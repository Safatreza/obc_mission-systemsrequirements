# Test Cases: TC/TM Protocol Unit Tests

> **Document ID:** PS-TC-001
> **Test Level:** L1 (Unit Tests)
> **Status:** Defined — pending software implementation
> **Relates to:** [tests/test_strategy.md](../test_strategy.md), VER-020 through VER-026

---

## Test Environment

- Host: Development workstation (any OS)
- Under test: TC parser module + HMAC authenticator module
- Stubs required: HAL_FS (returns pre-loaded test TC file from local disk)
- Test framework: Pytest / CUnit / GoogleTest (TBD per language choice)

---

## VER-020: Valid TC Accepted

| Field | Value |
|---|---|
| ID | VER-020 |
| Requirement | IF-REQ-009; docs/08_telemetry_events.md §2.4 |
| Description | A correctly formatted TC with valid HMAC is accepted and dispatched |

**Preconditions:**
- TC_AUTH_KEY-001 loaded in key store with known test value.
- Payload OBC sequence counter initialized to 0.

**Inputs:**
```json
{
  "tc_version": "1.0",
  "tc_id": "TC-TEST-001",
  "sequence_counter": 1,
  "spacecraft_target_id": "PS-01",
  "commands": [{"command_id": 1, "command_name": "CMD_FSM_SAFE", "execute_mode": "IMMEDIATE", "execute_utc": null, "parameters": {}}],
  "auth_algorithm": "HMAC-SHA256",
  "auth_key_id": "TC_AUTH_KEY-001",
  "auth_tag": "<correct_hmac_precomputed>"
}
```

**Expected Outputs:**
- Return code: `TC_ACCEPTED`
- Command `CMD_FSM_SAFE` dispatched to FSM.
- ACK file written: `result = ACCEPTED`.
- Sequence counter updated to 1 in NVM.
- No EV-0x010x events generated.

**Pass/Fail Criteria:** All expected outputs present.

---

## VER-021: Invalid JSON Rejected

| Field | Value |
|---|---|
| ID | VER-021 |
| Requirement | IF-REQ-009; docs/08_telemetry_events.md §2.4 |
| Description | A TC file containing invalid JSON syntax is rejected |

**Input:** A file with `{invalid json content` (syntax error).

**Expected Outputs:**
- Return code: `TC_REJECTED_INVALID_FORMAT`
- Event EV-0x0101 generated with detail `JSON_PARSE_ERROR`.
- No ACK file written (or ACK with `result = REJECTED`).
- Sequence counter NOT updated.
- FSM state unchanged.

---

## VER-022: Wrong Target ID Rejected

**Input:** Valid TC with `"spacecraft_target_id": "PS-99"` (not PS-01).

**Expected Outputs:**
- Return code: `TC_REJECTED_WRONG_TARGET`
- Event EV-0x0101 with detail `WRONG_TARGET_ID`.
- No command dispatched; sequence counter NOT updated.

---

## VER-023: Replay Attack Rejected

**Preconditions:** Sequence counter in NVM = 5.

**Input:** Valid TC with `"sequence_counter": 5` (equal to or less than current counter).

**Expected Outputs:**
- Return code: `TC_REJECTED_REPLAY`
- Event EV-0x0102 with detail `REPLAY_ATTACK`.
- No command dispatched; NVM counter unchanged (still 5).

---

## VER-024: HMAC Authentication Failure Rejected

**Input:** Valid TC JSON with correct format but auth_tag is wrong (`"auth_tag": "DEADBEEF..."`).

**Expected Outputs:**
- Return code: `TC_REJECTED_AUTH_FAIL`
- Event EV-0x0102 with detail `HMAC_MISMATCH`.
- No command dispatched.
- Sequence counter NOT updated (reject before accepting counter).

---

## VER-025: Unknown Command Rejected

**Input:** Valid TC with `"command_name": "CMD_DOES_NOT_EXIST"` (unknown command).

**Expected Outputs:**
- Return code: `TC_REJECTED_UNKNOWN_CMD`
- Event EV-0x0101 with detail `UNKNOWN_COMMAND`.
- No command dispatched.
- Sequence counter updated (TC was authenticated; only command unknown).
- ACK written with `result = REJECTED`.

---

## VER-026: Timed Command Scheduled Correctly

**Input:** Valid TC with `"execute_mode": "TIMED"`, `"execute_utc": "{T_future}"` (5 seconds in future).

**Expected Outputs:**
- Return code: `TC_ACCEPTED`
- Command placed in scheduler queue; NOT immediately executed.
- ACK written with `result = ACCEPTED`, `status = SCHEDULED`.
- At T_future: command executes; event EV-0x0020 (or equivalent) generated.
- Before T_future: command does NOT execute even if polled.

---

## VER-027: Multi-Command TC — Partial Failure

**Input:** Valid TC with 2 commands: `CMD_FSM_RECOVER` (valid in SAFE), `CMD_TAKE_LOAD_PLAN` (invalid in SAFE — will be rejected after RECOVER is processed and moves FSM to STANDBY).

**Expected Outputs:**
- Command 1 (RECOVER): ACCEPTED; FSM → STANDBY.
- Command 2 (LOAD_PLAN): Requires a plan_file parameter; if omitted, REJECTED with `MISSING_PARAM`.
- ACK lists both results individually.
- No global TC rejection for one bad command; processing continues.

---

## VER-028: Unsupported TC Version

**Input:** Valid TC with `"tc_version": "99.0"`.

**Expected Outputs:**
- Return code: `TC_REJECTED_UNSUPPORTED_VERSION`
- Event EV-0x0101 with detail `UNSUPPORTED_TC_VERSION`.
- No commands dispatched.

---

## Test Coverage Map

| Requirement | Test(s) |
|---|---|
| IF-REQ-009 (target ID check) | VER-022 |
| TC format validation | VER-021, VER-028 |
| Auth verification | VER-023, VER-024 |
| Replay prevention | VER-023 |
| Valid TC accepted | VER-020 |
| Timed execution | VER-026 |
| Multi-command TC | VER-027 |

---

*End of TC Protocol Unit Tests*
