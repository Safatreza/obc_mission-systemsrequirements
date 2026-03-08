#pragma once
// ============================================================================
// trigger.h  –  OBC-SAD FSM trigger (event) definitions (v0.2)
//
// Triggers are grouped into:
//   0x00-0x0F   internal / autonomous events
//   0x10-0x1F   operator commands
//   0x20-0x2F   fault events
//   0x30-0x3F   timeout / link events
// ============================================================================

#include <cstdint>
#include <string_view>

enum trigger_t : uint8_t {
    // ── Internal / autonomous ─────────────────────────────────────────────
    TRIG_BOOT_COMPLETE      = 0x00,  // BOOTING → STANDBY  (fired by init code)
    TRIG_CONFIG_OK          = 0x01,  // CONFIGURING → ARMED (apply succeeded)

    // ── Operator commands ─────────────────────────────────────────────────
    TRIG_CMD_SET_CONFIG     = 0x10,  // load new config
    TRIG_CMD_ARM            = 0x11,  // manual arm after config ready
    TRIG_CMD_START_RX       = 0x12,  // enable RX chain
    TRIG_CMD_START_TX       = 0x13,  // enable TX chain
    TRIG_CMD_START_STREAM   = 0x14,  // start IQ DMA stream
    TRIG_CMD_STOP_STREAM    = 0x15,  // stop IQ DMA stream (keep chain on)
    TRIG_CMD_STOP_RF        = 0x16,  // disable RF chain → back to ARMED
    TRIG_CMD_RECOVER        = 0x17,  // attempt recovery from SAFE

    // ── Fault events ──────────────────────────────────────────────────────
    TRIG_FAULT_WARN         = 0x20,  // soft warning; policy: stay in state
    TRIG_FAULT_SAFE         = 0x21,  // moderate fault  → SAFE
    TRIG_FAULT_FATAL        = 0x22,  // unrecoverable   → ERROR

    // ── Timeout / link ────────────────────────────────────────────────────
    TRIG_HEARTBEAT_TIMEOUT  = 0x30,  // HB missed; policy: → SAFE

    // Sentinel – keep last
    TRIG_COUNT
};

// ----------------------------------------------------------------------------
// to_string
// ----------------------------------------------------------------------------
constexpr std::string_view trigger_to_str(trigger_t t) noexcept
{
    switch (t) {
        case TRIG_BOOT_COMPLETE:     return "BOOT_COMPLETE";
        case TRIG_CONFIG_OK:         return "CONFIG_OK";
        case TRIG_CMD_SET_CONFIG:    return "CMD_SET_CONFIG";
        case TRIG_CMD_ARM:           return "CMD_ARM";
        case TRIG_CMD_START_RX:      return "CMD_START_RX";
        case TRIG_CMD_START_TX:      return "CMD_START_TX";
        case TRIG_CMD_START_STREAM:  return "CMD_START_STREAM";
        case TRIG_CMD_STOP_STREAM:   return "CMD_STOP_STREAM";
        case TRIG_CMD_STOP_RF:       return "CMD_STOP_RF";
        case TRIG_CMD_RECOVER:       return "CMD_RECOVER";
        case TRIG_FAULT_WARN:        return "FAULT_WARN";
        case TRIG_FAULT_SAFE:        return "FAULT_SAFE";
        case TRIG_FAULT_FATAL:       return "FAULT_FATAL";
        case TRIG_HEARTBEAT_TIMEOUT: return "HEARTBEAT_TIMEOUT";
        default:                     return "UNKNOWN";
    }
}
