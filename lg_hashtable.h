#ifndef LG_HASHTABLE_H
#define LG_HASHTABLE_H

#include <stdlib.h>
#include <stdint.h>
#include <string.h>

typedef struct LgHtEntry {
    char *clave;
    /* Valor almacenado (copiado) */
    void *valor; /* puntero a Valor (se gestiona externamente) */
    struct LgHtEntry *sig;
} LgHtEntry;

typedef struct {
    LgHtEntry **buckets;
    size_t nbuckets;
    size_t count;
} LgHashTable;

static unsigned long lg_ht_hash(const char *s) {
    unsigned long h = 5381;
    while (*s) h = ((h << 5) + h) + (unsigned char)*s++;
    return h;
}

static LgHashTable *lg_ht_crear(size_t nbuckets) {
    if (nbuckets == 0) nbuckets = 64;
    LgHashTable *ht = (LgHashTable *)calloc(1, sizeof(LgHashTable));
    if (!ht) return NULL;
    ht->buckets = (LgHtEntry **)calloc(nbuckets, sizeof(LgHtEntry *));
    if (!ht->buckets) { free(ht); return NULL; }
    ht->nbuckets = nbuckets;
    ht->count = 0;
    return ht;
}

static LgHtEntry *lg_ht_buscar(LgHashTable *ht, const char *clave) {
    if (!ht || !clave) return NULL;
    unsigned long h = lg_ht_hash(clave) % ht->nbuckets;
    for (LgHtEntry *e = ht->buckets[h]; e; e = e->sig)
        if (!strcmp(e->clave, clave)) return e;
    return NULL;
}

static __attribute__((unused)) int lg_ht_set(LgHashTable *ht, const char *clave, void *valor) {
    if (!ht || !clave) return -1;
    LgHtEntry *e = lg_ht_buscar(ht, clave);
    if (e) { e->valor = valor; return 0; }
    if (ht->count >= ht->nbuckets * 2) {
        /* redimensionar */
        size_t nn = ht->nbuckets * 2;
        LgHtEntry **nb = (LgHtEntry **)calloc(nn, sizeof(LgHtEntry *));
        if (!nb) return -1;
        for (size_t i = 0; i < ht->nbuckets; i++) {
            for (LgHtEntry *e2 = ht->buckets[i]; e2; ) {
                LgHtEntry *nxt = e2->sig;
                unsigned long nh = lg_ht_hash(e2->clave) % nn;
                e2->sig = nb[nh];
                nb[nh] = e2;
                e2 = nxt;
            }
        }
        free(ht->buckets);
        ht->buckets = nb;
        ht->nbuckets = nn;
    }
    unsigned long h = lg_ht_hash(clave) % ht->nbuckets;
    e = (LgHtEntry *)malloc(sizeof(LgHtEntry));
    if (!e) return -1;
    e->clave = strdup(clave);
    e->valor = valor;
    e->sig = ht->buckets[h];
    ht->buckets[h] = e;
    ht->count++;
    return 0;
}

static __attribute__((unused)) void *lg_ht_get(LgHashTable *ht, const char *clave) {
    LgHtEntry *e = lg_ht_buscar(ht, clave);
    return e ? e->valor : NULL;
}

static __attribute__((unused)) int lg_ht_eliminar(LgHashTable *ht, const char *clave) {
    if (!ht || !clave) return -1;
    unsigned long h = lg_ht_hash(clave) % ht->nbuckets;
    LgHtEntry **pp = &ht->buckets[h];
    while (*pp) {
        if (!strcmp((*pp)->clave, clave)) {
            LgHtEntry *dead = *pp;
            *pp = dead->sig;
            free(dead->clave);
            free(dead);
            ht->count--;
            return 0;
        }
        pp = &(*pp)->sig;
    }
    return -1;
}

static __attribute__((unused)) void lg_ht_liberar(LgHashTable *ht, void (*free_val)(void *)) {
    if (!ht) return;
    for (size_t i = 0; i < ht->nbuckets; i++) {
        for (LgHtEntry *e = ht->buckets[i]; e; ) {
            LgHtEntry *nxt = e->sig;
            if (free_val) free_val(e->valor);
            free(e->clave);
            free(e);
            e = nxt;
        }
    }
    free(ht->buckets);
    free(ht);
}

static __attribute__((unused)) size_t lg_ht_count(LgHashTable *ht) { return ht ? ht->count : 0; }

/* Iteracion */
typedef struct { LgHashTable *ht; size_t bucket; LgHtEntry *entry; } LgHtIter;
static __attribute__((unused)) void lg_ht_iter_inicio(LgHtIter *it, LgHashTable *ht) {
    it->ht = ht; it->bucket = 0; it->entry = NULL;
    if (ht) {
        while (it->bucket < ht->nbuckets && !ht->buckets[it->bucket]) it->bucket++;
        if (it->bucket < ht->nbuckets) it->entry = ht->buckets[it->bucket];
    }
}
static __attribute__((unused)) int lg_ht_iter_siguiente(LgHtIter *it, const char **clave, void **valor) {
    if (!it->ht || !it->entry) return 0;
    *clave = it->entry->clave;
    *valor = it->entry->valor;
    it->entry = it->entry->sig;
    if (!it->entry) {
        it->bucket++;
        while (it->bucket < it->ht->nbuckets && !it->ht->buckets[it->bucket]) it->bucket++;
        if (it->bucket < it->ht->nbuckets) it->entry = it->ht->buckets[it->bucket];
    }
    return 1;
}

#endif /* LG_HASHTABLE_H */
