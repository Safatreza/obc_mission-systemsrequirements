# Data Product and Pipeline Requirements

> **Document ID:** PS-REQ-DATA-001
> **Status:** Baseline — Pre-PDR
> **Verification Authority:** Data Systems Lead

---

## DATA-REQ-010 through DATA-REQ-019 — Store-and-Forward Architecture

| ID | Requirement Text | Verification | Heritage Basis | Status | Assumptions |
|---|---|---|---|---|---|
| DATA-REQ-010 | The payload shall retain all acquired IQ data in on-board NVM storage until confirmed received by the ground or until storage overwrite policy forces deletion. | [T][D] Store-and-forward demonstration | DS-NISAR-001 | BASELINE | ASM-005 |
| DATA-REQ-011 | The payload shall generate a SHA-256 checksum for every data file written to `downlink/` or `storage/`. | [T] Checksum computation test | DS-NISAR-002 | BASELINE | ASM-010 |
| DATA-REQ-012 | The payload shall include file checksums in the downlink manifest, enabling the ground to detect file corruption or truncation without decoding the data. | [I][T] Manifest checksum verification | DS-NISAR-002 | BASELINE | — |
| DATA-REQ-013 | The payload shall support file retransmission: upon receipt of `CMD_DATA_RETRANSMIT(filename)`, the payload shall move the named file from `storage/` back to `downlink/` within `TBD_retransmit_latency_s` seconds. | [T] Retransmit command test | DS-NISAR-002 | BASELINE | — |
| DATA-REQ-014 | The payload shall log, for each data file, the number of times it has been placed in `downlink/`. A file retransmit count exceeding `TBD_max_retransmit_count` shall generate `EV-0x0602` and require explicit ground command to retry. | [T] Retransmit count tracking test | DS-NISAR-002 | BASELINE | — |

---

## DATA-REQ-020 through DATA-REQ-029 — Product Metadata

| ID | Requirement Text | Verification | Heritage Basis | Status | Assumptions |
|---|---|---|---|---|---|
| DATA-REQ-020 | Every IQ data file shall include a metadata sidecar (JSON) containing the mandatory fields defined in [docs/06_data_pipeline.md](../docs/06_data_pipeline.md) §4.3. | [I][T] Sidecar schema validation against all mandatory fields | DS-NISAR-003, DS-SWOT-002 | BASELINE | — |
| DATA-REQ-021 | The metadata sidecar shall include spacecraft position in ECEF coordinates (meters) at take start and stop, obtained from the bus AOCS. | [T] AOCS data embedding test | DS-SWOT-002 | BASELINE | ASM-003 |
| DATA-REQ-022 | The metadata sidecar shall include spacecraft attitude as a quaternion (body frame to ECEF) at take start and stop, obtained from the bus AOCS. | [T] Attitude quaternion embedding test | DS-SWOT-002, DS-SMAP-002 | BASELINE | ASM-003 |
| DATA-REQ-023 | The metadata sidecar shall include: radar center frequency (Hz), PRF (Hz), pulse width (s), samples per pulse (count), sample bit depth, and compression and encryption parameters applied. | [I][T] Metadata completeness test | DS-SWOT-002 | BASELINE | — |
| DATA-REQ-024 | The metadata sidecar shall include a `validity` field with one of the defined values: `NOMINAL`, `PARTIAL`, `DEGRADED`, `CALIBRATION`. Any take with a fault event during acquisition shall be marked `PARTIAL` or `DEGRADED`, never `NOMINAL`. | [T] Validity flag correctness test across fault scenarios | DS-SRTM-002 | BASELINE | — |
| DATA-REQ-025 | The metadata sidecar shall include the software version and processing chain version used to generate the file. | [I] Metadata content inspection | DS-SWOT-001 | BASELINE | — |

---

## DATA-REQ-030 through DATA-REQ-039 — Processing Auditability

| ID | Requirement Text | Verification | Heritage Basis | Status | Assumptions |
|---|---|---|---|---|---|
| DATA-REQ-030 | If on-board processing (compression or encryption) is applied to IQ data, the processing algorithm name, version, and parameter set shall be recorded in the metadata sidecar. | [I][T] Processing metadata inspection | DS-SWOT-001 | BASELINE | — |
| DATA-REQ-031 | If lossy compression is applied (bits truncated), the number of truncated bits shall be recorded in the metadata sidecar field `lossy_bits_truncated`. A lossy-processed file shall never have `validity = NOMINAL`; it shall use `validity = DEGRADED` unless a dedicated `LOSSY` validity value is agreed with the science team. | [T] Lossy compression audit test | DS-SWOT-001 | BASELINE | ASM-021 |
| DATA-REQ-032 | The Payload OBC shall retain the software capability to output raw (unprocessed) IQ data at any time by setting `processing_mode = RAW` in the Take Plan, even if compression and encryption are normally enabled. | [D][T] Raw mode demonstration | DS-SWOT-001 | BASELINE | — |

---

## DATA-REQ-040 through DATA-REQ-049 — Take Plan and Scheduling

| ID | Requirement Text | Verification | Heritage Basis | Status | Assumptions |
|---|---|---|---|---|---|
| DATA-REQ-040 | The Take Plan format shall conform to the schema defined in [examples/take_plan_example.json](../examples/take_plan_example.json). Each take in the plan shall specify: take ID, start UTC, duration, mode, PRF, center frequency, compression config, encryption config, and geometry context. | [I][T] Take Plan schema validation | DS-SRTM-001 | BASELINE | — |
| DATA-REQ-041 | The payload shall enforce clean take start and stop boundaries. The IQ file header shall include a `start_clean` boolean flag, set to `true` only if warmup completed successfully and the PA health check passed before the first pulse. | [T] Clean start verification | DS-SRTM-002 | BASELINE | — |
| DATA-REQ-042 | For each take in the Take Plan, the payload shall log the outcome as `COMPLETE`, `PARTIAL`, `MISSED` (did not start), or `FAILED` (started but aborted). The take log shall be included in the downlink manifest. | [I][T] Take log completeness test | DS-SRTM-001 | BASELINE | — |
| DATA-REQ-043 | If a scheduled take start time has passed and the payload is not in READY or ACTIVE state, the take shall be logged as `MISSED` with reason code `NOT_READY`. The next scheduled take in the plan shall not be affected. | [T] Missed take handling test | DS-SRTM-001 | BASELINE | — |

---

## DATA-REQ-050 through DATA-REQ-059 — Downlink Manifest

| ID | Requirement Text | Verification | Heritage Basis | Status | Assumptions |
|---|---|---|---|---|---|
| DATA-REQ-050 | The payload shall generate a downlink manifest file conforming to the schema in [examples/downlink_manifest_example.json](../examples/downlink_manifest_example.json) after each group of files is placed in `downlink/`, and no later than `TBD_manifest_latency_s` seconds after the last file in the group is written. | [T] Manifest generation timing test | DS-NISAR-002 | BASELINE | — |
| DATA-REQ-051 | The manifest shall include a manifest-level checksum (SHA-256 of manifest contents) to enable the ground to verify manifest integrity. | [T] Manifest checksum verification | DS-NISAR-002 | BASELINE | — |
| DATA-REQ-052 | The manifest shall list all files in `downlink/` not yet confirmed as received by the ground, not just files added since the last manifest. This enables the ground to detect any files silently dropped by Satrev in transit. | [T] Cumulative manifest content test | DS-NISAR-002 | BASELINE | — |

---

## DATA-REQ-060 through DATA-REQ-069 — Storage Management

| ID | Requirement Text | Verification | Heritage Basis | Status | Assumptions |
|---|---|---|---|---|---|
| DATA-REQ-060 | The payload shall maintain a storage usage log in NVM, updated after each file write, recording: total used bytes, file count in `downlink/`, file count in `storage/`, and date of oldest unconfirmed take. | [I][T] Storage log content inspection | DS-NISAR-001 | BASELINE | ASM-005 |
| DATA-REQ-061 | The payload shall generate `EV-0x0601` when storage usage exceeds `TBD_storage_warn_pct`% of total capacity. | [T] Storage warning threshold test | DS-NISAR-001 | BASELINE | — |
| DATA-REQ-062 | The payload shall implement the ground-command-driven storage cleanup interface: `CMD_DATA_DELETE_STORAGE(filename)` and `CMD_DATA_CONFIRM_RECEIPT(take_id_list)`. Receipt confirmation shall update the overwrite eligibility of confirmed takes. | [T] Delete and confirm commands test | DS-NISAR-001 | BASELINE | — |

---

*End of Data Requirements*
