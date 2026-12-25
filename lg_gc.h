#pragma GCC diagnostic ignored "-Wunused-function"
#ifndef LG_GC_H
#define LG_GC_H

#include <stdlib.h>
#include <string.h>
#include <stdint.h>

/* ------------------------------------------------------------------
 * GC Mark-and-Sweep ligero para PJScript.
 * Gestiona strings, listas y diccionarios de Valor.
 * Las asignaciones pasan por lg_gc_malloc / lg_gc_strdup.
 * val_free se vuelve seguro (no-op): el GC libera los no alcanzables.
 * ------------------------------------------------------------------ */

typedef enum { LG_GC_STR, LG_GC_LISTA, LG_GC_DICT, LG_GC_CLAVES } LgGcTipo;

typedef struct LgGcHdr {
    LgGcTipo tipo;
    int marcado;
    struct LgGcHdr *sig;
    size_t size;
} LgGcHdr;

static LgGcHdr *lg_gc_lista = NULL;

/* Reserva memoria gestionada por el GC. */
static void *lg_gc_malloc(size_t size) {
    LgGcHdr *h = (LgGcHdr *)malloc(sizeof(LgGcHdr) + size);
    if (!h) return NULL;
    h->tipo = LG_GC_STR;
    h->marcado = 0;
    h->sig = lg_gc_lista;
    h->size = size;
    lg_gc_lista = h;
    return (void *)(h + 1);
}

static char *lg_gc_strdup(const char *s) {
    if (!s) s = "";
    size_t n = strlen(s) + 1;
    char *p = (char *)lg_gc_malloc(n);
    if (p) memcpy(p, s, n);
    return p;
}

/* Obtiene la cabecera a partir del puntero de usuario. */
static int lg_gc_es_gestionado(void *p) {
    if (!p) return 0;
    for (LgGcHdr *h = lg_gc_lista; h; h = h->sig) {
        if ((void *)(h + 1) == p) return 1;
    }
    return 0;
}
static LgGcHdr *lg_gc_hdr(void *p) {
    if (!p || !lg_gc_es_gestionado(p)) return NULL;
    return ((LgGcHdr *)p) - 1;
}

/* Marcado recursivo de un Valor. */
/* Forward declaration para evitar include circular. */
typedef struct { int tipo; } ValorFwd;

/* Se define en lg.c como funcion externa. */
void lg_gc_marcar_valor(void *v);

/* Recolecta: marca roots (provisto por lg.c via callback) y barre. */
static void (*lg_gc_marcar_roots)(void) = NULL;

static void lg_gc_collect(void) {
    /* 1. Desmarcar todo */
    for (LgGcHdr *h = lg_gc_lista; h; h = h->sig) h->marcado = 0;
    /* 2. Marcar roots */
    if (lg_gc_marcar_roots) lg_gc_marcar_roots();
    /* 3. Barrer */
    LgGcHdr **pp = &lg_gc_lista;
    while (*pp) {
        if (!(*pp)->marcado) {
            LgGcHdr *dead = *pp;
            *pp = dead->sig;
            free(dead);
        } else {
            pp = &(*pp)->sig;
        }
    }
}

#endif /* LG_GC_H */
