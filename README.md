# RVCoreLab – RISC-V Processor Emulation and System Architecture

RVCoreLab is a C-based, single-hart RISC-V emulator intended for systems-programming study and experimentation. Its implementation brings the processor, privileged architecture, memory-protection mechanisms, and a small example SoC into one readable codebase. The project prioritizes clarity over execution speed.

**Maintainer:** Hritik

The emulator can load a raw firmware image and an optional device-tree blob into its example platform. Linux boot configurations are supplied as device-tree sources; booting Linux additionally requires compatible firmware and kernel images built separately.

## 1. Project Overview

The program models one RISC-V hart and an example memory-mapped system. The CPU fetches, decodes, and executes instructions, accesses memory through the MMU and PMP checks, and communicates with RAM and devices through a SoC bus callback. The SoC updates the interrupt controllers and UART around the instruction-execution loop.

The implementation is educational rather than a complete system emulator. It does not aim to provide the device coverage, operating-system compatibility, or performance of QEMU.

## 2. Project Objectives

- Make the relationship between RISC-V instruction encodings and their C implementations easy to inspect.
- Demonstrate a processor execution loop and a callback-based physical bus.
- Provide examples of CSRs, privilege modes, traps, address translation, and physical-memory checks.
- Model a small platform with timer/software interrupts, external interrupts, and serial I/O.
- Provide starting points for extensions and experiments while keeping the implementation compact.

## 3. Supported RISC-V Architectures

The build is configured for one XLEN at a time:

- **RV32**: 32-bit integer registers and the RV32 instruction forms implemented by the project.
- **RV64**: 64-bit integer registers and the RV64 instruction forms implemented by the project.

The configured ISA extensions are **I**, **M**, and **A**, together with the implemented Supervisor and User privilege-related support. The project does not implement every optional RISC-V extension or every behavior described by the specifications.

## 4. RV32IMA and RV64IMA

Both configurations implement the base integer instruction set and the implemented multiply/divide and atomic instructions. RV64 additionally includes 64-bit loads/stores and RV64 word-operation forms. The XLEN selection controls register types, immediate handling, instruction decoding, and related CSR behavior at compile time.

Build one architecture per build directory:

```sh
mkdir build64
cd build64
cmake -DRV_ARCH=64 ..
cmake --build .
```

For RV32, use a separate directory:

```sh
mkdir build32
cd build32
cmake -DRV_ARCH=32 ..
cmake --build .
```

The generated executable is named `rvcorelab`.

## 5. Memory Management Unit (MMU)

The MMU implements **Sv32 virtual-address translation** using a two-level page-table walk. It checks valid and leaf PTE properties, access permissions, User/Supervisor access rules, `SUM`, `MXR`, and accessed/dirty state. The `satp` CSR is connected to the MMU.

MMU support is currently limited to the RV32 Sv32 implementation. RV64 Sv39 and Sv48 are not implemented. The current translation code requires the accessed bit, and the dirty bit for writes, to already be set; it does not automatically update those PTE bits.

## 6. Physical Memory Protection (PMP)

PMP is enabled in the current core configuration. The implementation provides 16 PMP address entries, configuration/address CSRs, lock behavior, and TOR, NA4, and NAPOT region matching. It checks instruction fetches, loads, stores, and atomic memory accesses before forwarding physical accesses to the SoC bus.

## 7. CLINT and PLIC

The example SoC includes:

- **CLINT**: machine software interrupt (`msip`), timer compare (`mtimecmp`), and timer (`mtime`) registers. The timer advances as the emulator loop runs; it is not driven by a wall-clock scheduler.
- **PLIC**: priority, pending, enable, threshold, claim, and completion register handling. The SoC currently connects the UART interrupt as source ID 10.

These are compact, single-hart platform models. They should not be assumed to reproduce every detail of a production interrupt-controller implementation.

## 8. UART Interface

Two UART implementations are included:

- A minimal UART with data and status registers and small RX/TX FIFOs.
- A partial NS8250/16550-compatible UART with common register handling and FIFOs.

The host terminal input is connected to the emulated UART through a POSIX thread. UART output is written to standard output. The selected UART implementation depends on the `RISCV_EM_DEBUG` build setting: the default debug build uses the NS8250-style implementation; setting `RISCV_EM_DEBUG=0` selects the simple UART.

The UART models are intentionally limited; the NS8250 implementation does not provide complete modem, baud-rate, DMA, or hardware timing behavior.

## 9. System Architecture

The principal execution and access paths are:

```text
Application
  └── Example SoC
      ├── CPU: fetch → decode → execute
      ├── CSR and trap handling
      ├── MMU translation
      ├── PMP physical-access check
      └── Physical bus dispatch
          ├── RAM, MROM, filesystem region
          ├── CLINT
          ├── PLIC
          └── UART
```

The core calls a bus-access callback rather than directly accessing SoC memory. The SoC maps physical address ranges to RAM or device callbacks. After each instruction, the SoC updates peripheral state and passes pending interrupt signals to the core's trap/interrupt logic.

The default memory map is defined in `src/cpu/config.h`. It includes RAM at `0x80000000`, MROM at `0x1000`, CLINT at `0x02000000`, PLIC at `0x0C000000`, UART regions, and a filesystem-backed memory area at `0xC0000000`.

## 10. Installation Requirements

To build the emulator:

- CMake 3.12 or newer
- A C compiler with C11 support
- POSIX threads
- A POSIX-compatible environment for the current terminal input implementation (`pthread` and `termios`)

Optional tools and inputs:

- Device Tree Compiler (`dtc`) to compile the provided DTS files
- RISC-V bare-metal GCC toolchain and `objcopy` to build the example firmware
- Compatible firmware, device-tree, and Linux images for Linux boot experiments
- The Unity submodule for the component unit-test targets

Initialize the Unity submodule after cloning:

```sh
git submodule update --init --recursive
```

## 11. Build Instructions

From the repository root, configure and build RV64:

```sh
mkdir build64
cd build64
cmake -DRV_ARCH=64 ..
cmake --build .
```

To build RV32, configure a separate directory:

```sh
mkdir build32
cd build32
cmake -DRV_ARCH=32 ..
cmake --build .
```

The `RISCV_EM_DEBUG` CMake option defaults to `1`, enabling register/debug output and selecting the NS8250-style UART. To select the simple UART instead:

```sh
cmake -DRV_ARCH=64 -DRISCV_EM_DEBUG=0 ..
```

Run that configuration command from the intended build directory. Reconfigure an existing build directory when changing options.

To compile the supplied device-tree sources, run from the repository root:

```sh
./scripts/build_device_trees.sh
```

The script requires `dtc` and writes the generated `.dtb` files beside their `.dts` sources in `platform/dts/`.

To build the RV32 hello-world firmware, run:

```sh
./scripts/build_firmware.sh
```

This requires `riscv32-none-elf-gcc` and `riscv32-none-elf-objcopy`. The resulting firmware files are placed in `examples/hello_rv32/`.

## 12. Execution Instructions

Run the emulator with a firmware image and, where needed, a DTB:

```sh
./build64/rvcorelab \
  -f path/to/firmware.bin \
  -d platform/dts/rv64_nommu_linux.dtb
```

The executable accepts these options:

| Option | Meaning |
|---|---|
| `-f FILE` | Firmware image to load; required |
| `-d FILE` | Optional device-tree blob |
| `-i FILE` | Optional image loaded into the platform's filesystem region |
| `-s ADDRESS` | Stop when the PC reaches the hexadecimal address |
| `-n CYCLES` | Stop after the specified number of emulated cycles |

Firmware and DTB inputs must match the selected architecture and platform configuration. The command-line program does not build Linux or OpenSBI images; those must be prepared separately.

## 13. Testing and Validation

The repository contains Unity-based component test sources for the MMU, PMP, traps, and PLIC, along with a small circular-buffer test program. Their CMake files are module-local; the root `CMakeLists.txt` builds the emulator and does not register these tests with CTest.

The `scripts/ci/` scripts describe an upstream-oriented Linux CI workflow involving external RISC-V toolchains and RISC-V test scripts. They require those external dependencies and are not a self-contained test command for a fresh checkout. No test outcome is implied by these instructions.

For manual validation, build each XLEN configuration separately, run a small firmware image, and test the MMU/PMP/trap components with the corresponding test targets once Unity and their required toolchains are available.

## 14. Project Directory Structure

```text
.
├── src/
│   ├── app/                 # Command-line entry point
│   ├── common/              # Circular buffer and file loader
│   ├── cpu/                 # CPU, ISA configuration, CSRs, MMU, PMP, traps
│   ├── devices/             # CLINT, PLIC, and UART models
│   └── platform/            # Example SoC and physical memory map
├── platform/
│   └── dts/                 # RV32/RV64 platform device-tree sources
├── examples/
│   └── hello_rv32/          # Minimal RV32 firmware
├── tests/
│   └── isa/                 # ISA test support files
├── scripts/                 # Firmware, DTB, and CI helper scripts
├── vendor/
│   └── unity/               # Unity test framework submodule
├── .github/workflows/       # GitHub Actions workflow
├── CMakeLists.txt
├── LICENSE
└── README.md
```

## 15. Future Improvements

The following are potential areas for future work, not features currently claimed by RVCoreLab:

- RV64 Sv39/Sv48 translation and additional MMU conformance tests
- More complete interrupt-controller and NS8250 behavior
- Multi-hart support
- Additional RISC-V extensions, such as compressed or floating-point instructions
- Improved test integration through a root-level CTest configuration
- More portable host input and terminal handling
- Additional platform devices and improved image-loading support

## 16. Acknowledgements and Original Repository Attribution

RVCoreLab is a reorganization and continuation of **`riscv_em` by Franz Flasch**, originally published at [github.com/franzflasch/riscv_em](https://github.com/franzflasch/riscv_em). The project retains the upstream implementation's educational focus and GPL-3.0 licensing. Changes made in this repository do not replace or remove the original attribution.

The repository also uses the [Unity](https://github.com/ThrowTheSwitch/Unity) test framework as a Git submodule. RISC-V toolchains, ISA test suites, and QEMU may be used by the external build or comparison scripts; those projects retain their own licenses and attribution.

## 17. License

This project is distributed under the GNU General Public License, version 3. See [LICENSE](LICENSE) for the complete license text.
