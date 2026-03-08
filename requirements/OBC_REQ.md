# Payload OBC Requirements

> **Document ID:** PS-REQ-OBC-001
> **Status:** Baseline — Pre-PDR
> **Verification Authority:** Flight Software Lead

---

## OBC-REQ-010 through OBC-REQ-019 — IQ Ingest

| ID | Requirement Text | Verification | Heritage Basis | Status | Assumptions |
|---|---|---|---|---|---|
| OBC-REQ-010 | The Payload OBC shall support DMA-based (or equivalent zero-copy) IQ sample transfer from the ADC interface to storage at a sustained rate of at least `TBD_peak_iq_rate_mbps` Mbps without software-induced gaps. | [T] DMA throughput measurement | DS-NISAR-004 | BASELINE | ASM-006 |
| OBC-REQ-011 | The Payload OBC shall maintain a ring buffer in SRAM of at least `TBD_ring_buf_size_mb` MB between the ADC interface and the storage write path, sufficient to absorb storage write latency spikes without sample loss under nominal conditions. | [T][A] Buffer sizing analysis + overflow injection test | DS-NISAR-004 | BASELINE | — |
| OBC-REQ-012 | The Payload OBC shall monitor the ring buffer fill level and generate `EV-0x0401` when fill exceeds `TBD_ring_buf_warn_pct`% and `EV-0x0402` on overflow. | [T] Buffer fill level test with throttled storage write | — | BASELINE | — |
| OBC-REQ-013 | On ring buffer overflow, the Payload OBC shall set the IQ file validity flag to `DEGRADED` and continue acquisition; it shall not abort the take due to buffer overflow alone. | [T] Overflow resilience test | DS-SRTM-003 | BASELINE | — |

---

## OBC-REQ-020 through OBC-REQ-029 — Geometry and Time

| ID | Requirement Text | Verification | Heritage Basis | Status | Assumptions |
|---|---|---|---|---|---|
| OBC-REQ-020 | The Payload OBC shall embed a hardware timestamp in the IQ file header at the moment of the first radar pulse, accurate to `TBD_time_accuracy_us` µs relative to the bus time reference. | [T][A] Timestamp accuracy measurement | DS-NISAR-003 | BASELINE | ASM-003 |
| OBC-REQ-021 | The Payload OBC shall read attitude and position data from the bus AOCS interface at the start and end of each data take and embed this data in the product metadata sidecar. | [T][I] Metadata sidecar content inspection | DS-SWOT-002 | BASELINE | ASM-003 |
| OBC-REQ-022 | If the bus time reference is lost (time quality = INVALID), the Payload OBC shall generate `EV-0x0801`, continue the current data take, mark the product `time_quality = ESTIMATED`, and not initiate new data takes until time is re-acquired. | [T] Time sync loss injection test | DS-NISAR-003 | BASELINE | — |

---

## OBC-REQ-030 through OBC-REQ-039 — Watchdog and Recovery

| ID | Requirement Text | Verification | Heritage Basis | Status | Assumptions |
|---|---|---|---|---|---|
| OBC-REQ-030 | The Payload OBC shall use a hardware watchdog timer (WDT) with a timeout of `TBD_wdt_timeout_s` seconds. The WDT shall be serviced by the main software loop; if not serviced, the WDT shall trigger a hardware reboot. | [T] WDT expiry test (freeze main loop, verify reboot) | DS-CLOUDSAT-003 | BASELINE | — |
| OBC-REQ-031 | After a WDT-triggered reboot, the Payload OBC shall boot into SAFE state (FSM state S0), increment the reboot counter in NVM, and generate `EV-0x0702`. | [T] WDT reboot sequence verification | DS-CLOUDSAT-003 | BASELINE | — |
| OBC-REQ-032 | The Payload OBC shall maintain a reboot counter in NVM, retaining its value across power cycles and reboots. | [I][T] NVM persistence test across power cycle | DS-CLOUDSAT-003 | BASELINE | — |
| OBC-REQ-033 | If the reboot counter exceeds `TBD_max_reboot_count` within `TBD_reboot_window_hours` hours, the Payload OBC shall remain in SAFE state and require explicit ground command (`CMD_FSM_RECOVER`) to exit. | [T] Rapid-reboot loop test | DS-CLOUDSAT-003 | BASELINE | — |

---

## OBC-REQ-040 through OBC-REQ-049 — Data Take Execution

| ID | Requirement Text | Verification | Heritage Basis | Status | Assumptions |
|---|---|---|---|---|---|
| OBC-REQ-040 | The Payload OBC shall enforce a clean start boundary for each data take: the PA warm-up sequence must complete and the PA health check must pass before the first radar pulse. | [T] Take start timing and health verification | DS-SRTM-002 | BASELINE | — |
| OBC-REQ-041 | The Payload OBC shall apply `TBD_guard_pulses` guard pulses at the start and stop of each data take and shall flag these guard pulses in the IQ file header so that ground processing can exclude them. | [I][T] Guard pulse presence verification | DS-SRTM-002 | BASELINE | — |
| OBC-REQ-042 | The Payload OBC shall record the UTC timestamp of the first and last valid (non-guard) radar pulse in the product metadata sidecar. | [T] Timestamp presence and accuracy test | DS-NISAR-003, DS-SRTM-002 | BASELINE | — |
| OBC-REQ-043 | The Payload OBC shall validate all preconditions before every data take (time sync, power budget, storage quota, TX-arm status) and shall abort with a rejection event rather than proceeding with any precondition unmet. | [T] Precondition failure injection test | DS-SMAP-001 | BASELINE | — |

---

## OBC-REQ-050 through OBC-REQ-059 — Long Take and Thermal Management

| ID | Requirement Text | Verification | Heritage Basis | Status | Assumptions |
|---|---|---|---|---|---|
| OBC-REQ-050 | For data takes longer than `TBD_long_take_threshold_s` seconds, the Payload OBC shall use streaming writes to NVM (continuous flush; no RAM accumulation) to prevent memory exhaustion. | [T][A] Memory usage measurement during long take | DS-SRTM-003 | BASELINE | — |
| OBC-REQ-051 | During ACTIVE state, the Payload OBC shall update HK at `TBD_active_hk_cadence_s` s intervals, including current storage fill rate, ring buffer fill level, PA current, and all monitored temperatures. | [T] HK content and cadence verification | DS-SRTM-003, DS-CLOUDSAT-001 | BASELINE | — |
| OBC-REQ-052 | If PA temperature exceeds `TBD_thermal_warn_c`°C during ACTIVE, the Payload OBC shall generate `EV-0x0901` and update HK immediately (out-of-cadence). If PA temperature exceeds `TBD_thermal_crit_c`°C, the Payload OBC shall gracefully terminate the data take, reassert TX-inhibit, and transition to SAFE. | [T] Thermal threshold injection test | DS-SRTM-003 | BASELINE | — |

---

## OBC-REQ-060 through OBC-REQ-069 — File Protocol

| ID | Requirement Text | Verification | Heritage Basis | Status | Assumptions |
|---|---|---|---|---|---|
| OBC-REQ-060 | The Payload OBC shall compute a SHA-256 checksum of every completed file before moving it to `downlink/`. The checksum shall be recorded in both the metadata sidecar and the downlink manifest. | [T] Checksum correctness test; bit-flip injection | DS-NISAR-002 | BASELINE | ASM-010 |
| OBC-REQ-061 | The Payload OBC shall use the file naming convention defined in [docs/06_data_pipeline.md](../docs/06_data_pipeline.md) §2.3 for all data product files. | [I] File naming inspection | — | BASELINE | — |
| OBC-REQ-062 | The Payload OBC shall write a JSON metadata sidecar conforming to the schema in [docs/06_data_pipeline.md](../docs/06_data_pipeline.md) §4.3 for every data file placed in `downlink/`. | [I][T] Sidecar schema validation | — | BASELINE | — |

---

*End of OBC Requirements*
