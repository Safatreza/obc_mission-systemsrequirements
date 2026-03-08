# Test Strategy

> **Document ID:** PS-TEST-000
> **Status:** Baseline — Pre-PDR
> **Heritage Basis:** DS-CLOUDSAT-003 (long-life software; regression testing); DS-SMAP-001 (mode transition testing)
> **Relates to:** All requirements documents

---

## 1. Test Philosophy

> **"Test what you can, simulate what you can't, and document every assumption."**

The test strategy for Project-S is designed to maximize verification coverage despite:
- No access to Satrev OBC simulator.
- No final OBC hardware selected.
- Small team and limited test infrastructure.

The strategy is layered: each layer builds on the one below, and each layer can be executed independently as tooling becomes available.

---

## 2. Test Levels

```mermaid
graph BT
    L1[Level 1: Unit Tests\nAlgorithm correctness\nno hardware required] --> L2
    L2[Level 2: Integration Tests\nFolder simulator\nno Satrev hardware] --> L3
    L3[Level 3: HIL Tests\nTarget OBC hardware\nSatrev sim or stub] --> L4
    L4[Level 4: Acceptance Tests\nFull system\nwith Satrev hardware or simulator]
```

| Level | Name | Environment | Satrev Required | Status |
|---|---|---|---|---|
| L1 | Unit Tests | Development workstation | No | Executable now |
| L2 | Integration Tests | Folder simulator (Deliverable 3) | No | Executable after D3 |
| L3 | HIL Tests | Target OBC + internal stubs | Satrev sim preferred | Pending OBC selection |
| L4 | Acceptance Tests | Full payload hardware | Yes — Satrev required | Pending Satrev |

---

## 3. Unit Test Scope (Level 1)

Unit tests verify individual software modules in isolation. All external dependencies are stubbed or mocked.

### 3.1 FSM Tests

| VER-### | Description | Input | Expected Output |
|---|---|---|---|
| VER-001 | Boot → SAFE | Power-on | FSM state = SAFE; TX-inhibit asserted |
| VER-002 | SAFE → STANDBY (valid) | CMD_RECOVER (auth OK, no faults) | FSM state = STANDBY |
| VER-003 | SAFE → STANDBY (no auth) | CMD_RECOVER (auth fail) | FSM state = SAFE; EV-0x0102 generated |
| VER-004 | SAFE → STANDBY (active faults) | CMD_RECOVER (fault active) | FSM state = SAFE; EV-0x0110 generated |
| VER-005 | STANDBY → READY (valid plan) | CMD_LOAD_PLAN (valid JSON) | FSM state = READY; scheduler armed |
| VER-006 | STANDBY → READY (invalid plan) | CMD_LOAD_PLAN (invalid schema) | FSM state = STANDBY; EV-0x0103 generated |
| VER-007 | READY → WARMUP (preconditions pass) | Scheduler trigger; all preconditions green | FSM state = WARMUP; warmup timer started |
| VER-008 | READY → STANDBY (precondition fail: no time sync) | Scheduler trigger; time_quality = INVALID | FSM state = STANDBY; EV-0x0031 |
| VER-009 | WARMUP → ACTIVE (PA health pass) | Warmup timer expiry; PA current in range | FSM state = ACTIVE; TX-inhibit cleared |
| VER-010 | WARMUP → SAFE (PA fault) | PA current out of range | FSM state = SAFE; EV-0x0041 |
| VER-011 | ACTIVE → POST-TAKE (normal completion) | Take duration elapsed | FSM state = POST-TAKE; file closed |
| VER-012 | ACTIVE → SAFE (thermal critical) | PA temp > TBD_thermal_crit_c | FSM state = SAFE; TX-inhibit asserted; EV-0x0902 |
| VER-013 | ACTIVE → POST-TAKE (CMD_STOP_TAKE) | CMD_STOP_TAKE received | FSM state = POST-TAKE; graceful stop |
| VER-014 | POST-TAKE → STANDBY (complete) | Post-take processing complete | FSM state = STANDBY |
| VER-015 | Any state → SAFE (CMD_SAFE) | CMD_SAFE from any state | FSM state = SAFE; TX-inhibit asserted |
| VER-016 | WDT reboot → SAFE (not previous state) | Simulate WDT reboot | FSM state = SAFE; EV-0x0702; counter incremented |

### 3.2 TC Protocol Tests

| VER-### | Description | Input | Expected Output |
|---|---|---|---|
| VER-020 | Valid TC accepted | Valid JSON + valid HMAC | Command dispatched; ACK written |
| VER-021 | Invalid JSON rejected | Malformed JSON | EV-0x0101; no command dispatched |
| VER-022 | Wrong target ID rejected | tc.spacecraft_target_id ≠ own ID | EV-0x0101; no command dispatched |
| VER-023 | Replay attack rejected | sequence_counter ≤ last accepted | EV-0x0102; no command dispatched |
| VER-024 | Auth failure rejected | HMAC tag incorrect | EV-0x0102; no command dispatched |
| VER-025 | Unknown command rejected | command_name = "CMD_UNKNOWN" | EV-0x0101; no command dispatched |
| VER-026 | Timed command scheduled | execute_mode = TIMED, future UTC | Command placed in scheduler; not immediately executed |

### 3.3 File Protocol Tests

| VER-### | Description | Expected |
|---|---|---|
| VER-030 | Atomic write (normal) | File appears in downlink/ only after rename; tmp/ cleaned up |
| VER-031 | Atomic write (simulated power cut during write) | tmp/ file visible but not in downlink/; no corrupt file in downlink/ |
| VER-032 | Checksum computation | SHA-256 of known test vector matches expected value |
| VER-033 | Chunking: file exceeds max size | File split into N+1 chunks; each chunk ≤ max_file_size_mb |
| VER-034 | Manifest: all chunk entries present | Manifest lists all N chunks with correct checksums |
| VER-035 | Naming convention: all file types | Each file type generates correctly formatted filename |

### 3.4 HK and Event Tests

| VER-### | Description | Expected |
|---|---|---|
| VER-040 | HK packet contains all mandatory fields | Schema validation passes on output JSON |
| VER-041 | HK cadence correct per state | In SAFE: slow rate; in ACTIVE: fast rate |
| VER-042 | Event generated for each defined code | All 33 event codes produce correctly formatted JSON |
| VER-043 | Event severity correctly set | CRITICAL events include EV with severity = CRITICAL |

### 3.5 Compression and Security Tests

| VER-### | Description | Expected |
|---|---|---|
| VER-050 | Rice encode/decode round-trip | Decoded output equals original input exactly (lossless) |
| VER-051 | Lossy bits truncation | `lossy_bits_truncated = 2` zeros 2 LSBs of each sample |
| VER-052 | Compression ratio feedback | If ratio < `abort_if_ratio_below`, raw file kept; event generated |
| VER-053 | AES-256-GCM encrypt/decrypt | Decrypt with correct key/IV/tag restores original; tampered tag fails |
| VER-054 | Wrong key decryption fails | Decrypt with wrong key returns error; data not returned |

---

## 4. Integration Test Scope (Level 2)

Integration tests run against the folder simulator (Deliverable 3). The entire payload software stack runs on a development PC with the folder simulator mimicking Satrev.

### 4.1 Nominal Pass Test

**VER-100: Complete Nominal Pass Simulation**
1. Simulator deposits Take Plan in `uplink/`.
2. Payload software detects and loads plan.
3. Scheduler fires at T₀ (simulated).
4. Synthetic IQ data generated (PRNG or pre-recorded test vector).
5. Post-take: compressed, checksummed, manifest written.
6. Files appear in `downlink/`.
7. Simulator reads downlink/: verifies all chunk files present, checksums match manifest.
8. Pass: all chunks present; manifest checksum valid; take log shows COMPLETE.

**VER-101: Multi-Take Plan Execution**
Load a plan with 3 takes. Verify all 3 execute sequentially, each with correct metadata sidecar.

### 4.2 Fault Injection Tests

| VER-### | Fault Injected | Expected System Behavior |
|---|---|---|
| VER-110 | Folder write failure (downlink/ made read-only) | EV-0x0A02; retry; transition to SAFE |
| VER-111 | Storage overwrite threshold exceeded | EV-0x0602; oldest take overwritten; newer takes preserved |
| VER-112 | Time sync lost during READY | EV-0x0801; take aborted; EV-0x0031 TAKE_PRECOND_FAIL |
| VER-113 | PA fault during WARMUP | EV-0x0041; transition to SAFE; no RF emission |
| VER-114 | Thermal critical during ACTIVE | EV-0x0902; take aborted; partial file with VALIDITY=PARTIAL |
| VER-115 | WDT simulated reboot mid-take | NVM state recovered; plan restored; SAFE state; EV-0x0702 |
| VER-116 | Bus safe mode asserted mid-take | TX-inhibit asserted; take partial file; FSM → SAFE |
| VER-117 | Replay TC attack | Second identical TC rejected; EV-0x0102 |
| VER-118 | Lossy take with invalid auth reference | Take Plan rejected; EV-0x0103 |

---

## 5. HIL Test Scope (Level 3 — Future)

When the target OBC hardware is available, Level 3 tests verify:
- HAL_DMA throughput at full `TBD_peak_iq_rate_mbps` Mbps without sample loss.
- Hardware WDT expiry causes reboot within `TBD_wdt_timeout_s` s.
- TX-inhibit GPIO state verifiable with oscilloscope.
- Time sync accuracy from bus time reference.
- Power draw measurements in each FSM state.

**VER-200:** Full take at maximum IQ rate; verify zero buffer overflow events.
**VER-201:** WDT expiry on target hardware; verify reboot and SAFE entry.
**VER-202:** TX-inhibit GPIO verified asserted at boot before any software runs.
**VER-203:** Thermal threshold injection on target OBC; verify safe transition.

---

## 6. Acceptance Test Scope (Level 4 — Requires Satrev)

Acceptance tests are conducted with Satrev hardware or their confirmed simulator:

**VER-300:** End-to-end TC uplink to payload response via real Satrev uplink/ folder.
**VER-301:** End-to-end data product downlink via real Satrev downlink/ → TOTEM → ground.
**VER-302:** Bus safe mode signal → payload SAFE transition, timing measured.
**VER-303:** Completeness: 10-take plan executed; all 10 products received and checksums verified on ground.
**VER-304:** Software update: new image loaded, verified, and activated via folder interface.

---

## 7. Test Coverage vs Requirements

Every requirement in `requirements/` carries a `[T]`, `[A]`, `[I]`, or `[D]` tag. The following table summarizes planned coverage:

| Requirement Document | Total Requirements | [T] Covered | [A] Covered | [I] Covered | [D] Covered |
|---|---|---|---|---|---|
| SYS_REQ.md | 19 | 15 | 4 | 8 | 4 |
| OBC_REQ.md | 17 | 14 | 3 | 5 | 2 |
| IF_REQ.md | 22 | 16 | 2 | 6 | 3 |
| DATA_REQ.md | 20 | 16 | 1 | 6 | 2 |
| FDIR_REQ.md | 22 | 20 | 1 | 4 | 1 |

> Note: These counts are approximate; exact mapping is maintained in the test cases files.

---

## 8. Known Test Gaps (Risks)

| Gap | Cause | Mitigation |
|---|---|---|
| Bus interface integration cannot be tested | No Satrev simulator | Folder simulator covers logic; HAL adapters tested on available hardware |
| Radiation-induced SEU behavior | No radiation test facility yet | Software-only: NVM write-verify, checksum on FSM state |
| Long-duration (multi-day) endurance | Test environment limitation | Accelerated time test (simulate multiple orbits in compressed time) |
| Satrev-specific file access errors | Unknown Satrev file API | Design fault injection against generic POSIX errors; adapt when API is known |

---

*End of Test Strategy*
