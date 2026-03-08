# Test Cases: Folder Simulator Integration Tests

> **Document ID:** PS-TC-002
> **Test Level:** L2 (Integration — Folder Simulator)
> **Status:** Defined — executable after Deliverable 3 complete
> **Relates to:** [tests/test_strategy.md](../test_strategy.md), VER-100 through VER-118

---

## Test Environment

- Host: Development workstation
- Folder simulator: Python/shell script that creates and manages `uplink/`, `downlink/`, `storage/` on local disk.
- Under test: Full payload software stack (FSM + TC handler + scheduler + data pipeline + file protocol).
- Synthetic IQ data: PRNG-generated samples or pre-recorded test vector.

---

## VER-100: Nominal Single-Take Pass Simulation

**Purpose:** End-to-end verification of one complete data take from TC to ground receipt.

**Setup:**
1. Start payload software in SAFE state.
2. Start folder simulator.

**Procedure:**
1. Simulator deposits `CMD_FSM_RECOVER` TC in `uplink/`.
2. Wait: payload transitions to STANDBY (verify via HK file in `downlink/`).
3. Simulator deposits Take Plan (1 take, 10 s duration, no compression, no encryption) in `uplink/`.
4. Wait: payload transitions to READY; scheduler armed for T₀.
5. T₀ arrives: payload enters WARMUP, then ACTIVE.
6. T₀ + 10 s: take completes; payload enters POST-TAKE.
7. Post-take complete: IQ file + sidecar + manifest appear in `downlink/`.

**Verification Points:**
- [ ] HK file shows FSM state progression: SAFE → STANDBY → READY → WARMUP → ACTIVE → POST-TAKE → STANDBY.
- [ ] IQ file present in `downlink/` with correct naming convention.
- [ ] Sidecar JSON present; all mandatory fields populated.
- [ ] SHA-256 checksum in sidecar matches SHA-256 computed on IQ file.
- [ ] Manifest lists the IQ file with correct checksum.
- [ ] Manifest checksum valid.
- [ ] Take log shows take_id as COMPLETE.
- [ ] No CRITICAL events in event log.

**Pass Criteria:** All verification points checked.

---

## VER-101: Multi-Take Plan Sequential Execution

**Procedure:** Load a plan with 3 takes separated by 30 s gaps. Verify each take:
- Executes at the correct scheduled UTC.
- Produces independent IQ file with unique take_id in filename.
- Generates correct sidecar.
- Previous take does not interfere with next take scheduling.

**Verification:** After all 3 takes, take log shows COMPLETE × 3; manifest lists 3 sets of files.

---

## VER-102: Compressed Take Round-Trip

**Procedure:** Take Plan with `compression.enabled = true, algorithm = RICE`. After take, decompress output file and compare with expected synthetic IQ data.

**Verification:**
- [ ] Compressed file smaller than raw equivalent by at least 5% (ratio > 1.05).
- [ ] Decompressed bytes exactly equal to synthetic IQ input.
- [ ] Sidecar records `compression_algorithm = RICE`, `compression_ratio` > 1.0.

---

## VER-103: Encrypted Take — Key Round-Trip

**Procedure:** Take Plan with `encryption.enabled = true, key_id = KEY-TEST`. After take, decrypt using test key + IV from sidecar. Verify original data recovered.

**Verification:**
- [ ] Encrypted file is different bytes from plain data (sanity check).
- [ ] Decryption with correct key/IV/tag recovers original data exactly.
- [ ] Sidecar records `encryption_algorithm = AES-256-GCM`, `encryption_key_id`.
- [ ] Wrong key: decryption fails, GCM tag mismatch error returned.

---

## VER-110: Downlink Folder Write Failure Recovery

**Procedure:**
1. Take completes normally.
2. Make `downlink/` read-only before post-take file write.
3. Observe behavior.

**Expected:**
- [ ] EV-0x0A02 (DOWNLINK_WRITE_FAIL) generated.
- [ ] Payload retries write `TBD_write_retry_count` times.
- [ ] After retries exhausted: payload transitions to SAFE.
- [ ] IQ data preserved in storage (not lost); pending file still in `storage/` or tmp/.

---

## VER-111: Storage Quota Exceeded — Overwrite Policy

**Procedure:**
1. Fill `storage/` with synthetic files to exceed `TBD_storage_full_threshold_pct`%.
2. Complete a new take.

**Expected:**
- [ ] EV-0x0601 (STORAGE_WARN) at warn threshold.
- [ ] EV-0x0602 (STORAGE_FULL_OVERWRITE) when oldest take is overwritten.
- [ ] New take's data preserved; oldest confirmed-received take overwritten first.
- [ ] NVM storage log updated with correct used_bytes.

---

## VER-112: Time Sync Lost — Take Precondition Failure

**Procedure:**
1. Payload in READY with scheduled take in 60 s.
2. Inject: set time_quality = INVALID (simulate GPS loss).
3. Observe scheduler behavior at T₀.

**Expected:**
- [ ] EV-0x0801 (TIME_SYNC_LOST) generated on sync loss.
- [ ] At T₀: take precondition check fails; EV-0x0031 with reason = TIME_NOT_SYNCED.
- [ ] FSM transitions to STANDBY (not SAFE; time loss is not a critical fault alone).
- [ ] Next take in plan also fails precondition until time sync restored.
- [ ] After injecting time restore: EV-0x0802 (TIME_SYNC_ACQUIRED); subsequent takes allowed.

---

## VER-115: WDT Simulated Reboot Mid-Take

**Procedure:**
1. Take in progress (ACTIVE state).
2. Simulate WDT reboot: kill and restart payload software process; NVM state preserved on disk.

**Expected:**
- [ ] On restart: FSM initializes to SAFE (not ACTIVE).
- [ ] EV-0x0702 (BOOT_WDT_RESET) generated.
- [ ] Reboot counter in NVM incremented.
- [ ] Partial IQ file flushed and closed with VALIDITY = PARTIAL before reboot (if software had time to flush; if not, file marked INVALID on restart by NVM scan).
- [ ] Take Plan restored from NVM but remains pending (awaiting CMD_FSM_RECOVER).

---

## VER-116: Bus Safe Mode Mid-Take

**Procedure:**
1. Take in progress (ACTIVE state).
2. Simulator asserts safe mode signal (writes a sentinel file or sets a flag readable by payload software via HAL stub).

**Expected:**
- [ ] Within `TBD_safe_detect_ms` ms: TX-inhibit asserted; IQ ingest stopped.
- [ ] EV-0x0301 (TAKE_ABORTED_SAFE) generated.
- [ ] Partial IQ file closed with VALIDITY = PARTIAL and moved to `downlink/`.
- [ ] FSM → SAFE.
- [ ] HK continues at slow rate.
- [ ] Only CMD_FSM_RECOVER accepted.

---

## VER-118: Lossy Take Plan — Missing Science Auth Reference

**Procedure:** Submit Take Plan with `lossy_bits_truncated = 2` but science authorization reference field empty.

**Expected:**
- [ ] Take Plan rejected with EV-0x0103.
- [ ] Rejection detail includes `MISSING_LOSSY_AUTH_REFERENCE`.
- [ ] FSM returns to STANDBY.

---

*End of Folder Integration Test Cases*
