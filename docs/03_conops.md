# Concept of Operations (ConOps)

> **Document ID:** PS-DOC-003
> **Status:** Baseline — Pre-PDR
> **Heritage Basis:** DS-SRTM-001, DS-NISAR-001, DS-CLOUDSAT-001
> **Relates to:** [docs/05_fsm.md](05_fsm.md), [SYS_REQ.md](../requirements/SYS_REQ.md)

---

## 1. Mission Phases

```mermaid
graph LR
    A[Launch & Separation] --> B[Early Operations / LEOP]
    B --> C[Commissioning]
    C --> D[Nominal Operations]
    D --> E[Extended Operations]
    D --> F[Contingency / Safe Mode]
    F --> D
    E --> G[End of Mission]
```

| Phase | Duration | Key Activities |
|---|---|---|
| LEOP | T+0 to T+72 h | Bus activation, power-on, initial HK verification |
| Commissioning | T+3 days to T+30 days | Payload power-on, loopback tests, TX-inhibit verification, first data take (engineering) |
| Nominal Operations | T+30 days onward | Systematic data-take scheduling, routine downlink |
| Extended Operations | As declared | Reduced cadence; opportunistic data takes |
| Contingency | Any time | Safe mode entry; fault recovery sequence |

---

## 2. Nominal Orbit Cycle (Single Pass)

> Assumptions: LEO orbit, ~90-minute period, `TBD_contact_duration_min` min contact per pass, up to `TBD_max_takes_per_orbit` data takes per orbit. (ASM-006, ASM-007)

```mermaid
sequenceDiagram
    participant GS as Ground Station
    participant BUS as Host OBC
    participant ROBC as Payload OBC (Payload)
    participant RF as Radar Front-End

    Note over GS,RF: --- Uplink Window (start of contact) ---
    GS->>BUS: Deposit Take Plan to uplink/ folder
    GS->>BUS: Deposit configuration updates (if any)
    BUS-->>ROBC: Payload OBC polls uplink/ folder
    ROBC->>ROBC: Parse & validate Take Plan
    ROBC->>BUS: Write TC acknowledgement to downlink/

    Note over GS,RF: --- Out-of-Contact (autonomous ops) ---
    ROBC->>ROBC: Scheduler fires at Take Start UTC
    ROBC->>RF: Arm transmitter (TX-inhibit cleared per take plan)
    ROBC->>RF: Execute Data Take (acquire IQ samples)
    ROBC->>ROBC: Stream IQ to on-board storage
    RF-->>ROBC: IQ stream complete
    ROBC->>ROBC: Optional compress + encrypt IQ file
    ROBC->>ROBC: Write downlink manifest + checksum
    ROBC->>BUS: Move product files to downlink/ folder
    ROBC->>RF: Return to STANDBY (TX-inhibit reasserted)
    ROBC->>ROBC: Update HK: takes completed, storage used, errors

    Note over GS,RF: --- Downlink Window ---
    BUS->>GS: Transmit downlink/ folder contents via TOTEM SDR
    GS->>GS: Verify checksums, reconstruct data product
    GS->>GS: Log completeness; request retransmit if needed
```

---

## 3. Data-Take Timeline (Detailed)

A single nominal data take proceeds through the following phases, each with defined timing windows. Time-critical phases are marked `[HARD]`; others are `[SOFT]`.

```
T₀  = Scheduled take start UTC (from Take Plan)

T₀ - Δpre   [SOFT]  Scheduler wakes, validates preconditions:
                      - FSM state == STANDBY or READY
                      - Power budget available (ASM-008)
                      - Storage quota not exceeded
                      - TX-inhibit cleared for this take

T₀ - Δwarm  [HARD]  Transmitter warm-up begins
                      - PA biasing, oscillator stabilization
                      - Duration: TBD_warmup_time_s seconds (ASM-009)

T₀           [HARD]  First radar pulse transmitted
                      - Data take start timestamp recorded (NVM + product header)
                      - IQ ingest begins

T₀ → T₀+D   [HARD]  Continuous acquisition
                      - Streaming write to on-board storage (not buffered in RAM)
                      - Per-chunk HK update (storage used, ingest rate, temperature)
                      - Thermal monitor active; graceful stop if limit approached

T₀ + D       [HARD]  Last radar pulse transmitted
                      - Guard pulses applied (TBD_guard_pulses count)
                      - TX-inhibit reasserted immediately after last pulse

T₀ + D + Δpost [SOFT] Post-take housekeeping
                      - Close and flush IQ file to NVM
                      - Compute file checksum (SHA-256 or CRC-32 per ASM-010)
                      - Write product metadata file (.json sidecar)
                      - Write take completion event (EV-0x0201)
                      - Move file pair {data + metadata} to downlink/ folder
                      - Update take status log

Where:
  D    = take duration (from Take Plan)
  Δpre = TBD_pre_take_setup_s  seconds before T₀
  Δwarm = TBD_warmup_time_s    seconds (subset of Δpre)
  Δpost = TBD_post_take_s      seconds after T₀+D
```

---

## 4. Commissioning Phase ConOps

The commissioning phase is the critical first demonstration of payload operation and cannot begin until the following prerequisites are met:

| Prerequisite | Verified By |
|---|---|
| TX-inhibit confirmed active at boot (hardware interlock functional) | [VER-010] |
| HK telemetry received on ground | [VER-011] |
| Uplink folder polling functional (ground deposits a test file; Payload OBC acknowledges) | [VER-012] |
| Downlink folder write functional (Payload OBC writes a test file; ground receives) | [VER-013] |
| FSM transitions: SAFE → STANDBY → READY | [VER-014] |

**Commissioning Data Take:**
The first data take uses minimum power, minimum duration (`TBD_comm_take_duration_s` s), and a non-radiating RF loopback path (if available). The output IQ file is downlinked and inspected for format correctness before any over-the-air transmission is authorized. (ASM-011)

---

## 5. Contingency Behavior

### 5.1 Bus Safe Mode Assertion

When Satrev bus asserts a safe mode signal:

1. Payload OBC detects the signal within `TBD_safe_detect_ms` ms.
2. Payload OBC immediately reasserts TX-inhibit (if not already active).
3. Payload OBC terminates any in-progress data take: flushes and closes the file, writes a partial-take event (`EV-0x0301`), and records the partial file with a `PARTIAL` validity flag.
4. Payload OBC transitions FSM to SAFE state.
5. Payload OBC reduces HK cadence to minimum rate.
6. Payload OBC awaits explicit ground command to recover.

### 5.2 On-Board Fault (Internal)

See [FDIR_REQ.md](../requirements/FDIR_REQ.md) and [docs/05_fsm.md](05_fsm.md) for fault transition details.

### 5.3 Loss of Contact (Extended)

If no ground contact is received for more than `TBD_contact_loss_timeout_hours` hours:
- Payload OBC continues executing pre-loaded Take Plans.
- Payload OBC continues writing data to storage and downlink folders.
- Payload OBC does NOT autonomously execute software updates or non-scheduled operations.
- If storage fills beyond `TBD_storage_full_threshold_pct`%, the oldest undownlinked data take is overwritten according to policy (ASM-012). An event is logged.

---

## 6. Ground Operations View

### 6.1 Standard Pass (Both Uplink and Downlink)

```
Pass start (AOS - Acquisition of Signal):
  1. Uplink new Take Plans + any config updates → deposited by GS into uplink/ folder
  2. Payload OBC acknowledges receipt of new plans via downlink/ folder

During pass:
  3. Bus downlinks contents of downlink/ folder via TOTEM SDR
  4. Ground receives, checksums, and ingests data products
  5. Ground generates completeness report

Pass end (LOS - Loss of Signal):
  6. Ground team reviews event log for anomalies
  7. Ground team dispatches any required corrective commands for next pass
```

### 6.2 Downlink-Only Pass

If uplink is unavailable or not needed:
- Bus downlinks existing downlink/ folder contents.
- Payload OBC continues executing pre-loaded Take Plans.
- No new Take Plans uploaded; existing schedule continues.

### 6.3 Emergency Pass

Triggered by anomaly event received in TM:
1. Ground team assesses event.
2. Uplink safe/recovery command sequence.
3. Payload OBC acknowledges and reports FSM state.
4. Normal operations resume only after ground authorization.

---

## 7. Uplink / Downlink / Storage Folder Model

```mermaid
flowchart TD
    GS[Ground Station] -->|deposits files| UF[uplink/ folder<br>managed by Satrev]
    UF -->|Payload OBC polls| ROBC[Payload OBC Software]
    ROBC -->|writes products + manifests| DF[downlink/ folder<br>managed by Satrev]
    ROBC -->|stores deferred products| SF[storage/ folder<br>managed by Satrev]
    DF -->|Satrev transmits via TOTEM| GS
    SF -->|ground command→move→downlink| DF

    subgraph "Payload Domain"
        ROBC
    end

    subgraph "Satrev Domain"
        UF
        DF
        SF
    end
```

**Folder semantics:**
- `uplink/`: Ground → Payload. Payload reads; Satrev writes. Payload must never write to this folder. (ASM-013)
- `downlink/`: Payload → Ground. Payload writes; Satrev reads and transmits. Payload treats this as a write-once queue. (ASM-014)
- `storage/`: Payload ↔ Storage. Both payload and ground (via Satrev commands) may manage this folder. Used for deferred downlink, calibration tables, and Take Plan archives. (ASM-015)

---

*End of ConOps Document*
