// ============================================================================
// fsm.cpp  –  OBC-SAD FSM implementation (v0.2)
//
// Structure
// ─────────
//  1. Guard functions   (pure, no side-effects)
//  2. Action functions  (side-effects; ctx->current_state = OLD state)
//  3. Transition table  (single source of truth)
//  4. fsm_init / fsm_handle / fsm_table_size
// ============================================================================

#include "fsm.h"
#include <cstdio>    // printf – swap for your telemetry logger
#include <cstring>   // memset
#include <iterator>  // std::size

// ============================================================================
// 1. Guard functions  (pure – no side-effects, return bool)
// ============================================================================

// Reject re-entering the config pipeline from a degraded state.
static bool g_not_safe_or_error(const fsm_ctx_t *ctx)
{
    return ctx->current_state != STATE_SAFE &&
           ctx->current_state != STATE_ERROR;
}

// A validated, complete config must be loaded.
static bool g_config_valid(const fsm_ctx_t *ctx)
{
    return ctx->config_valid;
}

// Power and thermal interlocks must be healthy before enabling any RF chain.
static bool g_interlocks_ok(const fsm_ctx_t *ctx)
{
    return !ctx->pa_overcurrent && (ctx->temp_rf < TEMP_RF_MAX_C);
}

// DMA controller and IQ buffer must have enough headroom for a stream.
static bool g_stream_resources_ok(const fsm_ctx_t *ctx)
{
    return ctx->dma_ready && (ctx->free_buf >= MIN_FREE_BUF);
}

// Operator must have cleared all latched fault bits before requesting recovery.
static bool g_fault_cleared(const fsm_ctx_t *ctx)
{
    return ctx->fault_flags == 0u;
}

// Prevent FAULT_SAFE from downgrading a fatal ERROR latch.
static bool g_not_error(const fsm_ctx_t *ctx)
{
    return ctx->current_state != STATE_ERROR;
}

// ============================================================================
// 2. Action functions  (side-effects)
//
// IMPORTANT: when an action executes ctx->current_state still holds the
// PRE-transition (old) state.  Actions such as a_stop_rx_chain use this to
// decide whether a DMA flush is needed before powering down the chain.
//
// Hardware calls are printf stubs.  Replace with real HAL calls.
// ============================================================================

static void a_start_hk_baseline(fsm_ctx_t *ctx)
{
    (void)ctx;
    printf("[ACT] start housekeeping baseline\n");
}

static void a_apply_config(fsm_ctx_t *ctx)
{
    (void)ctx;
    printf("[ACT] apply radio config (PLL, filters, gain tables)\n");
}

static void a_enable_rx_chain(fsm_ctx_t *ctx)
{
    (void)ctx;
    printf("[ACT] enable RX chain (LNA bias on, ADC clk enable)\n");
}

static void a_enable_tx_chain(fsm_ctx_t *ctx)
{
    (void)ctx;
    printf("[ACT] enable TX chain (PA bias on, DAC clk enable)\n");
}

// Idempotent – safe to call even when not actively streaming.
static void a_stop_iq_stream(fsm_ctx_t *ctx)
{
    (void)ctx;
    printf("[ACT] stop IQ DMA stream (flush, disable IRQ, reset descriptor ring)\n");
}

static void a_start_iq_stream(fsm_ctx_t *ctx)
{
    (void)ctx;
    printf("[ACT] start IQ DMA stream (arm descriptor ring, enable IRQ)\n");
}

// Stop RX chain.  Flushes the DMA pipeline first if we were streaming.
static void a_stop_rx_chain(fsm_ctx_t *ctx)
{
    if (ctx->current_state == STATE_RX_STREAM) {
        a_stop_iq_stream(ctx);
    }
    printf("[ACT] disable RX chain (LNA bias off, ADC clk disable)\n");
}

// Stop TX chain.  Flushes the DMA pipeline first if we were streaming.
static void a_stop_tx_chain(fsm_ctx_t *ctx)
{
    if (ctx->current_state == STATE_TX_STREAM) {
        a_stop_iq_stream(ctx);
    }
    printf("[ACT] disable TX chain (PA bias off, DAC clk disable)\n");
}

// Unconditionally bring all RF activity to a halt and latch a generic fault.
static void a_enter_safe(fsm_ctx_t *ctx)
{
    printf("[ACT] enter SAFE – disabling all RF\n");

    if (ctx->current_state == STATE_RX_STREAM ||
        ctx->current_state == STATE_TX_STREAM)
    {
        a_stop_iq_stream(ctx);
    }

    if (ctx->current_state == STATE_RX_IDLE ||
        ctx->current_state == STATE_RX_STREAM)
    {
        printf("[ACT]   disable RX chain\n");
    }
    else if (ctx->current_state == STATE_TX_IDLE ||
             ctx->current_state == STATE_TX_STREAM)
    {
        printf("[ACT]   disable TX chain\n");
    }

    ctx->fault_flags |= FAULT_GENERIC;
}

// Latch a fatal, unrecoverable fault.  Unconditionally halts all RF.
static void a_latch_error(fsm_ctx_t *ctx)
{
    printf("[ACT] FATAL – latching error state, all RF disabled\n");
    a_stop_iq_stream(ctx);  // idempotent
    printf("[ACT]   disable RX + TX chains\n");
    ctx->fault_flags = 0xFFFFFFFFu;  // saturate all bits; operator must clear
}

// Minimal reinitialisation on recovery from SAFE.
// Precondition: fault_flags == 0 (enforced by g_fault_cleared guard).
static void a_reinit_minimal(fsm_ctx_t *ctx)
{
    (void)ctx;
    printf("[ACT] minimal reinit after fault recovery\n");
}

// Log a soft warning; no hardware change.
static void a_log_warn(fsm_ctx_t *ctx)
{
    (void)ctx;
    printf("[ACT] WARN – soft fault logged (no state change)\n");
}

// ============================================================================
// 3. Transition table  (single source of truth)
//
// Column layout: { from, trig, to, guard, action }
//
// Priority rule (enforced in fsm_handle):
//   Exact-state rows   (from == current_state)  are checked BEFORE
//   Wildcard rows      (from == STATE_ANY).
//   Within each pass the first row whose guard passes wins.
//
// Wildcard rows appear at the END of the table to make priority obvious.
//
// Special 'to' value: STATE_ANY means "stay in current state" (self-transition).
//   Used for FAULT_WARN which must not change state.
// ============================================================================

static const transition_t k_transitions[] = {

    // ── Bring-up ─────────────────────────────────────────────────────────
    { STATE_BOOTING,      TRIG_BOOT_COMPLETE,     STATE_STANDBY,
      /*guard*/ nullptr,  /*action*/ a_start_hk_baseline },

    // ── Config / arm ─────────────────────────────────────────────────────
    // Load and apply a new radio configuration.
    { STATE_STANDBY,      TRIG_CMD_SET_CONFIG,    STATE_CONFIGURING,
      g_not_safe_or_error, a_apply_config },

    // Internal event: fired by apply-config logic when validation succeeds.
    { STATE_CONFIGURING,  TRIG_CONFIG_OK,         STATE_ARMED,
      nullptr,            nullptr },

    // Operator manual arm (alternative path if config already valid).
    { STATE_CONFIGURING,  TRIG_CMD_ARM,           STATE_ARMED,
      g_config_valid,     nullptr },

    // ── Enable RF chains ─────────────────────────────────────────────────
    { STATE_ARMED,        TRIG_CMD_START_RX,      STATE_RX_IDLE,
      g_interlocks_ok,    a_enable_rx_chain },

    { STATE_ARMED,        TRIG_CMD_START_TX,      STATE_TX_IDLE,
      g_interlocks_ok,    a_enable_tx_chain },

    // ── Start / stop IQ streaming ─────────────────────────────────────────
    { STATE_RX_IDLE,      TRIG_CMD_START_STREAM,  STATE_RX_STREAM,
      g_stream_resources_ok, a_start_iq_stream },

    { STATE_RX_STREAM,    TRIG_CMD_STOP_STREAM,   STATE_RX_IDLE,
      nullptr,            a_stop_iq_stream },

    { STATE_TX_IDLE,      TRIG_CMD_START_STREAM,  STATE_TX_STREAM,
      g_stream_resources_ok, a_start_iq_stream },

    { STATE_TX_STREAM,    TRIG_CMD_STOP_STREAM,   STATE_TX_IDLE,
      nullptr,            a_stop_iq_stream },

    // ── Stop RF (unconditionally allowed from any RF state) ───────────────
    // a_stop_rx/tx_chain inspects current_state to flush DMA when streaming.
    { STATE_RX_IDLE,      TRIG_CMD_STOP_RF,       STATE_ARMED,
      nullptr,            a_stop_rx_chain },

    { STATE_RX_STREAM,    TRIG_CMD_STOP_RF,       STATE_ARMED,
      nullptr,            a_stop_rx_chain },

    { STATE_TX_IDLE,      TRIG_CMD_STOP_RF,       STATE_ARMED,
      nullptr,            a_stop_tx_chain },

    { STATE_TX_STREAM,    TRIG_CMD_STOP_RF,       STATE_ARMED,
      nullptr,            a_stop_tx_chain },

    // ── Recovery from SAFE ───────────────────────────────────────────────
    // Operator must zero fault_flags before sending CMD_RECOVER.
    { STATE_SAFE,         TRIG_CMD_RECOVER,       STATE_STANDBY,
      g_fault_cleared,    a_reinit_minimal },

    // ─────────────────────────────────────────────────────────────────────
    // Wildcard rows (STATE_ANY) – checked AFTER all exact-state rows.
    // ─────────────────────────────────────────────────────────────────────

    // Soft warning: log but do not change state (to == STATE_ANY = stay).
    { STATE_ANY,          TRIG_FAULT_WARN,        STATE_ANY,
      nullptr,            a_log_warn },

    // Moderate fault: disable RF and enter safe mode.
    // Guard prevents downgrading a fatal ERROR latch.
    { STATE_ANY,          TRIG_FAULT_SAFE,        STATE_SAFE,
      g_not_error,        a_enter_safe },

    // Fatal fault: unconditional ERROR latch (no guard).
    { STATE_ANY,          TRIG_FAULT_FATAL,       STATE_ERROR,
      nullptr,            a_latch_error },

    // Heartbeat timeout: same policy as FAULT_SAFE.
    { STATE_ANY,          TRIG_HEARTBEAT_TIMEOUT, STATE_SAFE,
      g_not_error,        a_enter_safe },
};

// ============================================================================
// 4. Public API
// ============================================================================

void fsm_init(fsm_ctx_t *ctx)
{
    std::memset(ctx, 0, sizeof(*ctx));
    ctx->current_state = STATE_BOOTING;
    // Caller must set guard inputs (temp_rf, dma_ready, etc.) before
    // posting any trigger that requires them.
}

std::size_t fsm_table_size() noexcept
{
    return std::size(k_transitions);
}

// ----------------------------------------------------------------------------
// fsm_handle – two-pass table dispatch
//
// Pass 0: scan for rows where from == current_state (exact match).
// Pass 1: scan for rows where from == STATE_ANY      (wildcard).
//
// Within each pass: first row whose (trig matches AND guard passes) wins.
// If a row matches on (from, trig) but its guard fails the scan continues –
// this allows stacked rows with different guards on the same (from, trig).
//
// Tracking variables:
//   found_any_row – true if any row matched on (from/ANY, trig); used to
//                   distinguish REJECTED_NO_TRANSITION from GUARD_FAILED.
//   matched       – pointer to the winning row (guard passed).
// ----------------------------------------------------------------------------
fsm_result_t fsm_handle(fsm_ctx_t *ctx, trigger_t trig)
{
    const transition_t *matched   = nullptr;
    bool                found_any = false;

    for (int pass = 0; pass < 2 && !matched; ++pass) {
        for (const auto &row : k_transitions) {
            // pass 0 = exact, pass 1 = wildcard
            if (pass == 0 && row.from != ctx->current_state) continue;
            if (pass == 1 && row.from != STATE_ANY)          continue;
            if (row.trig != trig)                             continue;

            found_any = true;

            if (row.guard && !row.guard(ctx)) continue;  // guard blocked; try next

            matched = &row;
            break;
        }
    }

    if (!matched) {
        printf("[FSM] %s  state=%-14s  trig=%s\n",
               found_any ? "REJECTED_GUARD_FAILED " : "REJECTED_NO_TRANSITION",
               state_to_str(ctx->current_state).data(),
               trigger_to_str(trig).data());
        return found_any ? fsm_result_t::REJECTED_GUARD_FAILED
                         : fsm_result_t::REJECTED_NO_TRANSITION;
    }

    // ── Execute action (current_state is still the OLD state here) ────────
    if (matched->action) {
        matched->action(ctx);
    }

    // ── Resolve next state ────────────────────────────────────────────────
    // STATE_ANY as 'to' is a self-transition: stay in current state.
    const state_t old_state = ctx->current_state;
    const state_t new_state = (matched->to == STATE_ANY) ? old_state : matched->to;

    ctx->current_state = new_state;

    printf("[FSM] %-14s --%s--> %s\n",
           state_to_str(old_state).data(),
           trigger_to_str(trig).data(),
           state_to_str(new_state).data());

    // ── State-change notification ─────────────────────────────────────────
    if (ctx->on_state_change && new_state != old_state) {
        ctx->on_state_change(old_state, new_state, trig, ctx);
    }

    return fsm_result_t::OK;
}
