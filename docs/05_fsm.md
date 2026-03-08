# Payload Finite State Machine (FSM)

> **Document ID:** PS-DOC-005
> **Status:** Baseline — Pre-PDR
> **Heritage Basis:** DS-SMAP-001, DS-CLOUDSAT-001, DS-CLOUDSAT-002
> **Relates to:** [FDIR_REQ.md](../requirements/FDIR_REQ.md), [OBC_REQ.md](../requirements/OBC_REQ.md)

---

## 1. Design Principles

1. **TX-inhibit is the default.** After any power-on or reset, the transmitter is hardware-inhibited. The inhibit is cleared only by an explicit authenticated ground command for each data take. No software logic can auto-clear the inhibit without a ground authorization.
2. **SAFE state is always reachable.** From any state, a SAFE transition must be possible. SAFE is the highest-priority state; no state transition can block a SAFE request.
3. **Invalid transitions are rejected, not silently ignored.** (Heritage: DS-SMAP-001.) An invalid transition request generates an event with the current state and the rejected transition type.
4. **State is persistent.** The current FSM state and transition history are written to NVM on every state change. After reboot, the FSM recovers to SAFE state (not the pre-reboot state) and generates a reboot event.
5. **One state at a time.** The payload is a single-threaded FSM with respect to operational mode; sub-states are not nested. This simplifies ground monitoring and anomaly diagnosis.

---

## 2. State Definitions

| State ID | State Name | TX Status | Power Level | Description |
|---|---|---|---|---|
| `S0` | **SAFE** | Inhibited (hardware) | Minimum | Default post-boot/fault state. Transmitter hardware-inhibited. Minimal HK only. Awaits ground recovery command. |
| `S1` | **STANDBY** | Inhibited (hardware + software) | Low | Healthy idle state. Ready to receive commands and Take Plans. HK at nominal rate. |
| `S2` | **READY** | Inhibited (software only) | Nominal | Take Plan loaded and validated. System preconditions checked. Awaiting T₀ (scheduled start). |
| `S3` | **WARMUP** | Inhibited (software) | Pre-transmit | PA biasing, oscillator stabilization. Duration = `TBD_warmup_time_s` s. |
| `S4` | **ACTIVE** | ENABLED | High | Radar transmitting and receiving. IQ data being acquired and streamed to storage. |
| `S5` | **POST-TAKE** | Inhibited (hardware reasserted) | Nominal | Data take complete. Flushing IQ file, computing checksum, writing manifest, moving to `downlink/`. |
| `S6` | **MAINTENANCE** | Inhibited (hardware) | Nominal | Reserved for ground-commanded diagnostic operations, software updates, calibration. |

---

## 3. State Transition Diagram

```mermaid
stateDiagram-v2
    [*] --> S0 : Power-on / Reset

    S0 --> S1 : CMD_RECOVER\n[auth OK, no active faults]
    S0 --> S0 : Any fault or bus SAFE assertion

    S1 --> S0 : CMD_SAFE or any critical fault
    S1 --> S2 : CMD_LOAD_PLAN\n[Take Plan valid]
    S1 --> S6 : CMD_MAINTENANCE\n[auth OK]

    S2 --> S1 : CMD_ABORT or plan validation fail
    S2 --> S0 : Any critical fault
    S2 --> S3 : Scheduler fires at T₀ - Δwarm\n[all preconditions pass]

    S3 --> S4 : Warmup timer expires\n[PA health OK]
    S3 --> S1 : CMD_ABORT
    S3 --> S0 : PA fault or critical fault

    S4 --> S5 : Take duration D elapsed\n[normal completion]
    S4 --> S5 : CMD_STOP_TAKE\n[graceful stop]
    S4 --> S0 : Critical fault\n[partial file saved + flagged]

    S5 --> S1 : Post-take processing complete\n[manifest written, file moved]
    S5 --> S1 : More takes in plan?\n→ remains READY logic
    S5 --> S0 : Critical fault during post-take

    S6 --> S1 : CMD_EXIT_MAINTENANCE

    note right of S0 : TX hardware-inhibited\nMinimum HK only\nAwaits CMD_RECOVER

    note right of S4 : TX enabled\nHigh power draw\nThermal monitor active
```

---

## 4. Detailed State Descriptions

### S0 — SAFE

**Entry Actions:**
- Assert TX-inhibit via hardware GPIO (or hardware interlock).
- Cancel any in-progress data take scheduler event.
- If a data take was in progress: flush and close the IQ file with `VALIDITY = PARTIAL`. Write `EV-0x0301 (TAKE_ABORTED_SAFE)`.
- Reduce HK cadence to `TBD_safe_hk_cadence_s` s (minimum rate).
- Write NVM: `FSM_STATE = SAFE`, `SAFE_ENTRY_REASON = <fault code>`, timestamp.
- Write event `EV-0x0010 (ENTERED_SAFE)` to downlink folder.

**Steady-State Actions:**
- HK at minimum rate.
- Monitor bus safe mode signal.
- Accept only `CMD_RECOVER` command (all others rejected with `EV-0x0110 CMD_REJECTED_IN_SAFE`).

**Exit Actions (→ S1):**
- Verify no active faults (FDIR health check).
- Write event `EV-0x0011 (EXITING_SAFE)`.
- Restore nominal HK cadence.

**Guard Conditions for → S1:**
- CMD_RECOVER received with valid authentication.
- FDIR health check passes (no uncleared faults).
- Bus safe mode signal is deasserted (ASM-017).

---

### S1 — STANDBY

**Entry Actions:**
- Confirm TX-inhibit is asserted (hardware AND software).
- Write NVM: `FSM_STATE = STANDBY`.
- Write event `EV-0x0020 (ENTERED_STANDBY)`.
- Start HK at nominal cadence.

**Steady-State Actions:**
- Poll `uplink/` folder every `TBD_poll_s` seconds for new TC files.
- Process incoming CMDs.
- Accept and validate Take Plans.
- Update HK.
- Monitor FDIR watchpoints.

**Exit Conditions:**
- → S0: CMD_SAFE or FDIR critical fault.
- → S2: CMD_LOAD_PLAN with valid Take Plan.
- → S6: CMD_MAINTENANCE.

---

### S2 — READY

**Entry Actions:**
- Store validated Take Plan in NVM (in case of reboot before T₀).
- Write event `EV-0x0030 (PLAN_LOADED, take_id)`.
- Arm scheduler for T₀ - Δwarm.

**Steady-State Actions:**
- Continue HK.
- Continue polling uplink folder.
- Accept CMD_ABORT (cancels plan, returns to S1).
- Monitor time to T₀; publish countdown in HK.

**Preconditions checked before → S3 (all must pass):**
- System time is synchronized (time source valid).
- Power budget available (`TBD_min_power_w` W margin).
- Storage quota not exceeded (`TBD_storage_full_threshold_pct`%).
- No active critical faults.
- TX-inhibit is armed for this take (from Take Plan `tx_arm = true` field).

**If any precondition fails:** Abort to S1, write `EV-0x0031 (TAKE_PRECOND_FAIL, reason)`.

---

### S3 — WARMUP

**Entry Actions:**
- Begin PA biasing and oscillator stabilization sequence.
- Start warmup timer (`TBD_warmup_time_s` s).
- Write event `EV-0x0040 (WARMUP_START, take_id)`.

**Steady-State Actions:**
- Monitor PA health indicators (drain current, temperature).
- Accept CMD_ABORT (go to S1).

**Guard for → S4:**
- Warmup timer expired.
- PA health indicators within nominal bounds (see FDIR-REQ-020).

**Fault transitions:**
- PA drain current out of range → → S0, `EV-0x0041 (PA_FAULT)`.
- Warmup timer expired but PA health fail → → S0.

---

### S4 — ACTIVE

**Entry Actions:**
- Clear TX-inhibit (software only; hardware inhibit has been cleared by ground for this take).
- Record data take start UTC timestamp in NVM and IQ file header.
- Start IQ ingest (DMA / streaming write to storage).
- Write event `EV-0x0050 (TAKE_START, take_id, timestamp)`.

**Steady-State Actions:**
- Stream IQ data to NVM storage.
- Update HK every `TBD_active_hk_cadence_s` s with: storage used, ingest rate, PA current, temperature.
- Monitor: thermal limits, storage quota, FDIR watchpoints.
- Accept CMD_STOP_TAKE (graceful, → S5).

**Exit Conditions:**
- → S5: Take duration D elapsed (normal).
- → S5: CMD_STOP_TAKE (graceful stop; file remains valid if ≥ `TBD_min_valid_take_s` s).
- → S0: Critical fault (thermal limit breach, PA fault, storage overflow).

**On critical fault during ACTIVE:**
- Reassert TX-inhibit immediately.
- Stop IQ ingest; flush and close file.
- Mark file `VALIDITY = PARTIAL`.
- Write `EV-0x0051 (TAKE_ABORTED_FAULT, fault_code)`.
- Proceed to S0.

---

### S5 — POST-TAKE

**Entry Actions:**
- Reassert TX-inhibit (hardware interlock).
- Close IQ data file.
- Record data take end UTC timestamp.
- Write event `EV-0x0060 (TAKE_COMPLETE, take_id, bytes_written, validity)`.

**Steady-State Actions (sequential):**
1. Flush all buffers to NVM.
2. Compute file checksum (CRC-32 or SHA-256 per ASM-010).
3. Write metadata sidecar JSON (see [DATA_REQ.md](../requirements/DATA_REQ.md)).
4. If compression enabled: compress and replace raw file (keep raw in `storage/` if configured).
5. If encryption enabled: encrypt output files.
6. Write downlink manifest file.
7. Move `{data_file, metadata_file, manifest_file}` to `downlink/` folder (atomic rename).
8. Update take log in NVM.

**Exit Conditions:**
- → S1: Post-take processing complete; if no more takes in plan.
- → S2: More takes remain in current plan (re-enter READY for next take at next T₀).
- → S0: Critical fault during post-take processing (write partial manifest, flag).

---

### S6 — MAINTENANCE

**Entry Actions:**
- Confirm TX-inhibit asserted.
- Write event `EV-0x0070 (ENTERED_MAINTENANCE)`.
- Disable Take Plan scheduler.

**Steady-State Actions:**
- Accept diagnostic commands, parameter updates, software load commands.
- HK at nominal rate.

**Exit Conditions:**
- → S1: CMD_EXIT_MAINTENANCE.
- → S0: Critical fault.

---

## 5. FSM Transition Table

| From | To | Trigger | Guard Conditions | Actions |
|---|---|---|---|---|
| [boot] | S0 | Power-on / hardware reset | Always | Assert TX-inhibit; enter SAFE |
| S0 | S1 | CMD_RECOVER | Auth OK; no active faults; bus safe deasserted | Clear faults; restore HK cadence |
| S1 | S0 | CMD_SAFE or critical fault | Any | Assert TX-inhibit; write event |
| S1 | S2 | CMD_LOAD_PLAN | Take Plan validates | Store plan; arm scheduler |
| S1 | S6 | CMD_MAINTENANCE | Auth OK | Disable scheduler |
| S2 | S1 | CMD_ABORT or plan fail | — | Disarm scheduler; write event |
| S2 | S3 | Scheduler fires at T₀-Δwarm | Preconditions pass | Begin warmup |
| S3 | S4 | Warmup timer complete | PA health OK | Enable TX; start IQ ingest |
| S3 | S0 | PA fault or CMD_ABORT→S0 | — | Reassert TX-inhibit |
| S4 | S5 | Duration D elapsed | — | Close file; begin post-take |
| S4 | S5 | CMD_STOP_TAKE | — | Graceful stop; close file |
| S4 | S0 | Critical fault | — | Stop TX; flush partial file |
| S5 | S1 | Post-take complete; no more takes | — | Idle in STANDBY |
| S5 | S2 | Post-take complete; more takes in plan | — | Arm scheduler for next take |
| S5 | S0 | Critical fault | — | Write partial manifest; safe |
| S6 | S1 | CMD_EXIT_MAINTENANCE | — | Enable scheduler |

---

## 6. Events Generated by FSM

| Event Code | Name | Severity | Generated When |
|---|---|---|---|
| EV-0x0010 | ENTERED_SAFE | CRITICAL | FSM enters S0 |
| EV-0x0011 | EXITING_SAFE | INFO | FSM exits S0 |
| EV-0x0020 | ENTERED_STANDBY | INFO | FSM enters S1 |
| EV-0x0030 | PLAN_LOADED | INFO | Take Plan accepted in S2 |
| EV-0x0031 | TAKE_PRECOND_FAIL | WARNING | Precondition check fails before S3 |
| EV-0x0040 | WARMUP_START | INFO | FSM enters S3 |
| EV-0x0041 | PA_FAULT | CRITICAL | PA health check fails |
| EV-0x0050 | TAKE_START | INFO | First pulse of data take |
| EV-0x0051 | TAKE_ABORTED_FAULT | CRITICAL | Take aborted due to fault |
| EV-0x0060 | TAKE_COMPLETE | INFO | Normal take completion |
| EV-0x0070 | ENTERED_MAINTENANCE | INFO | FSM enters S6 |
| EV-0x0101 | TC_REJECTED | WARNING | Invalid TC format |
| EV-0x0102 | TC_AUTH_FAIL | CRITICAL | Authentication failure on TC |
| EV-0x0103 | PLAN_REJECTED | WARNING | Take Plan fails validation |
| EV-0x0110 | CMD_REJECTED_IN_SAFE | WARNING | Non-RECOVER command in SAFE |
| EV-0x0201 | TAKE_COMPLETED_OK | INFO | Full take complete, file valid |
| EV-0x0301 | TAKE_ABORTED_SAFE | WARNING | Take aborted due to SAFE entry |

Full event table with field definitions: [docs/08_telemetry_events.md](08_telemetry_events.md)

---

*End of FSM Document*
