CC_HOST ?= clang
CFLAGS_HOST ?= -O2 -DPJ_HAS_EVAL_LINEA
LDFLAGS_HOST ?= -lncurses -lm -lcurl -lsqlite3

CC_KERN ?= clang
LD_KERN ?= ld.lld
CFLAGS_KERN ?= -target i386-unknown-none-elf -ffreestanding -fno-builtin -fno-stack-protector -O2
LDFLAGS_KERN ?= -m elf_i386 -T nucleo_so/linker.ld

KERN_OBJS := nucleo_so/arranque_x86.o nucleo_so/nucleo_minimo.o
KERN_ELF  := nucleo_so/pj_nucleo.elf

.PHONY: all hosted nucleo probar-terminal probar-tests limpiar-build

all: hosted nucleo

hosted: lg

lg: lg.c terminal_pj.h
	$(CC_HOST) $(CFLAGS_HOST) -o lg lg.c $(LDFLAGS_HOST)

nucleo: $(KERN_ELF)

nucleo_so/arranque_x86.o: nucleo_so/arranque_x86.S nucleo_so/pj_nucleo.h
	$(CC_KERN) $(CFLAGS_KERN) -c $< -o $@

nucleo_so/nucleo_minimo.o: nucleo_so/nucleo_minimo.c nucleo_so/pj_nucleo.h nucleo_so/pj_vm_nucleo.h
	$(CC_KERN) $(CFLAGS_KERN) -c $< -o $@

$(KERN_ELF): $(KERN_OBJS) nucleo_so/linker.ld
	$(LD_KERN) $(LDFLAGS_KERN) $(KERN_OBJS) -o $@

probar-terminal: lg
	printf "donde\nlimpiar\ncorrer\nsalir\n" | ./lg --terminal

probar-tests: lg
	./tests/run_tests.sh

limpiar-build:
	rm -f $(KERN_OBJS) $(KERN_ELF)
