# System-Level Requirements

> **Document ID:** PS-REQ-SYS-001
> **Status:** Baseline — Pre-PDR
> **Verification Authority:** Systems Engineering Lead

---

## Requirement Status Legend

| Status | Meaning |
|---|---|
| `BASELINE` | Agreed and stable; changes require CCB approval |
| `DRAFT` | Under review; may change |
| `TBD` | Requirement text or parameter TBD; tracked open item |
| `DELETED` | Removed; retained for traceability |

---

## SYS-REQ-001 through SYS-REQ-019 — Mission Performance

| ID | Requirement Text | Verification | Heritage Basis | Status | Assumptions |
|---|---|---|---|---|---|
| SYS-REQ-001 | The payload system shall acquire radar IQ data during scheduled data takes at a peak ingest rate of at least `TBD_peak_iq_rate_mbps` Mbps without sample loss. | [T] Ingest rate test with synthetic ADC input | DS-NISAR-004 | BASELINE | ASM-006 |
| SYS-REQ-002 | The payload system shall sustain IQ ingest for the full data take duration `TBD_max_data_take_s` seconds without interruption, unless a critical fault occurs. | [T] Long-duration ingest test | DS-SRTM-003 | BASELINE | ASM-006 |
| SYS-REQ-003 | The payload system shall timestamp the start of each data take to UTC accuracy of better than `TBD_time_accuracy_us` µs, referenced to the bus GPS time. | [T][A] Timestamp accuracy measurement | DS-NISAR-003 | BASELINE | ASM-006 |
| SYS-REQ-004 | The payload system shall achieve a data take completeness rate of ≥ `TBD_completeness_pct`% over any 30-day period, measured as (completed takes / scheduled takes). | [A][D] Completeness log review | DS-NISAR-001, DS-SRTM-001 | BASELINE | ASM-006 |
| SYS-REQ-005 | The payload system shall write all acquired data to non-volatile storage before the end of the post-take phase, with file integrity verified by checksum. | [T] Checksum verification after write | DS-NISAR-002 | BASELINE | — |
| SYS-REQ-006 | The payload system shall include, in every data product, the geometry metadata defined in DATA-REQ-021 and DATA-REQ-022. | [I][T] Metadata presence and value check | DS-SWOT-002 | BASELINE | — |
| SYS-REQ-007 | The payload system shall support a minimum of `TBD_max_takes_per_day` data takes per 24-hour period. | [T][D] Multi-take schedule execution | DS-SRTM-001 | BASELINE | ASM-007 |
| SYS-REQ-008 | The payload system shall write a downlink manifest after each pass, listing all files placed in `downlink/` with their checksums and take statuses. | [I][T] Manifest content verification | DS-NISAR-002 | BASELINE | — |
| SYS-REQ-009 | The payload system shall log each data take as COMPLETE, PARTIAL, MISSED, or FAILED in a persistent take log updated at the conclusion of each take. | [I][T] Take log inspection | DS-SRTM-001 | BASELINE | — |

---

## SYS-REQ-010 through SYS-REQ-019 — Data Management

| ID | Requirement Text | Verification | Heritage Basis | Status | Assumptions |
|---|---|---|---|---|---|
| SYS-REQ-010 | The payload system shall implement a store-and-forward architecture: data acquired during contact-unavailable periods shall be held in on-board storage and downlinked during subsequent contact windows. | [D] Contact-gap store-and-forward demonstration | DS-NISAR-001 | BASELINE | ASM-005 |
| SYS-REQ-011 | The payload system shall support on-board storage of at least `TBD_onboard_storage_gb` GB of IQ data. | [T][I] Storage capacity test | DS-NISAR-001 | BASELINE | ASM-005 |
| SYS-REQ-012 | The payload system shall enforce a maximum file size of `TBD_max_file_size_mb` MB for any file written to the `downlink/` folder, using sequential chunking for larger outputs. | [T] Chunk boundary test | CON-006 | BASELINE | ASM-004 |
| SYS-REQ-013 | When on-board storage exceeds `TBD_storage_full_threshold_pct`%, the payload system shall overwrite the oldest confirmed-received data take first. | [T] Storage overwrite policy test | DS-NISAR-001 | BASELINE | ASM-012 |
| SYS-REQ-014 | The payload system shall use atomic write semantics (write to tmp, then rename) for all files placed in `downlink/` and `storage/`. | [I][T] Atomic write inspection and power-cycle test | CON-001 | BASELINE | ASM-019 |
| SYS-REQ-015 | The payload system shall poll the `uplink/` folder at an interval not exceeding `TBD_poll_s` seconds to detect newly deposited TC files. | [T] TC response latency test | CON-001 | BASELINE | — |
| SYS-REQ-016 | The payload system shall write a TC acknowledgement to `downlink/` within `TBD_ack_latency_s` seconds of successfully parsing an authenticated TC. | [T] Acknowledgement latency test | CON-001 | BASELINE | — |

---

## SYS-REQ-020 through SYS-REQ-029 — Platform Agnosticism

| ID | Requirement Text | Verification | Heritage Basis | Status | Assumptions |
|---|---|---|---|---|---|
| SYS-REQ-020 | All hardware-specific interactions shall be encapsulated within a Hardware Abstraction Layer (HAL); application layer software shall not directly call hardware interfaces. | [I] Code review: no hardware calls outside HAL | DL-001 | BASELINE | — |
| SYS-REQ-021 | The payload software architecture shall be portable to any OBC providing the capabilities listed in [docs/04_system_architecture.md](../docs/04_system_architecture.md) §8, requiring only HAL modification. | [A][I] Architecture portability review | DL-001 | BASELINE | — |
| SYS-REQ-022 | The payload software shall not assume a specific RTOS scheduler type; timing guarantees shall be expressed as requirements on the HAL, not as RTOS-specific API calls. | [I] Code review | DL-001 | BASELINE | — |

---

## SYS-REQ-030 through SYS-REQ-039 — Power and Thermal

| ID | Requirement Text | Verification | Heritage Basis | Status | Assumptions |
|---|---|---|---|---|---|
| SYS-REQ-030 | The payload system shall operate within the bus-allocated power budget of `TBD_max_power_w` W during all modes, with the exception of brief transients during mode transitions not exceeding `TBD_max_transient_w` W. | [T][A] Power measurement and analysis | DS-CLOUDSAT-001, CON-002 | BASELINE | ASM-002 |
| SYS-REQ-031 | In SAFE state, the payload system shall draw no more than `TBD_safe_power_w` W. | [T] SAFE state power measurement | DS-CLOUDSAT-002 | BASELINE | — |
| SYS-REQ-032 | The payload system shall monitor OBC temperature and PA temperature continuously during ACTIVE state and shall initiate a graceful take termination if either exceeds `TBD_thermal_warn_c`°C, transitioning to SAFE if either exceeds `TBD_thermal_crit_c`°C. | [T] Thermal threshold test with heater injection | DS-SRTM-003 | BASELINE | — |

---

## SYS-REQ-040 through SYS-REQ-049 — Scheduling and Autonomy

| ID | Requirement Text | Verification | Heritage Basis | Status | Assumptions |
|---|---|---|---|---|---|
| SYS-REQ-040 | The payload system shall execute data takes from a pre-loaded Take Plan without requiring ground contact during execution. | [D] Autonomous execution demonstration | DS-SRTM-001, CON-011 | BASELINE | — |
| SYS-REQ-041 | The payload system shall support a Take Plan containing up to `TBD_max_takes_per_plan` data takes, each with an independent start UTC, duration, and parameter set. | [T] Multi-take plan execution test | DS-SRTM-001 | BASELINE | — |
| SYS-REQ-042 | The payload system shall validate a Take Plan before activation; an invalid plan shall be rejected with a specific rejection event, and the previous active plan (if any) shall be retained. | [T] Plan validation and rejection test | DS-SMAP-001 | BASELINE | — |
| SYS-REQ-043 | The payload system shall persist the active Take Plan in NVM; after a reboot, the Take Plan shall be recoverable from NVM and awaitable for the next scheduled take. | [T] Reboot recovery test | DS-CLOUDSAT-003 | BASELINE | — |

---

*End of System Requirements*
