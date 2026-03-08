# Data Pipeline: IQ Acquisition to Ground Delivery

> **Document ID:** PS-DOC-006
> **Status:** Baseline — Pre-PDR
> **Heritage Basis:** DS-NISAR-001/002/004, DS-SWOT-001/002, DS-SRTM-001/002
> **Relates to:** [DATA_REQ.md](../requirements/DATA_REQ.md), [interfaces/ICD_bulk_data.md](../interfaces/ICD_bulk_data.md)

---

## 1. Pipeline Overview

The data pipeline covers the journey of radar IQ samples from ADC output to verified ground receipt. The pipeline has four logical segments:

```
[1. Acquisition]  →  [2. On-Board Processing]  →  [3. File Management]  →  [4. Ground Delivery]
```

All stages are designed for **graceful degradation**: if an optional stage fails (e.g., compression), the pipeline falls back to the previous stage output rather than discarding data.

---

## 2. Stage 1 — IQ Acquisition

### 2.1 IQ Sample Format

| Parameter | Value | Notes |
|---|---|---|
| Sample type | Complex (I, Q) | Two components per sample |
| Sample width | `TBD_sample_bits` bits per component | 12 or 16 bits; confirm with RF design |
| Byte order | Little-endian (ASM-018) | |
| Packing | Interleaved I,Q pairs | `[I₀Q₀, I₁Q₁, ...]` |
| PRF | `TBD_prf_hz` Hz | From Take Plan |
| Samples per pulse | `TBD_samples_per_pulse` | Range gate count |

**Raw ingest rate:**
```
Rate = TBD_prf_hz × TBD_samples_per_pulse × 2 × (TBD_sample_bits / 8) bytes/s
     = TBD_peak_iq_rate_mbps Mbps
```
This rate must be sustained for the full take duration without sample loss.

### 2.2 IQ Ingest Path

```mermaid
flowchart LR
    ADC[ADC Output\nLVDS / SPI] -->|hardware trigger| DMA[DMA Controller]
    DMA -->|zero-copy| RING[Ring Buffer\nSRAM]
    RING -->|streaming write| NVM[NVM / Flash\nraw IQ file]
    RING -->|status| MON[Ingest Monitor\nbuffer fill level]
    MON -->|overflow alert| FDIR[FDIR Manager]
```

**Key ingest requirements:**
- DMA must not stall the CPU (OBC-REQ-010).
- Ring buffer fill level must be monitored; if fill exceeds `TBD_ring_buf_warn_pct`%, generate `EV-0x0401 (INGEST_BUFFER_WARN)`.
- If ring buffer overflows: mark file `VALIDITY = DEGRADED`; continue acquisition (do not abort); generate `EV-0x0402 (INGEST_BUFFER_OVERFLOW)`.

### 2.3 IQ File Naming Convention

Raw IQ files (before processing/compression) follow this naming scheme:

```
PS_TAKE_{TAKE_ID}_{UTC_START}_{MODE}_{SEQ}.iq.raw

Example:
PS_TAKE_0042_20260308T143022Z_SAR_L1_0001.iq.raw

Fields:
  TAKE_ID   : 4-digit zero-padded take plan identifier
  UTC_START : ISO 8601 compact UTC timestamp of first pulse
  MODE      : Radar mode string (e.g., SAR_L1, CAL_INT, DIAG)
  SEQ       : 4-digit chunk sequence number (001 = first chunk)
```

Compressed files append `.lz` or `.rice` extension. Encrypted files append `.enc`.

---

## 3. Stage 2 — On-Board Processing (Optional)

> Heritage: DS-SWOT-001 — if processing is applied, it must be auditable.

On-board processing is **optional** and controlled by the Take Plan `processing_mode` parameter. Three modes are defined:

| Mode | Description | Output |
|---|---|---|
| `RAW` | No processing; raw IQ written to storage | `.iq.raw` |
| `COMPRESS` | Lossless compression applied | `.iq.raw.lz` or `.iq.raw.rice` |
| `COMPRESS_ENC` | Compression then encryption applied | `.iq.raw.lz.enc` |

**Processing is never destructive to raw data without explicit ground authorization.** If `RAW` copy retention is enabled (Take Plan field `retain_raw = true`), the raw file is moved to `storage/` before processing, and the processed file is placed in `downlink/`.

### 3.1 Compression

See [docs/07_security_compression.md](07_security_compression.md) for algorithm selection rationale.

**Compression module interface (software):**
```
compress(input_file, algorithm, params) → output_file, compression_ratio, checksum
```
- Input: raw IQ file.
- Output: compressed file + compression ratio achieved.
- The ratio must be recorded in the metadata sidecar.
- If compression ratio < `TBD_min_useful_compression_ratio` (e.g., 1.05), write `EV-0x0501 (COMPRESSION_INEFFECTIVE)`; keep output anyway.

### 3.2 Encryption

See [docs/07_security_compression.md](07_security_compression.md).

**Encryption module interface:**
```
encrypt(input_file, key_id, algorithm) → output_file, iv, tag
```
- Key management: keys are stored in a dedicated NVM region. Key IDs are referenced in the Take Plan; keys themselves are never in the Take Plan.
- IV and authentication tag are stored in the metadata sidecar, never embedded in the data file.

---

## 4. Stage 3 — File Management and Protocol

### 4.1 Atomic Write Protocol

All files written to `downlink/` must use atomic write semantics to prevent Satrev from reading a partial file:

```
1. Write file to tmp/ folder: tmp/{filename}.tmp
2. Flush all data and metadata to NVM.
3. Compute checksum.
4. Write metadata sidecar: tmp/{filename}.json.tmp
5. Atomic rename: tmp/{filename}.tmp → downlink/{filename}
6. Atomic rename: tmp/{filename}.json.tmp → downlink/{filename}.json
7. Write manifest entry.
```

> **Why:** Satrev may begin transmitting a file as soon as it appears in `downlink/`. A partial file would cause ground reconstruction failure. The `tmp → rename` pattern ensures atomicity at the file system level (ASM-019).

### 4.2 Chunking

Files must not exceed `TBD_max_file_size_mb` MB (ASM-004). For takes that produce larger outputs, the IQ file is split into sequential chunks:

```
Chunk 0001: bytes [0         .. chunk_size - 1]
Chunk 0002: bytes [chunk_size .. 2*chunk_size - 1]
...
Chunk N:    bytes [(N-1)*chunk_size .. file_end]
```

Each chunk is an independent file with its own checksum. The manifest ties all chunks together under a single take ID.

### 4.3 Metadata Sidecar Format

Every data file in `downlink/` is accompanied by a JSON sidecar with the following mandatory fields:

```json
{
  "schema_version": "1.0",
  "take_id": "0042",
  "take_plan_version": "2026-03-08-001",
  "chunk_seq": 1,
  "chunk_total": 3,
  "utc_start": "2026-03-08T14:30:22.000000Z",
  "utc_stop": "2026-03-08T14:31:22.000000Z",
  "mode": "SAR_L1",
  "validity": "NOMINAL",
  "sample_bits": 16,
  "prf_hz": 5000,
  "samples_per_pulse": 2048,
  "center_freq_hz": 9600000000,
  "compression_algorithm": "RICE",
  "compression_ratio": 1.87,
  "encryption_algorithm": "AES-256-GCM",
  "encryption_key_id": "KEY-003",
  "aocs_position_ecef_m": [6371000.0, 0.0, 0.0],
  "aocs_attitude_quaternion": [1.0, 0.0, 0.0, 0.0],
  "spacecraft_time_quality": "GPS_LOCKED",
  "data_checksum_algorithm": "SHA-256",
  "data_checksum": "a3f4b2...",
  "software_version": "1.2.3",
  "processing_chain_version": "1.0.0"
}
```

**Validity field values:**
| Value | Meaning |
|---|---|
| `NOMINAL` | Take completed normally; data is expected to be science-quality |
| `PARTIAL` | Take was terminated early (graceful stop or fault); data up to stop time is valid |
| `DEGRADED` | Take completed but one or more anomalies occurred (e.g., buffer overflow) |
| `CALIBRATION` | Engineering/calibration take; may not be science-quality |

### 4.4 Downlink Manifest

Each pass produces a downlink manifest file that summarizes all files placed in `downlink/` since the last manifest. The manifest is the ground's primary tool for completeness verification.

```json
{
  "manifest_version": "1.0",
  "manifest_id": "PS_MAN_20260308T150000Z",
  "spacecraft_utc": "2026-03-08T15:00:00Z",
  "entries": [
    {
      "filename": "PS_TAKE_0042_20260308T143022Z_SAR_L1_0001.iq.raw.lz.enc",
      "sidecar": "PS_TAKE_0042_20260308T143022Z_SAR_L1_0001.iq.raw.lz.enc.json",
      "checksum_sha256": "a3f4b2...",
      "size_bytes": 52428800,
      "status": "COMPLETE"
    }
  ],
  "take_log": [
    {"take_id": "0042", "status": "COMPLETE", "chunks": 3},
    {"take_id": "0043", "status": "MISSED", "reason": "PRECOND_FAIL_POWER"},
    {"take_id": "0044", "status": "SCHEDULED"}
  ],
  "storage_used_bytes": 10737418240,
  "storage_total_bytes": 107374182400,
  "manifest_checksum_sha256": "b7c8d1..."
}
```

See [examples/downlink_manifest_example.json](../examples/downlink_manifest_example.json) for full example.

---

## 5. Stage 4 — Ground Delivery and Verification

### 5.1 Ground Reconstruction Steps

```
1. Receive files from Satrev / TOTEM SDR downlink
2. Parse manifest: identify expected files, chunk counts, checksums
3. Verify each file: SHA-256 against manifest entry
4. Reassemble chunks in sequence order → single IQ file per take
5. Decrypt (if encrypted): retrieve IV + tag from sidecar
6. Decompress (if compressed): verify decompressed checksum
7. Validate geometry metadata from sidecar
8. Ingest into science processing pipeline
9. Report completeness to ground operations
```

### 5.2 Missing File Handling

If a file listed in the manifest is not received by the ground:
1. Ground logs the gap.
2. During next contact, ground uplinks `CMD_RETRANSMIT_FILE(filename)`.
3. Payload OBC locates the file in `storage/` or re-moves from `downlink/` and re-queues.
4. (Feasibility of retransmission depends on `storage/` retention policy and storage quota.)

---

## 6. Storage Quota and Retention Policy

| Parameter | Token | Notes |
|---|---|---|
| Total on-board storage | `TBD_onboard_storage_gb` GB | (ASM-005) |
| Maximum storage fill before warning | `TBD_storage_warn_pct`% | Generates EV-0x0601 |
| Maximum storage fill before overwrite | `TBD_storage_full_threshold_pct`% | Oldest undownlinked take overwritten |
| Minimum retention for retransmit window | `TBD_retention_days` days | Takes in `storage/` are protected |

**Overwrite policy (ASM-012):** The oldest data take (by UTC start) that has been confirmed received by the ground (via ground CMD_CONFIRM_RECEIPT or implicit pass count) is overwritten first. Takes with `VALIDITY = PARTIAL` or `DEGRADED` are overwritten before NOMINAL takes of equal age.

---

*End of Data Pipeline Document*
