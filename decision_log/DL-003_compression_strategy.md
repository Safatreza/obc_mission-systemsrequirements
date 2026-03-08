# Decision Log DL-003: Hybrid Compression Strategy

> **Decision ID:** DL-003
> **Date:** 2026-03-08
> **Status:** APPROVED
> **Owner:** Data Systems Lead
> **Relates to:** [docs/07_security_compression.md](../docs/07_security_compression.md), DATA-REQ-030, DATA-REQ-031

---

## Decision

The Project-S compression strategy is:
1. **Default:** Lossless Rice coding (CCSDS 121.0-B) applied per-take when `compression.enabled = true`.
2. **Optional Lossy Hybrid:** Uniform bit truncation (LSBs zeroed) followed by Rice coding, available only when explicitly authorized by a science-team-approved Take Plan parameter (`lossy_bits_truncated > 0`).
3. **No compression** when `compression.enabled = false` (baseline for calibration and test takes).

Compression is applied inside the payload before files enter `downlink/`. SATRAP is assumed to not apply payload-level compression (ASM-020).

---

## Context

Four options were evaluated:

| Option | Algorithm | Ratio on IQ | Loss | CCSDS? |
|---|---|---|---|---|
| A | No compression | 1.0× | None | N/A |
| B | Lossless Rice (CCSDS 121.0-B) | 1.2–2.0× | None | Yes |
| C | CCSDS 122.0-B wavelet lossless | 1.5–3.0× | None | Yes |
| D | Hybrid: bit-truncation + Rice | 2.0–5.0× | Yes (noise floor elevation) | Partial |

Option A: adequate if downlink bandwidth is unlimited. Not adequate for high-rate radar missions (NISAR lesson).
Option B: good balance. CCSDS-aligned. Low computational overhead.
Option C: higher ratio but higher computational complexity; 122.0-B is primarily designed for imagery, not raw IQ.
Option D: best ratio but introduces lossy artifacts. Acceptable only under science team authorization.

---

## Decision Rationale

Option B is the **default** because it is lossless, CCSDS-aligned, and low-complexity. Option D is **optionally available** because downlink bandwidth may be limited and science teams sometimes accept noise floor elevation in exchange for coverage. Option D is gated by an explicit per-take authorization token to prevent accidental lossy processing.

---

## Consequences

1. Rice compression module must be implemented in the payload software.
2. A configuration parameter `lossy_bits_truncated` in Take Plan triggers bit truncation before Rice coding.
3. Lossy-processed files must be flagged `validity = DEGRADED` in the sidecar (DATA-REQ-031).
4. Science team must provide a formal authorization reference in the Take Plan for any lossy take.
5. A quality check (`abort_if_ratio_below`) allows the pipeline to fall back to raw if compression is ineffective.

---

## Open Items

1. Science team must define acceptable SNR loss per mission mode.
2. CCSDS 122.0-B feasibility for IQ data (vs. imagery) should be assessed in a separate trade study if higher ratios are needed.
3. Hardware acceleration availability on selected OBC should be assessed to confirm Rice coding is computationally feasible at full ingest rate.

---

*End of DL-003*
