# ArkOS Build System
TARGET    = arkos.bin
ISO       = arkos.iso
ISO_DIR   = isodir

CC        = gcc
ASM       = nasm
LD        = ld

# 32-bit bare-metal flags — no stdlib, no standard includes
CFLAGS    = -m32 -ffreestanding -fno-stack-protector -fno-pic \
            -Wall -Wextra -O2 -nostdlib -nostdinc \
            -I/usr/lib/gcc/x86_64-linux-gnu/13/include \
            -I.

ASFLAGS   = -f elf32
LDFLAGS   = -m elf_i386 -T linker.ld --oformat elf32-i386 --no-warn-rwx-segments

OBJS      = boot/boot.o       \
            kernel/kernel.o   \
            drivers/terminal.o \
            drivers/keyboard.o \
            fs/fs.o           \
            shell/shell.o

.PHONY: all clean iso run

all: $(TARGET)

# Assemble boot entry
boot/boot.o: boot/boot.asm
	$(ASM) $(ASFLAGS) $< -o $@

# Compile C sources
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

# Link kernel
$(TARGET): $(OBJS) linker.ld
	$(LD) $(LDFLAGS) -o $@ $(OBJS) /usr/lib/gcc/x86_64-linux-gnu/13/32/libgcc.a
	@echo ""
	@echo "  Kernel size:"
	@size $(TARGET)

# Build ISO with GRUB
iso: $(TARGET)
	@mkdir -p $(ISO_DIR)/boot/grub
	cp $(TARGET) $(ISO_DIR)/boot/$(TARGET)
	cp grub.cfg  $(ISO_DIR)/boot/grub/grub.cfg
	grub-mkrescue -o $(ISO) $(ISO_DIR) 2>/dev/null
	@echo ""
	@echo "  ISO built: $(ISO)"
	@ls -lh $(ISO)

# Run in QEMU (use from your local machine)
run: iso
	qemu-system-i386 -cdrom $(ISO) -m 32M -serial stdio

clean:
	rm -f $(OBJS) $(TARGET) $(ISO)
	rm -rf $(ISO_DIR)
