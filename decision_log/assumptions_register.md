# Assumptions Register

> **Document ID:** PS-DL-ASM-001
> **Status:** Living document — updated as assumptions are confirmed or invalidated
> **Owner:** Systems Engineering Lead

---

## Purpose

Every assumption in Project-S that affects design decisions is registered here. Each assumption has:
- A unique ID (`ASM-###`).
- A statement of the assumption.
- The dependent requirements or design decisions.
- A confirmation status and date (if known).
- An action if the assumption is invalidated.

---

## Assumption Table

| ID | Assumption | Dependent Requirements / Decisions | Confirmed? | Confirmation Date | If Invalidated |
|---|---|---|---|---|---|
| ASM-001 | Satrev provides a three-folder file interface (`uplink/`, `downlink/`, `storage/`) accessible to the payload. | IF-REQ-001 to IF-REQ-010; all of DL-002; all of ICD_bulk_data.md Mode A | Partially (Satrev verbal, not written) | TBD | Architecture requires complete redesign; raise RISK-001 |
| ASM-002 | Maximum continuous payload power draw is allocated by Satrev; specific value TBD (`TBD_max_power_w`). | SYS-REQ-030, FDIR-REQ-060, CON-002 | No | — | Update power budget; reassess duty cycle requirements |
| ASM-003 | Physical interface between Payload OBC and Host OBC is TBD; abstracted by HAL. Time sync, AOCS, and safe mode interfaces are all TBD. | OBC-REQ-020 through OBC-REQ-022, IF-REQ-030 through IF-REQ-033, SYS-REQ-003 | No | — | Implement specific HAL adapter once confirmed; no architectural change required if HAL is maintained |
| ASM-004 | Maximum file size in `downlink/` folder is TBD (`TBD_max_file_size_mb` MB). | SYS-REQ-012, IF-REQ-007, chunking algorithm | No | — | Adjust chunk size parameter; no algorithmic change required |
| ASM-005 | On-board storage available to payload is TBD (`TBD_onboard_storage_gb` GB). | SYS-REQ-011, DATA-REQ-060, storage budget analysis | No | — | If smaller than required, reduce take duration limits or increase compression ratio targets |
| ASM-006 | Peak IQ ingest rate is TBD (`TBD_peak_iq_rate_mbps` Mbps), determined by radar design. | SYS-REQ-001, OBC-REQ-010, OBC-REQ-011 | No | — | Update rate parameters; re-evaluate DMA and ring buffer sizing |
| ASM-007 | Orbit period is approximately 90 minutes; `TBD_max_takes_per_orbit` takes are achievable per orbit. | SYS-REQ-007, scheduling design | No | — | Adjust take plan limits |
| ASM-008 | Power budget is available at the start of each scheduled data take. Power availability is not actively negotiated with the bus before each take. | FSM S2→S3 transition, FDIR-REQ-060 | No | — | If bus provides power availability API, integrate into precondition check |
| ASM-009 | PA warm-up time is TBD (`TBD_warmup_time_s` s), determined by RF hardware. | FSM WARMUP state duration, OBC-REQ-040 | No | — | Update warmup timer in scheduler |
| ASM-010 | SHA-256 is used for all file checksums. CRC-32 is used for streaming frame checksums. | OBC-REQ-060, DATA-REQ-011, ICD_bulk_data.md | Design decision | 2026-03-08 | If SHA-256 is computationally too slow on selected OBC, use SHA-256 with hardware acceleration or downgrade to CRC-32 (requires CCB approval) |
| ASM-011 | First commissioning data take uses an RF loopback path (no over-the-air emission). | ConOps §4 | No — depends on RF hardware design | — | If no loopback: commissioning take requires range clearance; coordinate with launch authority |
| ASM-012 | Storage overwrite policy: oldest confirmed-received take is overwritten first. Partial/degraded takes before nominal takes of equal age. | DATA-REQ-060, SYS-REQ-013 | Design decision | 2026-03-08 | Alternative policy may be defined by ground ops; update storage manager policy parameter |
| ASM-013 | Payload OBC can read `uplink/` but cannot write to it. Satrev enforces this access control. | IF-REQ-001 | No — Satrev must confirm | — | If not enforced, implement software-level write guard in HAL_FS |
| ASM-014 | Payload OBC can write `downlink/` but will not delete or modify files once written (Satrev is responsible for deletion after transmission). | IF-REQ-002 | No — Satrev must confirm | — | If payload must manage downlink/ deletion, add explicit file lifecycle tracking |
| ASM-015 | Both Payload OBC and ground (via Satrev commands) can read/write `storage/`. Lifecycle is managed by ground commands. | IF-REQ-003 | No — Satrev must confirm | — | Implement conflict resolution if concurrent access is possible |
| ASM-016 | Baseline processing mode is `RAW` (no compression, no encryption) unless explicitly enabled in Take Plan. | DL-003, docs/07_security_compression.md | Design decision | 2026-03-08 | — |
| ASM-017 | Satrev bus safe mode signal is a discrete GPIO or equivalent. The payload can detect it within `TBD_safe_detect_ms` ms. | IF-REQ-030, FDIR-REQ-030 | No | — | If signal is a message (not GPIO), HAL_BUS must poll at sufficient rate |
| ASM-018 | IQ samples are packed as interleaved I,Q pairs in little-endian byte order. | docs/06_data_pipeline.md §2.1 | No — depends on ADC/FPGA design | — | Update IQ file format spec if different packing is used |
| ASM-019 | The Satrev file server supports atomic rename (write to tmp, then rename to final location). Files are not visible to Satrev until rename completes. | SYS-REQ-014, OBC-REQ-060, file protocol | No — Satrev must confirm | — | If rename is not atomic, Satrev must guarantee it will not read partial files; alternative: sentinel file pattern |
| ASM-020 | Satrev does not implement CCSDS compression (122.0-B) or CCSDS security (SDLS / 355.0-B) for payload data. All security and compression is payload-side. | docs/07_security_compression.md, DATA-REQ-030, IF-REQ-033 | No | — | If Satrev provides these, simplify payload pipeline; remove duplicate layers |
| ASM-021 | Rice lossless coding is the default compression algorithm. Lossy hybrid (bit truncation + Rice) is optional and requires science team authorization per take. | docs/07_security_compression.md §2.1, DATA-REQ-031 | Design decision | 2026-03-08 | — |
| ASM-022 | A hardware random number generator (RNG) is available on the selected OBC for IV generation in AES-GCM. If not, a software PRNG seeded from hardware entropy is used. | docs/07_security_compression.md §3.1 | No | — | Document entropy source in OBC selection criteria |
| ASM-023 | HK packets are JSON format in baseline. A binary-packed HK format may be defined later if bandwidth is constrained. | docs/08_telemetry_events.md §2 | Design decision | 2026-03-08 | Binary format requires separate schema document |
| ASM-024 | End-to-end TC latency (ground to payload execution) is TBD and accepted as non-real-time by operations concept. | ICD_control_telemetry.md §1 | No | — | If latency requirements tighten, uplink frequency must increase |
| ASM-025 | Mode B streaming frame payload size is TBD (`TBD_stream_frame_payload_bytes`). | ICD_bulk_data.md §3.2 | No | — | Update frame format spec once Satrev streaming interface is confirmed |

---

## Closed / Confirmed Assumptions

| ID | Confirmed Value | Date | Source |
|---|---|---|---|
| ASM-010 | SHA-256 for file checksums; CRC-32 for frames | 2026-03-08 | Internal team decision |
| ASM-012 | Overwrite oldest confirmed-received first | 2026-03-08 | Internal team decision |
| ASM-016 | RAW baseline | 2026-03-08 | Internal team decision |
| ASM-021 | Rice lossless + optional lossy | 2026-03-08 | Internal team decision (DL-003) |
| ASM-023 | JSON baseline HK | 2026-03-08 | Internal team decision |

---

## Invalidated / Changed Assumptions

*None yet.*

---

*End of Assumptions Register*
