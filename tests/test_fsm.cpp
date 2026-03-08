// ============================================================================
// test_fsm.cpp  –  OBC-SAD FSM unit tests (v0.2)
//
// Zero external dependencies: uses a minimal hand-rolled test harness.
//
// Test groups
// ───────────
//  T1  Table completeness
//        T1.1  Every concrete state has a path to SAFE on TRIG_FAULT_SAFE
//        T1.2  Every concrete state has a path to ERROR on TRIG_FAULT_FATAL
//        T1.3  STOP_RF is handled from all four RF states
//        T1.4  FAULT_WARN is a self-transition from any state
//
//  T2  Happy-path state sequences
//        T2.1  Bring-up: BOOTING → STANDBY
//        T2.2  Config / arm: STANDBY → CONFIGURING → ARMED (via TRIG_CONFIG_OK)
//        T2.3  Manual arm:   CONFIGURING → ARMED (via TRIG_CMD_ARM)
//        T2.4  RX streaming: ARMED → RX_IDLE → RX_STREAM → RX_IDLE → ARMED
//        T2.5  TX streaming: ARMED → TX_IDLE → TX_STREAM → TX_IDLE → ARMED
//        T2.6  STOP_RF from streaming: RX_STREAM → ARMED in one step
//        T2.7  Recovery: ARMED → SAFE (FAULT_SAFE) → STANDBY (CMD_RECOVER)
//
//  T3  Guard rejection
//        T3.1  CMD_START_STREAM rejected when dma_ready=false
//        T3.2  CMD_START_STREAM rejected when free_buf < MIN_FREE_BUF
//        T3.3  CMD_START_TX rejected when pa_overcurrent=true
//        T3.4  CMD_START_RX rejected when temp_rf >= TEMP_RF_MAX_C
//        T3.5  CMD_SET_CONFIG rejected from SAFE
//        T3.6  CMD_RECOVER rejected when fault_flags != 0
//        T3.7  FAULT_SAFE does not downgrade ERROR → SAFE
//
//  T4  Fault escalation / preemption
//        T4.1  FAULT_FATAL from RX_STREAM → ERROR (unconditional)
//        T4.2  FAULT_SAFE  from TX_STREAM → SAFE
//        T4.3  FAULT_FATAL from SAFE → ERROR (escalation)
//        T4.4  HEARTBEAT_TIMEOUT from ARMED → SAFE
//
//  T5  Invalid / unknown triggers
//        T5.1  Trigger with no matching row → REJECTED_NO_TRANSITION
// ============================================================================

#include "../fsm/fsm.h"

#include <cstdio>
#include <cstdlib>  // exit
#include <cstring>

// ── Minimal test harness ──────────────────────────────────────────────────────

static int s_tests_run    = 0;
static int s_tests_failed = 0;

#define CHECK(expr)                                                   \
    do {                                                              \
        ++s_tests_run;                                                \
        if (!(expr)) {                                                \
            ++s_tests_failed;                                         \
            printf("  FAIL  %s:%d  %s\n", __FILE__, __LINE__, #expr);\
        }                                                             \
    } while (0)

#define SECTION(name) printf("\n── %s ──\n", name)

// ── Helpers ───────────────────────────────────────────────────────────────────

// Return a context wired with all guard inputs in their "healthy / passing" state.
static fsm_ctx_t make_healthy_ctx()
{
    fsm_ctx_t ctx{};
    fsm_init(&ctx);
    ctx.config_valid   = true;
    ctx.temp_rf        = 25.0f;       // well within TEMP_RF_MAX_C
    ctx.pa_overcurrent = false;
    ctx.dma_ready      = true;
    ctx.free_buf       = MIN_FREE_BUF * 2;
    ctx.link_alive     = true;
    ctx.fault_flags    = 0u;
    ctx.on_state_change = nullptr;
    return ctx;
}

// Drive the FSM through the bring-up + arm sequence, returning an ARMED ctx.
static fsm_ctx_t reach_armed()
{
    fsm_ctx_t ctx = make_healthy_ctx();
    // BOOTING → STANDBY
    CHECK(fsm_handle(&ctx, TRIG_BOOT_COMPLETE) == fsm_result_t::OK);
    // STANDBY → CONFIGURING
    CHECK(fsm_handle(&ctx, TRIG_CMD_SET_CONFIG) == fsm_result_t::OK);
    // CONFIGURING → ARMED
    CHECK(fsm_handle(&ctx, TRIG_CONFIG_OK) == fsm_result_t::OK);
    CHECK(ctx.current_state == STATE_ARMED);
    return ctx;
}

// Drive to RX_IDLE from an ARMED context.
static fsm_ctx_t reach_rx_idle()
{
    fsm_ctx_t ctx = reach_armed();
    CHECK(fsm_handle(&ctx, TRIG_CMD_START_RX) == fsm_result_t::OK);
    CHECK(ctx.current_state == STATE_RX_IDLE);
    return ctx;
}

// Drive to TX_IDLE from an ARMED context.
static fsm_ctx_t reach_tx_idle()
{
    fsm_ctx_t ctx = reach_armed();
    CHECK(fsm_handle(&ctx, TRIG_CMD_START_TX) == fsm_result_t::OK);
    CHECK(ctx.current_state == STATE_TX_IDLE);
    return ctx;
}

// ── T1: Table completeness ────────────────────────────────────────────────────

// States that should appear in completeness checks (excludes sentinels).
static const state_t k_concrete_states[] = {
    STATE_BOOTING, STATE_STANDBY, STATE_CONFIGURING, STATE_ARMED,
    STATE_RX_IDLE, STATE_RX_STREAM, STATE_TX_IDLE, STATE_TX_STREAM,
    STATE_SAFE, STATE_ERROR,
};

// Check that firing trig from 'from' produces result 'expected_result'
// (without caring about the destination state).
static bool can_fire(state_t from, trigger_t trig)
{
    fsm_ctx_t ctx = make_healthy_ctx();
    ctx.current_state = from;
    return fsm_handle(&ctx, trig) == fsm_result_t::OK;
}

static void t1_table_completeness()
{
    SECTION("T1 – Table completeness");

    // T1.1 Every concrete state has a path to SAFE on FAULT_SAFE,
    //       except ERROR (which is guarded out, correctly).
    for (state_t s : k_concrete_states) {
        fsm_ctx_t ctx = make_healthy_ctx();
        ctx.current_state = s;
        auto result = fsm_handle(&ctx, TRIG_FAULT_SAFE);

        if (s == STATE_ERROR) {
            // FAULT_SAFE must be rejected from ERROR (guard: g_not_error).
            CHECK(result == fsm_result_t::REJECTED_GUARD_FAILED);
        } else {
            CHECK(result == fsm_result_t::OK);
            CHECK(ctx.current_state == STATE_SAFE);
        }
    }

    // T1.2 FAULT_FATAL reaches ERROR from every state (no guard).
    for (state_t s : k_concrete_states) {
        fsm_ctx_t ctx = make_healthy_ctx();
        ctx.current_state = s;
        CHECK(fsm_handle(&ctx, TRIG_FAULT_FATAL) == fsm_result_t::OK);
        CHECK(ctx.current_state == STATE_ERROR);
    }

    // T1.3 STOP_RF is handled from all four RF states.
    for (state_t s : { STATE_RX_IDLE, STATE_RX_STREAM,
                       STATE_TX_IDLE, STATE_TX_STREAM })
    {
        CHECK(can_fire(s, TRIG_CMD_STOP_RF));
        fsm_ctx_t ctx = make_healthy_ctx();
        ctx.current_state = s;
        fsm_handle(&ctx, TRIG_CMD_STOP_RF);
        CHECK(ctx.current_state == STATE_ARMED);
    }

    // T1.4 FAULT_WARN is a successful self-transition from any state.
    for (state_t s : k_concrete_states) {
        fsm_ctx_t ctx = make_healthy_ctx();
        ctx.current_state = s;
        CHECK(fsm_handle(&ctx, TRIG_FAULT_WARN) == fsm_result_t::OK);
        CHECK(ctx.current_state == s);  // must not change
    }
}

// ── T2: Happy-path sequences ──────────────────────────────────────────────────

static void t2_happy_paths()
{
    SECTION("T2 – Happy-path sequences");

    // T2.1 Bring-up
    {
        fsm_ctx_t ctx = make_healthy_ctx();
        CHECK(ctx.current_state == STATE_BOOTING);
        CHECK(fsm_handle(&ctx, TRIG_BOOT_COMPLETE) == fsm_result_t::OK);
        CHECK(ctx.current_state == STATE_STANDBY);
    }

    // T2.2 Config / arm via TRIG_CONFIG_OK
    {
        fsm_ctx_t ctx = make_healthy_ctx();
        fsm_handle(&ctx, TRIG_BOOT_COMPLETE);
        CHECK(fsm_handle(&ctx, TRIG_CMD_SET_CONFIG) == fsm_result_t::OK);
        CHECK(ctx.current_state == STATE_CONFIGURING);
        CHECK(fsm_handle(&ctx, TRIG_CONFIG_OK) == fsm_result_t::OK);
        CHECK(ctx.current_state == STATE_ARMED);
    }

    // T2.3 Manual arm via TRIG_CMD_ARM
    {
        fsm_ctx_t ctx = make_healthy_ctx();
        fsm_handle(&ctx, TRIG_BOOT_COMPLETE);
        fsm_handle(&ctx, TRIG_CMD_SET_CONFIG);
        CHECK(fsm_handle(&ctx, TRIG_CMD_ARM) == fsm_result_t::OK);
        CHECK(ctx.current_state == STATE_ARMED);
    }

    // T2.4 Full RX streaming cycle
    {
        fsm_ctx_t ctx = reach_armed();
        CHECK(fsm_handle(&ctx, TRIG_CMD_START_RX)     == fsm_result_t::OK);
        CHECK(ctx.current_state == STATE_RX_IDLE);
        CHECK(fsm_handle(&ctx, TRIG_CMD_START_STREAM)  == fsm_result_t::OK);
        CHECK(ctx.current_state == STATE_RX_STREAM);
        CHECK(fsm_handle(&ctx, TRIG_CMD_STOP_STREAM)   == fsm_result_t::OK);
        CHECK(ctx.current_state == STATE_RX_IDLE);
        CHECK(fsm_handle(&ctx, TRIG_CMD_STOP_RF)       == fsm_result_t::OK);
        CHECK(ctx.current_state == STATE_ARMED);
    }

    // T2.5 Full TX streaming cycle
    {
        fsm_ctx_t ctx = reach_armed();
        CHECK(fsm_handle(&ctx, TRIG_CMD_START_TX)     == fsm_result_t::OK);
        CHECK(ctx.current_state == STATE_TX_IDLE);
        CHECK(fsm_handle(&ctx, TRIG_CMD_START_STREAM) == fsm_result_t::OK);
        CHECK(ctx.current_state == STATE_TX_STREAM);
        CHECK(fsm_handle(&ctx, TRIG_CMD_STOP_STREAM)  == fsm_result_t::OK);
        CHECK(ctx.current_state == STATE_TX_IDLE);
        CHECK(fsm_handle(&ctx, TRIG_CMD_STOP_RF)      == fsm_result_t::OK);
        CHECK(ctx.current_state == STATE_ARMED);
    }

    // T2.6 STOP_RF from RX_STREAM in one step (stream flush + chain disable)
    {
        fsm_ctx_t ctx = reach_rx_idle();
        fsm_handle(&ctx, TRIG_CMD_START_STREAM);
        CHECK(ctx.current_state == STATE_RX_STREAM);
        CHECK(fsm_handle(&ctx, TRIG_CMD_STOP_RF) == fsm_result_t::OK);
        CHECK(ctx.current_state == STATE_ARMED);
    }

    // T2.7 FAULT_SAFE recovery cycle
    {
        fsm_ctx_t ctx = reach_armed();
        CHECK(fsm_handle(&ctx, TRIG_FAULT_SAFE) == fsm_result_t::OK);
        CHECK(ctx.current_state == STATE_SAFE);
        // Clear fault flags as the operator would.
        ctx.fault_flags = 0u;
        CHECK(fsm_handle(&ctx, TRIG_CMD_RECOVER) == fsm_result_t::OK);
        CHECK(ctx.current_state == STATE_STANDBY);
    }
}

// ── T3: Guard rejection ───────────────────────────────────────────────────────

static void t3_guard_rejection()
{
    SECTION("T3 – Guard rejection");

    // T3.1 CMD_START_STREAM rejected when DMA not ready.
    {
        fsm_ctx_t ctx = reach_rx_idle();
        ctx.dma_ready = false;
        CHECK(fsm_handle(&ctx, TRIG_CMD_START_STREAM) == fsm_result_t::REJECTED_GUARD_FAILED);
        CHECK(ctx.current_state == STATE_RX_IDLE);  // no state change
    }

    // T3.2 CMD_START_STREAM rejected when free_buf too small.
    {
        fsm_ctx_t ctx = reach_rx_idle();
        ctx.free_buf = MIN_FREE_BUF - 1u;
        CHECK(fsm_handle(&ctx, TRIG_CMD_START_STREAM) == fsm_result_t::REJECTED_GUARD_FAILED);
        CHECK(ctx.current_state == STATE_RX_IDLE);
    }

    // T3.3 CMD_START_TX rejected when PA overcurrent tripped.
    {
        fsm_ctx_t ctx = reach_armed();
        ctx.pa_overcurrent = true;
        CHECK(fsm_handle(&ctx, TRIG_CMD_START_TX) == fsm_result_t::REJECTED_GUARD_FAILED);
        CHECK(ctx.current_state == STATE_ARMED);
    }

    // T3.4 CMD_START_RX rejected when RF temperature at or above ceiling.
    {
        fsm_ctx_t ctx = reach_armed();
        ctx.temp_rf = TEMP_RF_MAX_C;  // at the ceiling, not below
        CHECK(fsm_handle(&ctx, TRIG_CMD_START_RX) == fsm_result_t::REJECTED_GUARD_FAILED);
        CHECK(ctx.current_state == STATE_ARMED);
    }

    // T3.5 CMD_SET_CONFIG rejected from SAFE (g_not_safe_or_error).
    {
        fsm_ctx_t ctx = reach_armed();
        fsm_handle(&ctx, TRIG_FAULT_SAFE);
        CHECK(ctx.current_state == STATE_SAFE);
        CHECK(fsm_handle(&ctx, TRIG_CMD_SET_CONFIG) == fsm_result_t::REJECTED_NO_TRANSITION);
        // Note: no row exists for (SAFE, SET_CONFIG) so it's NO_TRANSITION,
        // not GUARD_FAILED.  The guard on STANDBY row is unreachable from SAFE.
        CHECK(ctx.current_state == STATE_SAFE);
    }

    // T3.6 CMD_RECOVER rejected when fault_flags != 0 (g_fault_cleared).
    {
        fsm_ctx_t ctx = reach_armed();
        fsm_handle(&ctx, TRIG_FAULT_SAFE);
        // fault_flags set by a_enter_safe; do NOT clear them.
        CHECK(ctx.fault_flags != 0u);
        CHECK(fsm_handle(&ctx, TRIG_CMD_RECOVER) == fsm_result_t::REJECTED_GUARD_FAILED);
        CHECK(ctx.current_state == STATE_SAFE);
    }

    // T3.7 FAULT_SAFE does NOT downgrade ERROR (g_not_error).
    {
        fsm_ctx_t ctx = reach_armed();
        fsm_handle(&ctx, TRIG_FAULT_FATAL);
        CHECK(ctx.current_state == STATE_ERROR);
        CHECK(fsm_handle(&ctx, TRIG_FAULT_SAFE) == fsm_result_t::REJECTED_GUARD_FAILED);
        CHECK(ctx.current_state == STATE_ERROR);
    }
}

// ── T4: Fault escalation / preemption ────────────────────────────────────────

static void t4_fault_escalation()
{
    SECTION("T4 – Fault escalation / preemption");

    // T4.1 FAULT_FATAL from RX_STREAM → ERROR (unconditional).
    {
        fsm_ctx_t ctx = reach_rx_idle();
        fsm_handle(&ctx, TRIG_CMD_START_STREAM);
        CHECK(ctx.current_state == STATE_RX_STREAM);
        CHECK(fsm_handle(&ctx, TRIG_FAULT_FATAL) == fsm_result_t::OK);
        CHECK(ctx.current_state == STATE_ERROR);
        CHECK(ctx.fault_flags == 0xFFFFFFFFu);
    }

    // T4.2 FAULT_SAFE from TX_STREAM → SAFE.
    {
        fsm_ctx_t ctx = reach_tx_idle();
        fsm_handle(&ctx, TRIG_CMD_START_STREAM);
        CHECK(ctx.current_state == STATE_TX_STREAM);
        CHECK(fsm_handle(&ctx, TRIG_FAULT_SAFE) == fsm_result_t::OK);
        CHECK(ctx.current_state == STATE_SAFE);
    }

    // T4.3 FAULT_FATAL from SAFE → ERROR (escalation, no guard on FATAL).
    {
        fsm_ctx_t ctx = reach_armed();
        fsm_handle(&ctx, TRIG_FAULT_SAFE);
        CHECK(ctx.current_state == STATE_SAFE);
        CHECK(fsm_handle(&ctx, TRIG_FAULT_FATAL) == fsm_result_t::OK);
        CHECK(ctx.current_state == STATE_ERROR);
    }

    // T4.4 HEARTBEAT_TIMEOUT from ARMED → SAFE.
    {
        fsm_ctx_t ctx = reach_armed();
        CHECK(fsm_handle(&ctx, TRIG_HEARTBEAT_TIMEOUT) == fsm_result_t::OK);
        CHECK(ctx.current_state == STATE_SAFE);
    }
}

// ── T5: Invalid / unknown triggers ───────────────────────────────────────────

static void t5_invalid_triggers()
{
    SECTION("T5 – Invalid / unknown triggers");

    // T5.1 Trigger that has no row for the current state.
    {
        fsm_ctx_t ctx = make_healthy_ctx();  // BOOTING
        // STOP_STREAM has no row in BOOTING
        CHECK(fsm_handle(&ctx, TRIG_CMD_STOP_STREAM) == fsm_result_t::REJECTED_NO_TRANSITION);
        CHECK(ctx.current_state == STATE_BOOTING);
    }

    // T5.2 CMD_START_STREAM rejected from ARMED (no row exists).
    {
        fsm_ctx_t ctx = reach_armed();
        CHECK(fsm_handle(&ctx, TRIG_CMD_START_STREAM) == fsm_result_t::REJECTED_NO_TRANSITION);
        CHECK(ctx.current_state == STATE_ARMED);
    }

    // T5.3 CMD_RECOVER rejected from non-SAFE states (no row exists).
    {
        fsm_ctx_t ctx = reach_armed();
        CHECK(fsm_handle(&ctx, TRIG_CMD_RECOVER) == fsm_result_t::REJECTED_NO_TRANSITION);
        CHECK(ctx.current_state == STATE_ARMED);
    }
}

// ── T6: State-change callback ─────────────────────────────────────────────────

static int s_cb_count   = 0;
static state_t s_cb_from = STATE_INVALID;
static state_t s_cb_to   = STATE_INVALID;

static void on_change(state_t from, state_t to, trigger_t, fsm_ctx_t *)
{
    ++s_cb_count;
    s_cb_from = from;
    s_cb_to   = to;
}

static void t6_state_change_callback()
{
    SECTION("T6 – State-change callback");

    s_cb_count = 0;
    fsm_ctx_t ctx = make_healthy_ctx();
    ctx.on_state_change = on_change;

    fsm_handle(&ctx, TRIG_BOOT_COMPLETE);  // BOOTING → STANDBY
    CHECK(s_cb_count == 1);
    CHECK(s_cb_from == STATE_BOOTING);
    CHECK(s_cb_to   == STATE_STANDBY);

    // FAULT_WARN is a self-transition; callback must NOT fire.
    int before = s_cb_count;
    fsm_handle(&ctx, TRIG_FAULT_WARN);
    CHECK(s_cb_count == before);
}

// ── Entry point ───────────────────────────────────────────────────────────────

int main()
{
    printf("=== OBC-SAD FSM Unit Tests ===\n");
    printf("Transition table size: %zu rows\n\n", fsm_table_size());

    t1_table_completeness();
    t2_happy_paths();
    t3_guard_rejection();
    t4_fault_escalation();
    t5_invalid_triggers();
    t6_state_change_callback();

    printf("\n══════════════════════════════\n");
    printf("Results: %d / %d passed\n", s_tests_run - s_tests_failed, s_tests_run);

    if (s_tests_failed > 0) {
        printf("FAILED: %d test(s)\n", s_tests_failed);
        return EXIT_FAILURE;
    }

    printf("ALL TESTS PASSED\n");
    return EXIT_SUCCESS;
}
