#ifndef LG_DYNARRAY_H
#define LG_DYNARRAY_H

#include <stdlib.h>
#include <string.h>

/* ------------------------------------------------------------------
 * Dynamic Array generico para PJScript.
 * Almacena elementos de tamano fijo en un buffer contiguo.
 * Reemplaza arreglos estaticos como funcs[MAXF], scopes[MAX_SCOPES].
 * ------------------------------------------------------------------ */
typedef struct {
    void   *data;        /* buffer contiguo */
    size_t  elem_size;   /* bytes por elemento */
    size_t  count;       /* elementos usados */
    size_t  cap;         /* capacidad actual */
} LgDynArray;

/* Crea un dynamic array con capacidad inicial. */
static LgDynArray *lg_da_crear(size_t elem_size, size_t cap_inicial) {
    LgDynArray *da = (LgDynArray *)malloc(sizeof(LgDynArray));
    if (!da) return NULL;
    if (cap_inicial == 0) cap_inicial = 8;
    da->data = malloc(elem_size * cap_inicial);
    if (!da->data) { free(da); return NULL; }
    da->elem_size = elem_size;
    da->count = 0;
    da->cap = cap_inicial;
    return da;
}

/* Redimensiona la capacidad (interna). */
static __attribute__((unused)) int lg_da_asegurar(LgDynArray *da, size_t n) {
    if (!da) return -1;
    if (n <= da->cap) return 0;
    size_t nueva = da->cap ? da->cap : 8;
    while (nueva < n) nueva *= 2;
    void *tmp = realloc(da->data, da->elem_size * nueva);
    if (!tmp) return -1;
    da->data = tmp;
    da->cap = nueva;
    return 0;
}

/* Agrega un elemento al final. */
static __attribute__((unused)) int lg_da_agregar(LgDynArray *da, const void *elem) {
    if (!da || !elem) return -1;
    if (lg_da_asegurar(da, da->count + 1) != 0) return -1;
    memcpy((char *)da->data + da->count * da->elem_size, elem, da->elem_size);
    da->count++;
    return 0;
}

/* Obtiene puntero al elemento idx (NULL si fuera de rango). */
static __attribute__((unused)) void *lg_da_obtener(LgDynArray *da, size_t idx) {
    if (!da || idx >= da->count) return NULL;
    return (char *)da->data + idx * da->elem_size;
}

/* Asigna elemento en idx (extiende si es necesario). */
static __attribute__((unused)) int lg_da_asignar(LgDynArray *da, size_t idx, const void *elem) {
    if (!da || !elem) return -1;
    if (idx >= da->count) {
        if (lg_da_asegurar(da, idx + 1) != 0) return -1;
        /* Rellenar huecos con ceros */
        if (idx > da->count)
            memset((char *)da->data + da->count * da->elem_size, 0,
                   (idx - da->count) * da->elem_size);
        da->count = idx + 1;
    }
    memcpy((char *)da->data + idx * da->elem_size, elem, da->elem_size);
    return 0;
}

/* Elimina el ultimo elemento. */
static __attribute__((unused)) void lg_da_pop(LgDynArray *da) {
    if (da && da->count > 0) da->count--;
}

/* Libera el array y su buffer. */
static __attribute__((unused)) void lg_da_liberar(LgDynArray *da) {
    if (!da) return;
    free(da->data);
    free(da);
}

/* Macros de conveniencia para acceso tipado */
#define LG_DA_GET(da, type, idx) ((type *)lg_da_obtener((da), (idx)))
#define LG_DA_COUNT(da) ((da) ? (da)->count : 0)

#endif /* LG_DYNARRAY_H */
