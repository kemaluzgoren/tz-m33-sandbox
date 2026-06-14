CC      = arm-none-eabi-gcc
SIZE    = arm-none-eabi-size
CFLAGS  = -mcpu=cortex-m33 -mthumb -O1 -g -ffreestanding -nostdlib
LDFLAGS = -mcpu=cortex-m33 -mthumb -O1 -nostdlib -T tz.ld

BUILD   = build
SRCS    = startup.c sec.c ns.c
OBJS    = $(addprefix $(BUILD)/,$(SRCS:.c=.o))
ELF     = $(BUILD)/tz.elf

all: $(ELF)

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/%.o: %.c sh.h | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(ELF): $(OBJS) tz.ld | $(BUILD)
	$(CC) $(LDFLAGS) $(OBJS) -o $@
	$(SIZE) $@

# NOTE: Do NOT specify -cpu cortex-m33 here; it overrides the machine's
# native secure VTOR setting (=0x10000000), preventing the system from booting.
run: $(ELF)
	qemu-system-arm -M mps2-an505 -kernel $(ELF) -nographic \
		-semihosting-config enable=on,target=native

debug: $(ELF)
	qemu-system-arm -M mps2-an505 -kernel $(ELF) -nographic \
		-semihosting-config enable=on,target=native \
		-d in_asm,int,guest_errors -D $(BUILD)/run.log

clean:
	rm -rf $(BUILD)

.PHONY: all run debug clean