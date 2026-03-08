# Mission Needs, Objectives, and Constraints

> **Document ID:** PS-DOC-001
> **Status:** Baseline — Pre-PDR
> **Relates to:** [SYS_REQ.md](../requirements/SYS_REQ.md)

---

## 1. Mission Overview

Project-S is a **hosted payload radar system** operating on a spacecraft bus provided by Satrev. The payload is self-contained and consists of:

- A **Radar Front-End** (antenna + RF electronics + ADC).
- A **Radar/Payload On-Board Computer (Payload OBC)** responsible for sequencing, data acquisition, data management, and payload autonomy.
- A **TOTEM SDR** for communications and bulk data downlink.

The payload operates as a **guest** on Satrev's spacecraft bus. The bus provides power, attitude, and a file-based data handling service. The payload does not control the bus; it only receives resources from it and exchanges data via the agreed file interface.

---

## 2. Mission Objectives

| ID | Objective | Priority |
|---|---|---|
| MO-001 | Acquire radar IQ data products over defined target areas with sufficient SNR to support science/application goals | Essential |
| MO-002 | Downlink acquired IQ data products to ground with acceptable latency and completeness | Essential |
| MO-003 | Operate safely and autonomously during periods without ground contact | Essential |
| MO-004 | Support systematic, repeatable mission planning via structured take plans | Essential |
| MO-005 | Maintain payload health visibility to ground at all times through housekeeping telemetry | Essential |
| MO-006 | Support in-orbit calibration and parameter update via uplink commands | Desirable |
| MO-007 | Support optional on-board data quality screening to prioritize downlink bandwidth | Desirable |

---

## 3. Mission Constraints

### 3.1 Bus / Platform Constraints

| ID | Constraint | Source | Notes |
|---|---|---|---|
| CON-001 | Payload must use Satrev-provided three-folder file interface (`uplink/`, `downlink/`, `storage/`) for all data exchange with the bus | Satrev (ASM-001) | Bulk streaming mode is optional, TBD |
| CON-002 | Payload power budget is allocated by Satrev; maximum continuous draw is `TBD_max_power_w` watts | Satrev (ASM-002) | Drives duty-cycle limits |
| CON-003 | Physical interface between Payload OBC and Host OBC is `TBD_bus_interface` (e.g., SpaceWire, Ethernet, RS-422) | Satrev (ASM-003) | Abstracted behind HAL |
| CON-004 | Payload must not transmit RF without explicit arm command from ground (TX-inhibit at boot) | Safety requirement | See [FDIR_REQ.md](../requirements/FDIR_REQ.md) |
| CON-005 | Attitude control is provided by the bus; payload cannot command bus attitude | Satrev | Attitude metadata must be received from bus |
| CON-006 | Maximum file size in `downlink/` folder is `TBD_max_file_size_mb` MB | Satrev (ASM-004) | Drives chunking algorithm |
| CON-007 | Available onboard non-volatile storage for payload data is `TBD_onboard_storage_gb` GB | Satrev (ASM-005) | Drives store-and-forward budget |

### 3.2 Operational Constraints

| ID | Constraint | Source |
|---|---|---|
| CON-010 | Ground contact windows are `TBD_contact_duration_min` minutes per orbit per ground station | Derived from orbit |
| CON-011 | Ground contact may be unavailable for up to `TBD_max_eclipse_contact_gap_hours` hours; payload must operate autonomously | Ops requirement |
| CON-012 | All scheduled data takes must be planned on the ground and uplinked; no autonomous target selection in baseline | System policy |
| CON-013 | Payload software updates must be supportable via the uplink folder without physical access | Ops requirement |

### 3.3 Development Constraints

| ID | Constraint | Source |
|---|---|---|
| CON-020 | Software architecture must be platform-agnostic; no specific CPU or RTOS assumed until final OBC selection | Team decision (DL-001) |
| CON-021 | Satrev OBC simulator has not been provided after >10 days of requests; software integration against bus is blocked | Satrev blocker |
| CON-022 | All deliverables must be committed to the shared GitHub repository for team and investor visibility | Team requirement |

---

## 4. Stakeholder Needs

| Stakeholder | Need | Priority |
|---|---|---|
| Science / Application Users | High-fidelity IQ data with accurate geometry metadata and timestamps | Essential |
| Ground Operations Team | Clear event notifications; predictable downlink file structure; auditable logs | Essential |
| Investors / Management | Visible, concrete deliverables; risk-tracked progress; professional documentation | Essential |
| Satrev | Well-defined payload interface so bus integration is low-risk | Essential |
| Flight Software Team | Unambiguous, testable requirements; clear Satrev blockers; mockable interfaces | Essential |

---

## 5. Key Performance Parameters (KPP)

> All numerical values are placeholders. Parameter tokens must be resolved before CDR.

| KPP | Parameter Token | Unit | Heritage Basis |
|---|---|---|---|
| Peak IQ ingest rate | `TBD_peak_iq_rate_mbps` | Mbps | NISAR, SWOT |
| Sustained downlink throughput | `TBD_downlink_throughput_mbps` | Mbps | NISAR, SRTM |
| Data take maximum duration | `TBD_max_data_take_s` | seconds | SRTM, SMAP |
| Maximum number of takes per day | `TBD_max_takes_per_day` | count | SRTM |
| HK update cadence | `TBD_hk_cadence_s` | seconds | CloudSat |
| Maximum time to safe from fault detection | `TBD_safe_time_ms` | ms | CloudSat, FDIR |
| On-board storage capacity | `TBD_onboard_storage_gb` | GB | NISAR |
| Data completeness target | `TBD_completeness_pct` | % | NISAR, SRTM |

---

## 6. Applicable Standards (Informative)

| Standard | Applicability |
|---|---|
| CCSDS 131.0-B (TM Sync & Channel Coding) | Telemetry downlink framing |
| CCSDS 122.0-B (Lossless Data Compression) | On-board IQ compression (if supported by bus) |
| CCSDS 123.0-B (Multispectral/Hyperspectral Compression) | Informative; assessed for IQ use |
| CCSDS 355.0-B (Space Data Link Security) | Encryption layer (Satrev support TBD) |
| CCSDS 133.0-B (Space Packet Protocol) | TC/TM packetization |
| IEEE 754 | Floating-point representation in data products |
| ISO 8601 / CCSDS 301.0-B | Timestamp format |

> **Note:** Satrev compliance with these standards is unconfirmed. See [docs/07_security_compression.md](07_security_compression.md) and open question list in [interfaces/ICD_overview.md](../interfaces/ICD_overview.md).

---

*End of Mission Needs Document*
