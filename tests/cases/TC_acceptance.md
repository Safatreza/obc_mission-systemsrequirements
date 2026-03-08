# Test Cases: Acceptance Tests

> **Document ID:** PS-TC-003
> **Test Level:** L4 (Acceptance — Full System)
> **Status:** Defined — BLOCKED on Satrev hardware or confirmed simulator
> **Relates to:** [tests/test_strategy.md](../test_strategy.md), VER-300 through VER-304

---

## Prerequisite Conditions

All acceptance tests require:
- [ ] Satrev bus hardware or confirmed simulator is available.
- [ ] Physical payload hardware (Payload OBC + Radar FE in loopback mode) is available.
- [ ] Satrev ICD is finalized (all Satrev questions answered).
- [ ] Software: Level 1 and Level 2 tests have passed.
- [ ] RF clearance obtained for any over-the-air tests (VER-303).
- [ ] Test procedures reviewed and approved by systems lead.

**Current Status: BLOCKED.** Satrev simulator has not been delivered. These test cases are defined now so that testing can begin immediately upon Satrev delivery.

---

## VER-300: End-to-End TC Uplink to Payload Response

**Purpose:** Verify TC uplink through real Satrev infrastructure.

**Procedure:**
1. Ground deposits TC (`CMD_FSM_SAFE`) into Satrev ground uplink system.
2. Wait for Satrev to deliver TC to `uplink/` folder on bus.
3. Payload OBC polls `uplink/`, detects TC, executes.
4. ACK written to `downlink/`.
5. Satrev transmits `downlink/` contents.
6. Ground receives ACK.

**Verification:**
- [ ] ACK received at ground within `TBD_tc_e2e_latency_s` seconds of TC deposit.
- [ ] ACK contains correct TC ID and `result = ACCEPTED`.
- [ ] FSM state change reflected in next HK.
- [ ] No data corruption in TC file during transit.

---

## VER-301: End-to-End Data Product Downlink

**Purpose:** Verify data product from `downlink/` folder through TOTEM SDR to ground.

**Procedure:**
1. Execute a 10-second calibration take (no RF emission; loopback path).
2. Verify IQ file + sidecar + manifest appear in `downlink/`.
3. Wait for Satrev/TOTEM to transmit.
4. Receive files at ground.
5. Verify checksums.
6. Decompress and inspect file contents.

**Verification:**
- [ ] All files received at ground with no bytes missing.
- [ ] SHA-256 checksums match manifest.
- [ ] Sidecar metadata complete and consistent with take parameters.
- [ ] Decompressed IQ data matches known test vector (loopback).
- [ ] Ground receipt completeness = 100%.

---

## VER-302: Bus Safe Mode Signal Response Timing

**Purpose:** Verify FDIR-REQ-030 — safe mode response within `TBD_safe_detect_ms` ms.

**Procedure:**
1. Payload OBC in ACTIVE state (executing a calibration take).
2. Satrev asserts safe mode signal (hardware).
3. Measure elapsed time from signal assertion to TX-inhibit hardware reassertion.

**Verification:**
- [ ] TX-inhibit asserted within `TBD_safe_detect_ms` ms (measured with oscilloscope or logic analyzer).
- [ ] EV-0x0301 generated and written to `downlink/` after safe mode assertion.
- [ ] Partial take file recoverable from storage.

---

## VER-303: 10-Take Plan Completeness Test

**Purpose:** Verify mission-level completeness target (SYS-REQ-004).

**Procedure:**
1. Upload a 10-take plan (1-minute takes, 10 minutes apart, calibration mode).
2. Allow all 10 takes to execute autonomously.
3. Verify all 10 products received at ground.

**Verification:**
- [ ] Take log shows 10 × COMPLETE (no MISSED, no FAILED).
- [ ] 10 sets of IQ files received at ground with correct chunk counts.
- [ ] All checksums verified.
- [ ] Data completeness = 100% for this test run.
- [ ] Total downlink volume matches calculated expectation ± 1%.

---

## VER-304: Software Update via Folder Interface

**Purpose:** Verify in-orbit software update capability (CMD_SW_LOAD, CMD_SW_VERIFY, CMD_SW_ACTIVATE).

**Procedure:**
1. Ground deposits software image file in `uplink/`; ground deposits `CMD_SW_LOAD` TC.
2. Payload OBC moves image to `storage/`.
3. Ground deposits `CMD_SW_VERIFY` TC.
4. Payload OBC verifies image checksum; writes ACK with `VERIFIED`.
5. Ground deposits `CMD_SW_ACTIVATE` TC (dual-auth: ARM then EXECUTE).
6. Payload OBC reboots with new software image.
7. New software boots to SAFE state; writes boot event.

**Verification:**
- [ ] Image successfully transferred without corruption.
- [ ] Verification passes.
- [ ] Reboot completes; new software version reported in HK.
- [ ] FSM state = SAFE after reboot.
- [ ] Rollback test: if new software is not better, downgrade command accepted.

---

## Acceptance Test Summary Table

| VER-# | Test Name | Satrev Required | RF Required | Effort (days) | Status |
|---|---|---|---|---|---|
| VER-300 | TC E2E via Satrev | Yes | No | 1 | BLOCKED |
| VER-301 | Data product downlink E2E | Yes | No (loopback) | 1 | BLOCKED |
| VER-302 | Safe mode response timing | Yes | No | 0.5 | BLOCKED |
| VER-303 | 10-take completeness | Yes | No (loopback) | 2 | BLOCKED |
| VER-304 | Software update via folder | Yes | No | 1 | BLOCKED |

**All blocked on:** Satrev simulator or hardware delivery. See [Satrev-QUESTION-016].

---

*End of Acceptance Test Cases*
