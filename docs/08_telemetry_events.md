# Telemetry, Events, and Command Protocol

> **Document ID:** PS-DOC-008
> **Status:** Baseline — Pre-PDR
> **Heritage Basis:** DS-CLOUDSAT-001/003, DS-SMAP-003
> **Relates to:** [interfaces/ICD_control_telemetry.md](../interfaces/ICD_control_telemetry.md), [IF_REQ.md](../requirements/IF_REQ.md)

---

## 1. Overview

The payload produces three distinct types of information destined for the ground:

| Type | Acronym | Rate | Description |
|---|---|---|---|
| Housekeeping | HK | Periodic | Scheduled health/status telemetry |
| Events | EV | Asynchronous | Notifications triggered by state changes or anomalies |
| Telemetry | TM | Continuous stream | Encapsulating frame for HK + EV; also used for acknowledgements |

These are distinct from **bulk IQ data** (see [interfaces/ICD_bulk_data.md](../interfaces/ICD_bulk_data.md)). TC/TM/HK/EV use the same file-based channel but have size, priority, and formatting distinctions.

---

## 2. Housekeeping (HK)

### 2.1 HK Update Cadence

| FSM State | HK Cadence | Rationale |
|---|---|---|
| SAFE | `TBD_safe_hk_cadence_s` s (slow; ~60 s) | Minimize power in anomaly mode |
| STANDBY | `TBD_nominal_hk_cadence_s` s (~10 s) | Routine monitoring |
| READY | `TBD_nominal_hk_cadence_s` s | Same as STANDBY |
| WARMUP | `TBD_active_hk_cadence_s` s (~2 s) | Higher rate during transition |
| ACTIVE | `TBD_active_hk_cadence_s` s (~2 s) | High-rate thermal/power monitoring |
| POST-TAKE | `TBD_nominal_hk_cadence_s` s | Return to nominal |
| MAINTENANCE | `TBD_nominal_hk_cadence_s` s | Nominal |

### 2.2 HK Packet Structure

Each HK packet is a JSON file written to `downlink/` (or optionally formatted as a CCSDS Space Packet).

**Mandatory HK fields:**

```json
{
  "hk_version": "1.0",
  "packet_type": "HK",
  "sequence_counter": 12345,
  "spacecraft_utc": "2026-03-08T14:35:10.500000Z",
  "time_quality": "GPS_LOCKED",
  "fsm_state": "ACTIVE",
  "fsm_state_duration_s": 42.3,
  "tx_inhibit_status": "CLEARED",
  "reboot_count": 2,
  "last_reboot_reason": "WDT_EXPIRY",
  "power": {
    "input_voltage_v": 28.1,
    "input_current_a": 1.42,
    "pa_drain_current_ma": 320.5,
    "pa_drain_voltage_v": 5.0
  },
  "thermal": {
    "obc_temp_c": 24.3,
    "pa_temp_c": 41.7,
    "adc_temp_c": 22.1,
    "antenna_temp_c": -10.4
  },
  "storage": {
    "total_gb": 100.0,
    "used_gb": 23.4,
    "downlink_queue_files": 12,
    "downlink_queue_bytes": 549755813
  },
  "data_take": {
    "current_take_id": "0042",
    "takes_completed_today": 7,
    "takes_failed_today": 0,
    "ingest_rate_mbps": 85.3
  },
  "comms": {
    "tc_received_count": 143,
    "tc_rejected_count": 1,
    "last_tc_utc": "2026-03-08T13:00:00Z"
  },
  "fdir": {
    "active_fault_flags": 0,
    "watchdog_resets": 0
  }
}
```

**Total mandatory HK fields: 28.** The packet size in JSON is approximately 1–2 kB. For bandwidth-constrained scenarios, a binary-packed HK format may be defined (ASM-023).

---

## 3. Events (EV)

Events are asynchronous notifications. They are written immediately to `downlink/` in a dedicated event log file (not batched with HK to preserve timing).

### 3.1 Event Packet Structure

```json
{
  "ev_version": "1.0",
  "packet_type": "EV",
  "sequence_counter": 5001,
  "spacecraft_utc": "2026-03-08T14:30:22.001234Z",
  "event_code": "0x0050",
  "event_name": "TAKE_START",
  "severity": "INFO",
  "fsm_state_at_event": "ACTIVE",
  "parameters": {
    "take_id": "0042",
    "utc_first_pulse": "2026-03-08T14:30:22.000000Z"
  },
  "software_version": "1.2.3"
}
```

### 3.2 Severity Levels

| Level | Value | Action Required |
|---|---|---|
| `INFO` | 0 | No action required; nominal operations |
| `WARNING` | 1 | Ground awareness required; monitor trend |
| `CRITICAL` | 2 | Immediate ground action required; anomaly in progress |
| `FATAL` | 3 | Payload entered SAFE; system-level recovery required |

### 3.3 Complete Event Code Table

| Code | Name | Severity | Description |
|---|---|---|---|
| EV-0x0010 | ENTERED_SAFE | FATAL | FSM entered SAFE state |
| EV-0x0011 | EXITING_SAFE | INFO | FSM recovering from SAFE |
| EV-0x0020 | ENTERED_STANDBY | INFO | FSM in STANDBY |
| EV-0x0030 | PLAN_LOADED | INFO | Take Plan accepted and validated |
| EV-0x0031 | TAKE_PRECOND_FAIL | WARNING | Precondition check failed before take |
| EV-0x0040 | WARMUP_START | INFO | Transmitter warmup initiated |
| EV-0x0041 | PA_FAULT | CRITICAL | PA health check failed |
| EV-0x0050 | TAKE_START | INFO | First radar pulse of data take |
| EV-0x0051 | TAKE_ABORTED_FAULT | CRITICAL | Take aborted due to on-board fault |
| EV-0x0060 | TAKE_COMPLETE | INFO | Data take completed normally |
| EV-0x0070 | ENTERED_MAINTENANCE | INFO | FSM in MAINTENANCE |
| EV-0x0101 | TC_REJECTED | WARNING | TC rejected — invalid format |
| EV-0x0102 | TC_AUTH_FAIL | CRITICAL | TC authentication failure |
| EV-0x0103 | PLAN_REJECTED | WARNING | Take Plan rejected — validation failed |
| EV-0x0110 | CMD_REJECTED_IN_SAFE | WARNING | Non-RECOVER command rejected in SAFE |
| EV-0x0201 | TAKE_COMPLETED_OK | INFO | Take file verified and moved to downlink |
| EV-0x0301 | TAKE_ABORTED_SAFE | WARNING | Take aborted due to SAFE entry |
| EV-0x0401 | INGEST_BUFFER_WARN | WARNING | DMA ring buffer fill > warn threshold |
| EV-0x0402 | INGEST_BUFFER_OVERFLOW | CRITICAL | DMA buffer overflow; samples lost |
| EV-0x0501 | COMPRESSION_INEFFECTIVE | INFO | Compression ratio below threshold; raw kept |
| EV-0x0601 | STORAGE_WARN | WARNING | Storage used > warn threshold |
| EV-0x0602 | STORAGE_FULL_OVERWRITE | WARNING | Storage full; oldest take overwritten |
| EV-0x0701 | BOOT_NORMAL | INFO | System booted normally |
| EV-0x0702 | BOOT_WDT_RESET | CRITICAL | System rebooted by watchdog expiry |
| EV-0x0703 | BOOT_POWER_CYCLE | INFO | System rebooted after power cycle |
| EV-0x0801 | TIME_SYNC_LOST | CRITICAL | Time synchronization lost |
| EV-0x0802 | TIME_SYNC_ACQUIRED | INFO | Time synchronization acquired |
| EV-0x0901 | THERMAL_WARN | WARNING | Thermal threshold warning |
| EV-0x0902 | THERMAL_CRITICAL | CRITICAL | Thermal critical threshold; safing |
| EV-0x0A01 | UPLINK_FOLDER_POLL_FAIL | WARNING | Cannot read uplink/ folder |
| EV-0x0A02 | DOWNLINK_WRITE_FAIL | CRITICAL | Cannot write to downlink/ folder |
| EV-0x0B01 | KEY_EXPIRY_WARN | WARNING | Encryption key approaching expiry |
| EV-0x0B02 | KEY_EXPIRED | CRITICAL | Encryption key expired; encryption disabled |

---

## 4. Commands (CMD)

### 4.1 Command Categories

| Category | Prefix | Description |
|---|---|---|
| FSM Control | `CMD_FSM_` | State transitions |
| Data Take | `CMD_TAKE_` | Take plan management |
| Configuration | `CMD_CFG_` | Parameter updates |
| Data Management | `CMD_DATA_` | File management, retransmit |
| Security | `CMD_SEC_` | Key updates, auth |
| Diagnostic | `CMD_DIAG_` | Loopback, test, dump |
| Software | `CMD_SW_` | Software load, verify, activate |

### 4.2 Command Table

| Command | Category | Description | Auth Required | Safe-State Allowed |
|---|---|---|---|---|
| `CMD_FSM_SAFE` | FSM | Force transition to SAFE | Yes | Yes |
| `CMD_FSM_RECOVER` | FSM | Recover from SAFE to STANDBY | Yes | Yes (only) |
| `CMD_FSM_MAINTENANCE` | FSM | Enter MAINTENANCE | Yes | No |
| `CMD_FSM_EXIT_MAINTENANCE` | FSM | Exit MAINTENANCE | Yes | No |
| `CMD_TAKE_LOAD_PLAN` | Take | Upload and activate a Take Plan | Yes | No |
| `CMD_TAKE_ABORT` | Take | Abort current take; return to STANDBY | Yes | No |
| `CMD_TAKE_STOP` | Take | Graceful stop of active take | Yes | No |
| `CMD_CFG_HK_CADENCE` | Config | Set HK update rate | Yes | No |
| `CMD_CFG_STORAGE_POLICY` | Config | Update overwrite/retention policy | Yes | No |
| `CMD_CFG_TIME_SYNC` | Config | Force time synchronization | Yes | No |
| `CMD_DATA_RETRANSMIT` | Data | Request retransmit of named file | Yes | No |
| `CMD_DATA_DELETE_STORAGE` | Data | Delete named file from storage/ | Yes | No |
| `CMD_DATA_CONFIRM_RECEIPT` | Data | Ground acknowledges received files | No | No |
| `CMD_SEC_UPDATE_KEY` | Security | Replace encryption/auth key | Yes (dual-auth) | No |
| `CMD_DIAG_LOOPBACK` | Diag | IQ loopback test (no RF emission) | Yes | No |
| `CMD_DIAG_DUMP_NVM` | Diag | Dump persistent state to downlink | Yes | No |
| `CMD_SW_LOAD` | Software | Load software image to storage | Yes (dual-auth) | No |
| `CMD_SW_VERIFY` | Software | Verify loaded software image | Yes | No |
| `CMD_SW_ACTIVATE` | Software | Activate and reboot with new software | Yes (dual-auth) | No |

**Dual-auth:** Commands marked "dual-auth" require two sequential authorized TCs (first arm, then execute) with a `TBD_dual_auth_window_s` second window between them.

### 4.3 TC File Format

A TC file deposited in `uplink/` follows this structure:

```json
{
  "tc_version": "1.0",
  "tc_id": "TC-20260308-001",
  "sequence_counter": 501,
  "spacecraft_target_id": "PS-01",
  "commands": [
    {
      "command_id": 1,
      "command_name": "CMD_TAKE_LOAD_PLAN",
      "execute_mode": "IMMEDIATE",
      "execute_utc": null,
      "parameters": {
        "plan_file": "take_plan_20260308_001.json"
      }
    }
  ],
  "auth_algorithm": "HMAC-SHA256",
  "auth_key_id": "TC_AUTH_KEY-001",
  "auth_tag": "d4e5f6..."
}
```

---

## 5. Telemetry Downlink File Conventions

| File type | Naming | Cadence | Size |
|---|---|---|---|
| HK packet | `PS_HK_{UTC}_{SEQ}.json` | Per HK interval | ~2 kB |
| Event | `PS_EV_{UTC}_{CODE}_{SEQ}.json` | Per event occurrence | ~1 kB |
| TC acknowledgement | `PS_ACK_{TC_ID}_{UTC}.json` | Per TC received | ~1 kB |
| HK batch | `PS_HK_BATCH_{UTC_START}_{UTC_END}.json` | Per pass | ~100 kB |
| Event log | `PS_EV_LOG_{UTC_START}_{UTC_END}.json` | Per pass | ~50 kB |

---

*End of Telemetry and Events Document*
