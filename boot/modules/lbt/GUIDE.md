# Module Guide: `lbt` (Logical Block Table)

## 1. Purpose & Responsibilities
The Logical Block Table is the bootloader's **memory security boundary**. Every Flash Erase (`0x31 FF00`), RequestDownload (`0x34`), and CheckMemory (`0x31 0202`) request MUST be validated against the LBT so a malformed or malicious UDS request can **never** overwrite the bootloader itself or write outside valid Flash.

**Must NOT touch:** Hardware registers, CAN, or OS storage APIs. Pure logic over `g_lbt_table`.

## 2. How Multi-Board Config Works
`boot/config/lbt_cfg.c` populates `g_lbt_table` using `BOARD_APP_START_ADDR` and `BOARD_APP_PARTITION_SIZE` from `boards/<BOARD>/board_cfg.h`.
- On `stm32_f446re`: Block 0 = `0x08010000`, length `0x70000` (448 KB).
- On `ti_generic`: Block 0 = `0x00010000`, length `0x30000` (192 KB).
- On `host_sim`: Block 0 = `0x08010000`, length `0x70000`.

Later, you can add a second block (e.g. a Calibration Data partition with `LBT_FLAG_DATA`) just by adding one entry to `lbt_cfg.c`.

## 3. Step-by-Step Implementation Checklist
Match each step to `TODO(step N)` in `src/lbt.c`:
1. **`lbt_get_block_count()`** — Return `g_lbt_table.count`.
2. **`lbt_get_block(idx)`** — If `idx < g_lbt_table.count`, return `&g_lbt_table.blocks[idx]`, else `NULL`.
3. **`lbt_find_block_by_addr(addr)`** — Loop over blocks; return `i` if `(addr >= b->start_addr) && ((addr - b->start_addr) < b->length)`. Otherwise return `LBT_INVALID_BLOCK_IDX`.
4. **`lbt_is_range_in_block(idx, addr, len)`** — Fetch block; reject `NULL`, `len == 0U`, or `addr < b->start_addr`. Compute `offset = addr - b->start_addr` and return `(offset < b->length) && (len <= (b->length - offset))`.
5. **`lbt_get_default_app_block()`** — Find the first block with `(flags & LBT_FLAG_STARTUP_DEFAULT) != 0U`.

## 4. Classic Security Pitfall: 32-Bit Integer Overflow!
**WRONG:**
```c
if (addr >= b->start_addr && (addr + len) <= (b->start_addr + b->length))
```
If a tester sends `addr = 0x08010000`, `len = 0xFFFFFF00`, then `addr + len` **wraps around** 32-bit `uint32_t` to `0x0800FF00` — bypassing the check!
**RIGHT (overflow-safe subtraction form):**
```c
uint32_t offset = addr - b->start_addr;
return (offset < b->length) && (len <= (b->length - offset));
```

## 5. How to Test
```bash
mingw32-make BOARD=host_sim test
```
Verify normal addresses, exact start/end boundaries, `len == 0`, Bootloader address rejection (`0x08000000`), and `len = 0xFFFFFFFF` wrap-around rejection.
