# Fault Detection, Isolation, and Recovery (FDIR) Requirements

> **Document ID:** PS-REQ-FDIR-001
> **Status:** Baseline — Pre-PDR
> **Heritage Basis:** DS-SMAP-001/003, DS-CLOUDSAT-002/003, DS-SRTM-003
> **Verification Authority:** Systems Engineering + Flight Software Lead

---

## Design Philosophy

FDIR for Project-S is layered: hardware interlocks at the bottom (unconditional); software watchpoints in the middle; ground-commanded recovery at the top. **No autonomous recovery from critical faults.** The system safe-modes and waits for ground authorization to resume. This is consistent with heritage from CloudSat CPR (DS-CLOUDSAT-002) and SMAP (DS-SMAP-003).

```
Level 3: Ground commands recovery
Level 2: Software FDIR — detects faults, transitions to SAFE
Level 1: Hardware interlocks — TX-inhibit unconditional at boot
```

---

## FDIR-REQ-001 through FDIR-REQ-009 — TX-Inhibit (Transmitter Safety)

| ID | Requirement Text | Verification | Heritage Basis | Status |
|---|---|---|---|---|
| FDIR-REQ-001 | The Payload OBC shall assert the TX-inhibit signal at power-on, via a hardware mechanism, before any software runs. The hardware state of TX-inhibit shall be verifiable independently of software. | [T][I] Hardware interlock test; inspect circuit design | Safety requirement | BASELINE |
| FDIR-REQ-002 | Software shall not be capable of permanently clearing the TX-inhibit; the inhibit shall be cleared only for the duration of an active, authenticated data take and reasserted immediately after the take ends. | [I][T] TX-inhibit re-assertion timing test | FDIR-REQ-001 | BASELINE |
| FDIR-REQ-003 | An authenticated ground command (`CMD_TAKE_LOAD_PLAN` with `tx_arm = true`) shall be required before TX-inhibit can be cleared for a data take. A take plan with `tx_arm = false` shall never result in RF emission. | [T] TX-inhibit arm/clear sequence test | Safety requirement | BASELINE |
| FDIR-REQ-004 | If TX-inhibit is de-asserted but the FSM state is not ACTIVE, the Payload OBC shall immediately reassert TX-inhibit and generate `EV-0x0041`. | [T] Spurious de-assertion recovery test | Safety requirement | BASELINE |
| FDIR-REQ-005 | The TX-inhibit state shall be logged in every HK packet. Mismatches between expected and actual TX-inhibit state shall generate `EV-0x0041`. | [T] TX-inhibit state tracking test | Safety requirement | BASELINE |

---

## FDIR-REQ-010 through FDIR-REQ-019 — Mode Transition Guards

| ID | Requirement Text | Verification | Heritage Basis | Status |
|---|---|---|---|---|
| FDIR-REQ-010 | Every FSM state transition shall evaluate guard conditions as defined in [docs/05_fsm.md](../docs/05_fsm.md). A transition that fails its guard conditions shall be rejected; the FSM shall remain in the current state; a rejection event shall be generated. | [T] Guard condition rejection test for each transition | DS-SMAP-001 | BASELINE |
| FDIR-REQ-011 | Invalid commands (commands not permitted in the current FSM state) shall be rejected with event `EV-0x0110`. No state change shall occur. | [T] Invalid command rejection test per state | DS-SMAP-001 | BASELINE |
| FDIR-REQ-012 | The SAFE state shall be reachable from any other state via any critical fault or `CMD_FSM_SAFE`. No state shall block or delay a SAFE transition by more than `TBD_safe_time_ms` ms. | [T] SAFE transition timing from each state | DS-CLOUDSAT-002 | BASELINE |

---

## FDIR-REQ-020 through FDIR-REQ-029 — PA and RF Chain Health

| ID | Requirement Text | Verification | Heritage Basis | Status |
|---|---|---|---|---|
| FDIR-REQ-020 | The Payload OBC shall monitor PA drain current during WARMUP and ACTIVE states. If PA drain current is outside the range [`TBD_pa_current_min_ma`, `TBD_pa_current_max_ma`] mA, the payload shall transition to SAFE and generate `EV-0x0041 (PA_FAULT)`. | [T] PA current out-of-range injection test | DS-SMAP-003 | BASELINE |
| FDIR-REQ-021 | The Payload OBC shall monitor PA drain voltage during ACTIVE state. If PA drain voltage falls below `TBD_pa_voltage_min_v` V, the payload shall terminate the take and transition to SAFE. | [T] PA voltage drop injection test | DS-SMAP-003 | BASELINE |
| FDIR-REQ-022 | The Payload OBC shall perform a PA health check at the end of every WARMUP phase before clearing TX-inhibit. If the health check fails, the take shall be aborted (logged as FAILED), and the FSM shall transition to STANDBY (not SAFE unless this is a repeat failure). | [T] PA health check failure test | DS-SMAP-003 | BASELINE |
| FDIR-REQ-023 | If PA health check fails on more than `TBD_pa_consecutive_fail_count` consecutive takes, the payload shall transition to SAFE and require ground command to attempt further takes. | [T] Consecutive PA failure escalation test | DS-SMAP-003 | BASELINE |

---

## FDIR-REQ-030 through FDIR-REQ-039 — Bus Safe Mode Response

| ID | Requirement Text | Verification | Heritage Basis | Status | Satrev Dependency |
|---|---|---|---|---|---|
| FDIR-REQ-030 | Upon receiving a bus-asserted safe mode signal, the Payload OBC shall reassert TX-inhibit and transition to SAFE state within `TBD_safe_detect_ms` ms. | [T] Bus safe signal injection test | DS-CLOUDSAT-002 | BASELINE | ASM-017 |
| FDIR-REQ-031 | Upon entering SAFE in response to a bus safe mode assertion, any in-progress data take shall be gracefully terminated: IQ file flushed, closed with `VALIDITY = PARTIAL`, and moved to `downlink/`. | [T] Bus safe-mode mid-take termination test | DS-CLOUDSAT-002 | BASELINE | — |
| FDIR-REQ-032 | In SAFE state, the payload shall not attempt to recover autonomously. Recovery requires an explicit authenticated `CMD_FSM_RECOVER` command. | [I][T] No autonomous recovery verification | DS-CLOUDSAT-002 | BASELINE | — |
| FDIR-REQ-033 | In SAFE state, the payload shall continue writing minimal HK to `downlink/` at reduced cadence (`TBD_safe_hk_cadence_s` s) to maintain ground visibility. | [T] SAFE state HK continuity test | DS-CLOUDSAT-001 | BASELINE | — |

---

## FDIR-REQ-040 through FDIR-REQ-049 — Watchdog and Reboot Recovery

| ID | Requirement Text | Verification | Heritage Basis | Status |
|---|---|---|---|---|
| FDIR-REQ-040 | After any reboot (power cycle, WDT, or commanded), the Payload OBC shall initialize in SAFE state. The SAFE state shall not transition out until `CMD_FSM_RECOVER` is received. | [T] Post-reboot state verification | DS-CLOUDSAT-003 | BASELINE |
| FDIR-REQ-041 | After any WDT-triggered reboot, the Payload OBC shall generate `EV-0x0702 (BOOT_WDT_RESET)` and increment the persistent NVM reboot counter before attempting any other operation. | [T] WDT reboot counter increment test | DS-CLOUDSAT-003 | BASELINE |
| FDIR-REQ-042 | The Payload OBC shall restore the active Take Plan from NVM after reboot. The restored plan shall remain in a pending state (FSM = SAFE); it shall not auto-execute until ground commands recovery. | [T] Take Plan NVM restoration test | DS-SRTM-001 | BASELINE |
| FDIR-REQ-043 | If the reboot counter exceeds `TBD_max_reboot_count` in `TBD_reboot_window_hours` hours, the Payload OBC shall inhibit all Take Plan execution and await ground diagnosis and explicit command to re-enable. | [T] Reboot loop protection test | DS-CLOUDSAT-003 | BASELINE |

---

## FDIR-REQ-050 through FDIR-REQ-059 — Thermal FDIR

| ID | Requirement Text | Verification | Heritage Basis | Status |
|---|---|---|---|---|
| FDIR-REQ-050 | The Payload OBC shall define two thermal thresholds for each monitored component (OBC, PA, ADC, antenna): `WARN` and `CRITICAL`. `WARN` generates an event and HK update. `CRITICAL` triggers safe state entry. | [T] Thermal threshold test for each component | DS-SRTM-003 | BASELINE |
| FDIR-REQ-051 | During ACTIVE state, thermal monitoring shall occur at least every `TBD_thermal_monitor_s` seconds. Thermal limits shall not be checked only at take boundaries. | [T] Thermal monitor cadence verification | DS-SRTM-003 | BASELINE |
| FDIR-REQ-052 | If thermal CRITICAL is reached during ACTIVE state, the Payload OBC shall: (1) reassert TX-inhibit, (2) gracefully stop IQ ingest, (3) flush and close the file with `VALIDITY = PARTIAL`, (4) generate `EV-0x0902`, (5) transition to SAFE. | [T] Thermal critical mid-take response test | DS-SRTM-003 | BASELINE |

---

## FDIR-REQ-060 through FDIR-REQ-069 — Power FDIR

| ID | Requirement Text | Verification | Heritage Basis | Status |
|---|---|---|---|---|
| FDIR-REQ-060 | If bus power monitoring (via `TBD_power_monitor_interface`) indicates payload draw exceeds `TBD_max_power_w` W, the Payload OBC shall immediately abort any active data take (to reduce power) and transition to STANDBY. If the condition persists for more than `TBD_power_overrun_persist_s` s, transition to SAFE. | [T] Power overrun injection test | DS-CLOUDSAT-001 | BASELINE |
| FDIR-REQ-061 | Input power supply voltage shall be monitored. If input voltage drops below `TBD_min_voltage_v` V, the payload shall not initiate a new data take and shall generate `EV-0x0031 (TAKE_PRECOND_FAIL)` with reason `LOW_VOLTAGE`. | [T] Low voltage precondition test | DS-CLOUDSAT-001 | BASELINE |

---

## FDIR-REQ-070 through FDIR-REQ-079 — Data Integrity FDIR

| ID | Requirement Text | Verification | Heritage Basis | Status |
|---|---|---|---|---|
| FDIR-REQ-070 | If a checksum verification failure is detected on a file written to `downlink/` or `storage/`, the payload shall not transmit the corrupt file. It shall re-write the file or mark it as FAILED and generate an event. | [T] File checksum failure response test | DS-NISAR-002 | BASELINE |
| FDIR-REQ-071 | NVM write errors shall be detected (via write-verify or ECC). A single NVM write error on a non-critical file shall generate a WARNING event. Three consecutive NVM write errors on any file shall generate a CRITICAL event and transition to SAFE. | [T] NVM write error injection test | DS-NISAR-001 | BASELINE |

---

## FDIR Open Items

| Item | Description | Resolution |
|---|---|---|
| FDIR-OPEN-001 | Safe mode signal type from Satrev (GPIO level, message, timeout) is unknown. Response timing may need to adjust. | [Satrev-QUESTION-007] |
| FDIR-OPEN-002 | Power monitoring interface is unknown. Cannot implement FDIR-REQ-060 without bus power signal. | [Satrev-QUESTION-010] |
| FDIR-OPEN-003 | Radiation-induced fault rates are not yet analyzed. SEU-induced FSM corruption is not yet addressed. | Separate radiation analysis TBD |

---

*End of FDIR Requirements*
