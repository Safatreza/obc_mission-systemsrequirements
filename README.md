# Project-S — Radar Payload OBC System & Mission Requirements

> **Classification:** Internal / Investor-Ready
> **Status:** Pre-PDR — Living Document
> **Last Updated:** 2026-03-08
> **Document Owner:** Payload Systems Team

---

## What Is This Repository?

This repository is the single source of truth for the **software architecture, system requirements, interface definitions, and operational concept** of the Project-S hosted payload radar system. It contains no production flight code; its purpose is to produce reviewable, traceable engineering artifacts that can be shared with the internal team, investors, and the bus provider (Satrev).

> **Principle:** *"Better to do nothing than implement wrong without requirements."*
> Every requirement in this repository must be traceable to a mission need, a heritage driver, or a Satrev interface constraint. Nothing is implemented speculatively.

---

## Repository Structure

```
project-s-obc-docs/
│
├── README.md                          ← You are here
│
├── docs/
│   ├── 00_glossary.md                 ← All acronyms and defined terms
│   ├── 01_mission_needs.md            ← Mission objectives and constraints
│   ├── 02_heritage_drivers.md         ← NASA heritage analysis (5 missions)
│   ├── 03_conops.md                   ← Operational concept and data-take timeline
│   ├── 04_system_architecture.md      ← High-level architecture + Mermaid diagrams
│   ├── 05_fsm.md                      ← Payload FSM: states, transitions, guards
│   ├── 06_data_pipeline.md            ← IQ → compress → encrypt → downlink pipeline
│   ├── 07_security_compression.md     ← CCSDS compression & encryption strategy
│   ├── 08_telemetry_events.md         ← TC/TM/HK/EV scheme and field definitions
│   └── 09_next_deliverables.md        ← Prioritized next 5 deliverables (team momentum)
│
├── requirements/
│   ├── SYS_REQ.md                     ← System-level requirements (platform-agnostic)
│   ├── OBC_REQ.md                     ← Payload/Radar OBC requirements
│   ├── IF_REQ.md                      ← Interface requirements (Satrev + internal)
│   ├── DATA_REQ.md                    ← Data product and pipeline requirements
│   └── FDIR_REQ.md                    ← FDIR, safing, and fault management
│
├── interfaces/
│   ├── ICD_overview.md                ← Interface control document overview
│   ├── ICD_control_telemetry.md       ← TC/TM/HK/EV/CMD protocol spec
│   └── ICD_bulk_data.md               ← Bulk IQ data transfer interface (file + streaming)
│
├── examples/
│   ├── take_plan_example.json         ← Example radar data-take plan uplink file
│   └── downlink_manifest_example.json ← Example downlink manifest with checksums
│
├── decision_log/
│   ├── DL-001_platform_agnostic_arch.md
│   ├── DL-002_file_based_baseline.md
│   ├── DL-003_compression_strategy.md
│   └── assumptions_register.md        ← All ASM-### tracked here
│
└── tests/
    ├── test_strategy.md               ← Overall test philosophy and levels
    └── cases/
        ├── TC_protocol_unit_tests.md
        ├── TC_folder_integration.md
        └── TC_acceptance.md
```

---

## Quick Navigation

| Topic | Document |
|---|---|
| Glossary / Acronyms | [docs/00_glossary.md](docs/00_glossary.md) |
| Mission Needs & Objectives | [docs/01_mission_needs.md](docs/01_mission_needs.md) |
| NASA Heritage Analysis | [docs/02_heritage_drivers.md](docs/02_heritage_drivers.md) |
| ConOps & Data-Take Timeline | [docs/03_conops.md](docs/03_conops.md) |
| System Architecture | [docs/04_system_architecture.md](docs/04_system_architecture.md) |
| Finite State Machine | [docs/05_fsm.md](docs/05_fsm.md) |
| Data Pipeline | [docs/06_data_pipeline.md](docs/06_data_pipeline.md) |
| Security & Compression | [docs/07_security_compression.md](docs/07_security_compression.md) |
| Telemetry & Events | [docs/08_telemetry_events.md](docs/08_telemetry_events.md) |
| Next 5 Deliverables | [docs/09_next_deliverables.md](docs/09_next_deliverables.md) |
| System Requirements | [requirements/SYS_REQ.md](requirements/SYS_REQ.md) |
| OBC Requirements | [requirements/OBC_REQ.md](requirements/OBC_REQ.md) |
| Interface Requirements | [requirements/IF_REQ.md](requirements/IF_REQ.md) |
| Data Requirements | [requirements/DATA_REQ.md](requirements/DATA_REQ.md) |
| FDIR Requirements | [requirements/FDIR_REQ.md](requirements/FDIR_REQ.md) |
| ICD Overview | [interfaces/ICD_overview.md](interfaces/ICD_overview.md) |
| TC/TM/HK Interface | [interfaces/ICD_control_telemetry.md](interfaces/ICD_control_telemetry.md) |
| Bulk Data Interface | [interfaces/ICD_bulk_data.md](interfaces/ICD_bulk_data.md) |
| Assumptions Register | [decision_log/assumptions_register.md](decision_log/assumptions_register.md) |
| Test Strategy | [tests/test_strategy.md](tests/test_strategy.md) |

---

## Key Open Issues (as of 2026-03-08)

> These blockers affect architecture finalization. See [decision_log/assumptions_register.md](decision_log/assumptions_register.md) and [requirements/IF_REQ.md](requirements/IF_REQ.md) for full details.

| # | Blocker | Owner | Impact |
|---|---|---|---|
| 1 | Satrev has not provided OBC simulator after >10 days of requests | Satrev | Cannot do software integration testing |
| 2 | Bulk IQ data transfer mechanism not confirmed (file vs. framed stream) | Satrev | Architecture branching point; both options documented |
| 3 | Maximum file size and throughput limits for downlink/ folder not specified | Satrev | Data chunking strategy TBD |
| 4 | CCSDS compression/encryption support by bus not confirmed | Satrev | Security architecture conditional |
| 5 | We may be the only hosted payload (simulator design responsibility unclear) | Satrev | Integration test environment undefined |

**Immediate Action:** Deliver 20–30 prioritized questions to Satrev. See [interfaces/ICD_overview.md](interfaces/ICD_overview.md) §6 for the full list.

---

## Requirement ID Scheme

| Prefix | Scope |
|---|---|
| `ASM-###` | Assumption |
| `RISK-###` | Risk |
| `SYS-REQ-###` | System-level requirement |
| `OBC-REQ-###` | Payload OBC requirement |
| `IF-REQ-###` | Interface requirement |
| `DATA-REQ-###` | Data / pipeline requirement |
| `FDIR-REQ-###` | FDIR / fault management requirement |
| `VER-###` | Verification / test case |

---

## Verification Method Codes

| Code | Meaning |
|---|---|
| `[T]` | Test — executable test against hardware or software |
| `[A]` | Analysis — mathematical or model-based demonstration |
| `[I]` | Inspection — review of design artifact, drawing, or code |
| `[D]` | Demonstration — functional exercise without formal measurement |

---

## Contributing

1. All requirements must carry a Heritage Basis reference (one or more of the five NASA missions).
2. All assumptions must be registered in `decision_log/assumptions_register.md`.
3. Every TBD parameter must include the parameter name token (e.g., `TBD_peak_rate_mbps`) so it can be searched and closed systematically.
4. Do not merge documents that contradict each other; raise a conflict in the decision log.

---

*This repository is generated and maintained by the Project-S Payload Software Team.*
