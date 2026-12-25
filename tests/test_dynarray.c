#include <stdio.h>
#include <string.h>
#include "lg_dynarray.h"

/* Ejemplo: migracion de Func funcs[MAXF] */
typedef struct { char nombre[32]; int aridad; } Func;

int main(void) {
    /* Antes: Func funcs[100]; int nfuncs = 0; */
    /* Despues: */
    LgDynArray *funcs = lg_da_crear(sizeof(Func), 16);
    if (!funcs) { fprintf(stderr, "sin memoria\n"); return 1; }

    Func f1; strcpy(f1.nombre, "sumar"); f1.aridad = 2;
    Func f2; strcpy(f2.nombre, "restar"); f2.aridad = 2;
    lg_da_agregar(funcs, &f1);
    lg_da_agregar(funcs, &f2);

    /* Redimension dinamica: agregar 200 funciones mas */
    for (int i = 0; i < 200; i++) {
        Func f; snprintf(f.nombre, sizeof(f.nombre), "f%d", i); f.aridad = 1;
        if (lg_da_agregar(funcs, &f) != 0) { fprintf(stderr, "fallo agregar\n"); return 1; }
    }

    printf("total funciones: %zu\n", LG_DA_COUNT(funcs));
    Func *p = LG_DA_GET(funcs, Func, 0);
    printf("primera: %s/%d\n", p->nombre, p->aridad);
    Func *q = LG_DA_GET(funcs, Func, 201);
    printf("ultima: %s/%d\n", q->nombre, q->aridad);

    lg_da_liberar(funcs);
    printf("OK: dynamic array funciona\n");
    return 0;
}
