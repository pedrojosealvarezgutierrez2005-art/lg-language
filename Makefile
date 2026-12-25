CC_HOST ?= clang
CFLAGS_HOST ?= -O2 -DPJ_HAS_EVAL_LINEA
LDFLAGS_HOST ?= -lncurses -lm -lcurl -lsqlite3

CC_KERN ?= clang
LD_KERN ?= ld.lld
CFLAGS_KERN ?= -target i386-unknown-none-elf -ffreestanding -fno-builtin -fno-stack-protector -O2
LDFLAGS_KERN ?= -m elf_i386 -T nucleo_so/linker.ld

KERN_OBJS := nucleo_so/arranque_x86.o nucleo_so/nucleo_minimo.o
KERN_ELF  := nucleo_so/pj_nucleo.elf

CC_WIN ?= x86_64-w64-mingw32-gcc
LDFLAGS_WIN ?= -lncurses -lcurl -lsqlite3 -lm -lws2_32 -lbcrypt

.PHONY: all hosted nucleo probar-terminal probar-tests limpiar-build compilar-windows compilar-macos compilar-linux

all: hosted nucleo

hosted: lg

lg: lg.c lg_extras.h lg_mejoras.h lg_crypto.h lg_nivel6.h lg_nivel7.h lg_lsp.h lg_nivel8.h lg_nivel9.h lg_nivel10.h terminal_pj.h
	$(CC_HOST) $(CFLAGS_HOST) -o lg lg.c $(LDFLAGS_HOST)

compilar-linux:
	gcc -O2 -DPJ_HAS_EVAL_LINEA -o lg lg.c -lncurses -lcurl -lsqlite3 -lm

compilar-macos:
	clang -O2 -DPJ_HAS_EVAL_LINEA -o lg lg.c -lncurses -lcurl -lsqlite3 -lm

compilar-windows: lg.c lg_extras.h lg_mejoras.h lg_crypto.h lg_nivel6.h lg_nivel7.h lg_lsp.h lg_nivel8.h lg_nivel9.h lg_nivel10.h terminal_pj.h
	$(CC_WIN) $(CFLAGS_HOST) -o lg.exe lg.c $(LDFLAGS_WIN)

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
