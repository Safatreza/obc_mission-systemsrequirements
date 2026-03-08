#pragma once
// ============================================================================
// fsm.h  –  OBC-SAD Finite State Machine (v0.2)
//
// Design rules
// ─────────────
//  • Only the transition table decides which transitions are legal.
//  • Guards are pure functions (no side-effects, return bool).
//  • Actions carry all side-effects; they execute before the state is updated
//    so ctx->current_state still reflects the OLD state during action execution.
//  • STATE_ANY in transition_t::from is a wildcard that matches every state.
//    Exact-state rows take priority over wildcard rows.
//  • fsm_handle is not re-entrant; callers must provide external locking if
//    multiple threads/ISRs post triggers.
// ============================================================================

#include <cstdint>
#include <string_view>
#include "state.h"
#include "trigger.h"

// ── Fault flag bitmask constants ─────────────────────────────────────────────
inline constexpr uint32_t FAULT_THERMAL    = (1u << 0);
inline constexpr uint32_t FAULT_PA_OVER_I  = (1u << 1);
inline constexpr uint32_t FAULT_LINK_LOSS  = (1u << 2);
inline constexpr uint32_t FAULT_DMA_ERR    = (1u << 3);
inline constexpr uint32_t FAULT_BUF_OVERFL = (1u << 4);
inline constexpr uint32_t FAULT_GENERIC    = (1u << 5);

// ── Interlock thresholds (tuneable at link time) ──────────────────────────────
inline constexpr float    TEMP_RF_MAX_C    = 85.0f;  // °C
inline constexpr uint32_t MIN_FREE_BUF     = 4096u;  // bytes

// ── FSM context ───────────────────────────────────────────────────────────────
//
// All fields marked "guard input" are written by the caller before
// (or concurrently with, under lock) calling fsm_handle().
//
struct fsm_ctx_t {
    // Current state – set by fsm_init / fsm_handle, read-only for callers.
    state_t  current_state;

    // ── Guard inputs (caller-maintained) ─────────────────────────────────
    bool     config_valid;       // a complete, validated config is loaded
    float    temp_rf;            // RF section temperature, °C
    bool     pa_overcurrent;     // PA current-limit trip flag
    bool     dma_ready;          // DMA controller allocated & ready
    uint32_t free_buf;           // free IQ buffer space, bytes
    bool     link_alive;         // uplink heartbeat within window

    // ── Latched fault bits ────────────────────────────────────────────────
    // Set by fault actions; cleared by caller before issuing CMD_RECOVER.
    uint32_t fault_flags;

    // ── Optional state-change hook ────────────────────────────────────────
    // Called after every successful transition, from within fsm_handle.
    // May be nullptr.
    using cb_t = void (*)(state_t from, state_t to, trigger_t trig,
                          fsm_ctx_t *ctx);
    cb_t on_state_change;
};

// ── Transition table types ────────────────────────────────────────────────────

using guard_fn_t  = bool (*)(const fsm_ctx_t *ctx);
using action_fn_t = void (*)(      fsm_ctx_t *ctx);

struct transition_t {
    state_t     from;    // STATE_ANY = wildcard; matches any current state
    trigger_t   trig;    // trigger that fires this row
    state_t     to;      // next state after successful transition
    guard_fn_t  guard;   // nullptr → guard always passes
    action_fn_t action;  // nullptr → no side-effect
};

// ── Dispatch result ───────────────────────────────────────────────────────────
enum class fsm_result_t : uint8_t {
    OK,                       // transition executed, state updated
    REJECTED_NO_TRANSITION,   // no table row matched (from, trig)
    REJECTED_GUARD_FAILED,    // row found but guard returned false
};

constexpr std::string_view fsm_result_to_str(fsm_result_t r) noexcept
{
    switch (r) {
        case fsm_result_t::OK:                    return "OK";
        case fsm_result_t::REJECTED_NO_TRANSITION: return "REJECTED_NO_TRANSITION";
        case fsm_result_t::REJECTED_GUARD_FAILED:  return "REJECTED_GUARD_FAILED";
        default:                                   return "UNKNOWN";
    }
}

// ── Public API ────────────────────────────────────────────────────────────────

// Initialise *ctx to default values and set state to STATE_BOOTING.
// Must be called exactly once before any fsm_handle call.
void fsm_init(fsm_ctx_t *ctx);

// Post trigger to the FSM.  Returns result code; never throws.
fsm_result_t fsm_handle(fsm_ctx_t *ctx, trigger_t trig);

// Expose transition table size for completeness checks in tests.
std::size_t fsm_table_size() noexcept;
