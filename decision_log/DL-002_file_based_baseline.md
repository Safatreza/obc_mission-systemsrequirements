# Decision Log DL-002: File-Based Transfer as Baseline Architecture

> **Decision ID:** DL-002
> **Date:** 2026-03-08
> **Status:** APPROVED
> **Owner:** Systems Architecture Lead
> **Relates to:** IF-REQ-040 through IF-REQ-053, [interfaces/ICD_bulk_data.md](../interfaces/ICD_bulk_data.md)

---

## Decision

The baseline bulk IQ data transfer mechanism is file-based using the Satrev three-folder model (Mode A). An optional framed streaming mode (Mode B) is documented and architecturally supported but shall not be implemented until Satrev confirms streaming capability.

---

## Context

Two data transfer mechanisms have been considered for moving bulk IQ data from the Payload OBC to the ground:

**Mode A — File-based (Satrev folder model):**
- Satrev has verbally confirmed the three-folder model exists.
- Implementation is fully within payload software control.
- Latency: one orbit (store-and-forward).
- No new dependencies on Satrev interface details.

**Mode B — Framed streaming:**
- Potentially lower latency.
- Requires Satrev to provide a streaming bulk data interface.
- Interface type, throughput, and frame format are unknown.
- Cannot be implemented without Satrev specification.

---

## Decision Rationale

Mode A is baselined because it is the only mechanism confirmed (even verbally) to exist. Mode B cannot be designed without Satrev responses to [Satrev-Q-005] and [Satrev-Q-006]. Baselined on Mode A avoids blocking the architecture on Satrev's slow response cadence.

The architecture is explicitly designed (HAL_BUS) so that adding Mode B support requires only a HAL implementation change — the application pipeline is identical for both modes.

---

## Consequences

1. Mode A (file-based) is fully designed, with chunking, manifest, and atomic write protocol. See [interfaces/ICD_bulk_data.md](../interfaces/ICD_bulk_data.md) §2.
2. Mode B design is documented as optional. See [interfaces/ICD_bulk_data.md](../interfaces/ICD_bulk_data.md) §3.
3. When Satrev answers [Satrev-Q-005/006], Mode B shall be assessed and, if feasible, added as a configurable alternative. No architectural change is required.
4. All IF-REQ-040 through IF-REQ-042 are written for Mode A. IF-REQ-050 through IF-REQ-053 are conditional on Satrev confirmation.

---

## Risk

If Satrev's folder model has insufficient throughput (e.g., write rate too slow to transfer one orbit of data before the next acquisition), Mode A may fail the data volume requirement. This is RISK-004. Mitigation: get Satrev to answer [Satrev-Q-004] promptly.

---

*End of DL-002*
