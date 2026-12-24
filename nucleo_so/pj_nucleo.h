#ifndef PJ_NUCLEO_H
#define PJ_NUCLEO_H

#include <stdint.h>

#define PJ_COM1 0x3F8u
#define PJ_VGA_TEXT 0xB8000u

static inline void escribir_puerto8(uint16_t puerto, uint8_t valor) {
    __asm__ volatile ("outb %0, %1" : : "a"(valor), "Nd"(puerto));
}

static inline uint8_t leer_puerto8(uint16_t puerto) {
    uint8_t ret;
    __asm__ volatile ("inb %1, %0" : "=a"(ret) : "Nd"(puerto));
    return ret;
}

typedef struct {
    void (*imprimir)(const char *msg);
    void (*panico)(const char *motivo);
    uint8_t (*leer_puerto)(uint16_t puerto);
    void (*escribir_puerto)(uint16_t puerto, uint8_t valor);
} PJNucleoAPI;

void pj_serie_iniciar(void);
void pj_serie_escribir(char c);
void pj_vga_limpiar(uint8_t atributo);
void pj_vga_escribir_cadena(const char *s, uint8_t atributo);
void pj_imprimir_nucleo(const char *msg);
void pj_panico(const char *motivo) __attribute__((noreturn));

#endif
