# Cortex-M33 TrustZone — QEMU Bare-Metal Demo

A minimal bare-metal example that demonstrates a real Secure → Non-secure transition and proves TrustZone isolation through a SecureFault, all running on QEMU with no hardware required.

Target platform: `mps2-an505` (single-core Cortex-M33 with TrustZone, Armv8-M).

This demo shows:

1. The CPU boots in the Secure state.
2. The SAU marks an address range as Non-secure.
3 The MPC (Memory Protection Controller — the QEMU equivalent of STM32 GTZC/MPCBB) grants Non-secure access to the physical memory bank containing the NS code.
4. Execution switches to the Non-secure state using BXNS.
5. The NS code intentionally attempts to access a Secure address (0x10000000).
6. The hardware blocks the access, raises a SecureFault, and the Secure-side handler catches it.

## Expected Output

```
[S] Booted in the Secure world (Secure state)
[S] SAU configured: 0x00-0x2FFFFFFF -> NS (secure aliases remain Secure via IDAU)
[S] MPC (ssram-1): all blocks configured as Non-secure
[S] Switching to the Non-secure world (BXNS)...
[NS] I am now running in the Non-secure state (entered via BXNS)
[NS] Attempting to read from a secure address (0x10000000)...
[S] *** SecureFault! NS attempted to access a secure address -> hardware blocked the access ***
```

## Requirements

Ubuntu/Debian:

```bash
sudo apt-get update
sudo apt-get install -y gcc-arm-none-eabi qemu-system-arm
```

## Build and Run 

```bash
make        # builds tz.elf
make run    # runs under QEMU (semihosting output appears in the terminal)
make debug  # runs with instruction trace and exception logging (run.log)
```

The demo terminates via the QEMU semihosting `SYS_EXIT` call. 

## Dosyalar

* `startup.c` — Vector table (located at 0x10000000). Vector index 7 is `SecureFault_Handler`.
* `sec.c` — Secure-side code: SAU and MPC configuration, SecureFault enablement, NS stack setup, transition via `BXNS`, and `SecureFault_Handle`.
* `ns.c` — Non-secure-side code: executes in the NS state and intentionally triggers a fault by accessing a Secure address. NS code resides in `.ns_code`; NS strings are placed in `.ns_rodata` (both are linked into the NS memory bank).
* `sh.h` — ARM semihosting helpers (console output, exit, and hexadecimal printing).
* `tz.ld` — Linker script: Secure code at `0x10000000` (ssram-0), NS code/data at `0x28000000` (ssram-1), Secure stack at `0x30000000`. NS content is collected solely by section name, with no object-file-specific references.

## Memory Map (QEMU mps2-an505)

The same physical SRAM is visible through Secure and Non-secure aliases. Security attribution is determined by bit 28 (IDAU behavior).

| Region            | Non-secure alias | Secure alias  | Size  | Usage                |
|-------------------|------------------|---------------|-------|----------------------|
| ssram-0 (SSRAM1)  | `0x00000000`     | `0x10000000`  | 4 MB  | secure code          |
| sram0 (dahili)    | `0x20000000`     | `0x30000000`  | 32 KB | secure stack         |
| ssram-1 (SSRAM2)  | `0x28000000`     | `0x38000000`  | 2 MB  | NS code + NS stack   |

## Security Flow (Mapped to the Code)

- **SAU** (`sec.c`):
  Region 0 covers 0x00000000..0x2FFFFFE0 and is configured as Non-secure.

  This range also includes addresses that map to Secure aliases when bit 28 is set (for example, 0x10000000). However, because the IDAU classifies those aliases as Secure, the "most restrictive attribution wins" rule applies and Secure aliases remain Secure.

  As a result, the SAU effectively downgrades only the bit28=0 regions to Non-secure.

- **MPC** (`sec.c`): 
  The SAU determines address attribution, but access to the underlying physical memory bank is controlled separately by the MPC.

  On reset, the ssram-1 MPC (0x58008000) marks all blocks as Secure-only. Therefore, the demo iterates through the entire BLK_LUT and marks every block as Non-secure.

  Without this step, the very first NS instruction fetch after BXNS would fail with a CFSR.IBUSERR fault.

- **MSP_NS** (`sec.c`): 

  ```asm
  msr MSP_NS, rX
  ``` 

  The Secure side initializes the Non-secure stack pointer through the banked MSP_NS register.

- **BXNS** (`sec.c`): 
  The target address is passed with bit 0 cleared.

  BXNS interprets this as a transition into the Non-secure state and transfers execution accordingly.

- **SecureFault** (`startup.c` + `sec.c`): 
  SecureFault handling is enabled through SHCSR.SECUREFAULTENA (bit 19).

  When the NS code attempts to access a Secure address:

  ```
  NS access to Secure memory
          ↓
  TrustZone security violation
          ↓
  SecureFault exception (#7)
          ↓
  SecureFault_Handler executes in Secure state
  ```
  This demonstrates that TrustZone isolation is enforced by hardware and cannot be bypassed by Non-secure software.

