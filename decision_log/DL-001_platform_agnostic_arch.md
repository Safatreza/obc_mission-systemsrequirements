# Decision Log DL-001: Platform-Agnostic Software Architecture

> **Decision ID:** DL-001
> **Date:** 2026-03-08
> **Status:** APPROVED
> **Owner:** Systems Architecture Lead
> **Relates to:** SYS-REQ-020 through SYS-REQ-022, [docs/04_system_architecture.md](../docs/04_system_architecture.md)

---

## Decision

The Payload OBC flight software shall be architected as a layered system with a strict Hardware Abstraction Layer (HAL) separating all hardware-specific code from application logic. No specific CPU, RTOS, or physical bus interface shall be assumed in the application or service layers.

---

## Context

As of the decision date, the final OBC hardware has not been selected. Satrev has not provided complete ICD information specifying the physical interface to the payload. The team must proceed with software development to produce visible deliverables while the hardware decision remains open.

Two approaches were considered:

**Option 1: Proceed with a specific OBC (e.g., OBC-X from vendor Y)**
- Pro: Can immediately target a development board.
- Con: If OBC-X is not the final selection (likely), significant rework. Creates false confidence in integration.

**Option 2: Platform-agnostic layered architecture with HAL**
- Pro: Application logic can be developed, tested, and reviewed independently of hardware. Porting to final OBC requires only HAL implementation (thin layer). All deliverables remain valid regardless of OBC choice.
- Con: HAL design requires discipline; interfaces must be defined clearly.

---

## Decision Rationale

Option 2 is selected. The cost of HAL discipline is low; the cost of rework from wrong OBC assumption is high. Furthermore, the FSM, TC/TM protocol, file protocol, and scheduler are all purely algorithmic — they have zero hardware dependencies and can be implemented and tested on a development PC immediately.

---

## Consequences

1. Application layer code must never contain `#include <hardware.h>` or equivalent direct hardware calls.
2. All HAL interfaces must be defined as abstract function signatures before any application code is written.
3. Unit tests for application logic must use mock/stub HAL implementations (no real hardware required).
4. The HAL interfaces defined in [docs/04_system_architecture.md](../docs/04_system_architecture.md) §3 (HAL_TIME, HAL_FS, HAL_DMA, HAL_WDT, HAL_NVM, HAL_GPIO, HAL_BUS) are the binding contract.

---

## Review Record

| Reviewer | Date | Verdict |
|---|---|---|
| Systems Lead | 2026-03-08 | Approved |
| Software Lead | 2026-03-08 | Approved |

---

*End of DL-001*
