# Next 5 Deliverables — Regaining Momentum

> **Document ID:** PS-DOC-009
> **Status:** Active — Team Action Plan
> **Audience:** Internal Team, Leo (Management Visibility)
> **Updated:** 2026-03-08

---

## Why This Document Exists

Progress on the software architecture has been blocked by missing Satrev information and the absence of a bus simulator. However, **meaningful engineering work can and must proceed in parallel**. This document defines five concrete, deliverable outputs that:
1. Are not blocked by Satrev.
2. Produce reviewable artifacts (committed to this repository).
3. Move us closer to a state where, once Satrev provides information, integration can proceed quickly.

Each deliverable has a defined output, owner, and acceptance criteria.

---

## Deliverable 1 — Payload FSM Prototype (Software)

**Output:** A runnable FSM implementation in a platform-agnostic language (C or Python), with all states and transitions from [docs/05_fsm.md](05_fsm.md) implemented. Compiled and testable on a development workstation.

**Not Required:** RTOS integration, hardware, or Satrev connection.

**Acceptance Criteria:**
- All 7 states implemented.
- All transitions from the FSM table produce the correct next state.
- TX-inhibit is a function call (stubbed hardware GPIO) asserted in SAFE, and only cleared in ACTIVE via explicit auth.
- Unit tests pass: at minimum 1 test per state transition row in the FSM table.
- Code committed to repository; test output attached to PR.

**Estimated Effort:** 3–5 days.
**Blocked by:** Nothing.
**Owner:** TBD.

---

## Deliverable 2 — TC/TM Protocol Layer Implementation

**Output:** Software implementation of:
1. TC file parser (JSON → command struct) with authentication verification (HMAC-SHA256 using a test key).
2. HK packet generator (system state → JSON file).
3. Event emitter (event code + parameters → JSON file).

**Acceptance Criteria:**
- TC parser rejects malformed JSON, wrong schema version, wrong target ID, and failed auth tag.
- HK generator produces valid JSON matching schema in [docs/08_telemetry_events.md](08_telemetry_events.md).
- Event emitter produces valid JSON for every event code in the event table.
- Unit tests cover all rejection paths.
- Code committed; test report committed.

**Estimated Effort:** 3–4 days.
**Blocked by:** Nothing.
**Owner:** TBD.

---

## Deliverable 3 — Folder Protocol Simulator and Integration Test Harness

**Output:** A desktop test harness that simulates the Satrev folder model:
- Creates and manages `uplink/`, `downlink/`, `storage/` directories on the development machine.
- Deposits TC files into `uplink/` on a schedule (mimicking ground uplink).
- Polls `downlink/` and logs received files and their checksums.
- Injects synthetic events: storage full, power warning, time sync loss.

This harness enables the FSM (Deliverable 1) and TC/TM layer (Deliverable 2) to be tested end-to-end **without any Satrev hardware**.

**Acceptance Criteria:**
- Full nominal pass test: TC with Take Plan deposited → FSM advances to ACTIVE → synthetic IQ data generated → product + manifest appear in downlink/ → checksums verified.
- Fault injection test: storage full during ACTIVE → graceful abort to SAFE → event EV-0x0602 written.
- Test report committed to `tests/cases/`.

**Estimated Effort:** 3–5 days.
**Blocked by:** Deliverable 1 and 2 (can proceed in parallel).
**Owner:** TBD.

---

## Deliverable 4 — Satrev Question List Submission

**Output:** The 25 prioritized questions from [interfaces/ICD_overview.md](../interfaces/ICD_overview.md) §6 formatted into a formal document (PDF + email) sent to Satrev, with a 10-business-day response deadline.

**Acceptance Criteria:**
- Document reviewed and approved internally.
- Sent to Satrev contact with read receipt.
- Response deadline tracked in project issue tracker.
- Satrev responses documented in this repository as they arrive (updates to `decision_log/` and `interfaces/`).

**Estimated Effort:** 1 day (document already in this repo; needs formatting and sign-off).
**Blocked by:** Internal review and sign-off only.
**Owner:** Systems Lead (Sandeep).

---

## Deliverable 5 — Take Plan + Manifest Schema Validation Tool

**Output:** A command-line tool that:
1. Validates a Take Plan JSON file against the schema in [examples/take_plan_example.json](../examples/take_plan_example.json).
2. Validates a downlink manifest JSON file against the schema in [examples/downlink_manifest_example.json](../examples/downlink_manifest_example.json).
3. Reports all missing mandatory fields, type mismatches, and constraint violations.
4. Optionally generates a test Take Plan and manifest to confirm the tool's own outputs are valid.

**Acceptance Criteria:**
- Tool correctly validates the example files as PASS.
- Tool correctly rejects intentionally malformed files (at least 5 corruption test cases).
- Tool is runnable with `python validate.py --take-plan <file>` or equivalent.
- Committed to `tools/` folder (new folder, created as needed).

**Estimated Effort:** 2 days.
**Blocked by:** Nothing; schema is defined in this repo.
**Owner:** TBD.

---

## Summary Timeline

```
Week 1:  D4 (Satrev questions — send NOW)
         D1 (FSM prototype — start NOW)
         D2 (TC/TM layer — start NOW, parallel with D1)

Week 2:  D1 complete + reviewed
         D2 complete + reviewed
         D5 (schema validator — start)

Week 3:  D3 (folder simulator — integrate D1 + D2)
         D5 complete
         Integration tests from D3 running

End of Week 3: Team has a runnable, testable payload software core;
               Satrev question response deadline approaching.
               No blockers except Satrev answers.
```

---

## Progress Tracking

Update this table as deliverables are completed:

| Deliverable | Status | Commit/PR | Notes |
|---|---|---|---|
| D1 — FSM Prototype | Not started | — | — |
| D2 — TC/TM Layer | Not started | — | — |
| D3 — Folder Simulator | Not started | — | — |
| D4 — Satrev Questions | Not started | — | Needs sign-off |
| D5 — Schema Validator | Not started | — | — |

---

*End of Next Deliverables Document*
