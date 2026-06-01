[README.md](https://github.com/user-attachments/files/28469649/README.md)
# ArkOS

**ArkOS** is a minimal, educational x86-32-bit (i686) bare-metal operating system written from scratch in C and NASM assembly. It boots via GRUB using the Multiboot specification and runs directly on hardware or in an emulator like QEMU — no libc, no standard library, no external dependencies.

```
   _         _    ___  ____
  / \   _ __| | _/ _ \/ ___|
 / _ \ | '__| |/ / | | \___ \
/ ___ \| |  |   <| |_| |___) |
/_/   \_\_|  |_|\_\\___/|____/
```

---

## Table of Contents

- [Features](#features)
- [Architecture](#architecture)
- [Build & Run](#build--run)
- [Project Structure](#project-structure)
- [License](#license)

---

## Features

### Boot Process
- **Multiboot-compliant** — GRUB loads the kernel with standard Multiboot header magic (`0x1BADB002`).
- **16 KB stack** allocated in BSS, set up before entering the C kernel.
- **Safe halt** — if `kernel_main` ever returns, the CPU halts indefinitely.

### Terminal (VGA Text Mode)
- Drives the **VGA text-mode buffer** at `0xB8000` (80 columns × 25 rows).
- **16 named colors** for foreground and background.
- **Character escape handling** — `\n`, `\r`, `\b`, `\t` (8-column tabs).
- **Automatic scrolling** when the cursor reaches the bottom of the screen.
- **`kprintf`** — a custom printf implementation supporting `%d`, `%u`, `%x`, `%X`, `%s`, `%c`, `%%`, zero-padding, and width specifiers.

### PS/2 Keyboard Driver
- **Polling-based** input from I/O ports `0x60` (data) and `0x64` (status).
- **Scancode set 1** to ASCII translation (US QWERTY layout).
- **Modifier key support** — left and right Shift, Caps Lock toggle.
- **Non-blocking `keyboard_poll()`** and **blocking `keyboard_getchar()`**.

### In-Memory Filesystem
- **Hierarchical, RAM-backed** filesystem with a fixed-size node pool.
- **Maximums:** 256 nodes, 32 children per directory, 4096 bytes per file, 64-character filenames.
- **Node types:** directories (`NODE_DIR`) and files (`NODE_FILE`).
- **Path resolution** — supports absolute, relative, `.`, and `..` paths.
- **Operations:** `mkdir`, `touch`, `rm`, `rmdir`, `write`, `read`, `ls`, `cd`, `pwd`.
- **Default structure** on boot: `/`, `/home`, `/home/user`, `/etc`, `/etc/motd`, `/bin`, `/tmp`.

### Interactive Shell
A feature-rich command-line shell with:

- **Readline input** — character-by-character editing with backspace.
- **Command history** — last 16 commands stored (no duplicate consecutive entries).
- **Colorized prompt** — `ark@ArkOS:/path $` with terminal colors.
- **MOTD banner** — displayed on boot.

#### Built-in Commands

| Command | Description |
|---|---|
| `help` | List all available commands |
| `ls` / `ls -l` | List directory contents; long mode shows type, size, name |
| `cd <dir>` | Change working directory |
| `pwd` | Print working directory |
| `mkdir <dir>` | Create a directory |
| `rmdir <dir>` | Remove an empty directory |
| `touch <file>` | Create an empty file |
| `rm <file>` | Remove a file |
| `echo <text>` | Print text to the terminal |
| `cat <file>` | Display file contents |
| `write <file> <text>` | Write text to a file |
| `cp <src> <dst>` | Copy a file |
| `mv <src> <dst>` | Move or rename a file |
| `clear` | Clear the terminal screen |
| `uname` / `uname -a` | Display kernel name and version info |
| `whoami` | Print current user name (`ark`) |
| `uptime` | Show approximate system uptime (via RDTSC) |
| `history` | Display command history |
| `tree` | Recursively print the directory tree |
| `reboot` | Reboot the system (triple fault) |
| `halt` | Halt the CPU |
| `exit` | Alias for `halt` |

---

## Architecture

### Boot Flow
1. GRUB loads `arkos.bin` to physical address **1 MiB** (`0x100000`).
2. `boot/boot.asm` sets up a 16 KB stack and calls `kernel_main`.
3. `kernel_main` initializes the terminal, keyboard, filesystem, and launches the shell.

### Kernel Design
- **Freestanding environment** — compiled with `-ffreestanding -nostdlib -nostdinc`.
- **No interrupts / IDT** — the kernel runs in polling mode.
- **No memory management** — static globals and fixed-size pools; no `malloc`/`free`.
- **No paging** — 32-bit protected mode with a flat memory model.
- **No user/kernel separation** — everything runs in ring 0.

### Technology Stack

| Component | Tool / Language |
|---|---|
| Kernel & drivers | **C (gnu99)** |
| Boot assembly | **NASM** |
| Compiler | **GCC** (`-m32 -ffreestanding`) |
| Linker | **GNU ld** (`-m elf_i386`) |
| Bootloader | **GRUB** (Multiboot) |
| Emulation | **QEMU** |
| Build | **GNU Make** |

---

## Build & Run

### Prerequisites
- `gcc` (with multilib / 32-bit support)
- `nasm`
- `grub-mkrescue` (from `grub-pc-bin` or `grub-common`)
- `xorriso` (for ISO generation)
- `qemu-system-i386` (for emulation)

### Commands

```sh
make          # Build kernel binary (arkos.bin)
make iso      # Build GRUB-bootable ISO (arkos.iso)
make run      # Build ISO + launch in QEMU
make clean    # Remove build artifacts
```

When running in QEMU with `make run`, serial output is redirected to stdio so you can interact with the shell directly from your terminal.

### GRUB Boot Menu

Two options are provided in `grub.cfg`:

- **ArkOS v1.0.0** — standard boot.
- **ArkOS v1.0.0 (safe mode)** — passes the `nosmp` argument (not yet parsed by the kernel).

---

## Project Structure

```
├── boot/
│   └── boot.asm          # Multiboot entry point and stack setup
├── drivers/
│   ├── keyboard.c        # PS/2 keyboard driver
│   └── terminal.c        # VGA text-mode terminal + kprintf
├── fs/
│   └── fs.c              # In-memory hierarchical filesystem
├── include/
│   ├── fs.h              # Filesystem types, limits, API
│   ├── keyboard.h        # Keyboard driver API
│   ├── shell.h           # Shell API
│   └── terminal.h        # Terminal colors and API
├── kernel/
│   └── kernel.c          # Kernel main initialization
├── shell/
│   └── shell.c           # Interactive shell and built-in commands
├── grub.cfg              # GRUB boot menu configuration
├── linker.ld             # Linker script
├── Makefile              # Build system
└── README.md             # This file
```

---

## License

This project is open-source and available for educational use.
