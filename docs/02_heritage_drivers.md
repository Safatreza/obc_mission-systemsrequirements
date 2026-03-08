# NASA Heritage Mission Analysis & Design Drivers

> **Document ID:** PS-DOC-002
> **Status:** Baseline
> **Relates to:** All requirements documents — every major requirement group references this analysis

---

## 1. Purpose

This document extracts design drivers from five NASA radar heritage missions and maps them explicitly into Project-S requirements. Every major requirement group in the `requirements/` folder includes a **Heritage Basis** column that references one or more of the five missions analyzed here.

This analysis serves three purposes:
1. Justify architectural choices with flight-proven precedent.
2. Identify risks that heritage missions encountered and that Project-S must mitigate.
3. Provide investor and Satrev audiences with confidence that the design is informed by operational reality.

---

## 2. Heritage Mission Summary Table

| Mission | Agency | Radar Type | Key Challenge Relevant to Project-S |
|---|---|---|---|
| NISAR | NASA / ISRO | L-band + S-band SAR | Extremely high data volume; recorder + store-and-forward; precision timing |
| SWOT / KaRIn | NASA / CNES | Ka-band interferometric radar altimeter | On-board processing requirements; stringent geometry metadata |
| SMAP Radar | NASA | L-band rotating-scan SAR | Mode sequencing; geometry + timestamp metadata; duty cycle |
| CloudSat CPR | NASA / CSA | W-band cloud profiling radar | Power-constrained small satellite; duty cycle; safing behavior |
| SRTM | NASA / DLR | C-band + X-band SAR (Shuttle) | Campaign mapping; data-take discipline; systematic acquisitions |

---

## 3. Mission-by-Mission Analysis

---

### 3.1 NISAR — NASA-ISRO Synthetic Aperture Radar

**Mission Profile:** L-band (24 cm) and S-band (12 cm) SAR in a sun-synchronous LEO. 2,400 km/day measurement coverage. Data volume: ~85 TB/year downlinked.

**Relevant Design Challenges:**

**Challenge A — Extreme data volume and store-and-forward:**
NISAR generates raw SAR data at rates exceeding 380 Mbps during acquisition passes. The on-board solid-state recorder (SSR) buffers this data between acquisition and downlink. Multiple downlink stations are needed to keep pace with acquisition. Data completeness targets exceed 99%.

→ **Design Driver DS-NISAR-001:** The Payload OBC must implement a store-and-forward data management architecture. Data is acquired into on-board storage and downlinked asynchronously. The pipeline must be designed so that no data is lost due to buffer overflow during a contact gap.

→ **Design Driver DS-NISAR-002:** A downlink manifest and checksum scheme must enable the ground to detect missing or corrupted files and request retransmission. ([DATA-REQ-010 through DATA-REQ-014](../requirements/DATA_REQ.md))

**Challenge B — Precision timing and synchronization:**
SAR imaging requires absolute timing knowledge of each pulse to centimeter-level ranging accuracy. NISAR uses a GPS-disciplined oscillator and encodes pulse-accurate timestamps into every data product.

→ **Design Driver DS-NISAR-003:** The Payload OBC must record a hardware timestamp (synchronized to GPS or bus time reference) for every data-take start and stop, and this timestamp must be embedded in the data product header. ([DATA-REQ-020](../requirements/DATA_REQ.md))

**Challenge C — High-rate ingest without loss:**
At 380 Mbps, any software-induced latency in the ingest path risks sample loss. NISAR uses dedicated DMA hardware and a circular buffer architecture.

→ **Design Driver DS-NISAR-004:** The Payload OBC ingest architecture must not introduce sample loss. The software design must support DMA or equivalent zero-copy transfer; this is a platform requirement, not a software algorithm choice. ([OBC-REQ-010](../requirements/OBC_REQ.md))

**Mapped Requirements:** SYS-REQ-010, SYS-REQ-011, DATA-REQ-010–014, DATA-REQ-020, OBC-REQ-010, OBC-REQ-011

---

### 3.2 SWOT / KaRIn — Ka-band Radar Interferometer

**Mission Profile:** Ka-band interferometric altimeter designed to measure global surface water levels. KaRIn uses two antennas separated by a 10-meter mast to generate interferometric swaths. On-board processing reduces data volume before downlink.

**Relevant Design Challenges:**

**Challenge A — Mandatory on-board processing:**
KaRIn raw data rates are too high for direct downlink. The instrument performs on-board Doppler processing, range compression, and multi-look averaging before writing science products. The processing pipeline must be deterministic and auditable (the ground can verify on-board processing outputs against raw calibration data).

→ **Design Driver DS-SWOT-001:** The data pipeline architecture must clearly separate raw IQ acquisition from any optional processing step. If processing is applied on-board, the processing algorithm version, parameters, and input/output checksums must be recorded in the product metadata. ([DATA-REQ-030, DATA-REQ-031](../requirements/DATA_REQ.md))

**Challenge B — Geometry metadata is as important as the data itself:**
KaRIn science data is worthless without precise knowledge of antenna pointing, spacecraft attitude, and orbital position at the time of each pulse. SWOT embeds attitude quaternions and position vectors into each science data file.

→ **Design Driver DS-SWOT-002:** Every data product must include geometry metadata: UTC timestamp, spacecraft position (from bus AOCS), attitude quaternion, PRF, pulse width, center frequency, and mode ID. Metadata absence is a critical data quality failure. ([DATA-REQ-021, DATA-REQ-022](../requirements/DATA_REQ.md))

**Challenge C — Interferometric baseline knowledge:**
The mast flexure introduces baseline uncertainty that must be calibrated. This requires periodic calibration data takes and an uplink command interface to update calibration tables.

→ **Design Driver DS-SWOT-003:** The uplink interface must support delivery of calibration parameter files that are stored in the `storage/` folder and loaded by the payload software on command. ([IF-REQ-020](../requirements/IF_REQ.md))

**Mapped Requirements:** DATA-REQ-020–023, DATA-REQ-030–031, IF-REQ-020, OBC-REQ-020

---

### 3.3 SMAP Radar — Soil Moisture Active Passive

**Mission Profile:** L-band rotating scan SAR. The antenna rotated at 14.6 rpm, and the instrument had to interleave transmit and receive events within a millisecond-scale timing budget while simultaneously managing spin geometry. (Note: SMAP radar failed in 2015 after 2.5 months; lessons from the failure are informative for FDIR.)

**Relevant Design Challenges:**

**Challenge A — Complex mode sequencing:**
SMAP operated in multiple modes (active-only, passive-only, combined) with transitions that required precise timing relative to antenna rotation. Sequencer errors during mode transitions could invalidate data or damage hardware.

→ **Design Driver DS-SMAP-001:** The payload FSM must include guard conditions on all mode transitions that validate timing and hardware state prerequisites before permitting a transition. Invalid transitions must be rejected with an event notification, not silently ignored. ([docs/05_fsm.md](05_fsm.md), FDIR-REQ-010)

**Challenge B — Geometry and timestamp metadata for rotating geometry:**
Each SMAP pulse had a unique look angle determined by antenna rotation phase. Ground processing required per-pulse geometry records, not just per-pass records.

→ **Design Driver DS-SMAP-002:** If Project-S uses a non-fixed antenna geometry, per-pulse or per-burst geometry metadata must be embedded in the data stream. Even for fixed-beam designs, per-burst timestamps are required to support coherent processing. ([DATA-REQ-022](../requirements/DATA_REQ.md))

**Challenge C — FDIR for hardware anomaly (heritage from SMAP failure):**
SMAP's radar failed due to a hardware fault in the high-power amplifier. Post-failure analysis indicated that better on-board diagnostics of PA health (drain current, output power monitor) could have detected the degradation earlier.

→ **Design Driver DS-SMAP-003:** The payload FDIR must monitor key transmit-chain health indicators (e.g., PA current, output power, temperature) and autonomously safe the transmitter if thresholds are exceeded. ([FDIR_REQ.md](../requirements/FDIR_REQ.md), FDIR-REQ-020–022)

**Mapped Requirements:** FSM states and transitions in [docs/05_fsm.md](05_fsm.md), FDIR-REQ-010–022, DATA-REQ-022

---

### 3.4 CloudSat CPR — Cloud Profiling Radar

**Mission Profile:** W-band (94 GHz) cloud profiling radar on a small satellite (~750 kg). CloudSat operated as part of the A-Train constellation. CPR consumed ~165 W during transmit, a substantial fraction of spacecraft power. The mission lasted 16+ years.

**Relevant Design Challenges:**

**Challenge A — Power-constrained radar; duty cycle as a critical parameter:**
CPR could not transmit continuously without violating spacecraft power budgets. The instrument used a carefully managed duty cycle (approximately 17% transmit time). Mode transitions in and out of standby were power-event driven, not just schedule-driven.

→ **Design Driver DS-CLOUDSAT-001:** The payload FSM must include a STANDBY state in which the radar front-end draws minimal power while the Payload OBC remains active. Transitions from STANDBY to ACTIVE (transmit) must be contingent on power availability as reported by the bus. ([docs/05_fsm.md](05_fsm.md), SYS-REQ-030)

**Challenge B — Safing on fault:**
CloudSat suffered several battery anomalies that triggered spacecraft safe mode. The CPR automatically entered its own safe configuration (transmitter off, heater management active, reduced telemetry rate) in response to bus safe mode assertions.

→ **Design Driver DS-CLOUDSAT-002:** The payload must autonomously enter SAFE mode within `TBD_safe_time_ms` ms of detecting a bus-asserted safe mode signal or any critical on-board fault. SAFE mode must disable the transmitter, reduce power consumption, and maintain minimal HK telemetry. ([FDIR_REQ.md](../requirements/FDIR_REQ.md), FDIR-REQ-030)

**Challenge C — Long-life software; watchdog and autonomous recovery:**
CloudSat's CPR ran for 16 years on space-qualified software with minimal patches. The software used watchdog timers and autonomous reboot sequences to recover from software hangs.

→ **Design Driver DS-CLOUDSAT-003:** The Payload OBC software must use a hardware watchdog timer (WDT). On WDT expiry, the system must reboot, re-enter a known safe state (SAFE or STANDBY), and generate an anomaly event. The reboot count must be tracked in persistent (NVM) storage. ([OBC-REQ-030, FDIR-REQ-040](../requirements/OBC_REQ.md))

**Mapped Requirements:** SYS-REQ-030, OBC-REQ-030, FDIR-REQ-030–045

---

### 3.5 SRTM — Shuttle Radar Topography Mission

**Mission Profile:** C-band and X-band SAR on Space Shuttle Endeavour. 11-day campaign producing the first near-global digital elevation model (SRTM DEM). Systematic data takes covering every land area between ±60° latitude. Data volume: ~9.8 TB during the 11-day mission.

**Relevant Design Challenges:**

**Challenge A — Systematic, campaign-style acquisition planning:**
SRTM used a pre-planned acquisition schedule with hundreds of data takes per day, each defined by geographic target, duration, and mode. Deviations from the plan were explicitly managed; any missed take was recorded and the gap tracked for potential re-acquisition.

→ **Design Driver DS-SRTM-001:** The payload must support a structured Take Plan format that defines multiple sequential data takes, each with explicit start time, duration, mode, and geographic context. The system must log completed, missed, and failed takes for ground review. ([examples/take_plan_example.json](../examples/take_plan_example.json), DATA-REQ-040)

**Challenge B — Data-take discipline: clean start and stop:**
SAR processing requires clean start/stop boundaries for each coherent processing interval. SRTM used precise UTC-synchronized start gates. Any RF transient at take boundaries degrades processing quality.

→ **Design Driver DS-SRTM-002:** The payload must enforce clean start and stop boundaries on every data take: (a) stabilization time before transmit begin, (b) defined number of guard pulses at start/stop, and (c) a data validity flag in the file header indicating whether the take boundaries were clean. ([DATA-REQ-041, OBC-REQ-040](../requirements/OBC_REQ.md))

**Challenge C — Long acquisition duration; thermal and memory management:**
SRTM ran continuous acquisitions for up to 45 minutes per orbit. Memory must not be exhausted; thermal limits must be respected continuously, not just at start of take.

→ **Design Driver DS-SRTM-003:** For long data takes, the payload must implement streaming write-to-storage (not buffered in RAM) and must monitor thermal state continuously. If thermal limits are approached, the take must be gracefully terminated and the anomaly event recorded. ([OBC-REQ-050, FDIR-REQ-050](../requirements/OBC_REQ.md))

**Mapped Requirements:** SYS-REQ-040, OBC-REQ-040–050, DATA-REQ-040–041

---

## 4. Heritage-to-Requirement Traceability Matrix

| Heritage Driver | Requirement Groups | Key Requirements |
|---|---|---|
| DS-NISAR-001 | Data, System | DATA-REQ-010, SYS-REQ-010 |
| DS-NISAR-002 | Data | DATA-REQ-011–014 |
| DS-NISAR-003 | Data | DATA-REQ-020 |
| DS-NISAR-004 | OBC | OBC-REQ-010 |
| DS-SWOT-001 | Data | DATA-REQ-030–031 |
| DS-SWOT-002 | Data | DATA-REQ-021–022 |
| DS-SWOT-003 | Interface | IF-REQ-020 |
| DS-SMAP-001 | FSM, FDIR | FSM transitions, FDIR-REQ-010 |
| DS-SMAP-002 | Data | DATA-REQ-022 |
| DS-SMAP-003 | FDIR | FDIR-REQ-020–022 |
| DS-CLOUDSAT-001 | System, FSM | SYS-REQ-030, STANDBY state |
| DS-CLOUDSAT-002 | FDIR | FDIR-REQ-030 |
| DS-CLOUDSAT-003 | OBC, FDIR | OBC-REQ-030, FDIR-REQ-040 |
| DS-SRTM-001 | Data, OBC | DATA-REQ-040, Take Plan format |
| DS-SRTM-002 | Data, OBC | DATA-REQ-041, OBC-REQ-040 |
| DS-SRTM-003 | OBC, FDIR | OBC-REQ-050, FDIR-REQ-050 |

---

## 5. Key Lessons Not Yet Addressed (Risks)

| Lesson | Source Mission | Project-S Risk |
|---|---|---|
| Early in-orbit software bugs caused unplanned mode entries | SMAP | Without bus simulator, integration testing is limited — RISK-005 |
| Ground station pass scheduling errors caused data gaps | NISAR (planning) | Take plan validation must be robust — RISK-006 |
| On-board storage management failures caused data loss | Multiple | Storage quota management must be explicitly designed — RISK-007 |
| Power transients during mode transitions caused hardware resets | CloudSat | Power sequencing spec needed from Satrev — RISK-003 |

---

*End of Heritage Drivers Document*
