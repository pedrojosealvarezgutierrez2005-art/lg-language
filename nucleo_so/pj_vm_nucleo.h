#ifndef PJ_VM_NUCLEO_H
#define PJ_VM_NUCLEO_H

#include <stdint.h>
#include "pj_nucleo.h"

#define PJ_VM_PILA_MAX 64

typedef enum {
    PJ_OP_CONST = 1,
    PJ_OP_SUMAR,
    PJ_OP_RESTAR,
    PJ_OP_IMPRIMIR_STR,
    PJ_OP_IMPRIMIR_U32,
    PJ_OP_PUERTO8_ESCR,
    PJ_OP_ALTO
} PJOpNucleo;

typedef struct {
    const uint8_t *codigo;
    uint32_t len_codigo;
    const uint32_t *constantes;
    uint32_t n_constantes;
    const char *const *cadenas;
    uint32_t n_cadenas;
} PJChunkEstatico;

static void pj_vm_imprimir_u32_simple(const PJNucleoAPI *api, uint32_t v) {
    char buf[12];
    int i = 0;
    if (v == 0) {
        buf[i++] = '0';
    } else {
        char tmp[12];
        int t = 0;
        while (v > 0 && t < 11) {
            tmp[t++] = (char)('0' + (v % 10u));
            v /= 10u;
        }
        while (t > 0) buf[i++] = tmp[--t];
    }
    buf[i++] = '\n';
    buf[i] = '\0';
    api->imprimir(buf);
}

static int pj_vm_ejecutar_estatico(const PJChunkEstatico *chunk, const PJNucleoAPI *api) {
    if (!chunk || !chunk->codigo || !api) return -1;

    uint32_t pila[PJ_VM_PILA_MAX];
    int sp = 0;
    uint32_t ip = 0;

    while (ip < chunk->len_codigo) {
        uint8_t op = chunk->codigo[ip++];
        switch (op) {
            case PJ_OP_CONST: {
                if (ip >= chunk->len_codigo || sp < 0 || sp >= PJ_VM_PILA_MAX) {
                    api->panico("VM: desborde en PJ_OP_CONST");
                }
                uint8_t idx = chunk->codigo[ip++];
                if (idx >= chunk->n_constantes) {
                    api->panico("VM: indice de constante invalido");
                }
                pila[sp++] = chunk->constantes[idx];
                break;
            }
            case PJ_OP_SUMAR: {
                if (sp < 2) api->panico("VM: pila insuficiente en PJ_OP_SUMAR");
                uint32_t b = pila[--sp];
                uint32_t a = pila[--sp];
                pila[sp++] = a + b;
                break;
            }
            case PJ_OP_RESTAR: {
                if (sp < 2) api->panico("VM: pila insuficiente en PJ_OP_RESTAR");
                uint32_t b = pila[--sp];
                uint32_t a = pila[--sp];
                pila[sp++] = a - b;
                break;
            }
            case PJ_OP_IMPRIMIR_STR: {
                if (ip >= chunk->len_codigo) api->panico("VM: falta operando en IMPRIMIR_STR");
                uint8_t idx = chunk->codigo[ip++];
                if (idx >= chunk->n_cadenas || !chunk->cadenas[idx]) {
                    api->panico("VM: cadena invalida");
                }
                api->imprimir(chunk->cadenas[idx]);
                break;
            }
            case PJ_OP_IMPRIMIR_U32: {
                if (sp < 1) api->panico("VM: pila vacia en IMPRIMIR_U32");
                pj_vm_imprimir_u32_simple(api, pila[--sp]);
                break;
            }
            case PJ_OP_PUERTO8_ESCR: {
                if (ip + 1 >= chunk->len_codigo || sp < 1) {
                    api->panico("VM: operandos invalidos en PUERTO8_ESCR");
                }
                uint16_t puerto = (uint16_t)chunk->codigo[ip] | ((uint16_t)chunk->codigo[ip + 1] << 8);
                ip += 2;
                uint8_t val = (uint8_t)(pila[--sp] & 0xFFu);
                api->escribir_puerto(puerto, val);
                break;
            }
            case PJ_OP_ALTO:
                return 0;
            default:
                api->panico("VM: opcode desconocido");
        }
    }
    return 0;
}

#endif
