# System Architecture

> **Document ID:** PS-DOC-004
> **Status:** Baseline — Pre-PDR
> **Heritage Basis:** DS-NISAR-001, DS-CLOUDSAT-001, DS-SWOT-002
> **Relates to:** [SYS_REQ.md](../requirements/SYS_REQ.md), [OBC_REQ.md](../requirements/OBC_REQ.md), [IF_REQ.md](../requirements/IF_REQ.md)

---

## 1. Architecture Philosophy

> **Platform-Agnostic by Design.** (Decision DL-001)
>
> The Payload OBC software architecture makes no assumption about CPU architecture, RTOS, or the physical layer of the bus interface. All hardware-specific interactions are encapsulated behind a **Hardware Abstraction Layer (HAL)**. The architecture is a layered model: application logic never calls hardware directly.

This approach is motivated by:
- The final OBC hardware selection depends on Satrev confirmation (ASM-003).
- The team must make engineering progress without blocking on hardware decisions.
- Platform-agnostic software is demonstrably more portable and maintainable.

---

## 2. System Context Diagram

```mermaid
graph TB
    subgraph "Ground Segment"
        GS_OPS[Ground Operations Center]
        GS_PROC[Data Processing / Science]
    end

    subgraph "Launch Vehicle"
        LV[Launch Vehicle Interface<br>separation signal]
    end

    subgraph "Spacecraft"
        subgraph "Satrev Bus"
            BUS_OBC[Host OBC<br>Satrev-provided]
            BUS_POWER[Power System]
            BUS_AOCS[AOCS / GPS]
            BUS_COMM[TOTEM SDR<br>Uplink/Downlink RF]
            BUS_FS[File Server<br>uplink/ downlink/ storage/]
        end

        subgraph "Project-S Payload"
            ROBC[Payload OBC<br>Payload Computer]
            RADAR_FE[Radar Front-End<br>PA + LNA + ADC]
            ANTENNA[Radar Antenna]
        end
    end

    GS_OPS -->|TC / Take Plans| BUS_COMM
    BUS_COMM -->|TM / Data Products| GS_PROC
    BUS_COMM -->|writes to uplink/| BUS_FS
    BUS_FS -->|Payload OBC reads uplink/| ROBC
    ROBC -->|writes to downlink/| BUS_FS
    BUS_FS -->|Satrev reads downlink/| BUS_COMM

    BUS_POWER -->|regulated power| ROBC
    BUS_POWER -->|regulated power| RADAR_FE
    BUS_AOCS -->|attitude + time sync| ROBC
    BUS_OBC -->|safe mode signal| ROBC

    ROBC -->|control / timing| RADAR_FE
    RADAR_FE -->|IQ samples| ROBC
    RADAR_FE -->|RF| ANTENNA

    LV -->|separation| BUS_OBC
```

---

## 3. Payload OBC Software Architecture (Layered Model)

```mermaid
graph TB
    subgraph "Application Layer"
        FSM[Payload FSM Manager]
        SCHED[Data-Take Scheduler]
        HK_MGR[HK / Telemetry Manager]
        EV_MGR[Event Manager]
        FDIR[FDIR Manager]
    end

    subgraph "Service Layer"
        TC_SVC[TC Ingest Service]
        TM_SVC[TM / EV Dispatch Service]
        FILE_SVC[File Protocol Service<br>atomic write, naming, manifest]
        COMPRESS[Compression Module<br>pluggable, optional]
        ENCRYPT[Encryption Module<br>pluggable, optional]
        STORE[Storage Manager<br>quota, retention, overwrite policy]
    end

    subgraph "Hardware Abstraction Layer (HAL)"
        HAL_TIME[Time / Clock HAL]
        HAL_FS[File System HAL<br>folder mount abstraction]
        HAL_DMA[IQ Ingest HAL<br>DMA / streaming]
        HAL_WDT[Watchdog HAL]
        HAL_NVM[NVM / Persistent State HAL]
        HAL_GPIO[GPIO / TX-Inhibit HAL]
        HAL_BUS[Bus Interface HAL<br>SpaceWire / Eth / UART abstraction]
    end

    subgraph "Hardware"
        HW_CPU[CPU / FPGA]
        HW_NVM[Flash / NVM]
        HW_ADC[ADC / IQ Interface]
        HW_BUS[Physical Bus Interface]
    end

    FSM --> TC_SVC
    FSM --> TM_SVC
    FSM --> FDIR
    SCHED --> FSM
    HK_MGR --> TM_SVC
    EV_MGR --> TM_SVC

    TC_SVC --> FILE_SVC
    TM_SVC --> FILE_SVC
    FILE_SVC --> COMPRESS
    FILE_SVC --> ENCRYPT
    FILE_SVC --> STORE

    TC_SVC --> HAL_FS
    STORE --> HAL_FS
    SCHED --> HAL_TIME
    HK_MGR --> HAL_TIME
    FDIR --> HAL_WDT
    FDIR --> HAL_GPIO
    STORE --> HAL_NVM
    FILE_SVC --> HAL_DMA
    TC_SVC --> HAL_BUS

    HAL_FS --> HW_NVM
    HAL_DMA --> HW_ADC
    HAL_WDT --> HW_CPU
    HAL_NVM --> HW_NVM
    HAL_BUS --> HW_BUS
```

**Layer Descriptions:**

| Layer | Purpose | Platform Dependency |
|---|---|---|
| Application | Mission logic, FSM, scheduling, FDIR | None — pure logic |
| Service | Protocol encoding, file management, compression, encryption | None — pure software |
| HAL | Thin wrappers around hardware resources | Yes — ported per OBC |
| Hardware | Physical compute, memory, ADC, bus | OBC-specific |

---

## 4. Data Flow: IQ Acquisition to Downlink

```mermaid
flowchart LR
    ADC[ADC / IQ Source] -->|raw samples DMA| BUF[Ring Buffer\non-chip SRAM]
    BUF -->|streaming write| RAW[raw IQ file\nstorage/takes/]
    RAW -->|optional| COMP[Compression\nModule]
    COMP -->|optional| ENC[Encryption\nModule]
    ENC --> CHUNK[Chunker\nmax_file_size enforcement]
    CHUNK --> MANIFEST[Manifest Writer\nchecksum + metadata]
    MANIFEST --> DL[downlink/ folder\nSatrev picks up]
    DL -->|TOTEM SDR| GND[Ground Station]

    style COMP fill:#ffe0b2
    style ENC fill:#ffe0b2
```

> Orange modules: optional, enabled by Take Plan parameter. Baseline is uncompressed, unencrypted (ASM-016).

---

## 5. Control Flow: TC Uplink to Command Execution

```mermaid
flowchart TD
    GS[Ground] -->|file in uplink/ folder| POLL[TC Poller\nevery TBD_poll_s seconds]
    POLL -->|new file detected| PARSE[TC Parser\nvalidate format + auth]
    PARSE -->|invalid| EV_ERR[Event: TC_REJECTED\nEV-0x0101]
    PARSE -->|valid| AUTH[Authentication\nHMAC / signature check]
    AUTH -->|fail| EV_AUTH[Event: TC_AUTH_FAIL\nEV-0x0102]
    AUTH -->|pass| DISPATCH[Command Dispatcher]
    DISPATCH -->|immediate| EXEC[Immediate Execution]
    DISPATCH -->|timed| SCHED[Scheduler Queue]
    DISPATCH -->|take plan| PLAN[Take Plan Parser\n+ Validator]
    PLAN -->|invalid| EV_PLAN[Event: PLAN_REJECTED\nEV-0x0103]
    PLAN -->|valid| SCHED
    EXEC --> FSM[FSM Transition\nor Parameter Update]
    SCHED -->|at T₀| FSM
    FSM --> TM[Acknowledgement\nto downlink/ folder]
```

---

## 6. Key Architectural Decisions

| Decision | Choice | Rationale | Ref |
|---|---|---|---|
| Software architecture pattern | Layered with HAL | Platform-agnostic; portable | DL-001 |
| Baseline data transfer mechanism | File-based (Satrev folder model) | Only confirmed mechanism | DL-002 |
| IQ storage strategy | Streaming write (no full-RAM buffer) | NISAR/SRTM lesson; large data volumes | DS-NISAR-004 |
| Compression | Optional, pluggable module | Satrev support unconfirmed | DL-003 |
| Encryption | Optional, pluggable module | Satrev support unconfirmed | DL-003 |
| TX-inhibit default | Inhibited at boot | Safety requirement; SMAP lesson | FDIR-REQ-001 |
| Scheduler type | Absolute UTC-based (not relative) | SRTM lesson; systematic acquisition | DS-SRTM-001 |
| Watchdog | Hardware WDT, mandatory | CloudSat lesson | DS-CLOUDSAT-003 |

---

## 7. External Interfaces Summary

| Interface | Direction | Mechanism | Status |
|---|---|---|---|
| Bus power feed | Bus → Payload | Physical connector (ASM-002) | TBD voltage/current |
| Bus time / GPS sync | Bus → Payload OBC | `TBD_time_sync_interface` | Satrev TBD |
| Bus safe mode signal | Bus → Payload OBC | `TBD_safing_signal_type` (GPIO / message) | Satrev TBD |
| Bus AOCS data | Bus → Payload OBC | `TBD_aocs_interface` | Satrev TBD |
| Uplink folder | Ground → Payload OBC via Bus | File server (bus provides) | Confirmed by Satrev (ASM-001) |
| Downlink folder | Payload OBC → Ground via Bus | File server (bus provides) | Confirmed by Satrev (ASM-001) |
| Storage folder | Payload OBC ↔ Bus | File server (bus provides) | Confirmed by Satrev (ASM-001) |
| Optional streaming | Payload OBC → Bus | `TBD_streaming_interface` | Satrev TBD — not confirmed |
| IQ from ADC | Radar FE → Payload OBC | `TBD_adc_interface` (LVDS / SPI / parallel) | Internal design TBD |

---

## 8. Platform Requirements (OBC Selection Criteria)

The following capabilities are required from the selected OBC, regardless of vendor:

| Capability | Minimum Requirement | Derived From |
|---|---|---|
| CPU throughput | Sufficient for `TBD_peak_iq_rate_mbps` Mbps real-time ingest + file management | DS-NISAR-004 |
| DMA controller | Must support zero-copy streaming from ADC to storage | OBC-REQ-010 |
| Non-volatile storage interface | Flash controller with wear leveling; `TBD_onboard_storage_gb` GB capacity | CON-007 |
| Hardware watchdog timer | Independent of software; reboot on expiry | DS-CLOUDSAT-003 |
| Hardware TX-inhibit signal | GPIO or equivalent; asserted at power-on | FDIR-REQ-001 |
| Real-time clock / time sync | Synchronizable to GPS or bus time pulse; accuracy `TBD_time_accuracy_us` µs | DS-NISAR-003 |
| Bus interface | Compatible with Satrev-specified physical layer | CON-003 |
| Radiation tolerance | TID and SEL per mission radiation environment analysis | Separate analysis TBD |

---

*End of System Architecture Document*
