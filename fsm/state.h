#pragma once
// ============================================================================
// state.h  –  OBC-SAD FSM state definitions (v0.2)
//
// Enum layout:
//   0x00        sentinel / unset
//   0x10-0x17   operational states (stable + RF streaming)
//   0x20-0x21   terminal/fault states
//   0xFF        wildcard used only inside the transition table
// ============================================================================

#include <cstdint>
#include <string_view>

enum state_t : uint8_t {
    // ── Sentinel ─────────────────────────────────────────────────────────
    STATE_INVALID      = 0x00,   // unset / catch-all

    // ── Operational ──────────────────────────────────────────────────────
    STATE_BOOTING      = 0x10,   // HW init in progress
    STATE_STANDBY      = 0x11,   // idle, no config loaded
    STATE_CONFIGURING  = 0x12,   // config being applied
    STATE_ARMED        = 0x13,   // config valid, RF chains off

    STATE_RX_IDLE      = 0x14,   // RX chain on, no IQ stream
    STATE_RX_STREAM    = 0x15,   // RX chain on + IQ DMA stream active

    STATE_TX_IDLE      = 0x16,   // TX chain on, no IQ stream
    STATE_TX_STREAM    = 0x17,   // TX chain on + IQ DMA stream active

    // ── Fault ────────────────────────────────────────────────────────────
    STATE_SAFE         = 0x20,   // RF off, throttled – recoverable
    STATE_ERROR        = 0x21,   // fatal latch – requires reboot / ground cmd

    // ── Transition-table internal only ───────────────────────────────────
    STATE_ANY          = 0xFF,   // wildcard: matches every current state
};

// ----------------------------------------------------------------------------
// to_string
// ----------------------------------------------------------------------------
constexpr std::string_view state_to_str(state_t s) noexcept
{
    switch (s) {
        case STATE_INVALID:      return "INVALID";
        case STATE_ANY:          return "ANY";
        case STATE_BOOTING:      return "BOOTING";
        case STATE_STANDBY:      return "STANDBY";
        case STATE_CONFIGURING:  return "CONFIGURING";
        case STATE_ARMED:        return "ARMED";
        case STATE_RX_IDLE:      return "RX_IDLE";
        case STATE_RX_STREAM:    return "RX_STREAM";
        case STATE_TX_IDLE:      return "TX_IDLE";
        case STATE_TX_STREAM:    return "TX_STREAM";
        case STATE_SAFE:         return "SAFE";
        case STATE_ERROR:        return "ERROR";
        default:                 return "UNKNOWN";
    }
}
