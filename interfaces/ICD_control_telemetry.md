# ICD: Control and Telemetry Interface (TC/TM/HK/EV/CMD)

> **Document ID:** PS-ICD-001
> **Status:** Baseline (file-based protocol) — Pre-PDR
> **Relates to:** [IF_REQ.md](../requirements/IF_REQ.md), [docs/08_telemetry_events.md](../docs/08_telemetry_events.md)

---

## 1. Interface Overview

The control and telemetry interface uses the Satrev three-folder model exclusively. There is no dedicated real-time TC/TM channel separate from the file interface. All control and status exchange occurs through files in `uplink/` and `downlink/`.

```
Ground  ──[TC file]──►  uplink/  ──[Payload OBC polls]──►  Payload OBC
Payload OBC  ──[HK/EV/ACK files]──►  downlink/  ──[Satrev transmits]──►  Ground
```

This model introduces TC delivery latency equal to the sum of:
1. Ground-to-bus uplink RF propagation + Satrev delivery to `uplink/`.
2. Payload OBC polling interval (`TBD_poll_s` s).
3. TC parsing and execution time.

Total end-to-end TC latency (worst case) = `TBD_tc_e2e_latency_s` seconds. (ASM-024)

---

## 2. Telecommand (TC) Protocol

### 2.1 TC File Lifecycle

```mermaid
sequenceDiagram
    participant GS as Ground Station
    participant FS as Satrev uplink/ folder
    participant ROBC as Payload OBC

    GS->>FS: Deposit TC file (atomic)
    note over FS: File visible to Payload OBC
    ROBC->>FS: Poll (every TBD_poll_s s)
    FS-->>ROBC: List new files
    ROBC->>ROBC: Read TC file
    ROBC->>ROBC: Validate format
    ROBC->>ROBC: Verify authentication (HMAC-SHA256)
    ROBC->>ROBC: Dispatch command(s)
    ROBC->>FS: Write ACK file to downlink/
    note over FS: File marked as processed in Payload OBC log
```

### 2.2 TC File Schema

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
    },
    {
      "command_id": 2,
      "command_name": "CMD_CFG_HK_CADENCE",
      "execute_mode": "TIMED",
      "execute_utc": "2026-03-08T15:00:00Z",
      "parameters": {
        "cadence_s": 5
      }
    }
  ],
  "auth_algorithm": "HMAC-SHA256",
  "auth_key_id": "TC_AUTH_KEY-001",
  "auth_tag": "d4e5f6a7b8c9d0e1f2a3b4c5d6e7f8a9b0c1d2e3f4a5b6c7d8e9f0a1b2c3d4e5"
}
```

### 2.3 TC File Naming Convention

```
PS_TC_{SPACECRAFT_ID}_{UTC_CREATED}_{SEQUENCE}.json

Example:
PS_TC_PS-01_20260308T130000Z_0501.json
```

### 2.4 TC Validation Rules

The Payload OBC shall reject a TC file if any of the following apply:

| Rule | Rejection Code | Event |
|---|---|---|
| JSON parse error | INVALID_FORMAT | EV-0x0101 |
| `tc_version` not supported | UNSUPPORTED_VERSION | EV-0x0101 |
| `spacecraft_target_id` ≠ own ID | WRONG_TARGET | EV-0x0101 |
| `sequence_counter` ≤ last accepted counter | REPLAY_ATTACK | EV-0x0102 |
| `auth_key_id` not found in key store | UNKNOWN_KEY | EV-0x0102 |
| HMAC verification fails | AUTH_FAIL | EV-0x0102 |
| Any `command_name` unknown | UNKNOWN_CMD | EV-0x0101 |
| Command not permitted in current FSM state | CMD_NOT_IN_STATE | EV-0x0110 |

### 2.5 TC Acknowledgement File

Written to `downlink/` within `TBD_ack_latency_s` s of TC receipt:

```json
{
  "ack_version": "1.0",
  "packet_type": "ACK",
  "tc_id": "TC-20260308-001",
  "tc_sequence_counter": 501,
  "receipt_utc": "2026-03-08T13:00:01.234Z",
  "fsm_state_at_receipt": "STANDBY",
  "result": "ACCEPTED",
  "command_results": [
    {
      "command_id": 1,
      "status": "ACCEPTED",
      "detail": "Plan loaded, 3 takes scheduled"
    },
    {
      "command_id": 2,
      "status": "SCHEDULED",
      "detail": "Will execute at 2026-03-08T15:00:00Z"
    }
  ]
}
```

**ACK file naming:** `PS_ACK_{TC_ID}_{UTC}.json`

---

## 3. Housekeeping (HK) Protocol

HK packets are written periodically to `downlink/`. Each HK packet is a self-contained JSON file. Naming: `PS_HK_{UTC}_{SEQ}.json`.

For high-frequency HK during ACTIVE state, individual files per packet may accumulate. At end of pass (or every `TBD_hk_batch_s` seconds), HK files shall be batched into a single `PS_HK_BATCH_{UTC_START}_{UTC_END}.json` to reduce file count. Individual files shall then be deleted from `downlink/` after batching (or after Satrev acknowledges pickup).

Full HK field schema: [docs/08_telemetry_events.md](../docs/08_telemetry_events.md) §2.2.

---

## 4. Event (EV) Protocol

Events are written immediately to `downlink/` when they occur, independently of the HK schedule. Each event is a separate file. At pass end, events are batch-archived into `PS_EV_LOG_{UTC_START}_{UTC_END}.json`.

**Critical events** (severity CRITICAL or FATAL) shall also trigger an immediate extra HK packet write to ensure ground has current system state in context.

Event naming: `PS_EV_{UTC}_{CODE}_{SEQ}.json`

Full event code table: [docs/08_telemetry_events.md](../docs/08_telemetry_events.md) §3.3.

---

## 5. Sequence Counter Anti-Replay

The Payload OBC maintains a persistent TC sequence counter in NVM. Each accepted TC must have a sequence counter strictly greater than the last accepted counter. This prevents replay attacks where a valid but old TC is re-deposited in `uplink/`.

After a reboot, the counter is restored from NVM. A first-time boot initializes the counter from `CMD_SEC_INIT_COUNTER` (ground command required before any operational TC will be accepted post-delivery).

---

## 6. Dual-Authorization Protocol

Commands marked `dual-auth` in [docs/08_telemetry_events.md](../docs/08_telemetry_events.md) §4.2 require:
1. TC₁: `ARM` command with the target command name.
2. TC₂: `EXECUTE` command with same target command name, within `TBD_dual_auth_window_s` seconds.

If TC₂ is not received within the window, the ARM expires silently. A new ARM must be sent.

```
GS: TC₁ → CMD_SEC_ARM { target: "CMD_SW_ACTIVATE" }
Payload OBC: ACK (armed, window open)
GS: TC₂ → CMD_SW_ACTIVATE { ... }   ← must arrive within TBD_dual_auth_window_s s
Payload OBC: ACK (executed)
```

---

## 7. Open Items

| Item | Ref | Status |
|---|---|---|
| CCSDS Space Packet encapsulation of TC/TM (if Satrev requires) | Satrev-Q-013 | TBD |
| Binary-packed HK format for bandwidth reduction | ASM-023 | Design decision pending |
| TC delivery latency budget confirmation | Satrev-Q-020 | TBD |

---

*End of TC/TM ICD*
