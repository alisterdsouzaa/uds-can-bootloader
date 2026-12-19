# Module Guide: `uds_security` (Service `0x27` SecurityAccess)

## 1. Purpose & Responsibilities
Protects sensitive diagnostic & flashing services (`0x10 02`, `0x11`, `0x28`, `0x2E`, `0x31 FF00/0202/FF01`, `0x34/0x36/0x37`, `0x85`) using a challenge-response **Seed & Key** handshake with brute-force lockout protection.

**Must NOT touch:** CAN/ISO-TP directly or hardware RNG registers directly (use a pluggable `uds_sec_algo_t`).

## 2. State Machine
```text
LOCKED ──(RequestSeed)──> SEED_SENT ──(valid SendKey)──> UNLOCKED ──(lock/S3)──> LOCKED
  ▲                           │
  └──(invalid key, < max)─────┤
                              └──(invalid key, >= max)──> LOCKED_DELAY ──(10s tick)──> LOCKED
```

## 3. Critical ISO 14229-1 Rules
1. **NRC Precedence in `SendKey` (`0x27 02` / `0x27 12`):**
   Always check **`key_len != UDS_SEC_KEY_LEN` (`NRC 0x13`) BEFORE `state != SEED_SENT` (`NRC 0x24`)**!
   Why? If a tester sends a malformed short `0x27 02 00` without requesting a seed first, ISO 14229-1 requires `NRC 0x13` (format error) before checking sequence state (`NRC 0x24`).
2. **Already Unlocked Rule:** If the tester requests a seed for the **currently unlocked** level, ISO 14229-1 requires returning a positive response with an **all-zero seed** (`00 00 ... 00`) rather than re-locking or failing!
3. **Never Generate an All-Zero Seed:** A real challenge seed must have at least one non-zero byte so the tester can distinguish a challenge from "already unlocked".
4. **Lockout Persistence:** Calling `uds_security_lock()` (e.g., on session change) must **NOT** clear an active `LOCKED_DELAY` timer — otherwise an attacker could bypass the 10 s lockout by toggling sessions!
5. **Constant-Time Key Compare:** Always XOR-accumulate all key bytes instead of `memcmp()` to avoid timing side channels.

## 4. Step-by-Step Implementation Checklist
1. **Step 1 (`uds_security_lock`):** Clear `active_level`, `pending_level`, and `seed`; transition to `LOCKED` *only* if not in `LOCKED_DELAY`.
2. **Step 2 (`uds_security_tick_1ms`):** Decrement `delay_timer_ms` in `LOCKED_DELAY`; unlock delay and reset `failed_attempts` at 0.
3. **Step 3 (`uds_security_request_seed`):** Check delay (`0x37`), already-unlocked (all-zero seed), else generate seed and move to `SEED_SENT`.
4. **Step 4 (`uds_security_send_key`):** Implement the exact 4-step precedence order (`0x13` → `0x37` → `0x24` → `verify_key` → `0x00` / `0x35` / `0x36`).

## 5. Upgrade Idea After Basic Works
Replace the demo callback with **HMAC-SHA256** (using a hardware TRNG seed via `os_sys_random()` that you add to `os/`!).

## 6. How to Test
```bash
mingw32-make BOARD=host_sim test
```
Verify: short SendKey without seed -> `0x13`; normal SendKey without seed -> `0x24`; valid seed+key -> unlocked; RequestSeed while unlocked -> all-zero seed; 3 bad keys -> `0x35`, `0x35`, `0x36` then `0x37` until 10,000 ms ticks elapse.
