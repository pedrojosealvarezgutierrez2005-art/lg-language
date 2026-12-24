#include "pj_nucleo.h"

static uint16_t vga_cursor = 0;

static int serie_lista_tx(void) {
    return (leer_puerto8(PJ_COM1 + 5) & 0x20u) != 0;
}

void pj_serie_iniciar(void) {
    escribir_puerto8(PJ_COM1 + 1, 0x00);
    escribir_puerto8(PJ_COM1 + 3, 0x80);
    escribir_puerto8(PJ_COM1 + 0, 0x03);
    escribir_puerto8(PJ_COM1 + 1, 0x00);
    escribir_puerto8(PJ_COM1 + 3, 0x03);
    escribir_puerto8(PJ_COM1 + 2, 0xC7);
    escribir_puerto8(PJ_COM1 + 4, 0x0B);
}

void pj_serie_escribir(char c) {
    if (c == '\n') pj_serie_escribir('\r');
    while (!serie_lista_tx()) { }
    escribir_puerto8(PJ_COM1, (uint8_t)c);
}

void pj_vga_limpiar(uint8_t atributo) {
    volatile uint16_t *vga = (volatile uint16_t *)(uintptr_t)PJ_VGA_TEXT;
    uint16_t celda = ((uint16_t)atributo << 8) | (uint8_t)' ';
    for (uint16_t i = 0; i < 80u * 25u; i++) {
        vga[i] = celda;
    }
    vga_cursor = 0;
}

void pj_vga_escribir_cadena(const char *s, uint8_t atributo) {
    volatile uint16_t *vga = (volatile uint16_t *)(uintptr_t)PJ_VGA_TEXT;
    for (const char *p = s; *p; p++) {
        if (*p == '\n') {
            vga_cursor = (uint16_t)(((vga_cursor / 80u) + 1u) * 80u);
        } else {
            vga[vga_cursor++] = ((uint16_t)atributo << 8) | (uint8_t)*p;
        }
        if (vga_cursor >= 80u * 25u) vga_cursor = 0;
    }
}

void pj_imprimir_nucleo(const char *msg) {
    pj_vga_escribir_cadena(msg, 0x0F);
    for (const char *p = msg; *p; p++) {
        pj_serie_escribir(*p);
    }
}

void pj_panico(const char *motivo) {
    pj_imprimir_nucleo("\n[PANICO PJScript] ");
    pj_imprimir_nucleo(motivo);
    pj_imprimir_nucleo("\nSistema detenido.\n");
    for (;;) {
        __asm__ volatile ("cli; hlt");
    }
}

static void ejecutar_bytecode_arranque(const PJNucleoAPI *api) {
    api->imprimir("VM freestanding lista (sin libc).\n");
}

void kmain(uint32_t magic, uint32_t info_addr) {
    (void)info_addr;
    pj_serie_iniciar();
    pj_vga_limpiar(0x07);

    pj_imprimir_nucleo("PJScript SO - nucleo minimo iniciado\n");
    if (magic != 0x2BADB002u) {
        pj_panico("cabecera Multiboot invalida");
    }

    PJNucleoAPI api = {
        .imprimir = pj_imprimir_nucleo,
        .panico = pj_panico,
        .leer_puerto = leer_puerto8,
        .escribir_puerto = escribir_puerto8
    };
    ejecutar_bytecode_arranque(&api);

    for (;;) {
        __asm__ volatile ("hlt");
    }
}
