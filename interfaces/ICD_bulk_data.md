# ICD: Bulk IQ Data Transfer Interface

> **Document ID:** PS-ICD-002
> **Status:** Mode A — Baseline; Mode B — Optional/Conditional
> **Relates to:** [IF_REQ.md](../requirements/IF_REQ.md) §IF-REQ-040 through IF-REQ-053
> **Heritage Basis:** DS-NISAR-001, DS-SWOT-001

---

## 1. Overview

Bulk IQ data transfer is the dominant data volume on the mission. Two modes are defined:

| Mode | Name | Mechanism | Status |
|---|---|---|---|
| A | File-Based Transfer | IQ data written as files to `downlink/` folder | **BASELINE — Use this** |
| B | Framed Streaming | IQ data streamed frame-by-frame over a dedicated bus interface | **OPTIONAL — Requires Satrev confirmation** |

**Architectural note:** Both modes share the same application-layer data pipeline (acquire → compress → encrypt). The difference is only in the final delivery step: Mode A writes to the folder; Mode B frames and streams. This is abstracted in HAL_BUS so the same code path serves both. (ASM-001, DL-002)

---

## 2. Mode A — File-Based Transfer (BASELINE)

### 2.1 Data Flow

```mermaid
flowchart LR
    ADC[ADC / IQ Source] --> INGEST[IQ Ingest\nDMA streaming]
    INGEST --> RAW[raw IQ file\n/tmp/]
    RAW --> PROC[Optional Processing\ncompress + encrypt]
    PROC --> CHUNK[Chunker\nmax TBD_max_file_size_mb MB]
    CHUNK --> SIDECARS[Sidecar Writer\nmetadata JSON per chunk]
    SIDECARS --> ATOMIC[Atomic Rename\ntmp/ → downlink/]
    ATOMIC --> MANIFEST[Manifest Writer\nupdate PS_MAN_*.json]
    MANIFEST --> Satrev[Satrev picks up\ndownlink/ → TOTEM → GS]
```

### 2.2 File Types Written to downlink/

| File Type | Extension | Description |
|---|---|---|
| Raw IQ (unprocessed) | `.iq.raw` | Uncompressed, unencrypted |
| Compressed IQ | `.iq.raw.lz` or `.iq.raw.rice` | After lossless compression |
| Compressed + Encrypted | `.iq.raw.lz.enc` | After compression then encryption |
| Metadata sidecar | `.json` | Accompanies every data file |
| Downlink manifest | `PS_MAN_*.json` | Per-pass cumulative manifest |
| HK packet | `PS_HK_*.json` | Housekeeping |
| Event | `PS_EV_*.json` | Asynchronous events |
| TC acknowledgement | `PS_ACK_*.json` | Per-TC response |

### 2.3 File Size Budget (Mode A)

| Take parameter | Example value | Files generated |
|---|---|---|
| Take duration | 60 s | — |
| IQ rate | `TBD_peak_iq_rate_mbps` Mbps | — |
| Raw file size | `TBD_peak_iq_rate_mbps` × 60 / 8 MB | Before compression |
| Compression ratio (Rice) | ~1.8× | — |
| Compressed size | Raw / 1.8 MB | — |
| Chunk size limit | `TBD_max_file_size_mb` MB | N chunks per take |

> Example (placeholder): if rate = 100 Mbps, duration = 60 s: raw size = 750 MB. With 1.8× compression = 417 MB. If max file size = 100 MB: 5 chunks.

### 2.4 Throughput Requirement (Mode A)

The write rate from storage to `downlink/` must be at least:
```
Required write rate = (data_per_orbit_MB) / (available_write_window_s) MB/s
```

This is `TBD_downlink_throughput_mbps` Mbps. Satrev must confirm that the file server supports this sustained write rate. [Satrev-Q-004]

### 2.5 Data Product Lifecycle in Mode A

```
1. Take complete → IQ in storage/takes/raw/
2. Post-take: compress → storage/takes/proc/
3. Post-take: encrypt → storage/takes/proc/
4. Chunking → storage/takes/chunks/ (multiple chunk files)
5. Manifest written
6. Atomic rename → downlink/ (all chunks + manifest)
7. Satrev transmits downlink/ → ground
8. Ground confirms → CMD_DATA_CONFIRM_RECEIPT
9. Take marked eligible for overwrite in storage
```

---

## 3. Mode B — Framed Streaming (OPTIONAL)

> **Prerequisite:** Satrev must confirm support. See [Satrev-Q-005, Satrev-Q-006].
> **Do not implement until confirmation received.**

### 3.1 Use Case for Mode B

Mode B is preferable when:
- Downlink bandwidth is limited and per-file overhead (manifest, sidecar, folder writes) is significant.
- Near-real-time data delivery is required (latency < one orbit).
- The Satrev bus supports a framed streaming channel with guaranteed throughput.

### 3.2 Frame Format (Proposed — Pending Satrev Confirmation)

Each Mode B frame is a fixed-header + variable-payload structure:

```
Offset  Size    Field
0       4B      Frame sync word: 0x1ACFFC1D (CCSDS-compatible)
4       2B      Version + frame type (0x0001 = IQ data)
6       4B      Take ID (uint32)
10      4B      Chunk sequence number (uint32)
14      4B      Payload length (bytes, uint32)
18      8B      UTC timestamp (64-bit µs since J2000)
26      2B      CRC-16 of header (bytes 0–25)
28      N B     IQ payload (N = payload_length bytes)
28+N    4B      CRC-32 of payload
```

**Frame size:** Fixed 32-byte header + variable payload. Payload size = `TBD_stream_frame_payload_bytes` bytes. (ASM-025)

### 3.3 Mode B Data Flow

```mermaid
flowchart LR
    ADC[ADC] --> INGEST[IQ Ingest\nDMA]
    INGEST --> FRAME[Frame Builder\nheader + payload + CRC]
    FRAME --> HAL_BUS[HAL_BUS\nstreaming interface]
    HAL_BUS --> Satrev_STREAM[Satrev Streaming\ninterface TBD]
    Satrev_STREAM --> TOTEM[TOTEM SDR\ndownlink RF]
    TOTEM --> GS[Ground]
```

### 3.4 Mode B vs Mode A Comparison

| Parameter | Mode A (File) | Mode B (Streaming) |
|---|---|---|
| Latency | One orbit (store-and-forward) | Near real-time (if in contact) |
| Overhead | File system overhead; manifest; chunk seams | Frame header per frame |
| Reliability | SHA-256 + retransmit capability | Frame CRC; no auto-retransmit |
| Complexity | Higher (file management) | Lower streaming path |
| Satrev dependency | Low (folder model confirmed) | High (streaming interface TBD) |
| Status | **BASELINE** | **OPTIONAL** |

### 3.5 Fallback from Mode B to Mode A

If the streaming interface fails during a take:
1. Payload OBC detects stream failure (timeout, error return from HAL_BUS).
2. Payload OBC generates `EV-0x0A02` with detail `STREAM_FAIL`.
3. Payload OBC continues writing IQ data to on-board storage (same as Mode A).
4. Post-take: data product placed in `downlink/` via Mode A protocol.
5. An event in the manifest flags the take as `STREAMING_FALLBACK`.

---

## 4. Data Volume Estimates (Placeholder)

> All values use placeholder rate until `TBD_peak_iq_rate_mbps` is confirmed.

| Parameter | Value | Notes |
|---|---|---|
| IQ rate (raw) | `TBD_peak_iq_rate_mbps` Mbps | — |
| Compression ratio | 1.5–2.0× | Rice lossless on IQ |
| Effective downlink rate | `TBD_downlink_throughput_mbps` Mbps | Post-compression |
| Takes per day | `TBD_max_takes_per_day` | — |
| Data per take (raw) | `TBD_peak_iq_rate_mbps` × `TBD_max_data_take_s` / 8 MB | — |
| Data per day (raw) | (above) × takes_per_day MB | — |
| Downlink capacity per day | `TBD_downlink_throughput_mbps` × contacts × pass_duration / 8 MB | — |
| Balance (uplink - downlink) | Must be ≤ 0 for sustainable ops | Design constraint |

---

## 5. Open Items

| Item | Question | Priority |
|---|---|---|
| Satrev-Q-003 | Maximum file size in downlink/ | HIGH |
| Satrev-Q-004 | File server write throughput | HIGH |
| Satrev-Q-005 | Streaming interface availability | MEDIUM |
| Satrev-Q-006 | Streaming interface spec | MEDIUM (after Q-005) |
| Satrev-Q-011 | Total downlink capacity per day | HIGH |

---

*End of Bulk Data ICD*
