# Security and Compression Strategy

> **Document ID:** PS-DOC-007
> **Status:** Conditional Baseline — depends on Satrev confirmation
> **Heritage Basis:** DS-NISAR-002 (data integrity); informed by CCSDS standards
> **Relates to:** [DATA_REQ.md](../requirements/DATA_REQ.md), [IF_REQ.md](../requirements/IF_REQ.md)

> **Critical Assumption:** ASM-020 — Satrev's on-board and ground-link infrastructure does not natively implement CCSDS compression or CCSDS security (SDLS) for payload data. All compression and encryption capability is therefore implemented within the Payload OBC payload software, applied before files enter the `downlink/` folder. **This assumption must be confirmed with Satrev. [Satrev-QUESTION-012, -013]**

---

## 1. Design Philosophy

1. **Optional, not mandatory.** Compression and encryption are optional pipeline stages controlled per-take by the Take Plan. The baseline (uncompressed, unencrypted) must always work.
2. **Pluggable modules.** Both compression and encryption are implemented as software modules with defined interfaces (see [docs/06_data_pipeline.md](06_data_pipeline.md) §3.1, 3.2). Swapping algorithm is a configuration change, not an architectural change.
3. **CCSDS-guided, not CCSDS-mandated.** We adopt CCSDS algorithm recommendations as the reference, but actual standards compliance depends on Satrev's ground-link infrastructure. Our implementation targets compatibility, not certification.
4. **Data integrity is always maintained.** Regardless of compression or encryption state, every file has a checksum computed on its final (compressed+encrypted) form and recorded in the manifest.

---

## 2. Compression

### 2.1 Compression Algorithm Selection

IQ data from radar systems has specific statistical characteristics:

- **Real (non-modulated) noise floor:** IQ samples near noise floor are approximately Gaussian. Lossless compression of Gaussian noise achieves poor ratios with general-purpose compressors.
- **Signal + noise:** Strong radar returns have significant correlation and can be compressed. Range-correlation structure can be exploited.
- **Dynamic range:** With 16-bit samples, the distribution can be bimodal (noise floor + strong returns).

Given these characteristics, the following options are evaluated:

| Algorithm | Type | Typical Ratio on IQ | CCSDS Standard? | Notes |
|---|---|---|---|---|
| Rice / Golomb coding | Lossless | 1.2–2.0× (signal-dependent) | CCSDS 121.0-B | Low complexity; hardware-friendly; recommended for uniform distributions |
| CCSDS 122.0-B (wavelet) | Lossless + lossy | Up to 3–4× lossless | CCSDS 122.0-B | Originally for imaging; applicable with modification |
| FAPEC | Lossless | 1.5–3.0× | Not CCSDS | Used on ESA missions; high ratio on scientific data |
| LZ4 / Zstandard | Lossless | 1.0–1.5× on IQ noise | Not CCSDS | General-purpose; fast; poor on noise-floor data |
| Hybrid: quantize then Rice | Lossy+Lossless | 2–5× | CCSDS 122.0-B (lossy mode) | Quality loss; requires science team approval |

**Recommended Baseline (ASM-021):**
- **Lossless: CCSDS Rice coding (CCSDS 121.0-B).** Good ratio on radar IQ, low computational overhead, CCSDS-aligned.
- **Optional Lossy Hybrid:** Apply uniform re-quantization (reduce effective bits) before Rice coding to achieve 2–4× improvement in ratio at the cost of noise floor elevation. This must be authorized per-take via the Take Plan `lossy_bits_truncated` field.

> **Key Decision (DL-003):** The team adopts a hybrid compression strategy: lossless Rice coding as default; optional lossy-lossless hybrid only when explicitly authorized by a science-team-approved Take Plan parameter. Lossy mode data files must be flagged `VALIDITY = DEGRADED` unless a separate `VALIDITY_LOSSY` flag is defined.

**Open Questions for Science Team:**
- What SNR loss is acceptable for mission objectives?
- Is lossless-only acceptable even if it limits downlink volume?
- Should a compression quality flag be added to the sidecar?

### 2.2 Compression Parameters (Per-Take)

The Take Plan `compression` block:

```json
"compression": {
  "enabled": true,
  "algorithm": "RICE",
  "rice_k": "AUTO",
  "lossy_bits_truncated": 0,
  "abort_if_ratio_below": 1.02
}
```

| Field | Meaning |
|---|---|
| `enabled` | Master enable |
| `algorithm` | `RICE`, `LZ4`, `ZSTD`, `NONE` |
| `rice_k` | Rice parameter k; `AUTO` = estimated from first block |
| `lossy_bits_truncated` | Number of LSBs to zero before compression; 0 = lossless |
| `abort_if_ratio_below` | If achieved ratio < this value, abort compression and use raw |

---

## 3. Encryption

### 3.1 Encryption Architecture

**Algorithm:** AES-256-GCM (NIST FIPS 197; aligned with CCSDS 355.0-B SDLS spirit).

**Why AES-256-GCM:**
- GCM mode provides both confidentiality and integrity (authenticated encryption).
- No separate MAC required.
- Hardware acceleration available on most embedded platforms.
- Widely supported for ground-segment decryption.

**Key management:**
```
Key store → NVM (dedicated encrypted region, or hardware secure element if available)
Key IDs   → referenced in Take Plan (never actual key bytes in uplink files)
Key update → via CMD_UPDATE_KEY command (authenticated); key file delivered via storage/ folder
```

| Key type | Usage | Rotation |
|---|---|---|
| `DATA_ENC_KEY` | Encrypts IQ data files | Per-mission or per ground command |
| `TC_AUTH_KEY` | HMAC authentication of telecommands | Per-mission or per ground command |

**Encryption parameters per-take:**

```json
"encryption": {
  "enabled": true,
  "algorithm": "AES-256-GCM",
  "key_id": "KEY-003",
  "iv_source": "RANDOM_HARDWARE"
}
```

IV is generated by a hardware random number generator (if available) or a deterministic PRNG seeded from hardware entropy (ASM-022). IV and GCM tag are stored in the metadata sidecar, never in the data file.

### 3.2 TC Authentication

All telecommand files must be authenticated before acceptance. The baseline scheme:

```
HMAC-SHA256(TC_AUTH_KEY, tc_file_contents) → authentication_tag
```

The authentication tag is appended to the TC file as a fixed-length trailer. The Payload OBC verifies the tag before processing any command. Failed authentication generates `EV-0x0102 (TC_AUTH_FAIL)` and the TC is rejected.

> **Satrev Question [Satrev-QUESTION-014]:** Does Satrev apply any authentication to TC files deposited in the `uplink/` folder, or is the payload solely responsible for TC authentication?

### 3.3 CCSDS SDLS Considerations

CCSDS 355.0-B Space Data Link Security (SDLS) defines link-layer security for TC and TM frames. If Satrev implements SDLS on the TC/TM channel, it would provide:
- Authenticated TC delivery.
- Encrypted TM downlink.

**Current assumption (ASM-020):** Satrev does not implement SDLS. Our payload applies application-level authentication and encryption above the Satrev file interface. If Satrev later confirms SDLS support, our application-level mechanisms are complementary and can be simplified.

---

## 4. Data Integrity (Always On)

Regardless of compression or encryption state, every data file in `downlink/` must have:

| Integrity Mechanism | Applied | When |
|---|---|---|
| SHA-256 file checksum | Always | Computed on final (post-compress, post-encrypt) file |
| CRC-32 per chunk | Always | Embedded in chunk header (first 4 bytes) |
| GCM authentication tag | When encrypted | Stored in sidecar |
| Manifest checksum | Always | SHA-256 of manifest contents |

---

## 5. Open Items and Satrev Dependencies

| Item | Impact if Satrev doesn't support | Action |
|---|---|---|
| Satrev CCSDS 122.0-B hardware compression | Payload must compress in software (more CPU) | Ask [Satrev-QUESTION-012] |
| Satrev SDLS on downlink | Payload must apply application-level encryption | Ask [Satrev-QUESTION-013] |
| Ground segment decryption capability | Data products unreadable unless decryption tooling exists | Confirm with ground ops team |
| Randomness source on Payload OBC (for IV) | IV generation falls back to software PRNG | Confirm with OBC hardware team |

---

*End of Security and Compression Document*
