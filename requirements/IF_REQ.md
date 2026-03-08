# Interface Requirements

> **Document ID:** PS-REQ-IF-001
> **Status:** Baseline (folder model) / Conditional (streaming) — Pre-PDR
> **Verification Authority:** Systems Engineering Lead

---

## IF-REQ-001 through IF-REQ-019 — Folder-Based Interface (Baseline)

> **Baseline assumption:** Satrev provides a three-folder file server accessible to the payload. (ASM-001)

| ID | Requirement Text | Verification | Heritage Basis | Status | Satrev Dependency |
|---|---|---|---|---|---|
| IF-REQ-001 | The payload software shall read TC files exclusively from the `uplink/` folder and shall not write to this folder. | [I][T] Write-attempt rejection test | CON-001 | BASELINE | ASM-013 |
| IF-REQ-002 | The payload software shall write all outbound data products, HK, event logs, manifests, and acknowledgements to the `downlink/` folder and shall not read from this folder after writing. | [I][T] Read-attempt inspection | CON-001 | BASELINE | ASM-014 |
| IF-REQ-003 | The payload software shall use the `storage/` folder for deferred data products, calibration tables, Take Plan archives, and software images, and shall manage this folder's contents under ground command. | [I][D] Storage folder lifecycle demonstration | CON-001 | BASELINE | ASM-015 |
| IF-REQ-004 | The payload software shall poll the `uplink/` folder at an interval not exceeding `TBD_poll_s` seconds and shall detect any new file deposited since the last poll. | [T] Poll interval and detection test | CON-001 | BASELINE | — |
| IF-REQ-005 | If the payload software cannot read the `uplink/` folder (access error, mount failure), it shall generate `EV-0x0A01` and retry at the next poll interval. A consecutive read failure count exceeding `TBD_folder_fail_count` shall trigger a transition to SAFE. | [T] Folder unavailability injection test | FDIR | BASELINE | — |
| IF-REQ-006 | If the payload software cannot write to the `downlink/` folder (access error, full), it shall generate `EV-0x0A02` and retry up to `TBD_write_retry_count` times. If retries are exhausted, it shall transition to SAFE. | [T] Write failure injection test | FDIR | BASELINE | — |
| IF-REQ-007 | Files placed in `downlink/` shall comply with the maximum file size constraint `TBD_max_file_size_mb` MB [Satrev-QUESTION-003]. | [T] File size compliance test | CON-006 | BASELINE | ASM-004 |
| IF-REQ-008 | File transfers to `downlink/` shall use atomic write semantics as defined in [docs/06_data_pipeline.md](../docs/06_data_pipeline.md) §4.1. | [T][I] Atomic write verification | CON-001 | BASELINE | ASM-019 |
| IF-REQ-009 | The payload shall include, in each uplink/ TC file, a spacecraft target ID field. The payload shall reject TCs not addressed to its assigned target ID. | [T] Mis-addressed TC rejection test | — | BASELINE | — |
| IF-REQ-010 | The interface between the Payload OBC and the Satrev file server shall be abstracted behind the File System HAL (HAL_FS); no direct file system calls shall exist outside this HAL. | [I] Code review | DL-001, DL-002 | BASELINE | — |

---

## IF-REQ-020 through IF-REQ-029 — Calibration and Configuration File Interface

| ID | Requirement Text | Verification | Heritage Basis | Status | Assumptions |
|---|---|---|---|---|---|
| IF-REQ-020 | The payload shall support receiving calibration parameter files (JSON or binary) via the `uplink/` folder. Upon receipt of `CMD_CFG_APPLY_CALIBRATION`, the payload shall load the named calibration file from `storage/` and apply it. | [T][D] Calibration load and apply test | DS-SWOT-003 | BASELINE | — |
| IF-REQ-021 | Calibration files shall carry a schema version field. The payload shall reject calibration files with a schema version it does not support, generating a rejection event with the received and supported versions. | [T] Version mismatch rejection test | — | BASELINE | — |
| IF-REQ-022 | The payload shall support receiving software image files via the `storage/` folder and shall execute `CMD_SW_VERIFY` before any `CMD_SW_ACTIVATE`. The payload shall reject `CMD_SW_ACTIVATE` if the image checksum does not match the verified value. | [T] Software update flow test | — | BASELINE | — |

---

## IF-REQ-030 through IF-REQ-039 — Bus Interface (Power, Time, AOCS)

| ID | Requirement Text | Verification | Heritage Basis | Status | Satrev Dependency |
|---|---|---|---|---|---|
| IF-REQ-030 | The payload shall accept a bus safe-mode assertion signal from Satrev via `TBD_safing_signal_type` and shall transition to SAFE within `TBD_safe_detect_ms` ms. [Satrev-QUESTION-007] | [T] Safe mode signal injection test | DS-CLOUDSAT-002 | BASELINE | ASM-017 |
| IF-REQ-031 | The payload shall synchronize its internal clock to the bus time reference (GPS or oscillator) at boot and after every bus time update. The synchronization interface type is `TBD_time_sync_interface`. [Satrev-QUESTION-008] | [T][A] Time sync accuracy measurement | DS-NISAR-003 | BASELINE | ASM-003 |
| IF-REQ-032 | The payload shall read AOCS attitude data from the bus at the interface type `TBD_aocs_interface`. If the AOCS data is stale by more than `TBD_aocs_stale_s` s, the payload shall flag the product metadata as `aocs_quality = STALE`. [Satrev-QUESTION-009] | [T] AOCS data staleness test | DS-SWOT-002 | BASELINE | ASM-003 |
| IF-REQ-033 | The payload shall operate within the power envelope allocated by Satrev. If bus power monitoring indicates the payload is exceeding `TBD_max_power_w` W, the FDIR system shall initiate a power reduction response per FDIR-REQ-060. [Satrev-QUESTION-010] | [T] Power overrun response test | DS-CLOUDSAT-001 | BASELINE | ASM-002 |

---

## IF-REQ-040 through IF-REQ-059 — Bulk Data Interface

> Two transfer modes are defined. **Mode A (file-based) is baseline.** Mode B (framed streaming) is optional and requires Satrev confirmation.

### Mode A — File-Based Bulk Transfer (BASELINE)

| ID | Requirement Text | Verification | Heritage Basis | Status |
|---|---|---|---|---|
| IF-REQ-040 | IQ data products shall be transferred to the ground via the `downlink/` folder model described in IF-REQ-001 through IF-REQ-010. | [D] End-to-end file transfer demonstration | DS-NISAR-001 | BASELINE |
| IF-REQ-041 | The payload shall support throughput from storage to `downlink/` at a rate sufficient to transfer all data acquired during one orbit before the next acquisition pass begins. Minimum required rate: `TBD_downlink_throughput_mbps` Mbps. [Satrev-QUESTION-004] | [T][A] Storage-to-downlink throughput measurement | DS-NISAR-001 | BASELINE |
| IF-REQ-042 | Satrev shall be responsible for transmitting `downlink/` folder contents via the TOTEM SDR. The payload has no control over the TOTEM SDR directly. | [I] ICD review and interface inspection | CON-001 | BASELINE |

### Mode B — Framed Streaming Transfer (OPTIONAL — Satrev Confirmation Required)

> **Status: OPTIONAL.** Mode B requires confirmation that Satrev supports a streaming data interface from the payload. [Satrev-QUESTION-005, Satrev-QUESTION-006]
> **Motivation:** Lower latency than file-based mode; useful if real-time or near-real-time delivery is required.

| ID | Requirement Text | Verification | Heritage Basis | Status |
|---|---|---|---|---|
| IF-REQ-050 | If Satrev provides a streaming bulk data interface, the payload shall be capable of transmitting IQ data frames directly to this interface at a sustained rate of `TBD_peak_iq_rate_mbps` Mbps. | [T] Streaming throughput test | DS-NISAR-004 | OPTIONAL |
| IF-REQ-051 | Streaming frames shall include a take ID, chunk sequence number, timestamp, and CRC in the frame header. | [I][T] Frame format inspection | DS-NISAR-002 | OPTIONAL |
| IF-REQ-052 | The streaming interface shall be abstracted behind the HAL_BUS layer; the same application-layer code shall support both file-based and streaming modes, configured at initialization. | [I] Architecture review | DL-001 | OPTIONAL |
| IF-REQ-053 | If the streaming interface fails mid-take, the payload shall fall back to file-based mode for the current take without data loss. | [T] Streaming failure fallback test | DS-SMAP-001 (resilience) | OPTIONAL |

---

## Open Interface Questions (Satrev Priority List)

See full 25-question list in [interfaces/ICD_overview.md](../interfaces/ICD_overview.md) §6.

| Ref | Question | Impact |
|---|---|---|
| [Satrev-QUESTION-001] | What is the physical interface type to the file server? | HAL_FS implementation |
| [Satrev-QUESTION-002] | What file naming restrictions apply? | File naming convention |
| [Satrev-QUESTION-003] | What is the maximum file size in downlink/? | Chunking design |
| [Satrev-QUESTION-004] | What is the throughput limit of the file server? | Downlink scheduling |
| [Satrev-QUESTION-005] | Is a streaming bulk data interface available? | Architecture choice |
| [Satrev-QUESTION-006] | If streaming: what is the frame format and max rate? | Mode B design |
| [Satrev-QUESTION-007] | What is the safe mode signal type and latency? | FDIR design |
| [Satrev-QUESTION-008] | What is the time sync interface and accuracy? | Timestamp accuracy |
| [Satrev-QUESTION-009] | What is the AOCS interface and update rate? | Geometry metadata |
| [Satrev-QUESTION-010] | How is payload power monitored by the bus? | Power management |

---

*End of Interface Requirements*
