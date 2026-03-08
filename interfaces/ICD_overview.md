# Interface Control Document — Overview and SATRAP Question List

> **Document ID:** PS-ICD-000
> **Status:** Pre-PDR Draft — SATRAP details pending
> **Relates to:** [IF_REQ.md](../requirements/IF_REQ.md), [ICD_control_telemetry.md](ICD_control_telemetry.md), [ICD_bulk_data.md](ICD_bulk_data.md)

---

## 1. Purpose

This document provides an overview of all interfaces between Project-S payload and external entities (SATRAP bus, ground segment, internal subsystems). It catalogs:
- What is confirmed (from SATRAP or internal design decisions).
- What is assumed (with ASM-### references).
- What is a blocker (open questions requiring SATRAP responses).

---

## 2. Interface List

| Interface ID | Description | Direction | Protocol/Medium | Status |
|---|---|---|---|---|
| INT-001 | TC uplink: ground commands to payload | GS → R-OBC | File in `uplink/` folder | Confirmed (folder model) |
| INT-002 | TM/HK downlink: payload status to ground | R-OBC → GS | File in `downlink/` folder | Confirmed (folder model) |
| INT-003 | Event downlink: async events to ground | R-OBC → GS | File in `downlink/` folder | Confirmed |
| INT-004 | Bulk IQ downlink (file-based) | R-OBC → GS | File in `downlink/` folder | Confirmed (baseline) |
| INT-005 | Bulk IQ downlink (streaming) | R-OBC → Bus | TBD streaming interface | OPTIONAL — SATRAP TBD |
| INT-006 | Calibration / config files upload | GS → R-OBC | File in `uplink/`, stored in `storage/` | Confirmed (folder model) |
| INT-007 | Software image upload | GS → R-OBC | File in `storage/` | Confirmed (folder model) |
| INT-008 | Bus power feed | Bus → Payload | Physical power connector | TBD voltage/current spec |
| INT-009 | Bus time / GPS synchronization | Bus → R-OBC | TBD (PPS, NTP, message) | TBD — SATRAP |
| INT-010 | Bus AOCS data | Bus → R-OBC | TBD (message/file) | TBD — SATRAP |
| INT-011 | Bus safe mode signal | Bus → R-OBC | TBD (GPIO, message) | TBD — SATRAP |
| INT-012 | Bus power monitoring signal | Bus → R-OBC | TBD | TBD — SATRAP |
| INT-013 | IQ samples from ADC | Radar FE → R-OBC | TBD (LVDS, SPI, parallel) | Internal design TBD |

---

## 3. Folder Interface Architecture

```mermaid
graph TD
    GS[Ground Station / Mission Control] -->|uploads via SATRAP GS link| UF
    subgraph "On-Board SATRAP File Server"
        UF[uplink/\nground → payload]
        DF[downlink/\npayload → ground]
        SF[storage/\nshared persistent]
    end
    ROBC[R-OBC Software] -->|polls| UF
    ROBC -->|writes products, HK, EV, manifests| DF
    ROBC -->|reads/writes calibration, deferred data| SF
    SATRAP[SATRAP Bus OBC] -->|transmits via TOTEM| DF
    SATRAP -->|delivers| GS
```

---

## 4. Interface Status Summary

| Interface | Confirmed | Assumed | TBD / Blocker |
|---|---|---|---|
| Folder model (3 folders) | Yes (ASM-001) | — | Details (size, throughput) |
| Maximum file size | No | `TBD_max_file_size_mb` (ASM-004) | [SATRAP-Q-003] |
| Folder throughput | No | Sufficient for mission | [SATRAP-Q-004] |
| Physical bus interface type | No | TBD (ASM-003) | [SATRAP-Q-001] |
| Time sync interface | No | TBD (ASM-003) | [SATRAP-Q-008] |
| AOCS data interface | No | TBD (ASM-003) | [SATRAP-Q-009] |
| Safe mode signal | No | GPIO or message (ASM-017) | [SATRAP-Q-007] |
| Streaming bulk interface | No | Not available (ASM-001) | [SATRAP-Q-005/006] |
| CCSDS compression by bus | No | Not supported (ASM-020) | [SATRAP-Q-012] |
| CCSDS security by bus | No | Not supported (ASM-020) | [SATRAP-Q-013] |
| OBC simulator provided | **No — BLOCKED** | — | >10 days overdue |

---

## 5. How We Proceed Without a Complete ICD

Given that SATRAP has not provided simulator access or complete ICD details, the team adopts the following strategy:

1. **Baseline on confirmed information only.** The three-folder model is confirmed. All architecture built on this assumption is safe to proceed.
2. **All unknown parameters get a TBD token.** Parameters like `TBD_max_file_size_mb` are placeholders; the software design is structured so that these values are configuration parameters (not hardcoded), ensuring minimal re-work when values are confirmed.
3. **Optional interfaces are designed but not integrated.** Mode B streaming (INT-005) is architected and documented but not the critical path. When SATRAP answers [SATRAP-Q-005/006], the HAL_BUS module is the only change point.
4. **Simulators are built internally.** The folder simulator (Deliverable 3 in [docs/09_next_deliverables.md](../docs/09_next_deliverables.md)) replicates the SATRAP environment. We do not wait for SATRAP to test.
5. **Every blocker is tracked publicly in this document.** If a delivery is delayed due to SATRAP, this document is the evidence.

---

## 6. SATRAP Question List (25 Questions, Prioritized)

> These questions must be submitted to SATRAP with a 10-business-day response deadline. See [docs/09_next_deliverables.md](../docs/09_next_deliverables.md) Deliverable 4.

### Group A — File Interface (Highest Priority — Architecture Blockers)

| Ref | Question | Impact if Unanswered |
|---|---|---|
| SATRAP-Q-001 | What is the physical interface type between the payload and the SATRAP file server? (e.g., SpaceWire, Ethernet, RS-422, shared memory) What API/driver is provided? | Cannot implement HAL_FS |
| SATRAP-Q-002 | What character set and length constraints apply to filenames in each folder? Are subdirectories supported within each folder? | File naming convention finalization |
| SATRAP-Q-003 | What is the maximum allowed file size in the `downlink/` folder? Is there a different limit for `storage/`? | Chunking algorithm design |
| SATRAP-Q-004 | What is the maximum write throughput (bytes/second) available to the payload for writing to `downlink/` and `storage/`? Is this rate guaranteed or best-effort? | Downlink scheduling; data rate sizing |
| SATRAP-Q-005 | Does SATRAP support any form of real-time or streaming bulk data transfer from payload to bus (i.e., not via the folder model)? | Architecture branching — Mode A vs Mode B |
| SATRAP-Q-006 | If streaming is supported: what is the interface type, maximum sustained rate (Mbps), frame format, and latency? | Mode B design |

### Group B — Timing and Synchronization (High Priority)

| Ref | Question | Impact if Unanswered |
|---|---|---|
| SATRAP-Q-007 | What is the safe mode signal interface? (GPIO line, message on bus interface, or other?) What is the worst-case latency from bus fault detection to safe mode signal assertion? | FDIR-REQ-030 implementation |
| SATRAP-Q-008 | What time synchronization interface does the bus provide to the payload? (PPS signal, NTP, message with GPS time?) What is the achievable time accuracy at the payload? | DS-NISAR-003 / SYS-REQ-003 |
| SATRAP-Q-009 | What is the AOCS data interface? (periodic message, on-demand query, file in `uplink/`?) What is the update rate and what fields are provided (position, velocity, quaternion)? | DATA-REQ-021/022 |
| SATRAP-Q-010 | What power monitoring information does the bus provide to the payload? Is there a power over-current notification? | FDIR-REQ-060 |

### Group C — Data Handling and Throughput (High Priority)

| Ref | Question | Impact if Unanswered |
|---|---|---|
| SATRAP-Q-011 | What is the end-to-end downlink data rate (from `downlink/` folder to ground) achievable per contact pass? What is the maximum contact duration and how many contacts per day? | Mission data budget analysis |
| SATRAP-Q-012 | Does the bus (SATRAP or TOTEM SDR) apply any compression to `downlink/` folder contents before transmission? If so, what algorithm? | Compression strategy (DL-003) |
| SATRAP-Q-013 | Does the bus apply any encryption or authentication to `downlink/` folder contents or the TC link? Does the bus implement any CCSDS SDLS equivalent? | Security architecture (DL-003) |
| SATRAP-Q-014 | What authentication, if any, does SATRAP apply to files deposited in `uplink/`? Can unauthorized parties inject TC files? | TC authentication design |
| SATRAP-Q-015 | What is the maximum number of files allowed in each folder simultaneously? Is there a quota on the total size of `storage/` accessible to the payload? | Storage management |

### Group D — Integration and Simulator (Critical — Blocking Testing)

| Ref | Question | Impact if Unanswered |
|---|---|---|
| SATRAP-Q-016 | Why has the OBC simulator not been provided despite >10 days of requests? What is the committed delivery date? | Software integration testing completely blocked |
| SATRAP-Q-017 | Is Project-S the only hosted payload on the bus? If yes, who designs and provides the payload simulator for bus-level integration testing? | Integration test environment |
| SATRAP-Q-018 | What is the software interface (SDK, API, or file format) for communicating with the SATRAP file server? Is a software driver provided or must we implement it? | HAL_FS implementation |
| SATRAP-Q-019 | What OS and runtime environment does the SATRAP bus OBC run? Are there any constraints on what software/OS the payload OBC may run? | OBC hardware/software selection |

### Group E — Operations and Mission (Medium Priority)

| Ref | Question | Impact if Unanswered |
|---|---|---|
| SATRAP-Q-020 | What is the SATRAP ground station contact schedule (frequency, duration per pass, latency between TC upload and file appearing in `uplink/`)? | Operational planning; latency budgeting |
| SATRAP-Q-021 | Does SATRAP guarantee ordering of file delivery in `downlink/`? Can files be transmitted out of order or dropped silently? | Manifest and completeness design |
| SATRAP-Q-022 | What is the process for payload-requested retransmission of a downlinked file that was not received by the ground? Does SATRAP support explicit retransmit requests? | Data-REQ-013 feasibility |
| SATRAP-Q-023 | What are the power cycling procedures? Can the payload be power-cycled independently of the bus, or does it require a full spacecraft power cycle? | Commissioning and recovery planning |

### Group F — Physical and Mechanical (Lower Priority, But Required for CDR)

| Ref | Question | Impact if Unanswered |
|---|---|---|
| SATRAP-Q-024 | What are the payload power supply voltage rails, maximum current, and transient limits? | Power management design |
| SATRAP-Q-025 | What are the thermal interface conditions (sink temperature, allowable heat dissipation path)? | Thermal management design |

---

*End of ICD Overview*
