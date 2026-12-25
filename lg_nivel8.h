/* =====================================================================
 * LG / PJScript - Modulo "nivel 8" (lg_nivel8.h)
 * Se incluye en lg.c despues de lg_nivel7.h, antes de llamar_funcion().
 * Motores propios, en C, sin lenguajes ni bibliotecas externas:
 *   - Compilador de .pj a bytecode (formato en memoria y LGBYT1 portable)
 *   - VM propia con pila, marcos, funciones, recursion y listas
 *   - Recolector de memoria mark-sweep propio (gc)
 * ===================================================================== */
#ifndef LG_NIVEL8_H
#define LG_NIVEL8_H

#include <stdint.h>
#include <stdarg.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <ctype.h>
#include <setjmp.h>

#define LG8_STACK_MAX 4096
#define LG8_MAX_MARCOS 256
#define LG8_MAX_GLOBALES 256
#define LG8_MAX_FNS 64
#define LG8_MAX_CONST 1024
#define LG8_MAX_LOCALES 32
#define LG8_MAX_PARAMS 8
#define LG8_MAX_CODIGO 65535
#define LG8_MAX_MODULOS 16
#define LG8_MAX_ARGS 8
#define LG8_MAX_PASOS 20000000L
#define LG8_MAX_CLASES 32
#define LG8_MAX_METODOS 32
#define LG8_MAX_TRY 16
#define LG8_GC_UMBRAL_INICIAL (64 * 1024)

/* ---------------------------------------------------------------------
 * 1) Valores y objetos administrados por el recolector
 * ------------------------------------------------------------------- */
typedef enum { LG8_T_NULO = 0, LG8_T_NUM = 1, LG8_T_OBJ = 2 } Lg8TipoValor;
typedef enum { LG8_OBJ_TEXTO = 0, LG8_OBJ_LISTA = 1, LG8_OBJ_FN = 2, LG8_OBJ_MODULO = 3,
               LG8_OBJ_DICT = 4, LG8_OBJ_CLASE = 5, LG8_OBJ_INSTANCIA = 6, LG8_OBJ_ADN = 7 } Lg8TipoObj;

typedef struct Lg8Obj {
    Lg8TipoObj tipo;
    unsigned char marcado;
    struct Lg8Obj *sig;
} Lg8Obj;

typedef struct {
    unsigned char tipo;
    double num;
    Lg8Obj *obj;
} Lg8Valor;

typedef struct {
    Lg8Obj obj;
    char *datos;
    int largo;
} Lg8Texto;

typedef struct {
    Lg8Obj obj;
    Lg8Valor *items;
    int n;
    int cap;
} Lg8Lista;

typedef struct {
    Lg8Obj obj;
    char nombre[32];
    int aridad;
    int nlocales;
    int inicio;
    int fin;
} Lg8Fn;

typedef struct {
    char *clave;
    int largo;
    Lg8Valor val;
} Lg8Par;

typedef struct {
    Lg8Obj obj;
    Lg8Par *pares;
    int n;
    int cap;
} Lg8Dict;

typedef struct {
    Lg8Obj obj;
    char nombre[32];
    Lg8Fn *metodos[LG8_MAX_METODOS];
    char mnombre[LG8_MAX_METODOS][32];
    int nmetodos;
} Lg8Clase;

typedef struct {
    Lg8Obj obj;
    Lg8Clase *clase;
    Lg8Dict *campos;
} Lg8Instancia;

typedef struct {
    Lg8Obj obj;
    unsigned char *codigo;
    int ncodigo;
    int capcodigo;
    int *lineas;
    Lg8Valor *consts;
    int nconst;
    Lg8Fn **fns;
    int nfns;
    char gnombre[LG8_MAX_GLOBALES][32];
    int nglob;
    int inicio_main;
    Lg8Clase **clases;
    int nclases;
    char origen[160];
} Lg8Modulo;

typedef struct {
    Lg8Obj *cabeza;
    size_t bytes;
    size_t umbral;
    int objetos;
    int recolecciones;
    int liberados;
    int pausa;
} Lg8GC;

static Lg8GC lg8_gc = {NULL, 0, LG8_GC_UMBRAL_INICIAL, 0, 0, 0, 0};
static Lg8Modulo *lg8_modulos[LG8_MAX_MODULOS];

static void lg8_descontar(size_t n) {
    if (n > lg8_gc.bytes) lg8_gc.bytes = 0;
    else lg8_gc.bytes -= n;
}

static void *lg8_memoria(size_t n) {
    void *m = calloc(1, n ? n : 1);
    if (!m) {
        fprintf(stderr, "VM: sin memoria\n");
        exit(1);
    }
    return m;
}

static Lg8Obj *lg8_obj_nuevo(Lg8TipoObj tipo, size_t tam) {
    Lg8Obj *o = (Lg8Obj *)lg8_memoria(tam);
    o->tipo = tipo;
    o->marcado = 0;
    o->sig = lg8_gc.cabeza;
    lg8_gc.cabeza = o;
    lg8_gc.objetos++;
    lg8_gc.bytes += tam;
    return o;
}

static Lg8Valor lg8_val_nulo(void) {
    Lg8Valor v;
    v.tipo = LG8_T_NULO;
    v.num = 0;
    v.obj = NULL;
    return v;
}

static Lg8Valor lg8_val_num(double n) {
    Lg8Valor v = lg8_val_nulo();
    v.tipo = LG8_T_NUM;
    v.num = n;
    return v;
}

static Lg8Valor lg8_val_obj(Lg8Obj *o) {
    Lg8Valor v = lg8_val_nulo();
    v.tipo = LG8_T_OBJ;
    v.obj = o;
    return v;
}

static int lg8_es_texto(Lg8Valor v) {
    return v.tipo == LG8_T_OBJ && v.obj && v.obj->tipo == LG8_OBJ_TEXTO;
}

static int lg8_es_lista(Lg8Valor v) {
    return v.tipo == LG8_T_OBJ && v.obj && v.obj->tipo == LG8_OBJ_LISTA;
}

static int lg8_es_dict(Lg8Valor v) {
    return v.tipo == LG8_T_OBJ && v.obj && v.obj->tipo == LG8_OBJ_DICT;
}

static int lg8_es_instancia(Lg8Valor v) {
    return v.tipo == LG8_T_OBJ && v.obj && v.obj->tipo == LG8_OBJ_INSTANCIA;
}

static int lg8_es_adn(Lg8Valor v) {
    return v.tipo == LG8_T_OBJ && v.obj && v.obj->tipo == LG8_OBJ_ADN;
}

static Lg8Texto *lg8_nuevo_adn(const char *s, int largo) {
    Lg8Texto *t = (Lg8Texto *)lg8_obj_nuevo(LG8_OBJ_ADN, sizeof(Lg8Texto));
    t->datos = (char *)malloc((size_t)largo + 1);
    if (!t->datos) { fprintf(stderr, "VM: sin memoria\n"); exit(1); }
    if (s && largo > 0) memcpy(t->datos, s, (size_t)largo);
    t->datos[largo] = 0;
    t->largo = largo;
    lg8_gc.bytes += (size_t)largo + 1;
    return t;
}

static int lg8_verdad(Lg8Valor v) {
    if (v.tipo == LG8_T_NUM) return v.num != 0.0;
    if (v.tipo == LG8_T_OBJ && v.obj) {
        if (v.obj->tipo == LG8_OBJ_TEXTO) return ((Lg8Texto *)v.obj)->largo > 0;
        if (v.obj->tipo == LG8_OBJ_LISTA) return ((Lg8Lista *)v.obj)->n > 0;
        if (v.obj->tipo == LG8_OBJ_DICT) return ((Lg8Dict *)v.obj)->n > 0;
        return 1;
    }
    return 0;
}

static Lg8Texto *lg8_nuevo_texto(const char *s, int largo) {
    Lg8Texto *t;
    if (largo < 0) largo = 0;
    t = (Lg8Texto *)lg8_obj_nuevo(LG8_OBJ_TEXTO, sizeof(Lg8Texto));
    t->datos = (char *)malloc((size_t)largo + 1);
    if (!t->datos) {
        fprintf(stderr, "VM: sin memoria\n");
        exit(1);
    }
    if (s && largo > 0) memcpy(t->datos, s, (size_t)largo);
    t->datos[largo] = 0;
    t->largo = largo;
    lg8_gc.bytes += (size_t)largo + 1;
    return t;
}

static Lg8Texto *lg8_texto_cstr(const char *s) {
    if (!s) s = "";
    return lg8_nuevo_texto(s, (int)strlen(s));
}

static Lg8Lista *lg8_nueva_lista(int cap) {
    Lg8Lista *l = (Lg8Lista *)lg8_obj_nuevo(LG8_OBJ_LISTA, sizeof(Lg8Lista));
    l->n = 0;
    l->cap = cap > 0 ? cap : 0;
    l->items = NULL;
    if (l->cap > 0) {
        l->items = (Lg8Valor *)calloc((size_t)l->cap, sizeof(Lg8Valor));
        if (!l->items) {
            fprintf(stderr, "VM: sin memoria\n");
            exit(1);
        }
    }
    return l;
}

static void lg8_lista_agregar(Lg8Lista *l, Lg8Valor v) {
    if (l->n >= l->cap) {
        int nc = l->cap ? l->cap * 2 : 4;
        Lg8Valor *ni = (Lg8Valor *)realloc(l->items, (size_t)nc * sizeof(Lg8Valor));
        if (!ni) {
            fprintf(stderr, "VM: sin memoria\n");
            exit(1);
        }
        l->items = ni;
        l->cap = nc;
    }
    l->items[l->n++] = v;
}

static Lg8Dict *lg8_nuevo_dict(int cap) {
    Lg8Dict *d = (Lg8Dict *)lg8_obj_nuevo(LG8_OBJ_DICT, sizeof(Lg8Dict));
    d->n = 0;
    d->cap = cap > 0 ? cap : 0;
    d->pares = NULL;
    if (d->cap > 0) {
        d->pares = (Lg8Par *)calloc((size_t)d->cap, sizeof(Lg8Par));
        if (!d->pares) {
            fprintf(stderr, "VM: sin memoria\n");
            exit(1);
        }
    }
    return d;
}

static int lg8_dict_buscar(Lg8Dict *d, const char *clave, int largo) {
    int i;
    for (i = 0; i < d->n; i++)
        if (d->pares[i].largo == largo &&
            (largo == 0 || memcmp(d->pares[i].clave, clave, (size_t)largo) == 0)) return i;
    return -1;
}

static void lg8_dict_poner(Lg8Dict *d, const char *clave, int largo, Lg8Valor v) {
    int i;
    if (!clave) {
        clave = "";
        largo = 0;
    }
    if (largo < 0) largo = 0;
    i = lg8_dict_buscar(d, clave, largo);
    if (i >= 0) {
        d->pares[i].val = v;
        return;
    }
    if (d->n >= d->cap) {
        int nc = d->cap ? d->cap * 2 : 4;
        Lg8Par *np = (Lg8Par *)realloc(d->pares, (size_t)nc * sizeof(Lg8Par));
        if (!np) {
            fprintf(stderr, "VM: sin memoria\n");
            exit(1);
        }
        d->pares = np;
        d->cap = nc;
    }
    d->pares[d->n].clave = (char *)malloc((size_t)largo + 1);
    if (!d->pares[d->n].clave) {
        fprintf(stderr, "VM: sin memoria\n");
        exit(1);
    }
    if (largo > 0) memcpy(d->pares[d->n].clave, clave, (size_t)largo);
    d->pares[d->n].clave[largo] = 0;
    d->pares[d->n].largo = largo;
    d->pares[d->n].val = v;
    d->n++;
    lg8_gc.bytes += (size_t)largo + 1 + sizeof(Lg8Par) + sizeof(char *);
}

static Lg8Clase *lg8_nueva_clase(const char *nombre) {
    Lg8Clase *cl = (Lg8Clase *)lg8_obj_nuevo(LG8_OBJ_CLASE, sizeof(Lg8Clase));
    snprintf(cl->nombre, sizeof(cl->nombre), "%s", nombre ? nombre : "");
    cl->nmetodos = 0;
    return cl;
}

static void lg8_clase_metodo(Lg8Clase *cl, const char *nombre, Lg8Fn *fn) {
    if (!cl || cl->nmetodos >= LG8_MAX_METODOS) return;
    snprintf(cl->mnombre[cl->nmetodos], sizeof(cl->mnombre[0]), "%s", nombre ? nombre : "");
    cl->metodos[cl->nmetodos] = fn;
    cl->nmetodos++;
}

static Lg8Fn *lg8_clase_buscar_metodo(Lg8Clase *cl, const char *nombre) {
    int i;
    if (!cl) return NULL;
    for (i = 0; i < cl->nmetodos; i++)
        if (cl->metodos[i] && !strcmp(cl->mnombre[i], nombre)) return cl->metodos[i];
    return NULL;
}

static Lg8Clase *lg8_modulo_buscar_clase(Lg8Modulo *m, const char *nombre) {
    int i;
    if (!m) return NULL;
    for (i = 0; i < m->nclases; i++)
        if (m->clases[i] && !strcmp(m->clases[i]->nombre, nombre)) return m->clases[i];
    return NULL;
}

static Lg8Instancia *lg8_nueva_instancia(Lg8Clase *cl) {
    Lg8Instancia *in = (Lg8Instancia *)lg8_obj_nuevo(LG8_OBJ_INSTANCIA, sizeof(Lg8Instancia));
    in->clase = cl;
    in->campos = lg8_nuevo_dict(0);
    return in;
}

static Lg8Dict *lg8_dict_de_valor(Lg8Valor v) {
    if (v.tipo == LG8_T_OBJ && v.obj) {
        if (v.obj->tipo == LG8_OBJ_DICT) return (Lg8Dict *)v.obj;
        if (v.obj->tipo == LG8_OBJ_INSTANCIA) return ((Lg8Instancia *)v.obj)->campos;
    }
    return NULL;
}

/* ---------------------------------------------------------------------
 * 2) Buffer de texto interno y utilidades de valores
 * ------------------------------------------------------------------- */
typedef struct {
    char *d;
    size_t n;
    size_t cap;
} Lg8Buf;

static void lg8_buf_reserva(Lg8Buf *b, size_t extra) {
    if (b->n + extra + 1 > b->cap) {
        size_t nc = b->cap ? b->cap * 2 : 64;
        char *nd;
        while (nc < b->n + extra + 1) nc *= 2;
        nd = (char *)realloc(b->d, nc);
        if (!nd) return;
        b->d = nd;
        b->cap = nc;
    }
}

static void lg8_buf_addn(Lg8Buf *b, const char *s, size_t n) {
    lg8_buf_reserva(b, n);
    if (!b->d) return;
    if (n > 0) memcpy(b->d + b->n, s, n);
    b->n += n;
    b->d[b->n] = 0;
}

static void lg8_buf_addc(Lg8Buf *b, char c) {
    lg8_buf_addn(b, &c, 1);
}

static void lg8_buf_printf(Lg8Buf *b, const char *fmt, ...) {
    char tmp[256];
    va_list ap;
    int k;
    va_start(ap, fmt);
    k = vsnprintf(tmp, sizeof(tmp), fmt, ap);
    va_end(ap);
    if (k > 0) lg8_buf_addn(b, tmp, (size_t)(k < (int)sizeof(tmp) ? k : (int)sizeof(tmp) - 1));
}

static void lg8_fmt_valor(Lg8Buf *b, Lg8Valor v) {
    if (v.tipo == LG8_T_NULO) {
        lg8_buf_addn(b, "nulo", 4);
    } else if (v.tipo == LG8_T_NUM) {
        char t[64];
        snprintf(t, sizeof(t), "%.12g", v.num);
        lg8_buf_addn(b, t, strlen(t));
    } else if (v.tipo == LG8_T_OBJ && v.obj) {
        if (v.obj->tipo == LG8_OBJ_TEXTO || v.obj->tipo == LG8_OBJ_ADN) {
            Lg8Texto *t = (Lg8Texto *)v.obj;
            lg8_buf_addn(b, t->datos, (size_t)t->largo);
        } else if (v.obj->tipo == LG8_OBJ_LISTA) {
            Lg8Lista *l = (Lg8Lista *)v.obj;
            int i;
            lg8_buf_addc(b, '[');
            for (i = 0; i < l->n; i++) {
                if (i > 0) lg8_buf_addn(b, ", ", 2);
                lg8_fmt_valor(b, l->items[i]);
            }
            lg8_buf_addc(b, ']');
        } else if (v.obj->tipo == LG8_OBJ_DICT || v.obj->tipo == LG8_OBJ_INSTANCIA) {
            Lg8Dict *d = lg8_dict_de_valor(v);
            int i;
            lg8_buf_addc(b, '{');
            for (i = 0; i < d->n; i++) {
                if (i > 0) lg8_buf_addn(b, ", ", 2);
                lg8_buf_addn(b, d->pares[i].clave, (size_t)d->pares[i].largo);
                lg8_buf_addn(b, ": ", 2);
                lg8_fmt_valor(b, d->pares[i].val);
            }
            lg8_buf_addc(b, '}');
        } else if (v.obj->tipo == LG8_OBJ_CLASE) {
            lg8_buf_addn(b, "<clase ", 7);
            lg8_buf_addn(b, ((Lg8Clase *)v.obj)->nombre, strlen(((Lg8Clase *)v.obj)->nombre));
            lg8_buf_addc(b, '>');
        } else {
            lg8_buf_addn(b, "(objeto)", 8);
        }
    }
}

static int lg8_igual(Lg8Valor a, Lg8Valor b);

static int lg8_dict_igual(Lg8Dict *da, Lg8Dict *db) {
    int i;
    if (da->n != db->n) return 0;
    for (i = 0; i < da->n; i++) {
        int j = lg8_dict_buscar(db, da->pares[i].clave, da->pares[i].largo);
        if (j < 0 || !lg8_igual(da->pares[i].val, db->pares[j].val)) return 0;
    }
    return 1;
}

static int lg8_igual(Lg8Valor a, Lg8Valor b) {
    if (a.tipo != b.tipo) return 0;
    if (a.tipo == LG8_T_NULO) return 1;
    if (a.tipo == LG8_T_NUM) return a.num == b.num;
    if (!a.obj || !b.obj) return a.obj == b.obj;
    if (a.obj->tipo != b.obj->tipo) return 0;
    if (a.obj->tipo == LG8_OBJ_TEXTO || a.obj->tipo == LG8_OBJ_ADN) {
        Lg8Texto *ta = (Lg8Texto *)a.obj;
        Lg8Texto *tb = (Lg8Texto *)b.obj;
        return ta->largo == tb->largo &&
               (ta->largo == 0 || memcmp(ta->datos, tb->datos, (size_t)ta->largo) == 0);
    }
    if (a.obj->tipo == LG8_OBJ_LISTA) {
        Lg8Lista *la = (Lg8Lista *)a.obj;
        Lg8Lista *lb = (Lg8Lista *)b.obj;
        int i;
        if (la->n != lb->n) return 0;
        for (i = 0; i < la->n; i++)
            if (!lg8_igual(la->items[i], lb->items[i])) return 0;
        return 1;
    }
    if (a.obj->tipo == LG8_OBJ_DICT)
        return lg8_dict_igual((Lg8Dict *)a.obj, (Lg8Dict *)b.obj);
    if (a.obj->tipo == LG8_OBJ_INSTANCIA) {
        Lg8Instancia *ia = (Lg8Instancia *)a.obj;
        Lg8Instancia *ib = (Lg8Instancia *)b.obj;
        return ia->clase == ib->clase && lg8_dict_igual(ia->campos, ib->campos);
    }
    return a.obj == b.obj;
}

static int lg8_orden(Lg8Valor a, Lg8Valor b, int *cmp) {
    if (a.tipo == LG8_T_NUM && b.tipo == LG8_T_NUM) {
        *cmp = a.num < b.num ? -1 : (a.num > b.num ? 1 : 0);
        return 1;
    }
    if (lg8_es_texto(a) && lg8_es_texto(b)) {
        Lg8Texto *ta = (Lg8Texto *)a.obj;
        Lg8Texto *tb = (Lg8Texto *)b.obj;
        int mn = ta->largo < tb->largo ? ta->largo : tb->largo;
        int r = mn > 0 ? memcmp(ta->datos, tb->datos, (size_t)mn) : 0;
        if (r == 0) r = ta->largo < tb->largo ? -1 : (ta->largo > tb->largo ? 1 : 0);
        *cmp = r < 0 ? -1 : (r > 0 ? 1 : 0);
        return 1;
    }
    return 0;
}

static Lg8Fn *lg8_nueva_fn(const char *nombre, int aridad) {
    Lg8Fn *f = (Lg8Fn *)lg8_obj_nuevo(LG8_OBJ_FN, sizeof(Lg8Fn));
    snprintf(f->nombre, sizeof(f->nombre), "%s", nombre ? nombre : "");
    f->aridad = aridad;
    f->nlocales = 0;
    f->inicio = 0;
    f->fin = 0;
    return f;
}

/* ---------------------------------------------------------------------
 * 3) Bytecode propio (opcodes) y emisor
 * ------------------------------------------------------------------- */
typedef enum {
    LG8_OP_CONST = 1,
    LG8_OP_NULO,
    LG8_OP_POP,
    LG8_OP_GET_GLOBAL,
    LG8_OP_SET_GLOBAL,
    LG8_OP_GET_LOCAL,
    LG8_OP_SET_LOCAL,
    LG8_OP_ADD,
    LG8_OP_SUB,
    LG8_OP_MUL,
    LG8_OP_DIV,
    LG8_OP_MOD,
    LG8_OP_NEG,
    LG8_OP_NOT,
    LG8_OP_BOOL,
    LG8_OP_EQ,
    LG8_OP_NEQ,
    LG8_OP_LT,
    LG8_OP_GT,
    LG8_OP_LE,
    LG8_OP_GE,
    LG8_OP_JUMP,
    LG8_OP_JF,
    LG8_OP_JF_KEEP,
    LG8_OP_JT_KEEP,
    LG8_OP_LLAMA,
    LG8_OP_RETURN,
    LG8_OP_IMPRIMIR,
    LG8_OP_LISTA,
    LG8_OP_INDICE_GET,
    LG8_OP_INDICE_SET,
    LG8_OP_LONGITUD,
    LG8_OP_DICT,
    LG8_OP_PROPIEDAD_GET,
    LG8_OP_PROPIEDAD_SET,
    LG8_OP_METODO,
    LG8_OP_NUEVO,
    LG8_OP_ITERAR,
    LG8_OP_TRY,
    LG8_OP_FIN_TRY
} Lg8Op;

typedef struct {
    Lg8Modulo *m;
    char **lineas;
    int nlineas;
    int linea;
    char error[256];
    int fallo;
    int en_funcion;
    Lg8Fn *fn_actual;
    char locales[LG8_MAX_LOCALES][32];
    int nlocales;
    int iter_cont;
} Lg8Comp;

static void lg8_c_error(Lg8Comp *c, const char *msg) {
    if (!c->fallo) {
        c->fallo = 1;
        snprintf(c->error, sizeof(c->error), "linea %d: %s", c->linea, msg);
    }
}

static int lg8_emit(Lg8Comp *c, int b) {
    Lg8Modulo *m = c->m;
    if (c->fallo) return 0;
    if (m->ncodigo >= LG8_MAX_CODIGO) {
        lg8_c_error(c, "bytecode demasiado grande");
        return 0;
    }
    if (m->ncodigo + 1 > m->capcodigo) {
        int nc = m->capcodigo ? m->capcodigo * 2 : 128;
        unsigned char *cd;
        int *ln;
        if (nc > LG8_MAX_CODIGO + 1) nc = LG8_MAX_CODIGO + 1;
        cd = (unsigned char *)realloc(m->codigo, (size_t)nc);
        if (!cd) {
            lg8_c_error(c, "sin memoria en el compilador");
            return 0;
        }
        m->codigo = cd;
        ln = (int *)realloc(m->lineas, (size_t)nc * sizeof(int));
        if (!ln) {
            lg8_c_error(c, "sin memoria en el compilador");
            return 0;
        }
        m->lineas = ln;
        m->capcodigo = nc;
    }
    m->codigo[m->ncodigo] = (unsigned char)b;
    m->lineas[m->ncodigo] = c->linea;
    m->ncodigo++;
    return 1;
}

static int lg8_emit_u16(Lg8Comp *c, unsigned int v) {
    if (!lg8_emit(c, (int)((v >> 8) & 0xFF))) return 0;
    return lg8_emit(c, (int)(v & 0xFF));
}

static int lg8_salta(Lg8Comp *c, int op) {
    if (!lg8_emit(c, op)) return 0;
    if (!lg8_emit(c, 0xFF)) return 0;
    if (!lg8_emit(c, 0xFF)) return 0;
    return c->m->ncodigo - 2;
}

static void lg8_parche(Lg8Comp *c, int pos, int destino) {
    if (c->fallo || pos < 0 || pos + 1 >= c->m->ncodigo) return;
    if (destino < 0 || destino > 0xFFFF) {
        lg8_c_error(c, "salto fuera de rango en la VM");
        return;
    }
    c->m->codigo[pos] = (unsigned char)((destino >> 8) & 0xFF);
    c->m->codigo[pos + 1] = (unsigned char)(destino & 0xFF);
}

static int lg8_const_num(Lg8Comp *c, double d) {
    Lg8Modulo *m = c->m;
    int i;
    Lg8Valor *nc;
    for (i = 0; i < m->nconst; i++)
        if (m->consts[i].tipo == LG8_T_NUM && m->consts[i].num == d) return i;
    if (m->nconst >= LG8_MAX_CONST) {
        lg8_c_error(c, "demasiadas constantes en la VM");
        return 0;
    }
    nc = (Lg8Valor *)realloc(m->consts, (size_t)(m->nconst + 1) * sizeof(Lg8Valor));
    if (!nc) {
        lg8_c_error(c, "sin memoria en el compilador");
        return 0;
    }
    m->consts = nc;
    m->consts[m->nconst] = lg8_val_num(d);
    return m->nconst++;
}

static int lg8_const_texto(Lg8Comp *c, const char *s) {
    Lg8Modulo *m = c->m;
    int i, largo;
    Lg8Valor *nc;
    if (!s) s = "";
    largo = (int)strlen(s);
    for (i = 0; i < m->nconst; i++) {
        if (m->consts[i].tipo == LG8_T_OBJ && m->consts[i].obj &&
            m->consts[i].obj->tipo == LG8_OBJ_TEXTO) {
            Lg8Texto *t = (Lg8Texto *)m->consts[i].obj;
            if (t->largo == largo && (largo == 0 || memcmp(t->datos, s, (size_t)largo) == 0))
                return i;
        }
    }
    if (m->nconst >= LG8_MAX_CONST) {
        lg8_c_error(c, "demasiadas constantes en la VM");
        return 0;
    }
    nc = (Lg8Valor *)realloc(m->consts, (size_t)(m->nconst + 1) * sizeof(Lg8Valor));
    if (!nc) {
        lg8_c_error(c, "sin memoria en el compilador");
        return 0;
    }
    m->consts = nc;
    m->consts[m->nconst] = lg8_val_obj((Lg8Obj *)lg8_nuevo_texto(s, largo));
    return m->nconst++;
}

static int lg8_global_idx(Lg8Comp *c, const char *nombre) {
    Lg8Modulo *m = c->m;
    int i;
    for (i = 0; i < m->nglob; i++)
        if (!strcmp(m->gnombre[i], nombre)) return i;
    if (m->nglob >= LG8_MAX_GLOBALES) {
        lg8_c_error(c, "demasiadas variables globales en la VM");
        return 0;
    }
    snprintf(m->gnombre[m->nglob], sizeof(m->gnombre[0]), "%s", nombre);
    return m->nglob++;
}

static int lg8_local_buscar(Lg8Comp *c, const char *nombre) {
    int i;
    for (i = 0; i < c->nlocales; i++)
        if (!strcmp(c->locales[i], nombre)) return i;
    return -1;
}

static int lg8_local_anadir(Lg8Comp *c, const char *nombre) {
    int i;
    if (!c->en_funcion) return -1;
    i = lg8_local_buscar(c, nombre);
    if (i >= 0) return i;
    if (c->nlocales >= LG8_MAX_LOCALES) {
        lg8_c_error(c, "demasiadas variables locales en la VM (max 32)");
        return -1;
    }
    snprintf(c->locales[c->nlocales], sizeof(c->locales[0]), "%s", nombre);
    return c->nlocales++;
}

static void lg8_emit_get_var(Lg8Comp *c, const char *nombre) {
    if (c->en_funcion) {
        int li = lg8_local_buscar(c, nombre);
        if (li >= 0) {
            lg8_emit(c, LG8_OP_GET_LOCAL);
            lg8_emit(c, li);
            return;
        }
    }
    {
        int gi = lg8_global_idx(c, nombre);
        lg8_emit(c, LG8_OP_GET_GLOBAL);
        lg8_emit_u16(c, (unsigned int)gi);
    }
}

static void lg8_emit_set_var(Lg8Comp *c, const char *nombre) {
    if (c->en_funcion) {
        int li = lg8_local_anadir(c, nombre);
        if (li < 0) return;
        lg8_emit(c, LG8_OP_SET_LOCAL);
        lg8_emit(c, li);
        if (c->fn_actual) c->fn_actual->nlocales = c->nlocales;
        return;
    }
    {
        int gi = lg8_global_idx(c, nombre);
        lg8_emit(c, LG8_OP_SET_GLOBAL);
        lg8_emit_u16(c, (unsigned int)gi);
    }
}

/* ---------------------------------------------------------------------
 * 4) Utilidades de texto, palabras clave y lineas
 * ------------------------------------------------------------------- */
static void lg8_ws(const char **q) {
    while (**q == ' ' || **q == '\t' || **q == '\r') (*q)++;
}

static int lg8_kw(const char *s, const char *k) {
    size_t l = strlen(k);
    return strncmp(s, k, l) == 0 && !(isalnum((unsigned char)s[l]) || s[l] == '_');
}

static int lg8_leer_nombre(const char **q, char *out) {
    int i = 0;
    if (!(isalpha((unsigned char)**q) || **q == '_')) return 0;
    while (isalnum((unsigned char)**q) || **q == '_') {
        if (i < 31) out[i++] = **q;
        (*q)++;
    }
    out[i] = 0;
    return 1;
}

static char *lg8_leer_cadena(const char **q, int *largo_out) {
    const char *s = *q;
    char quote = *s++;
    size_t cap = 32, n = 0;
    char *out = (char *)malloc(cap);
    if (!out) return NULL;
    while (*s && *s != quote) {
        char c;
        if (*s == '\\' && s[1]) {
            s++;
            switch (*s) {
                case 'n': c = '\n'; break;
                case 't': c = '\t'; break;
                case 'r': c = '\r'; break;
                case '\\': c = '\\'; break;
                case '\'': c = '\''; break;
                case '"': c = '"'; break;
                default: c = *s; break;
            }
            s++;
        } else {
            c = *s++;
        }
        if (n + 2 > cap) {
            char *no;
            cap *= 2;
            no = (char *)realloc(out, cap);
            if (!no) {
                free(out);
                return NULL;
            }
            out = no;
        }
        out[n++] = c;
    }
    if (*s != quote) {
        free(out);
        return NULL;
    }
    s++;
    out[n] = 0;
    *q = s;
    if (largo_out) *largo_out = (int)n;
    return out;
}

static int lg8_abre_bloque(const char *s) {
    return lg8_kw(s, "si") || lg8_kw(s, "mientras") || lg8_kw(s, "para") ||
           lg8_kw(s, "funcion") || lg8_kw(s, "intentar") || lg8_kw(s, "clase");
}

static int lg8_buscar_marcas(Lg8Comp *c, int desde, int *marcas, int *nmarcas, int maxm, int *fin) {
    int d = 0, j, nm = 0;
    for (j = desde + 1; j < c->nlineas; j++) {
        const char *l = c->lineas[j];
        if (d == 0 && lg8_kw(l, "fin")) {
            if (nmarcas) *nmarcas = nm;
            *fin = j;
            return 1;
        }
        if (d == 0 && (lg8_kw(l, "sino") || lg8_kw(l, "capturar"))) {
            if (marcas && nm < maxm) marcas[nm] = j;
            nm++;
            continue;
        }
        if (lg8_abre_bloque(l)) d++;
        else if (lg8_kw(l, "fin")) d--;
    }
    c->linea = desde + 1;
    lg8_c_error(c, "falta 'fin' para el bloque");
    return 0;
}

static int lg8_es_sino_si(const char *l) {
    const char *r;
    if (!lg8_kw(l, "sino")) return 0;
    r = l + 4;
    lg8_ws(&r);
    return lg8_kw(r, "si");
}

static int lg8_buscar_fin(Lg8Comp *c, int desde, int *sino, int *fin) {
    int m[64], nm = 0, k;
    if (!lg8_buscar_marcas(c, desde, m, &nm, 64, fin)) return 0;
    *sino = -1;
    for (k = 0; k < nm && k < 64; k++)
        if (lg8_kw(c->lineas[m[k]], "sino")) {
            *sino = m[k];
            break;
        }
    return 1;
}

static char **lg8_partir_lineas(const char *texto, int *n_out) {
    int cap = 32, cnt = 0;
    char **ls = (char **)malloc((size_t)cap * sizeof(char *));
    const char *s = texto ? texto : "";
    if (!ls) return NULL;
    for (;;) {
        const char *nl = strchr(s, '\n');
        size_t len = nl ? (size_t)(nl - s) : strlen(s);
        size_t k;
        int corte = (int)len;
        char quote = 0;
        int a = 0, b;
        for (k = 0; k < len; k++) {
            char ch = s[k];
            if (quote) {
                if (ch == '\\' && k + 1 < len && s[k + 1]) k++;
                else if (ch == quote) quote = 0;
            } else if (ch == '"' || ch == '\'') {
                quote = ch;
            } else if (ch == '#') {
                corte = (int)k;
                break;
            }
        }
        b = corte;
        while (a < b && (s[a] == ' ' || s[a] == '\t' || s[a] == '\r')) a++;
        while (b > a && (s[b - 1] == ' ' || s[b - 1] == '\t' || s[b - 1] == '\r')) b--;
        if (b > a) {
            if (cnt >= cap) {
                char **nl2;
                cap *= 2;
                nl2 = (char **)realloc(ls, (size_t)cap * sizeof(char *));
                if (!nl2) break;
                ls = nl2;
            }
            ls[cnt] = (char *)malloc((size_t)(b - a) + 1);
            if (!ls[cnt]) break;
            memcpy(ls[cnt], s + a, (size_t)(b - a));
            ls[cnt][b - a] = 0;
            cnt++;
        }
        if (!nl) break;
        s = nl + 1;
    }
    *n_out = cnt;
    return ls;
}

static void lg8_liberar_lineas(char **ls, int n) {
    int i;
    if (!ls) return;
    for (i = 0; i < n; i++) free(ls[i]);
    free(ls);
}

/* ---------------------------------------------------------------------
 * 5) Analizador de expresiones del compilador
 * ------------------------------------------------------------------- */
static void lg8_p_or(Lg8Comp *c, const char **q);
static void lg8_p_atomo(Lg8Comp *c, const char **q);

static void lg8_c_fin(Lg8Comp *c, const char **q) {
    lg8_ws(q);
    if (**q) {
        char msg[80];
        snprintf(msg, sizeof(msg), "texto inesperado tras la sentencia: '%c'", **q);
        lg8_c_error(c, msg);
    }
}

static int lg8_p_argumentos(Lg8Comp *c, const char **q, int *argc) {
    int n = 0;
    if (**q != '(') {
        lg8_c_error(c, "se esperaba '('");
        return 0;
    }
    (*q)++;
    lg8_ws(q);
    if (**q == ')') {
        (*q)++;
        *argc = 0;
        return 1;
    }
    for (;;) {
        const char *antes = *q;
        lg8_p_or(c, q);
        if (c->fallo) return 0;
        n++;
        lg8_ws(q);
        if (*q == antes) {
            lg8_c_error(c, "argumento no valido en llamada");
            return 0;
        }
        if (**q == ',') {
            (*q)++;
            continue;
        }
        if (**q == ')') {
            (*q)++;
            break;
        }
        lg8_c_error(c, "se esperaba ',' o ')' en la llamada");
        return 0;
    }
    if (n > 255) {
        lg8_c_error(c, "demasiados argumentos en la llamada (max 255)");
        return 0;
    }
    *argc = n;
    return 1;
}

static void lg8_p_atomo(Lg8Comp *c, const char **q) {
    char ch;
    if (c->fallo) return;
    lg8_ws(q);
    ch = **q;
    if (ch == '(') {
        (*q)++;
        lg8_p_or(c, q);
        lg8_ws(q);
        if (**q != ')') {
            lg8_c_error(c, "se esperaba ')'");
            return;
        }
        (*q)++;
        return;
    }
    if (ch == '[') {
        int count = 0;
        (*q)++;
        lg8_ws(q);
        if (**q == ']') {
            (*q)++;
            lg8_emit(c, LG8_OP_LISTA);
            lg8_emit_u16(c, 0);
            return;
        }
        for (;;) {
            lg8_p_or(c, q);
            if (c->fallo) return;
            count++;
            lg8_ws(q);
            if (**q == ',') {
                (*q)++;
                continue;
            }
            if (**q == ']') {
                (*q)++;
                break;
            }
            lg8_c_error(c, "se esperaba ',' o ']' en la lista");
            return;
        }
        if (count > 255) {
            lg8_c_error(c, "lista literal demasiado larga en la VM (max 255)");
            return;
        }
        lg8_emit(c, LG8_OP_LISTA);
        lg8_emit_u16(c, (unsigned int)count);
        return;
    }
    if (ch == '{') {
        int count = 0;
        (*q)++;
        lg8_ws(q);
        if (**q == '}') {
            (*q)++;
            lg8_emit(c, LG8_OP_DICT);
            lg8_emit_u16(c, 0);
            return;
        }
        for (;;) {
            int largo = 0, idx;
            char *clave;
            lg8_ws(q);
            if (**q != '"' && **q != '\'') {
                lg8_c_error(c, "clave de diccionario debe ser texto");
                return;
            }
            clave = lg8_leer_cadena(q, &largo);
            if (!clave) {
                lg8_c_error(c, "clave sin cerrar o sin memoria");
                return;
            }
            idx = lg8_const_texto(c, clave);
            free(clave);
            if (c->fallo) return;
            lg8_emit(c, LG8_OP_CONST);
            lg8_emit_u16(c, (unsigned int)idx);
            lg8_ws(q);
            if (**q != ':') {
                lg8_c_error(c, "se esperaba ':' en el diccionario");
                return;
            }
            (*q)++;
            lg8_p_or(c, q);
            if (c->fallo) return;
            count++;
            lg8_ws(q);
            if (**q == ',') {
                (*q)++;
                continue;
            }
            if (**q == '}') {
                (*q)++;
                break;
            }
            lg8_c_error(c, "se esperaba ',' o '}' en el diccionario");
            return;
        }
        if (count > 255) {
            lg8_c_error(c, "diccionario literal demasiado largo en la VM (max 255)");
            return;
        }
        lg8_emit(c, LG8_OP_DICT);
        lg8_emit_u16(c, (unsigned int)count);
        return;
    }
    if (ch == '"' || ch == '\'') {
        int largo = 0;
        char *s = lg8_leer_cadena(q, &largo);
        int idx;
        if (!s) {
            lg8_c_error(c, "texto sin cerrar o sin memoria");
            return;
        }
        idx = lg8_const_texto(c, s);
        free(s);
        if (c->fallo) return;
        lg8_emit(c, LG8_OP_CONST);
        lg8_emit_u16(c, (unsigned int)idx);
        return;
    }
    if (isdigit((unsigned char)ch) || (ch == '.' && isdigit((unsigned char)(*q)[1]))) {
        char *fin = NULL;
        double d = strtod(*q, &fin);
        int idx;
        if (fin == *q) {
            lg8_c_error(c, "numero no valido");
            return;
        }
        *q = fin;
        idx = lg8_const_num(c, d);
        if (c->fallo) return;
        lg8_emit(c, LG8_OP_CONST);
        lg8_emit_u16(c, (unsigned int)idx);
        return;
    }
    if (isalpha((unsigned char)ch) || ch == '_') {
        char nombre[32];
        if (!lg8_leer_nombre(q, nombre)) {
            lg8_c_error(c, "identificador no valido");
            return;
        }
        lg8_ws(q);
        if (!strcmp(nombre, "nuevo") && (isalpha((unsigned char)**q) || **q == '_')) {
            char clase[32];
            int argc = 0, ci;
            if (!lg8_leer_nombre(q, clase)) {
                lg8_c_error(c, "nombre de clase no valido");
                return;
            }
            lg8_ws(q);
            if (!lg8_p_argumentos(c, q, &argc)) return;
            ci = lg8_const_texto(c, clase);
            if (c->fallo) return;
            lg8_emit(c, LG8_OP_NUEVO);
            lg8_emit_u16(c, (unsigned int)ci);
            lg8_emit(c, argc);
            return;
        }
        if (**q == '(') {
            int argc = 0, ci;
            if (!lg8_p_argumentos(c, q, &argc)) return;
            ci = lg8_const_texto(c, nombre);
            if (c->fallo) return;
            lg8_emit(c, LG8_OP_LLAMA);
            lg8_emit_u16(c, (unsigned int)ci);
            lg8_emit(c, argc);
            return;
        }
        if (!strcmp(nombre, "verdadero")) {
            int idx = lg8_const_num(c, 1.0);
            if (c->fallo) return;
            lg8_emit(c, LG8_OP_CONST);
            lg8_emit_u16(c, (unsigned int)idx);
            return;
        }
        if (!strcmp(nombre, "falso")) {
            int idx = lg8_const_num(c, 0.0);
            if (c->fallo) return;
            lg8_emit(c, LG8_OP_CONST);
            lg8_emit_u16(c, (unsigned int)idx);
            return;
        }
        if (!strcmp(nombre, "nulo")) {
            lg8_emit(c, LG8_OP_NULO);
            return;
        }
        lg8_emit_get_var(c, nombre);
        return;
    }
    lg8_c_error(c, "expresion no valida en la VM");
}

static void lg8_p_primario(Lg8Comp *c, const char **q) {
    lg8_p_atomo(c, q);
    while (!c->fallo) {
        lg8_ws(q);
        if (**q == '[') {
            (*q)++;
            lg8_p_or(c, q);
            if (c->fallo) return;
            lg8_ws(q);
            if (**q != ']') {
                lg8_c_error(c, "se esperaba ']' en el indice");
                return;
            }
            (*q)++;
            lg8_emit(c, LG8_OP_INDICE_GET);
        } else if (**q == '.') {
            char nombre[32];
            int ci;
            (*q)++;
            lg8_ws(q);
            if (!lg8_leer_nombre(q, nombre)) {
                lg8_c_error(c, "propiedad o metodo sin nombre");
                return;
            }
            lg8_ws(q);
            ci = lg8_const_texto(c, nombre);
            if (c->fallo) return;
            if (**q == '(') {
                int argc = 0;
                if (!lg8_p_argumentos(c, q, &argc)) return;
                lg8_emit(c, LG8_OP_METODO);
                lg8_emit_u16(c, (unsigned int)ci);
                lg8_emit(c, argc);
            } else {
                lg8_emit(c, LG8_OP_PROPIEDAD_GET);
                lg8_emit_u16(c, (unsigned int)ci);
            }
        } else {
            break;
        }
    }
}

static void lg8_p_unario(Lg8Comp *c, const char **q) {
    if (c->fallo) return;
    lg8_ws(q);
    if (**q == '-') {
        (*q)++;
        lg8_p_unario(c, q);
        lg8_emit(c, LG8_OP_NEG);
        return;
    }
    if (**q == '!') {
        (*q)++;
        lg8_p_unario(c, q);
        lg8_emit(c, LG8_OP_NOT);
        return;
    }
    if (lg8_kw(*q, "no")) {
        *q += 2;
        lg8_p_unario(c, q);
        lg8_emit(c, LG8_OP_NOT);
        return;
    }
    lg8_p_primario(c, q);
}

static void lg8_p_term(Lg8Comp *c, const char **q) {
    lg8_p_unario(c, q);
    while (!c->fallo) {
        lg8_ws(q);
        if (**q == '*') {
            (*q)++;
            lg8_p_unario(c, q);
            lg8_emit(c, LG8_OP_MUL);
        } else if (**q == '/') {
            (*q)++;
            lg8_p_unario(c, q);
            lg8_emit(c, LG8_OP_DIV);
        } else if (**q == '%') {
            (*q)++;
            lg8_p_unario(c, q);
            lg8_emit(c, LG8_OP_MOD);
        } else {
            break;
        }
    }
}

static void lg8_p_suma(Lg8Comp *c, const char **q) {
    lg8_p_term(c, q);
    while (!c->fallo) {
        lg8_ws(q);
        if (**q == '+') {
            (*q)++;
            lg8_p_term(c, q);
            lg8_emit(c, LG8_OP_ADD);
        } else if (**q == '-') {
            (*q)++;
            lg8_p_term(c, q);
            lg8_emit(c, LG8_OP_SUB);
        } else {
            break;
        }
    }
}

static void lg8_p_cmp(Lg8Comp *c, const char **q) {
    lg8_p_suma(c, q);
    while (!c->fallo) {
        lg8_ws(q);
        if ((*q)[0] == '=' && (*q)[1] == '=') {
            *q += 2;
            lg8_p_suma(c, q);
            lg8_emit(c, LG8_OP_EQ);
        } else if ((*q)[0] == '!' && (*q)[1] == '=') {
            *q += 2;
            lg8_p_suma(c, q);
            lg8_emit(c, LG8_OP_NEQ);
        } else if ((*q)[0] == '<' && (*q)[1] == '=') {
            *q += 2;
            lg8_p_suma(c, q);
            lg8_emit(c, LG8_OP_LE);
        } else if ((*q)[0] == '>' && (*q)[1] == '=') {
            *q += 2;
            lg8_p_suma(c, q);
            lg8_emit(c, LG8_OP_GE);
        } else if (**q == '<') {
            (*q)++;
            lg8_p_suma(c, q);
            lg8_emit(c, LG8_OP_LT);
        } else if (**q == '>') {
            (*q)++;
            lg8_p_suma(c, q);
            lg8_emit(c, LG8_OP_GT);
        } else {
            break;
        }
    }
}

static void lg8_p_and(Lg8Comp *c, const char **q) {
    lg8_p_cmp(c, q);
    while (!c->fallo) {
        int jf;
        lg8_ws(q);
        if (!((*q)[0] == '&' && (*q)[1] == '&')) break;
        *q += 2;
        jf = lg8_salta(c, LG8_OP_JF_KEEP);
        lg8_emit(c, LG8_OP_POP);
        lg8_p_cmp(c, q);
        lg8_parche(c, jf, c->m->ncodigo);
        lg8_emit(c, LG8_OP_BOOL);
    }
}

static void lg8_p_logica(Lg8Comp *c, const char **q) {
    lg8_p_and(c, q);
    while (!c->fallo) {
        int jt;
        lg8_ws(q);
        if (!((*q)[0] == '|' && (*q)[1] == '|')) break;
        *q += 2;
        jt = lg8_salta(c, LG8_OP_JT_KEEP);
        lg8_emit(c, LG8_OP_POP);
        lg8_p_and(c, q);
        lg8_parche(c, jt, c->m->ncodigo);
        lg8_emit(c, LG8_OP_BOOL);
    }
}

/* Pipeline en la VM: "a |> f(b)" compila como "f(a, b)". */
static void lg8_p_or(Lg8Comp *c, const char **q) {
    lg8_p_logica(c, q);
    while (!c->fallo) {
        char nombre[32];
        int nargs = 0, argc, ci;
        lg8_ws(q);
        if (!((*q)[0] == '|' && (*q)[1] == '>')) break;
        *q += 2;
        lg8_ws(q);
        if (!lg8_leer_nombre(q, nombre)) {
            lg8_c_error(c, "pipeline: se esperaba una funcion despues de |>");
            return;
        }
        lg8_ws(q);
        if (**q == '(') {
            if (!lg8_p_argumentos(c, q, &nargs)) return;
        }
        if (nargs >= 255) {
            lg8_c_error(c, "demasiados argumentos en pipeline (max 254)");
            return;
        }
        argc = nargs + 1;
        ci = lg8_const_texto(c, nombre);
        if (c->fallo) return;
        lg8_emit(c, LG8_OP_LLAMA);
        lg8_emit_u16(c, (unsigned int)ci);
        lg8_emit(c, argc);
    }
}

/* ---------------------------------------------------------------------
 * 6) Sentencias y compilacion de un programa .pj
 * ------------------------------------------------------------------- */
static void lg8_compilar_rango(Lg8Comp *c, int ini, int fin);

static void lg8_compilar_si(Lg8Comp *c, int i, const char *q, int *salto_fin) {
    int marcas[64], nm = 0, fin = -1, k, nje = 0, jends[64];
    int rama = i, em = 0, jf;
    (void)q;
    if (!lg8_buscar_marcas(c, i, marcas, &nm, 64, &fin)) return;
    if (nm > 64) {
        c->linea = i + 1;
        lg8_c_error(c, "demasiadas ramas sino si en la VM (max 64)");
        return;
    }
    *salto_fin = fin;
    for (;;) {
        const char *h = c->lineas[rama];
        c->linea = rama + 1;
        if (lg8_kw(h, "si")) {
            h += 2;
            lg8_ws(&h);
        } else if (lg8_kw(h, "sino")) {
            h += 4;
            lg8_ws(&h);
            if (!lg8_kw(h, "si")) {
                lg8_c_error(c, "'sino' inesperado");
                return;
            }
            h += 2;
            lg8_ws(&h);
        } else {
            lg8_c_error(c, "rama no valida en si");
            return;
        }
        lg8_p_or(c, &h);
        if (c->fallo) return;
        lg8_c_fin(c, &h);
        if (c->fallo) return;
        jf = lg8_salta(c, LG8_OP_JF);
        lg8_compilar_rango(c, rama + 1, em < nm ? marcas[em] : fin);
        if (c->fallo) return;
        if (em >= nm) {
            lg8_parche(c, jf, c->m->ncodigo);
            break;
        }
        {
            int sig = marcas[em++];
            const char *sg = c->lineas[sig];
            if (lg8_es_sino_si(sg)) {
                jends[nje++] = lg8_salta(c, LG8_OP_JUMP);
                lg8_parche(c, jf, c->m->ncodigo);
                rama = sig;
                continue;
            }
            if (lg8_kw(sg, "sino")) {
                const char *r = sg + 4;
                lg8_ws(&r);
                if (*r) {
                    c->linea = sig + 1;
                    lg8_c_error(c, "'sino' con texto sobrante");
                    return;
                }
                jends[nje++] = lg8_salta(c, LG8_OP_JUMP);
                lg8_parche(c, jf, c->m->ncodigo);
                c->linea = sig + 1;
                lg8_compilar_rango(c, sig + 1, fin);
                if (c->fallo) return;
                break;
            }
            c->linea = sig + 1;
            lg8_c_error(c, "marca no valida dentro de si");
            return;
        }
    }
    for (k = 0; k < nje; k++) lg8_parche(c, jends[k], c->m->ncodigo);
}

static void lg8_compilar_mientras(Lg8Comp *c, int i, const char *q, int *salto_fin) {
    int fin = -1, sino = -1, inicio, jf;
    if (!lg8_buscar_fin(c, i, &sino, &fin)) return;
    c->linea = i + 1;
    inicio = c->m->ncodigo;
    q += 8;
    lg8_ws(&q);
    lg8_p_or(c, &q);
    if (c->fallo) return;
    lg8_c_fin(c, &q);
    if (c->fallo) return;
    jf = lg8_salta(c, LG8_OP_JF);
    lg8_compilar_rango(c, i + 1, fin);
    if (c->fallo) return;
    lg8_emit(c, LG8_OP_JUMP);
    lg8_emit_u16(c, (unsigned int)inicio);
    lg8_parche(c, jf, c->m->ncodigo);
    *salto_fin = fin;
}

static void lg8_compilar_para(Lg8Comp *c, int i, const char *q, int *salto_fin) {
    int fin = -1, sino = -1, inicio, jf;
    char var[32], it[24], ix[24];
    if (!lg8_buscar_fin(c, i, &sino, &fin)) return;
    c->linea = i + 1;
    q += 4;
    lg8_ws(&q);
    if (!lg8_leer_nombre(&q, var)) {
        lg8_c_error(c, "'para' requiere una variable");
        return;
    }
    lg8_ws(&q);
    if (!lg8_kw(q, "en")) {
        lg8_c_error(c, "se esperaba 'en' despues de la variable");
        return;
    }
    q += 2;
    lg8_ws(&q);
    lg8_p_or(c, &q);
    if (c->fallo) return;
    lg8_c_fin(c, &q);
    if (c->fallo) return;
    snprintf(it, sizeof(it), "__vm_it_%d", c->iter_cont);
    snprintf(ix, sizeof(ix), "__vm_ix_%d", c->iter_cont);
    c->iter_cont++;
    lg8_emit_set_var(c, it);
    {
        int zi = lg8_const_num(c, 0.0);
        if (c->fallo) return;
        lg8_emit(c, LG8_OP_CONST);
        lg8_emit_u16(c, (unsigned int)zi);
    }
    lg8_emit_set_var(c, ix);
    inicio = c->m->ncodigo;
    lg8_emit_get_var(c, ix);
    lg8_emit_get_var(c, it);
    lg8_emit(c, LG8_OP_LONGITUD);
    lg8_emit(c, LG8_OP_LT);
    jf = lg8_salta(c, LG8_OP_JF);
    lg8_emit_get_var(c, it);
    lg8_emit_get_var(c, ix);
    lg8_emit(c, LG8_OP_ITERAR);
    lg8_emit_set_var(c, var);
    lg8_compilar_rango(c, i + 1, fin);
    if (c->fallo) return;
    lg8_emit_get_var(c, ix);
    {
        int ui = lg8_const_num(c, 1.0);
        if (c->fallo) return;
        lg8_emit(c, LG8_OP_CONST);
        lg8_emit_u16(c, (unsigned int)ui);
    }
    lg8_emit(c, LG8_OP_ADD);
    lg8_emit_set_var(c, ix);
    lg8_emit(c, LG8_OP_JUMP);
    lg8_emit_u16(c, (unsigned int)inicio);
    lg8_parche(c, jf, c->m->ncodigo);
    *salto_fin = fin;
}

static void lg8_compilar_intentar(Lg8Comp *c, int i, int *salto_fin) {
    int marcas[64], nm = 0, fin = -1, k, cap = -1, pos_salto, jend;
    if (!lg8_buscar_marcas(c, i, marcas, &nm, 64, &fin)) return;
    *salto_fin = fin;
    if (nm > 64) {
        c->linea = i + 1;
        lg8_c_error(c, "demasiadas marcas en intentar (max 64)");
        return;
    }
    for (k = 0; k < nm && k < 64; k++) {
        const char *l = c->lineas[marcas[k]];
        if (lg8_kw(l, "capturar")) {
            const char *r = l + 8;
            lg8_ws(&r);
            if (*r) {
                c->linea = marcas[k] + 1;
                lg8_c_error(c, "texto sobrante tras capturar");
                return;
            }
            if (cap >= 0) {
                c->linea = marcas[k] + 1;
                lg8_c_error(c, "solo se permite un capturar en la VM");
                return;
            }
            cap = marcas[k];
        } else {
            c->linea = marcas[k] + 1;
            lg8_c_error(c, "'sino' no valido dentro de intentar");
            return;
        }
    }
    if (cap < 0) {
        c->linea = i + 1;
        lg8_c_error(c, "'intentar' requiere 'capturar' en la VM");
        return;
    }
    c->linea = i + 1;
    lg8_emit(c, LG8_OP_TRY);
    lg8_emit(c, 0xFF);
    lg8_emit(c, 0xFF);
    pos_salto = c->m->ncodigo - 2;
    lg8_compilar_rango(c, i + 1, cap);
    if (c->fallo) return;
    lg8_emit(c, LG8_OP_FIN_TRY);
    jend = lg8_salta(c, LG8_OP_JUMP);
    lg8_parche(c, pos_salto, c->m->ncodigo);
    c->linea = cap + 1;
    lg8_emit_set_var(c, "error");
    if (c->fallo) return;
    lg8_compilar_rango(c, cap + 1, fin);
    if (c->fallo) return;
    lg8_parche(c, jend, c->m->ncodigo);
}

static void lg8_compilar_imprimir(Lg8Comp *c, const char *q) {
    int argc = 0;
    q += 8;
    for (;;) {
        const char *antes;
        lg8_ws(&q);
        if (!*q) break;
        antes = q;
        lg8_p_or(c, &q);
        if (c->fallo) return;
        argc++;
        lg8_ws(&q);
        if (*q == ',') {
            q++;
            continue;
        }
        if (!*q) break;
        if (q == antes) {
            lg8_c_error(c, "expresion no valida en imprimir");
            return;
        }
    }
    if (argc > 255) {
        lg8_c_error(c, "demasiados valores en imprimir (max 255)");
        return;
    }
    lg8_emit(c, LG8_OP_IMPRIMIR);
    lg8_emit(c, argc);
}

static void lg8_compilar_sentencia(Lg8Comp *c, const char *q0) {
    const char *q = q0;
    char nom[32];
    lg8_ws(&q);
    if (!*q) return;
    if (isalpha((unsigned char)*q) || *q == '_') {
        const char *q1 = q;
        if (lg8_leer_nombre(&q1, nom)) {
            lg8_ws(&q1);
            if (*q1 == '=' && q1[1] != '=') {
                q1++;
                lg8_p_or(c, &q1);
                if (c->fallo) return;
                lg8_emit_set_var(c, nom);
                lg8_c_fin(c, &q1);
                return;
            }
            if (*q1 == '[') {
                const char *q2 = q1 + 1;
                lg8_emit_get_var(c, nom);
                lg8_p_or(c, &q2);
                if (c->fallo) return;
                lg8_ws(&q2);
                if (*q2 != ']') {
                    lg8_c_error(c, "se esperaba ']'");
                    return;
                }
                q2++;
                lg8_ws(&q2);
                if (*q2 != '=' || q2[1] == '=') {
                    lg8_c_error(c, "se esperaba '=' en asignacion a indice");
                    return;
                }
                q2++;
                lg8_p_or(c, &q2);
                if (c->fallo) return;
                lg8_emit(c, LG8_OP_INDICE_SET);
                lg8_c_fin(c, &q2);
                return;
            }
            if (*q1 == '.') {
                const char *q2 = q1 + 1;
                char prop[32];
                int ci;
                if (lg8_leer_nombre(&q2, prop)) {
                    lg8_ws(&q2);
                    if (*q2 == '=' && q2[1] != '=') {
                        q2++;
                        lg8_emit_get_var(c, nom);
                        lg8_p_or(c, &q2);
                        if (c->fallo) return;
                        ci = lg8_const_texto(c, prop);
                        if (c->fallo) return;
                        lg8_emit(c, LG8_OP_PROPIEDAD_SET);
                        lg8_emit_u16(c, (unsigned int)ci);
                        lg8_c_fin(c, &q2);
                        return;
                    }
                    if (*q2 == '[') {
                        const char *q3 = q2 + 1;
                        lg8_emit_get_var(c, nom);
                        ci = lg8_const_texto(c, prop);
                        if (c->fallo) return;
                        lg8_emit(c, LG8_OP_PROPIEDAD_GET);
                        lg8_emit_u16(c, (unsigned int)ci);
                        lg8_p_or(c, &q3);
                        if (c->fallo) return;
                        lg8_ws(&q3);
                        if (*q3 != ']') {
                            lg8_c_error(c, "se esperaba ']' en la propiedad");
                            return;
                        }
                        q3++;
                        lg8_ws(&q3);
                        if (*q3 != '=' || q3[1] == '=') {
                            lg8_c_error(c, "se esperaba '=' en asignacion a indice");
                            return;
                        }
                        q3++;
                        lg8_p_or(c, &q3);
                        if (c->fallo) return;
                        lg8_emit(c, LG8_OP_INDICE_SET);
                        lg8_c_fin(c, &q3);
                        return;
                    }
                }
            }
        }
    }
    {
        const char *qe = q;
        lg8_p_or(c, &qe);
        if (c->fallo) return;
        lg8_c_fin(c, &qe);
        if (c->fallo) return;
        lg8_emit(c, LG8_OP_POP);
    }
}

static void lg8_compilar_rango(Lg8Comp *c, int ini, int fin) {
    int i = ini;
    while (i < fin && !c->fallo) {
        const char *q = c->lineas[i];
        int salto = i;
        c->linea = i + 1;
        if (!*q) {
            i++;
            continue;
        }
        if (lg8_kw(q, "si")) {
            lg8_compilar_si(c, i, q, &salto);
        } else if (lg8_kw(q, "mientras")) {
            lg8_compilar_mientras(c, i, q, &salto);
        } else if (lg8_kw(q, "para")) {
            lg8_compilar_para(c, i, q, &salto);
        } else if (lg8_kw(q, "funcion")) {
            lg8_c_error(c, "funcion anidada no soportada en la VM");
        } else if (lg8_kw(q, "intentar")) {
            lg8_compilar_intentar(c, i, &salto);
        } else if (lg8_kw(q, "clase")) {
            lg8_c_error(c, "clase solo se permite en el nivel superior de la VM");
        } else if (lg8_kw(q, "capturar")) {
            lg8_c_error(c, "'capturar' sin 'intentar'");
        } else if (lg8_kw(q, "sino")) {
            lg8_c_error(c, "'sino' sin 'si'");
        } else if (lg8_kw(q, "importar") || lg8_kw(q, "leer")) {
            lg8_c_error(c, "sentencia no soportada por la VM (importar o leer)");
        } else if (lg8_kw(q, "retornar")) {
            const char *r = q + 8;
            if (!c->en_funcion) {
                lg8_c_error(c, "'retornar' fuera de una funcion");
                return;
            }
            lg8_ws(&r);
            if (*r) {
                lg8_p_or(c, &r);
                if (c->fallo) return;
                lg8_c_fin(c, &r);
                if (c->fallo) return;
            } else {
                lg8_emit(c, LG8_OP_NULO);
            }
            lg8_emit(c, LG8_OP_RETURN);
        } else if (lg8_kw(q, "imprimir")) {
            lg8_compilar_imprimir(c, q);
        } else if (lg8_kw(q, "fin")) {
            lg8_c_error(c, "'fin' sobrante");
        } else {
            lg8_compilar_sentencia(c, q);
        }
        if (c->fallo) return;
        i = salto + 1;
    }
}

static void lg8_prescan_locales(Lg8Comp *c, int ini, int fin) {
    int i;
    for (i = ini; i < fin; i++) {
        const char *q = c->lineas[i];
        char nom[32];
        if (lg8_kw(q, "para")) {
            q += 4;
            lg8_ws(&q);
            if (lg8_leer_nombre(&q, nom)) lg8_local_anadir(c, nom);
            continue;
        }
        if (lg8_kw(q, "leer")) {
            q += 4;
            lg8_ws(&q);
            if (lg8_leer_nombre(&q, nom)) lg8_local_anadir(c, nom);
            continue;
        }
        if (!(isalpha((unsigned char)*q) || *q == '_')) continue;
        if (!lg8_leer_nombre(&q, nom)) continue;
        lg8_ws(&q);
        if (*q == '[') {
            int d = 0;
            char quote = 0;
            while (*q) {
                if (quote) {
                    if (*q == '\\' && q[1]) q++;
                    else if (*q == quote) quote = 0;
                } else if (*q == '"' || *q == '\'') {
                    quote = *q;
                } else if (*q == '[') {
                    d++;
                } else if (*q == ']') {
                    d--;
                    if (d == 0) {
                        q++;
                        break;
                    }
                }
                q++;
            }
            lg8_ws(&q);
        }
        if (*q == '=' && q[1] != '=') lg8_local_anadir(c, nom);
    }
}

static int lg8_parse_cabecera_fn(Lg8Comp *c, const char *q, char *nombre,
                                 char params[][32], int *nparams) {
    if (!lg8_kw(q, "funcion")) return 0;
    q += 7;
    lg8_ws(&q);
    if (!lg8_leer_nombre(&q, nombre)) {
        lg8_c_error(c, "funcion sin nombre");
        return 0;
    }
    lg8_ws(&q);
    if (*q != '(') {
        lg8_c_error(c, "funcion requiere '('");
        return 0;
    }
    q++;
    *nparams = 0;
    lg8_ws(&q);
    if (*q != ')') {
        for (;;) {
            char pn[32];
            lg8_ws(&q);
            if (!lg8_leer_nombre(&q, pn)) {
                lg8_c_error(c, "parametro no valido en funcion");
                return 0;
            }
            if (*nparams >= LG8_MAX_PARAMS) {
                lg8_c_error(c, "demasiados parametros en la VM (max 8)");
                return 0;
            }
            snprintf(params[(*nparams)++], 32, "%s", pn);
            lg8_ws(&q);
            if (*q == ',') {
                q++;
                continue;
            }
            break;
        }
    }
    if (*q != ')') {
        lg8_c_error(c, "se esperaba ')' en cabecera de funcion");
        return 0;
    }
    q++;
    lg8_ws(&q);
    if (*q) {
        lg8_c_error(c, "texto sobrante en cabecera de funcion");
        return 0;
    }
    return 1;
}

typedef struct {
    int linea;
    int fin;
    char nombre[32];
    char params[LG8_MAX_PARAMS][32];
    int nparams;
    Lg8Fn *fn;
    int es_metodo;
} Lg8FnInfo;

typedef struct {
    int linea;
    int fin;
    Lg8Clase *cl;
} Lg8ClaseInfo;

static Lg8Modulo *lg8_compilar(const char *texto, const char *origen, char *err, size_t errcap) {
    Lg8Modulo *m;
    Lg8Comp c;
    Lg8FnInfo *infos = NULL;
    Lg8ClaseInfo cinfo[LG8_MAX_CLASES];
    int infos_n = 0, cinfo_n = 0, i;
    memset(&c, 0, sizeof(c));
    memset(cinfo, 0, sizeof(cinfo));
    if (err && errcap) err[0] = 0;
    lg8_gc.pausa++;
    m = (Lg8Modulo *)lg8_obj_nuevo(LG8_OBJ_MODULO, sizeof(Lg8Modulo));
    snprintf(m->origen, sizeof(m->origen), "%s", origen ? origen : "<programa>");
    c.m = m;
    c.lineas = lg8_partir_lineas(texto, &c.nlineas);
    if (!c.lineas) {
        lg8_c_error(&c, "sin memoria al leer las lineas");
        goto fallo;
    }
    infos = (Lg8FnInfo *)calloc(LG8_MAX_FNS, sizeof(Lg8FnInfo));
    if (!infos) {
        lg8_c_error(&c, "sin memoria en el compilador");
        goto fallo;
    }
    for (i = 0; i < c.nlineas;) {
        if (lg8_kw(c.lineas[i], "funcion")) {
            Lg8FnInfo *inf;
            Lg8Fn **nf;
            int sino = -1, fin = -1, k;
            if (infos_n >= LG8_MAX_FNS) {
                c.linea = i + 1;
                lg8_c_error(&c, "demasiadas funciones en la VM (max 64)");
                goto fallo;
            }
            inf = &infos[infos_n];
            memset(inf, 0, sizeof(*inf));
            c.linea = i + 1;
            if (!lg8_parse_cabecera_fn(&c, c.lineas[i], inf->nombre, inf->params, &inf->nparams))
                goto fallo;
            for (k = 0; k < infos_n; k++) {
                if (!strcmp(infos[k].nombre, inf->nombre)) {
                    lg8_c_error(&c, "funcion duplicada en la VM");
                    goto fallo;
                }
            }
            if (!lg8_buscar_fin(&c, i, &sino, &fin)) goto fallo;
            inf->linea = i;
            inf->fin = fin;
            inf->fn = lg8_nueva_fn(inf->nombre, inf->nparams);
            nf = (Lg8Fn **)realloc(m->fns, (size_t)(m->nfns + 1) * sizeof(Lg8Fn *));
            if (!nf) {
                lg8_c_error(&c, "sin memoria en el compilador");
                goto fallo;
            }
            m->fns = nf;
            m->fns[m->nfns++] = inf->fn;
            infos_n++;
            i = fin + 1;
        } else if (lg8_kw(c.lineas[i], "clase")) {
            Lg8Clase *cl;
            Lg8Clase **ncl;
            char nombre_clase[32];
            const char *q = c.lineas[i] + 5;
            int fin_clase = -1, j;
            c.linea = i + 1;
            lg8_ws(&q);
            if (!lg8_leer_nombre(&q, nombre_clase)) {
                lg8_c_error(&c, "clase sin nombre");
                goto fallo;
            }
            lg8_ws(&q);
            if (*q) {
                lg8_c_error(&c, "texto sobrante en cabecera de clase");
                goto fallo;
            }
            if (lg8_modulo_buscar_clase(m, nombre_clase)) {
                lg8_c_error(&c, "clase duplicada en la VM");
                goto fallo;
            }
            if (m->nclases >= LG8_MAX_CLASES) {
                lg8_c_error(&c, "demasiadas clases en la VM (max 32)");
                goto fallo;
            }
            if (!lg8_buscar_marcas(&c, i, NULL, NULL, 0, &fin_clase)) goto fallo;
            cl = lg8_nueva_clase(nombre_clase);
            ncl = (Lg8Clase **)realloc(m->clases, (size_t)(m->nclases + 1) * sizeof(Lg8Clase *));
            if (!ncl) {
                lg8_c_error(&c, "sin memoria en el compilador");
                goto fallo;
            }
            m->clases = ncl;
            m->clases[m->nclases++] = cl;
            cinfo[cinfo_n].linea = i;
            cinfo[cinfo_n].fin = fin_clase;
            cinfo[cinfo_n].cl = cl;
            cinfo_n++;
            for (j = i + 1; j < fin_clase; j++) {
                if (lg8_kw(c.lineas[j], "funcion")) {
                    Lg8FnInfo *inf;
                    Lg8Fn **nf;
                    char metodo[32], completo[64];
                    int fin_m = -1, k2;
                    if (infos_n >= LG8_MAX_FNS) {
                        c.linea = j + 1;
                        lg8_c_error(&c, "demasiadas funciones en la VM (max 64)");
                        goto fallo;
                    }
                    inf = &infos[infos_n];
                    memset(inf, 0, sizeof(*inf));
                    c.linea = j + 1;
                    if (!lg8_parse_cabecera_fn(&c, c.lineas[j], metodo, inf->params, &inf->nparams))
                        goto fallo;
                    snprintf(completo, sizeof(completo), "%s.%s", nombre_clase, metodo);
                    for (k2 = 0; k2 < infos_n; k2++) {
                        if (!strcmp(infos[k2].nombre, completo)) {
                            c.linea = j + 1;
                            lg8_c_error(&c, "funcion o metodo duplicado en la VM");
                            goto fallo;
                        }
                    }
                    if (!lg8_buscar_marcas(&c, j, NULL, NULL, 0, &fin_m)) goto fallo;
                    if (cl->nmetodos >= LG8_MAX_METODOS) {
                        c.linea = j + 1;
                        lg8_c_error(&c, "demasiados metodos en la VM (max 32)");
                        goto fallo;
                    }
                    if (strlen(completo) >= sizeof(inf->nombre)) {
                        c.linea = j + 1;
                        lg8_c_error(&c, "nombre de clase y metodo demasiado largo en la VM (max 31)");
                        goto fallo;
                    }
                    memcpy(inf->nombre, completo, strlen(completo) + 1);
                    inf->linea = j;
                    inf->fin = fin_m;
                    inf->es_metodo = 1;
                    inf->fn = lg8_nueva_fn(inf->nombre, inf->nparams);
                    nf = (Lg8Fn **)realloc(m->fns, (size_t)(m->nfns + 1) * sizeof(Lg8Fn *));
                    if (!nf) {
                        lg8_c_error(&c, "sin memoria en el compilador");
                        goto fallo;
                    }
                    m->fns = nf;
                    m->fns[m->nfns++] = inf->fn;
                    lg8_clase_metodo(cl, metodo, inf->fn);
                    infos_n++;
                    j = fin_m;
                }
            }
            i = fin_clase + 1;
        } else {
            i++;
        }
    }
    for (i = 0; i < infos_n; i++) {
        Lg8FnInfo *inf = &infos[i];
        int k;
        c.en_funcion = 1;
        c.fn_actual = inf->fn;
        c.nlocales = 0;
        if (inf->es_metodo) lg8_local_anadir(&c, "esto");
        for (k = 0; k < inf->nparams; k++) lg8_local_anadir(&c, inf->params[k]);
        lg8_prescan_locales(&c, inf->linea + 1, inf->fin);
        if (c.fallo) goto fallo;
        inf->fn->inicio = m->ncodigo;
        c.linea = inf->linea + 1;
        lg8_compilar_rango(&c, inf->linea + 1, inf->fin);
        if (c.fallo) goto fallo;
        c.linea = inf->fin + 1;
        lg8_emit(&c, LG8_OP_NULO);
        lg8_emit(&c, LG8_OP_RETURN);
        inf->fn->fin = m->ncodigo;
        inf->fn->nlocales = c.nlocales;
        if (c.fallo) goto fallo;
    }
    c.en_funcion = 0;
    c.fn_actual = NULL;
    c.nlocales = 0;
    m->inicio_main = m->ncodigo;
    for (i = 0; i < c.nlineas && !c.fallo;) {
        if (lg8_kw(c.lineas[i], "funcion")) {
            int k, fin = i;
            for (k = 0; k < infos_n; k++)
                if (infos[k].linea == i) {
                    fin = infos[k].fin;
                    break;
                }
            i = fin + 1;
        } else if (lg8_kw(c.lineas[i], "clase")) {
            int k, fin = i;
            for (k = 0; k < cinfo_n; k++)
                if (cinfo[k].linea == i) {
                    fin = cinfo[k].fin;
                    break;
                }
            i = fin + 1;
        } else {
            int j = i;
            while (j < c.nlineas && !lg8_kw(c.lineas[j], "funcion") && !lg8_kw(c.lineas[j], "clase")) j++;
            lg8_compilar_rango(&c, i, j);
            i = j;
        }
    }
    if (c.fallo) goto fallo;
    c.linea = c.nlineas;
    lg8_emit(&c, LG8_OP_NULO);
    lg8_emit(&c, LG8_OP_RETURN);
    if (c.fallo) goto fallo;
    free(infos);
    lg8_liberar_lineas(c.lineas, c.nlineas);
    lg8_gc.pausa--;
    return m;
fallo:
    if (err && errcap) snprintf(err, errcap, "%s", c.error[0] ? c.error : "error de compilacion");
    if (infos) free(infos);
    lg8_liberar_lineas(c.lineas, c.nlineas);
    lg8_gc.pausa--;
    return NULL;
}

/* ---------------------------------------------------------------------
 * 7) VM propia y recolector mark-sweep
 * ------------------------------------------------------------------- */
typedef struct {
    Lg8Modulo *mod;
    Lg8Valor pila[LG8_STACK_MAX];
    int sp;
    Lg8Valor globales[LG8_MAX_GLOBALES];
    unsigned char ginit[LG8_MAX_GLOBALES];
    struct {
        Lg8Fn *fn;
        int ret_ip;
        int base;
        int es_constructor;
        int try_base;
    } marcos[LG8_MAX_MARCOS];
    int fm;
    jmp_buf try_jmp[LG8_MAX_TRY];
    struct {
        int sp;
        int fm;
        int ip;
        int catch_ip;
    } try_info[LG8_MAX_TRY];
    int try_depth;
    int capturar;
    char *salida;
    size_t salida_n;
    size_t salida_cap;
    char error[320];
    int fallo;
    long pasos;
    long max_pasos;
} Lg8VM;

static Lg8VM *lg8_vm_raiz = NULL;

static void lg8_marcar_obj(Lg8Obj *o);

static void lg8_marcar_valor(Lg8Valor v) {
    if (v.tipo == LG8_T_OBJ) lg8_marcar_obj(v.obj);
}

static void lg8_marcar_obj(Lg8Obj *o) {
    int i;
    if (!o || o->marcado) return;
    o->marcado = 1;
    if (o->tipo == LG8_OBJ_LISTA) {
        Lg8Lista *l = (Lg8Lista *)o;
        for (i = 0; i < l->n; i++) lg8_marcar_valor(l->items[i]);
    } else if (o->tipo == LG8_OBJ_DICT) {
        Lg8Dict *d = (Lg8Dict *)o;
        for (i = 0; i < d->n; i++) lg8_marcar_valor(d->pares[i].val);
    } else if (o->tipo == LG8_OBJ_CLASE) {
        Lg8Clase *cl = (Lg8Clase *)o;
        for (i = 0; i < cl->nmetodos; i++) lg8_marcar_obj((Lg8Obj *)cl->metodos[i]);
    } else if (o->tipo == LG8_OBJ_INSTANCIA) {
        Lg8Instancia *in = (Lg8Instancia *)o;
        lg8_marcar_obj((Lg8Obj *)in->clase);
        lg8_marcar_obj((Lg8Obj *)in->campos);
    } else if (o->tipo == LG8_OBJ_MODULO) {
        Lg8Modulo *m = (Lg8Modulo *)o;
        for (i = 0; i < m->nconst; i++) lg8_marcar_valor(m->consts[i]);
        for (i = 0; i < m->nfns; i++) lg8_marcar_obj((Lg8Obj *)m->fns[i]);
        for (i = 0; i < m->nclases; i++) lg8_marcar_obj((Lg8Obj *)m->clases[i]);
    }
}

static void lg8_obj_libera(Lg8Obj *o) {
    size_t tam = 0;
    if (o->tipo == LG8_OBJ_TEXTO || o->tipo == LG8_OBJ_ADN) {
        Lg8Texto *t = (Lg8Texto *)o;
        free(t->datos);
        tam = sizeof(Lg8Texto) + (size_t)t->largo + 1;
    } else if (o->tipo == LG8_OBJ_LISTA) {
        Lg8Lista *l = (Lg8Lista *)o;
        free(l->items);
        tam = sizeof(Lg8Lista);
    } else if (o->tipo == LG8_OBJ_FN) {
        tam = sizeof(Lg8Fn);
    } else if (o->tipo == LG8_OBJ_DICT) {
        Lg8Dict *d = (Lg8Dict *)o;
        int i;
        tam = sizeof(Lg8Dict);
        for (i = 0; i < d->n; i++) {
            tam += (size_t)d->pares[i].largo + 1 + sizeof(Lg8Par) + sizeof(char *);
            free(d->pares[i].clave);
        }
        free(d->pares);
    } else if (o->tipo == LG8_OBJ_CLASE) {
        tam = sizeof(Lg8Clase);
    } else if (o->tipo == LG8_OBJ_INSTANCIA) {
        tam = sizeof(Lg8Instancia);
    } else if (o->tipo == LG8_OBJ_MODULO) {
        Lg8Modulo *m = (Lg8Modulo *)o;
        free(m->codigo);
        free(m->lineas);
        free(m->consts);
        free(m->fns);
        free(m->clases);
        tam = sizeof(Lg8Modulo);
    }
    free(o);
    lg8_gc.objetos--;
    lg8_gc.liberados++;
    lg8_descontar(tam);
}

static int lg8_gc_recolectar(void) {
    Lg8Obj **pp;
    int i, liberados = 0;
    if (lg8_gc.pausa) return 0;
    for (i = 0; i < LG8_MAX_MODULOS; i++)
        if (lg8_modulos[i]) lg8_marcar_obj((Lg8Obj *)lg8_modulos[i]);
    if (lg8_vm_raiz) {
        Lg8VM *vm = lg8_vm_raiz;
        if (vm->mod) lg8_marcar_obj((Lg8Obj *)vm->mod);
        for (i = 0; i < vm->sp; i++) lg8_marcar_valor(vm->pila[i]);
        for (i = 0; i < vm->mod->nglob && i < LG8_MAX_GLOBALES; i++)
            if (vm->ginit[i]) lg8_marcar_valor(vm->globales[i]);
    }
    pp = &lg8_gc.cabeza;
    while (*pp) {
        Lg8Obj *o = *pp;
        if (!o->marcado) {
            *pp = o->sig;
            lg8_obj_libera(o);
            liberados++;
        } else {
            o->marcado = 0;
            pp = &o->sig;
        }
    }
    lg8_gc.recolecciones++;
    lg8_gc.umbral = lg8_gc.bytes * 2 + 32 * 1024;
    if (lg8_gc.umbral < LG8_GC_UMBRAL_INICIAL) lg8_gc.umbral = LG8_GC_UMBRAL_INICIAL;
    return liberados;
}

static void lg8_vm_error(Lg8VM *vm, int linea, const char *fmt, ...) {
    char msg[220];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(msg, sizeof(msg), fmt, ap);
    va_end(ap);
    snprintf(vm->error, sizeof(vm->error), "linea %d: %s", linea, msg);
    vm->fallo = 1;
    if (vm->try_depth > 0) {
        vm->try_depth--;
        longjmp(vm->try_jmp[vm->try_depth], 1);
    }
}

static int lg8_vm_push(Lg8VM *vm, Lg8Valor v) {
    if (vm->sp >= LG8_STACK_MAX) {
        lg8_vm_error(vm, 0, "pila de la VM llena");
        return 0;
    }
    vm->pila[vm->sp++] = v;
    return 1;
}

static Lg8Valor lg8_vm_pop(Lg8VM *vm) {
    if (vm->sp <= 0) {
        lg8_vm_error(vm, 0, "pila de la VM vacia");
        return lg8_val_nulo();
    }
    return vm->pila[--vm->sp];
}

static void lg8_vm_escribir(Lg8VM *vm, const char *s, size_t n) {
    if (!vm->capturar) {
        if (n > 0) fwrite(s, 1, n, stdout);
        return;
    }
    if (vm->salida_n + n + 1 > vm->salida_cap) {
        size_t nc = vm->salida_cap ? vm->salida_cap * 2 : 128;
        char *ns;
        while (nc < vm->salida_n + n + 1) nc *= 2;
        ns = (char *)realloc(vm->salida, nc);
        if (!ns) return;
        vm->salida = ns;
        vm->salida_cap = nc;
    }
    if (n > 0) memcpy(vm->salida + vm->salida_n, s, n);
    vm->salida_n += n;
    vm->salida[vm->salida_n] = 0;
}

static Lg8Fn *lg8_buscar_fn(Lg8Modulo *m, const char *nombre) {
    int i;
    for (i = 0; i < m->nfns; i++)
        if (m->fns[i] && !strcmp(m->fns[i]->nombre, nombre)) return m->fns[i];
    return NULL;
}

static int lg8_vm_entra_metodo(Lg8VM *vm, Lg8Fn *fn, int argc, int ret_ip, int es_constructor, int linea) {
    int base, k;
    if (argc != fn->aridad) {
        lg8_vm_error(vm, linea, "%s espera %d argumentos y recibio %d", fn->nombre, fn->aridad, argc);
        return -1;
    }
    if (vm->fm >= LG8_MAX_MARCOS) {
        lg8_vm_error(vm, linea, "pila de llamadas llena");
        return -1;
    }
    if (argc + 1 > vm->sp) {
        lg8_vm_error(vm, linea, "pila de la VM vacia");
        return -1;
    }
    base = vm->sp - argc - 1;
    if (base + fn->nlocales > LG8_STACK_MAX) {
        lg8_vm_error(vm, linea, "pila de la VM llena");
        return -1;
    }
    for (k = vm->sp; k < base + fn->nlocales; k++) vm->pila[k] = lg8_val_nulo();
    vm->sp = base + fn->nlocales;
    vm->marcos[vm->fm].fn = fn;
    vm->marcos[vm->fm].ret_ip = ret_ip;
    vm->marcos[vm->fm].base = base;
    vm->marcos[vm->fm].es_constructor = es_constructor;
    vm->marcos[vm->fm].try_base = vm->try_depth;
    vm->fm++;
    return fn->inicio;
}

/* ---------------------------------------------------------------------
 * Bridge: delega funciones desconocidas a la runtime del interprete
 * (Nivel 9, Nivel 10 y todas las nativas del interprete). Convierte
 * valores VM <-> interprete y captura errores con try/longjmp.
 * ------------------------------------------------------------------- */
static void lg8_bridge_serializar(Lg8Buf *b, Lg8Valor v);

static Lg8Valor lg8_de_interprete(Valor v) {
    if (v.tipo == T_NUM) return lg8_val_num(v.num);
    if (v.tipo == T_STR) {
        Lg8Texto *t = lg8_nuevo_texto(v.str ? v.str : "", v.str ? (int)strlen(v.str) : 0);
        return lg8_val_obj((Lg8Obj *)t);
    }
    if (v.tipo == T_ADN) {
        Lg8Texto *t = lg8_nuevo_adn(v.str ? v.str : "", v.str ? (int)strlen(v.str) : 0);
        return lg8_val_obj((Lg8Obj *)t);
    }
    if (v.tipo == T_LISTA) {
        Lg8Lista *l = lg8_nueva_lista(v.tam_lista > 0 ? v.tam_lista : 0);
        for (int i = 0; i < v.tam_lista; i++) lg8_lista_agregar(l, lg8_de_interprete(v.lista[i]));
        return lg8_val_obj((Lg8Obj *)l);
    }
    if (v.tipo == T_DICT || v.tipo == T_OBJ) {
        Lg8Dict *d = lg8_nuevo_dict(v.tam_dict > 0 ? v.tam_dict : 0);
        for (int i = 0; i < v.tam_dict; i++) {
            int largo = v.dict_claves[i] ? (int)strlen(v.dict_claves[i]) : 0;
            lg8_dict_poner(d, v.dict_claves[i] ? v.dict_claves[i] : "", largo,
                           lg8_de_interprete(v.dict_vals[i]));
        }
        return lg8_val_obj((Lg8Obj *)d);
    }
    return lg8_val_nulo();
}

static void lg8_bridge_serializar(Lg8Buf *b, Lg8Valor v) {
    if (v.tipo == LG8_T_NUM) {
        char t[64];
        snprintf(t, sizeof(t), "%.17g", v.num);
        lg8_buf_addn(b, t, strlen(t));
    } else if (v.tipo == LG8_T_OBJ && v.obj) {
        if (v.obj->tipo == LG8_OBJ_ADN) {
            Lg8Texto *t = (Lg8Texto *)v.obj;
            lg8_buf_addn(b, "secuencia_adn(\"", 15);
            for (int i = 0; i < t->largo; i++) {
                char c = t->datos[i];
                if (c == '"') lg8_buf_addn(b, "\\\"", 2);
                else if (c == '\\') lg8_buf_addn(b, "\\\\", 2);
                else lg8_buf_addc(b, c);
            }
            lg8_buf_addn(b, "\")", 2);
        } else if (v.obj->tipo == LG8_OBJ_TEXTO) {
            Lg8Texto *t = (Lg8Texto *)v.obj;
            lg8_buf_addc(b, '"');
            for (int i = 0; i < t->largo; i++) {
                char c = t->datos[i];
                if (c == '"') lg8_buf_addn(b, "\\\"", 2);
                else if (c == '\\') lg8_buf_addn(b, "\\\\", 2);
                else if (c == '\n') lg8_buf_addn(b, "\\n", 2);
                else if (c == '\t') lg8_buf_addn(b, "\\t", 2);
                else if (c == '\r') lg8_buf_addn(b, "\\r", 2);
                else lg8_buf_addc(b, c);
            }
            lg8_buf_addc(b, '"');
        } else if (v.obj->tipo == LG8_OBJ_LISTA) {
            Lg8Lista *l = (Lg8Lista *)v.obj;
            lg8_buf_addc(b, '[');
            for (int i = 0; i < l->n; i++) {
                if (i) lg8_buf_addn(b, ", ", 2);
                lg8_bridge_serializar(b, l->items[i]);
            }
            lg8_buf_addc(b, ']');
        } else if (v.obj->tipo == LG8_OBJ_DICT || v.obj->tipo == LG8_OBJ_INSTANCIA) {
            Lg8Dict *d = lg8_dict_de_valor(v);
            lg8_buf_addc(b, '{');
            for (int i = 0; i < d->n; i++) {
                if (i) lg8_buf_addn(b, ", ", 2);
                lg8_buf_addc(b, '"');
                for (int j = 0; j < d->pares[i].largo; j++) {
                    char c = d->pares[i].clave[j];
                    if (c == '"') lg8_buf_addn(b, "\\\"", 2);
                    else if (c == '\\') lg8_buf_addn(b, "\\\\", 2);
                    else lg8_buf_addc(b, c);
                }
                lg8_buf_addc(b, '"');
                lg8_buf_addn(b, ": ", 2);
                lg8_bridge_serializar(b, d->pares[i].val);
            }
            lg8_buf_addc(b, '}');
        } else {
            lg8_buf_addn(b, "nulo", 4);
        }
    } else {
        lg8_buf_addn(b, "nulo", 4);
    }
}

static int lg8_bridge_interprete(const char *nombre, Lg8Valor *args, int argc,
                                 Lg8Valor *res, char *err, size_t errcap, int linea) {
    Lg8Buf buf = {0};
    lg8_buf_addn(&buf, nombre, (size_t)strlen(nombre));
    lg8_buf_addc(&buf, '(');
    for (int i = 0; i < argc; i++) {
        if (i) lg8_buf_addn(&buf, ", ", 2);
        lg8_bridge_serializar(&buf, args[i]);
    }
    lg8_buf_addc(&buf, ')');
    if (!buf.d) { snprintf(err, errcap, "sin memoria en bridge"); return 0; }

    char *p_antes = p;
    int linea_antes = linea_actual;
    int idx = try_depth;
    if (idx >= MAX_TRY_DEPTH) {
        free(buf.d);
        snprintf(err, errcap, "demasiados try en bridge");
        return 0;
    }
    p = buf.d + (int)strlen(nombre);
    linea_actual = linea;

    Valor rint = val_num(0);
    int ok = 1;
    try_depth = idx + 1;
    if (setjmp(try_stack[idx]) == 0) {
        rint = llamar_funcion((char *)nombre, linea);
        try_depth = idx;
        ok = 1;
    } else {
        try_depth = idx;
        ok = 0;
    }

    p = p_antes;
    linea_actual = linea_antes;

    if (!ok) {
        free(buf.d);
        snprintf(err, errcap, "%.*s", (int)(errcap > 1 ? errcap - 1 : 0), mensaje_error[0] ? mensaje_error : "error en funcion");
        return 0;
    }
    Lg8Valor rv = lg8_de_interprete(rint);
    val_free(rint);
    free(buf.d);
    *res = rv;
    return 1;
}

static int lg8_nativa(const char *nombre, Lg8Valor *args, int argc, Lg8Valor *res,
                      char *err, size_t errcap, int linea) {
    if (!strcmp(nombre, "abs")) {
        if (argc != 1 || args[0].tipo != LG8_T_NUM) { snprintf(err, errcap, "abs requiere un numero"); return 0; }
        *res = lg8_val_num(fabs(args[0].num));
        return 1;
    }
    if (!strcmp(nombre, "raiz")) {
        if (argc != 1 || args[0].tipo != LG8_T_NUM || args[0].num < 0) { snprintf(err, errcap, "raiz requiere un numero no negativo"); return 0; }
        *res = lg8_val_num(sqrt(args[0].num));
        return 1;
    }
    if (!strcmp(nombre, "piso")) {
        if (argc != 1 || args[0].tipo != LG8_T_NUM) { snprintf(err, errcap, "piso requiere un numero"); return 0; }
        *res = lg8_val_num(floor(args[0].num));
        return 1;
    }
    if (!strcmp(nombre, "techo")) {
        if (argc != 1 || args[0].tipo != LG8_T_NUM) { snprintf(err, errcap, "techo requiere un numero"); return 0; }
        *res = lg8_val_num(ceil(args[0].num));
        return 1;
    }
    if (!strcmp(nombre, "redondeo")) {
        if (argc != 1 || args[0].tipo != LG8_T_NUM) { snprintf(err, errcap, "redondeo requiere un numero"); return 0; }
        *res = lg8_val_num(round(args[0].num));
        return 1;
    }
    if (!strcmp(nombre, "seno")) {
        if (argc != 1 || args[0].tipo != LG8_T_NUM) { snprintf(err, errcap, "seno requiere un numero"); return 0; }
        *res = lg8_val_num(sin(args[0].num));
        return 1;
    }
    if (!strcmp(nombre, "coseno")) {
        if (argc != 1 || args[0].tipo != LG8_T_NUM) { snprintf(err, errcap, "coseno requiere un numero"); return 0; }
        *res = lg8_val_num(cos(args[0].num));
        return 1;
    }
    if (!strcmp(nombre, "potencia")) {
        if (argc != 2 || args[0].tipo != LG8_T_NUM || args[1].tipo != LG8_T_NUM) { snprintf(err, errcap, "potencia requiere dos numeros"); return 0; }
        *res = lg8_val_num(pow(args[0].num, args[1].num));
        return 1;
    }
    if (!strcmp(nombre, "min") || !strcmp(nombre, "max")) {
        if (argc != 2 || args[0].tipo != LG8_T_NUM || args[1].tipo != LG8_T_NUM) { snprintf(err, errcap, "%s requiere dos numeros", nombre); return 0; }
        if (!strcmp(nombre, "min")) *res = lg8_val_num(args[0].num < args[1].num ? args[0].num : args[1].num);
        else *res = lg8_val_num(args[0].num > args[1].num ? args[0].num : args[1].num);
        return 1;
    }
    if (!strcmp(nombre, "longitud")) {
        if (argc != 1) { snprintf(err, errcap, "longitud requiere un argumento"); return 0; }
        if (lg8_es_lista(args[0])) { *res = lg8_val_num(((Lg8Lista *)args[0].obj)->n); return 1; }
        if (lg8_es_dict(args[0]) || lg8_es_instancia(args[0])) { *res = lg8_val_num(lg8_dict_de_valor(args[0])->n); return 1; }
        if (lg8_es_texto(args[0])) {
            Lg8Texto *t = (Lg8Texto *)args[0].obj;
            int i, c = 0;
            for (i = 0; i < t->largo; i++) if (((unsigned char)t->datos[i] & 0xC0) != 0x80) c++;
            *res = lg8_val_num(c);
            return 1;
        }
        snprintf(err, errcap, "longitud requiere texto, lista, diccionario u objeto");
        return 0;
    }
    if (!strcmp(nombre, "tipo_de")) {
        const char *tn = "nulo";
        if (argc != 1) { snprintf(err, errcap, "tipo_de requiere un argumento"); return 0; }
        if (args[0].tipo == LG8_T_NUM) tn = "numero";
        else if (lg8_es_adn(args[0])) tn = "adn";
        else if (lg8_es_texto(args[0])) tn = "texto";
        else if (lg8_es_lista(args[0])) tn = "lista";
        else if (lg8_es_dict(args[0])) tn = "diccionario";
        else if (lg8_es_instancia(args[0])) tn = "objeto";
        *res = lg8_val_obj((Lg8Obj *)lg8_texto_cstr(tn));
        return 1;
    }
    if (!strcmp(nombre, "cadena")) {
        Lg8Buf b = {0};
        if (argc != 1) { snprintf(err, errcap, "cadena requiere un argumento"); return 0; }
        lg8_fmt_valor(&b, args[0]);
        *res = lg8_val_obj((Lg8Obj *)lg8_nuevo_texto(b.d ? b.d : "", (int)b.n));
        free(b.d);
        return 1;
    }
    if (!strcmp(nombre, "numero")) {
        if (argc != 1) { snprintf(err, errcap, "numero requiere un argumento"); return 0; }
        if (args[0].tipo == LG8_T_NUM) { *res = args[0]; return 1; }
        if (lg8_es_texto(args[0])) {
            Lg8Texto *t = (Lg8Texto *)args[0].obj;
            char *fin = NULL;
            double d = strtod(t->datos, &fin);
            if (fin == t->datos || (fin && *fin != 0)) { snprintf(err, errcap, "numero: el texto no es un numero"); return 0; }
            *res = lg8_val_num(d);
            return 1;
        }
        snprintf(err, errcap, "numero requiere numero o texto");
        return 0;
    }
    if (!strcmp(nombre, "agregar")) {
        if (argc != 2 || !lg8_es_lista(args[0])) { snprintf(err, errcap, "agregar requiere lista y valor"); return 0; }
        lg8_lista_agregar((Lg8Lista *)args[0].obj, args[1]);
        *res = args[0];
        return 1;
    }
    if (!strcmp(nombre, "tiene_clave")) {
        Lg8Dict *d;
        Lg8Buf kb = {0};
        int idx;
        if (argc != 2 || !(lg8_es_dict(args[0]) || lg8_es_instancia(args[0]))) {
            snprintf(err, errcap, "tiene_clave requiere diccionario u objeto y clave");
            return 0;
        }
        d = lg8_dict_de_valor(args[0]);
        lg8_fmt_valor(&kb, args[1]);
        idx = lg8_dict_buscar(d, kb.d ? kb.d : "", (int)kb.n);
        free(kb.d);
        *res = lg8_val_num(idx >= 0 ? 1 : 0);
        return 1;
    }
    if (!strcmp(nombre, "claves")) {
        Lg8Dict *d;
        Lg8Lista *l;
        int k;
        if (argc != 1 || !(lg8_es_dict(args[0]) || lg8_es_instancia(args[0]))) {
            snprintf(err, errcap, "claves requiere diccionario u objeto");
            return 0;
        }
        d = lg8_dict_de_valor(args[0]);
        l = lg8_nueva_lista(d->n);
        for (k = 0; k < d->n; k++)
            l->items[l->n++] = lg8_val_obj((Lg8Obj *)lg8_nuevo_texto(d->pares[k].clave, d->pares[k].largo));
        *res = lg8_val_obj((Lg8Obj *)l);
        return 1;
    }
    if (!strcmp(nombre, "rango")) {
        double ini = 0, fin = 0, paso = 1;
        int n, k;
        Lg8Lista *l;
        if (argc < 1 || argc > 3) { snprintf(err, errcap, "rango requiere 1, 2 o 3 numeros"); return 0; }
        if (argc == 1) { fin = args[0].num; if (args[0].tipo != LG8_T_NUM) { snprintf(err, errcap, "rango requiere numeros"); return 0; } }
        else {
            if (args[0].tipo != LG8_T_NUM || args[1].tipo != LG8_T_NUM) { snprintf(err, errcap, "rango requiere numeros"); return 0; }
            ini = args[0].num;
            fin = args[1].num;
            if (argc == 3) { if (args[2].tipo != LG8_T_NUM) { snprintf(err, errcap, "rango requiere numeros"); return 0; } paso = args[2].num; }
        }
        if (paso == 0) { snprintf(err, errcap, "rango: paso cero"); return 0; }
        n = 0;
        if (paso > 0) { for (double v = ini; v < fin; v += paso) n++; }
        else { for (double v = ini; v > fin; v += paso) n++; }
        if (n > 100000) { snprintf(err, errcap, "rango demasiado grande"); return 0; }
        l = lg8_nueva_lista(n);
        k = 0;
        if (paso > 0) { for (double v = ini; v < fin && k < n; v += paso) l->items[l->n++] = lg8_val_num(v); }
        else { for (double v = ini; v > fin && k < n; v += paso) l->items[l->n++] = lg8_val_num(v); }
        *res = lg8_val_obj((Lg8Obj *)l);
        return 1;
    }
    /* Bridge a la runtime del interprete (Nivel 9/10 y nativas). */
    if (lg8_bridge_interprete(nombre, args, argc, res, err, errcap, linea)) return 1;
    snprintf(err, errcap, "funcion no definida en la VM: %s", nombre);
    return 0;
}

static int lg8_dbg_activo = 0;
static int *lg8_dbg_breaks = NULL;
static int lg8_dbg_nbreaks = 0;
static int lg8_dbg_breaks_cap = 0;
static int lg8_dbg_step = 0;
static int lg8_dbg_next = 0;
static int lg8_dbg_next_depth = 0;

static void lg8_dbg_cmd(Lg8VM *vm, int linea) { (void)linea;
    Lg8Modulo *m = vm->mod;
    for (;;) {
        char cmd[256];
        fprintf(stderr, "(dbg) ");
        fflush(stderr);
        if (!fgets(cmd, sizeof(cmd), stdin)) { lg8_dbg_activo = 0; return; }
        if (cmd[0] == 'c') return;
        if (cmd[0] == 'q') { lg8_dbg_activo = 0; vm->fallo = 1; snprintf(vm->error, sizeof(vm->error), "depuracion detenida por el usuario"); return; }
        if (cmd[0] == 's') { lg8_dbg_step = 1; return; }
        if (cmd[0] == 'n') { lg8_dbg_next = 1; lg8_dbg_next_depth = vm->fm; return; }
        if (cmd[0] == 'b') {
            int ln = 0; sscanf(cmd + 1, "%d", &ln);
            if (lg8_dbg_nbreaks >= lg8_dbg_breaks_cap) {
                int nc = lg8_dbg_breaks_cap ? lg8_dbg_breaks_cap*2 : 16;
                int *tmp = realloc(lg8_dbg_breaks, nc*sizeof(int));
                if (!tmp) { continue; }
                lg8_dbg_breaks = tmp;
                lg8_dbg_breaks_cap = nc;
            }
            lg8_dbg_breaks[lg8_dbg_nbreaks++] = ln; fprintf(stderr, "breakpoint en linea %d\n", ln);
            continue;
        }
        if (cmd[0] == 'p') {
            char name[64]; name[0] = 0;
            sscanf(cmd + 1, "%63s", name);
            int found = 0;
            for (int i = 0; i < m->nglob; i++) {
                if (!strcmp(m->gnombre[i], name)) {
                    if (!vm->ginit[i]) { fprintf(stderr, "%s: no definida\n", name); }
                    else {
                        Lg8Buf b = {0}; lg8_fmt_valor(&b, vm->globales[i]);
                        fprintf(stderr, "%s = %s\n", name, b.d ? b.d : "");
                        free(b.d);
                    }
                    found = 1; break;
                }
            }
            if (!found) fprintf(stderr, "variable no encontrada: %s\n", name);
            continue;
        }
        fprintf(stderr, "comandos: c s n p <var> b <linea> q\n");
    }
}

static int lg8_vm_correr(Lg8VM *vm) {
    Lg8Modulo *m = vm->mod;
    volatile int ip = m->inicio_main;
    for (;;) {
        unsigned char op;
        int linea;
        if (++vm->pasos > vm->max_pasos) {
            lg8_vm_error(vm, 0, "limite de pasos excedido");
            return 0;
        }
        if (lg8_gc.bytes > lg8_gc.umbral && !lg8_gc.pausa) lg8_gc_recolectar();
        if (ip < 0 || ip >= m->ncodigo) {
            lg8_vm_error(vm, 0, "fin de bytecode inesperado");
            return 0;
        }
        linea = m->lineas[ip];
        if (lg8_dbg_activo) {
            int is_break = 0;
            for (int _i = 0; _i < lg8_dbg_nbreaks; _i++) if (lg8_dbg_breaks[_i] == linea) is_break = 1;
            int trigger = is_break || lg8_dbg_step || (lg8_dbg_next && vm->fm <= lg8_dbg_next_depth);
            if (trigger) {
                lg8_dbg_step = 0; lg8_dbg_next = 0;
                fprintf(stderr, ">> linea %d\n", linea);
                fflush(stderr);
                lg8_dbg_cmd(vm, linea);
                if (vm->fallo) return 0;
                if (!lg8_dbg_activo) { /* continue running without debug */ }
            }
        }
        op = m->codigo[ip++];
        switch ((Lg8Op)op) {
            case LG8_OP_CONST: {
                int idx;
                if (ip + 1 >= m->ncodigo) { lg8_vm_error(vm, linea, "bytecode truncado"); return 0; }
                idx = (m->codigo[ip] << 8) | m->codigo[ip + 1];
                ip += 2;
                if (idx < 0 || idx >= m->nconst) { lg8_vm_error(vm, linea, "constante fuera de rango"); return 0; }
                if (!lg8_vm_push(vm, m->consts[idx])) return 0;
                break;
            }
            case LG8_OP_NULO:
                if (!lg8_vm_push(vm, lg8_val_nulo())) return 0;
                break;
            case LG8_OP_POP:
                (void)lg8_vm_pop(vm);
                if (vm->fallo) return 0;
                break;
            case LG8_OP_GET_GLOBAL: {
                int gi;
                if (ip + 1 >= m->ncodigo) { lg8_vm_error(vm, linea, "bytecode truncado"); return 0; }
                gi = (m->codigo[ip] << 8) | m->codigo[ip + 1];
                ip += 2;
                if (gi < 0 || gi >= m->nglob) { lg8_vm_error(vm, linea, "global fuera de rango"); return 0; }
                if (!vm->ginit[gi]) { lg8_vm_error(vm, linea, "variable no definida: %s", m->gnombre[gi]); return 0; }
                if (!lg8_vm_push(vm, vm->globales[gi])) return 0;
                break;
            }
            case LG8_OP_SET_GLOBAL: {
                int gi;
                Lg8Valor v;
                if (ip + 1 >= m->ncodigo) { lg8_vm_error(vm, linea, "bytecode truncado"); return 0; }
                gi = (m->codigo[ip] << 8) | m->codigo[ip + 1];
                ip += 2;
                if (gi < 0 || gi >= m->nglob) { lg8_vm_error(vm, linea, "global fuera de rango"); return 0; }
                v = lg8_vm_pop(vm);
                if (vm->fallo) return 0;
                vm->globales[gi] = v;
                vm->ginit[gi] = 1;
                break;
            }
            case LG8_OP_GET_LOCAL: {
                int li, base;
                if (ip >= m->ncodigo) { lg8_vm_error(vm, linea, "bytecode truncado"); return 0; }
                li = m->codigo[ip++];
                base = vm->marcos[vm->fm - 1].base;
                if (base + li >= LG8_STACK_MAX) { lg8_vm_error(vm, linea, "local fuera de rango"); return 0; }
                if (!lg8_vm_push(vm, vm->pila[base + li])) return 0;
                break;
            }
            case LG8_OP_SET_LOCAL: {
                int li, base;
                Lg8Valor v;
                if (ip >= m->ncodigo) { lg8_vm_error(vm, linea, "bytecode truncado"); return 0; }
                li = m->codigo[ip++];
                base = vm->marcos[vm->fm - 1].base;
                if (base + li >= LG8_STACK_MAX) { lg8_vm_error(vm, linea, "local fuera de rango"); return 0; }
                v = lg8_vm_pop(vm);
                if (vm->fallo) return 0;
                vm->pila[base + li] = v;
                break;
            }
            case LG8_OP_ADD:
            case LG8_OP_SUB:
            case LG8_OP_MUL:
            case LG8_OP_DIV:
            case LG8_OP_MOD: {
                Lg8Valor a, b;
                b = lg8_vm_pop(vm);
                if (vm->fallo) return 0;
                a = lg8_vm_pop(vm);
                if (vm->fallo) return 0;
                if (op == LG8_OP_ADD) {
                    if (a.tipo == LG8_T_NUM && b.tipo == LG8_T_NUM) {
                        if (!lg8_vm_push(vm, lg8_val_num(a.num + b.num))) return 0;
                    } else {
                        Lg8Buf buf = {0};
                        Lg8Valor r;
                        lg8_fmt_valor(&buf, a);
                        lg8_fmt_valor(&buf, b);
                        r = lg8_val_obj((Lg8Obj *)lg8_nuevo_texto(buf.d ? buf.d : "", (int)buf.n));
                        free(buf.d);
                        if (!lg8_vm_push(vm, r)) return 0;
                    }
                } else {
                    if (a.tipo != LG8_T_NUM || b.tipo != LG8_T_NUM) { lg8_vm_error(vm, linea, "se requiere numero"); return 0; }
                    if (op == LG8_OP_SUB) {
                        if (!lg8_vm_push(vm, lg8_val_num(a.num - b.num))) return 0;
                    } else if (op == LG8_OP_MUL) {
                        if (!lg8_vm_push(vm, lg8_val_num(a.num * b.num))) return 0;
                    } else if (op == LG8_OP_DIV) {
                        if (b.num == 0.0) { lg8_vm_error(vm, linea, "division por cero"); return 0; }
                        if (!lg8_vm_push(vm, lg8_val_num(a.num / b.num))) return 0;
                    } else {
                        long d = (long)b.num;
                        if (d == 0) { lg8_vm_error(vm, linea, "modulo por cero"); return 0; }
                        if (!lg8_vm_push(vm, lg8_val_num((double)((long)a.num % d)))) return 0;
                    }
                }
                break;
            }
            case LG8_OP_NEG: {
                Lg8Valor a = lg8_vm_pop(vm);
                if (vm->fallo) return 0;
                if (a.tipo != LG8_T_NUM) { lg8_vm_error(vm, linea, "no se puede negar texto"); return 0; }
                if (!lg8_vm_push(vm, lg8_val_num(-a.num))) return 0;
                break;
            }
            case LG8_OP_NOT: {
                Lg8Valor a = lg8_vm_pop(vm);
                if (vm->fallo) return 0;
                if (!lg8_vm_push(vm, lg8_val_num(lg8_verdad(a) ? 0 : 1))) return 0;
                break;
            }
            case LG8_OP_BOOL: {
                Lg8Valor a = lg8_vm_pop(vm);
                if (vm->fallo) return 0;
                if (!lg8_vm_push(vm, lg8_val_num(lg8_verdad(a) ? 1 : 0))) return 0;
                break;
            }
            case LG8_OP_EQ:
            case LG8_OP_NEQ: {
                Lg8Valor a, b;
                int eq;
                b = lg8_vm_pop(vm);
                if (vm->fallo) return 0;
                a = lg8_vm_pop(vm);
                if (vm->fallo) return 0;
                eq = lg8_igual(a, b);
                if (!lg8_vm_push(vm, lg8_val_num(op == LG8_OP_EQ ? eq : !eq))) return 0;
                break;
            }
            case LG8_OP_LT:
            case LG8_OP_GT:
            case LG8_OP_LE:
            case LG8_OP_GE: {
                Lg8Valor a, b;
                int cmp = 0, r = 0;
                b = lg8_vm_pop(vm);
                if (vm->fallo) return 0;
                a = lg8_vm_pop(vm);
                if (vm->fallo) return 0;
                if (!lg8_orden(a, b, &cmp)) { lg8_vm_error(vm, linea, "comparacion requiere numeros o textos"); return 0; }
                if (op == LG8_OP_LT) r = cmp < 0;
                else if (op == LG8_OP_GT) r = cmp > 0;
                else if (op == LG8_OP_LE) r = cmp <= 0;
                else r = cmp >= 0;
                if (!lg8_vm_push(vm, lg8_val_num(r))) return 0;
                break;
            }
            case LG8_OP_JUMP: {
                int t;
                if (ip + 1 >= m->ncodigo) { lg8_vm_error(vm, linea, "bytecode truncado"); return 0; }
                t = (m->codigo[ip] << 8) | m->codigo[ip + 1];
                if (t < 0 || t > m->ncodigo) { lg8_vm_error(vm, linea, "salto fuera de rango"); return 0; }
                ip = t;
                break;
            }
            case LG8_OP_JF: {
                int t;
                Lg8Valor cond;
                if (ip + 1 >= m->ncodigo) { lg8_vm_error(vm, linea, "bytecode truncado"); return 0; }
                t = (m->codigo[ip] << 8) | m->codigo[ip + 1];
                ip += 2;
                cond = lg8_vm_pop(vm);
                if (vm->fallo) return 0;
                if (!lg8_verdad(cond)) ip = t;
                break;
            }
            case LG8_OP_JF_KEEP: {
                int t;
                if (ip + 1 >= m->ncodigo) { lg8_vm_error(vm, linea, "bytecode truncado"); return 0; }
                t = (m->codigo[ip] << 8) | m->codigo[ip + 1];
                ip += 2;
                if (vm->sp <= 0) { lg8_vm_error(vm, linea, "pila de la VM vacia"); return 0; }
                if (!lg8_verdad(vm->pila[vm->sp - 1])) ip = t;
                break;
            }
            case LG8_OP_JT_KEEP: {
                int t;
                if (ip + 1 >= m->ncodigo) { lg8_vm_error(vm, linea, "bytecode truncado"); return 0; }
                t = (m->codigo[ip] << 8) | m->codigo[ip + 1];
                ip += 2;
                if (vm->sp <= 0) { lg8_vm_error(vm, linea, "pila de la VM vacia"); return 0; }
                if (lg8_verdad(vm->pila[vm->sp - 1])) ip = t;
                break;
            }
            case LG8_OP_LLAMA: {
                int ci, argc;
                Lg8Fn *fn;
                const char *nombre;
                if (ip + 2 >= m->ncodigo) { lg8_vm_error(vm, linea, "bytecode truncado"); return 0; }
                ci = (m->codigo[ip] << 8) | m->codigo[ip + 1];
                ip += 2;
                argc = m->codigo[ip++];
                if (ci < 0 || ci >= m->nconst || !lg8_es_texto(m->consts[ci])) { lg8_vm_error(vm, linea, "nombre de funcion no valido"); return 0; }
                nombre = ((Lg8Texto *)m->consts[ci].obj)->datos;
                fn = lg8_buscar_fn(m, nombre);
                if (fn) {
                    int base, k;
                    if (argc != fn->aridad) { lg8_vm_error(vm, linea, "%s espera %d argumentos y recibio %d", nombre, fn->aridad, argc); return 0; }
                    if (vm->fm >= LG8_MAX_MARCOS) { lg8_vm_error(vm, linea, "pila de llamadas llena"); return 0; }
                    if (argc > vm->sp) { lg8_vm_error(vm, linea, "pila de la VM vacia"); return 0; }
                    base = vm->sp - argc;
                    if (base + fn->nlocales > LG8_STACK_MAX) { lg8_vm_error(vm, linea, "pila de la VM llena"); return 0; }
                    for (k = vm->sp; k < base + fn->nlocales; k++) vm->pila[k] = lg8_val_nulo();
                    vm->sp = base + fn->nlocales;
                    vm->marcos[vm->fm].fn = fn;
                    vm->marcos[vm->fm].ret_ip = ip;
                    vm->marcos[vm->fm].base = base;
                    vm->marcos[vm->fm].es_constructor = 0;
                    vm->marcos[vm->fm].try_base = vm->try_depth;
                    vm->fm++;
                    ip = fn->inicio;
                } else {
                    Lg8Valor args[LG8_MAX_ARGS];
                    Lg8Valor r = lg8_val_nulo();
                    char ne[200];
                    int k;
                    if (argc > LG8_MAX_ARGS) { lg8_vm_error(vm, linea, "demasiados argumentos para funcion nativa"); return 0; }
                    if (argc > vm->sp) { lg8_vm_error(vm, linea, "pila de la VM vacia"); return 0; }
                    for (k = 0; k < argc; k++) args[k] = vm->pila[vm->sp - argc + k];
                    if (!lg8_nativa(nombre, args, argc, &r, ne, sizeof(ne), linea)) { lg8_vm_error(vm, linea, "%s", ne); return 0; }
                    vm->sp -= argc;
                    if (!lg8_vm_push(vm, r)) return 0;
                }
                break;
            }
            case LG8_OP_RETURN: {
                Lg8Valor r = lg8_val_nulo();
                int base;
                int es_con = vm->marcos[vm->fm - 1].es_constructor;
                if (!es_con && vm->sp > vm->marcos[vm->fm - 1].base) {
                    r = lg8_vm_pop(vm);
                    if (vm->fallo) return 0;
                }
                if (vm->fm <= 1) return 1;
                base = vm->marcos[vm->fm - 1].base;
                if (es_con) r = vm->pila[base];
                vm->try_depth = vm->marcos[vm->fm - 1].try_base;
                vm->fm--;
                vm->sp = base;
                if (!lg8_vm_push(vm, r)) return 0;
                ip = vm->marcos[vm->fm].ret_ip;
                break;
            }
            case LG8_OP_IMPRIMIR: {
                int argc, base, k;
                Lg8Buf line = {0};
                if (ip >= m->ncodigo) { lg8_vm_error(vm, linea, "bytecode truncado"); return 0; }
                argc = m->codigo[ip++];
                if (argc > vm->sp) { lg8_vm_error(vm, linea, "pila de la VM vacia"); return 0; }
                base = vm->sp - argc;
                for (k = 0; k < argc; k++) {
                    if (k > 0) lg8_buf_addc(&line, ' ');
                    lg8_fmt_valor(&line, vm->pila[base + k]);
                }
                lg8_buf_addc(&line, '\n');
                lg8_vm_escribir(vm, line.d ? line.d : "", line.n);
                free(line.d);
                vm->sp = base;
                break;
            }
            case LG8_OP_LISTA: {
                int count, base, k;
                Lg8Lista *l;
                if (ip + 1 >= m->ncodigo) { lg8_vm_error(vm, linea, "bytecode truncado"); return 0; }
                count = (m->codigo[ip] << 8) | m->codigo[ip + 1];
                ip += 2;
                if (count > vm->sp) { lg8_vm_error(vm, linea, "pila de la VM vacia"); return 0; }
                base = vm->sp - count;
                l = lg8_nueva_lista(count);
                for (k = 0; k < count; k++) l->items[l->n++] = vm->pila[base + k];
                vm->sp = base;
                if (!lg8_vm_push(vm, lg8_val_obj((Lg8Obj *)l))) return 0;
                break;
            }
            case LG8_OP_INDICE_GET: {
                Lg8Valor idxv, cont;
                idxv = lg8_vm_pop(vm);
                if (vm->fallo) return 0;
                cont = lg8_vm_pop(vm);
                if (vm->fallo) return 0;
                if (lg8_es_lista(cont)) {
                    Lg8Lista *l = (Lg8Lista *)cont.obj;
                    int idx;
                    if (idxv.tipo != LG8_T_NUM || (double)(int)idxv.num != idxv.num) { lg8_vm_error(vm, linea, "indice no entero"); return 0; }
                    idx = (int)idxv.num;
                    if (idx < 0 || idx >= l->n) { lg8_vm_error(vm, linea, "indice fuera de rango"); return 0; }
                    if (!lg8_vm_push(vm, l->items[idx])) return 0;
                } else if (lg8_es_texto(cont)) {
                    Lg8Texto *t = (Lg8Texto *)cont.obj;
                    int idx;
                    if (idxv.tipo != LG8_T_NUM || (double)(int)idxv.num != idxv.num) { lg8_vm_error(vm, linea, "indice no entero"); return 0; }
                    idx = (int)idxv.num;
                    if (idx < 0 || idx >= t->largo) { lg8_vm_error(vm, linea, "indice fuera de rango"); return 0; }
                    if (!lg8_vm_push(vm, lg8_val_obj((Lg8Obj *)lg8_nuevo_texto(t->datos + idx, 1)))) return 0;
                } else if (lg8_es_dict(cont) || lg8_es_instancia(cont)) {
                    Lg8Dict *d = lg8_dict_de_valor(cont);
                    Lg8Buf kb = {0};
                    int idx;
                    lg8_fmt_valor(&kb, idxv);
                    idx = lg8_dict_buscar(d, kb.d ? kb.d : "", (int)kb.n);
                    free(kb.d);
                    if (idx < 0) { lg8_vm_error(vm, linea, "clave no existe"); return 0; }
                    if (!lg8_vm_push(vm, d->pares[idx].val)) return 0;
                } else {
                    lg8_vm_error(vm, linea, "solo se puede indexar lista, texto, diccionario u objeto");
                    return 0;
                }
                break;
            }
            case LG8_OP_INDICE_SET: {
                Lg8Valor val, idxv, cont;
                val = lg8_vm_pop(vm);
                if (vm->fallo) return 0;
                idxv = lg8_vm_pop(vm);
                if (vm->fallo) return 0;
                cont = lg8_vm_pop(vm);
                if (vm->fallo) return 0;
                if (lg8_es_lista(cont)) {
                    Lg8Lista *l = (Lg8Lista *)cont.obj;
                    int idx;
                    if (idxv.tipo != LG8_T_NUM || (double)(int)idxv.num != idxv.num) { lg8_vm_error(vm, linea, "indice no entero"); return 0; }
                    idx = (int)idxv.num;
                    if (idx < 0 || idx >= l->n) { lg8_vm_error(vm, linea, "indice fuera de rango"); return 0; }
                    l->items[idx] = val;
                } else if (lg8_es_dict(cont) || lg8_es_instancia(cont)) {
                    Lg8Dict *d = lg8_dict_de_valor(cont);
                    Lg8Buf kb = {0};
                    lg8_fmt_valor(&kb, idxv);
                    lg8_dict_poner(d, kb.d ? kb.d : "", (int)kb.n, val);
                    free(kb.d);
                } else {
                    lg8_vm_error(vm, linea, "solo se puede asignar indice en lista, diccionario u objeto");
                    return 0;
                }
                break;
            }
            case LG8_OP_LONGITUD: {
                Lg8Valor a = lg8_vm_pop(vm);
                if (vm->fallo) return 0;
                if (lg8_es_lista(a)) { if (!lg8_vm_push(vm, lg8_val_num(((Lg8Lista *)a.obj)->n))) return 0; }
                else if (lg8_es_dict(a) || lg8_es_instancia(a)) { if (!lg8_vm_push(vm, lg8_val_num(lg8_dict_de_valor(a)->n))) return 0; }
                else if (lg8_es_texto(a)) {
                    Lg8Texto *t = (Lg8Texto *)a.obj;
                    int k, c = 0;
                    for (k = 0; k < t->largo; k++) if (((unsigned char)t->datos[k] & 0xC0) != 0x80) c++;
                    if (!lg8_vm_push(vm, lg8_val_num(c))) return 0;
                } else { lg8_vm_error(vm, linea, "longitud requiere lista, texto, diccionario u objeto"); return 0; }
                break;
            }
            case LG8_OP_DICT: {
                int count, base, k;
                Lg8Dict *d;
                if (ip + 1 >= m->ncodigo) { lg8_vm_error(vm, linea, "bytecode truncado"); return 0; }
                count = (m->codigo[ip] << 8) | m->codigo[ip + 1];
                ip += 2;
                if (count * 2 > vm->sp) { lg8_vm_error(vm, linea, "pila de la VM vacia"); return 0; }
                base = vm->sp - count * 2;
                d = lg8_nuevo_dict(count);
                for (k = 0; k < count; k++) {
                    Lg8Buf kb = {0};
                    lg8_fmt_valor(&kb, vm->pila[base + k * 2]);
                    lg8_dict_poner(d, kb.d ? kb.d : "", (int)kb.n, vm->pila[base + k * 2 + 1]);
                    free(kb.d);
                }
                vm->sp = base;
                if (!lg8_vm_push(vm, lg8_val_obj((Lg8Obj *)d))) return 0;
                break;
            }
            case LG8_OP_PROPIEDAD_GET: {
                int ci, idx;
                const char *nombre;
                Lg8Valor obj;
                Lg8Dict *d;
                if (ip + 1 >= m->ncodigo) { lg8_vm_error(vm, linea, "bytecode truncado"); return 0; }
                ci = (m->codigo[ip] << 8) | m->codigo[ip + 1];
                ip += 2;
                if (ci < 0 || ci >= m->nconst || !lg8_es_texto(m->consts[ci])) { lg8_vm_error(vm, linea, "nombre de propiedad no valido"); return 0; }
                nombre = ((Lg8Texto *)m->consts[ci].obj)->datos;
                obj = lg8_vm_pop(vm);
                if (vm->fallo) return 0;
                d = lg8_dict_de_valor(obj);
                if (!d) { lg8_vm_error(vm, linea, "la propiedad %s requiere objeto o diccionario", nombre); return 0; }
                idx = lg8_dict_buscar(d, nombre, (int)strlen(nombre));
                if (idx < 0) { lg8_vm_error(vm, linea, "propiedad no existe: %s", nombre); return 0; }
                if (!lg8_vm_push(vm, d->pares[idx].val)) return 0;
                break;
            }
            case LG8_OP_PROPIEDAD_SET: {
                int ci;
                const char *nombre;
                Lg8Valor obj, val;
                Lg8Dict *d;
                if (ip + 1 >= m->ncodigo) { lg8_vm_error(vm, linea, "bytecode truncado"); return 0; }
                ci = (m->codigo[ip] << 8) | m->codigo[ip + 1];
                ip += 2;
                if (ci < 0 || ci >= m->nconst || !lg8_es_texto(m->consts[ci])) { lg8_vm_error(vm, linea, "nombre de propiedad no valido"); return 0; }
                nombre = ((Lg8Texto *)m->consts[ci].obj)->datos;
                val = lg8_vm_pop(vm);
                if (vm->fallo) return 0;
                obj = lg8_vm_pop(vm);
                if (vm->fallo) return 0;
                d = lg8_dict_de_valor(obj);
                if (!d) { lg8_vm_error(vm, linea, "la propiedad %s requiere objeto o diccionario", nombre); return 0; }
                lg8_dict_poner(d, nombre, (int)strlen(nombre), val);
                break;
            }
            case LG8_OP_METODO: {
                int ci, argc, nip;
                const char *nombre;
                Lg8Valor rec;
                Lg8Clase *cl;
                Lg8Fn *fn;
                if (ip + 2 >= m->ncodigo) { lg8_vm_error(vm, linea, "bytecode truncado"); return 0; }
                ci = (m->codigo[ip] << 8) | m->codigo[ip + 1];
                ip += 2;
                argc = m->codigo[ip++];
                if (ci < 0 || ci >= m->nconst || !lg8_es_texto(m->consts[ci])) { lg8_vm_error(vm, linea, "nombre de metodo no valido"); return 0; }
                nombre = ((Lg8Texto *)m->consts[ci].obj)->datos;
                if (argc + 1 > vm->sp) { lg8_vm_error(vm, linea, "pila de la VM vacia"); return 0; }
                rec = vm->pila[vm->sp - argc - 1];
                if (!lg8_es_instancia(rec)) { lg8_vm_error(vm, linea, "solo se puede llamar metodos de un objeto"); return 0; }
                cl = ((Lg8Instancia *)rec.obj)->clase;
                fn = lg8_clase_buscar_metodo(cl, nombre);
                if (!fn) { lg8_vm_error(vm, linea, "metodo no encontrado en la clase %s: %s", cl ? cl->nombre : "?", nombre); return 0; }
                nip = lg8_vm_entra_metodo(vm, fn, argc, ip, 0, linea);
                if (nip < 0) return 0;
                ip = nip;
                break;
            }
            case LG8_OP_NUEVO: {
                int ci, argc, nip, k;
                const char *nombre;
                Lg8Clase *cl;
                Lg8Fn *crear;
                Lg8Instancia *in;
                if (ip + 2 >= m->ncodigo) { lg8_vm_error(vm, linea, "bytecode truncado"); return 0; }
                ci = (m->codigo[ip] << 8) | m->codigo[ip + 1];
                ip += 2;
                argc = m->codigo[ip++];
                if (ci < 0 || ci >= m->nconst || !lg8_es_texto(m->consts[ci])) { lg8_vm_error(vm, linea, "nombre de clase no valido"); return 0; }
                nombre = ((Lg8Texto *)m->consts[ci].obj)->datos;
                if (argc > vm->sp) { lg8_vm_error(vm, linea, "pila de la VM vacia"); return 0; }
                cl = lg8_modulo_buscar_clase(m, nombre);
                if (!cl) { lg8_vm_error(vm, linea, "clase no encontrada: %s", nombre); return 0; }
                crear = lg8_clase_buscar_metodo(cl, "crear");
                if (!crear) {
                    if (argc != 0) { lg8_vm_error(vm, linea, "la clase %s no define crear y recibio %d argumentos", nombre, argc); return 0; }
                    in = lg8_nueva_instancia(cl);
                    if (!lg8_vm_push(vm, lg8_val_obj((Lg8Obj *)in))) return 0;
                    break;
                }
                if (vm->sp >= LG8_STACK_MAX) { lg8_vm_error(vm, linea, "pila de la VM llena"); return 0; }
                in = lg8_nueva_instancia(cl);
                {
                    int base = vm->sp - argc;
                    for (k = vm->sp; k > base; k--) vm->pila[k] = vm->pila[k - 1];
                    vm->pila[base] = lg8_val_obj((Lg8Obj *)in);
                    vm->sp++;
                }
                nip = lg8_vm_entra_metodo(vm, crear, argc, ip, 1, linea);
                if (nip < 0) return 0;
                ip = nip;
                break;
            }
            case LG8_OP_ITERAR: {
                Lg8Valor idxv, cont;
                idxv = lg8_vm_pop(vm);
                if (vm->fallo) return 0;
                cont = lg8_vm_pop(vm);
                if (vm->fallo) return 0;
                if (idxv.tipo != LG8_T_NUM || (double)(int)idxv.num != idxv.num) { lg8_vm_error(vm, linea, "indice no entero"); return 0; }
                {
                    int idx = (int)idxv.num;
                    if (lg8_es_lista(cont)) {
                        Lg8Lista *l = (Lg8Lista *)cont.obj;
                        if (idx < 0 || idx >= l->n) { lg8_vm_error(vm, linea, "indice fuera de rango"); return 0; }
                        if (!lg8_vm_push(vm, l->items[idx])) return 0;
                    } else if (lg8_es_texto(cont)) {
                        Lg8Texto *t = (Lg8Texto *)cont.obj;
                        int b = 0, cp = 0, len = 1;
                        while (b < t->largo && cp < idx) {
                            b++;
                            while (b < t->largo && (((unsigned char)t->datos[b]) & 0xC0) == 0x80) b++;
                            cp++;
                        }
                        if (cp != idx || b >= t->largo) { lg8_vm_error(vm, linea, "indice fuera de rango"); return 0; }
                        while (b + len < t->largo && (((unsigned char)t->datos[b + len]) & 0xC0) == 0x80) len++;
                        if (!lg8_vm_push(vm, lg8_val_obj((Lg8Obj *)lg8_nuevo_texto(t->datos + b, len)))) return 0;
                    } else if (lg8_es_dict(cont) || lg8_es_instancia(cont)) {
                        Lg8Dict *d = lg8_dict_de_valor(cont);
                        if (idx < 0 || idx >= d->n) { lg8_vm_error(vm, linea, "indice fuera de rango"); return 0; }
                        if (!lg8_vm_push(vm, lg8_val_obj((Lg8Obj *)lg8_nuevo_texto(d->pares[idx].clave, d->pares[idx].largo)))) return 0;
                    } else {
                        lg8_vm_error(vm, linea, "para requiere lista, texto, diccionario u objeto");
                        return 0;
                    }
                }
                break;
            }
            case LG8_OP_TRY: {
                int catch_ip;
                if (ip + 1 >= m->ncodigo) { lg8_vm_error(vm, linea, "bytecode truncado"); return 0; }
                catch_ip = (m->codigo[ip] << 8) | m->codigo[ip + 1];
                ip += 2;
                if (catch_ip < 0 || catch_ip > m->ncodigo) { lg8_vm_error(vm, linea, "salto fuera de rango"); return 0; }
                if (vm->try_depth >= LG8_MAX_TRY) { lg8_vm_error(vm, linea, "intentar muy anidado"); return 0; }
                vm->try_info[vm->try_depth].sp = vm->sp;
                vm->try_info[vm->try_depth].fm = vm->fm;
                vm->try_info[vm->try_depth].ip = ip;
                vm->try_info[vm->try_depth].catch_ip = catch_ip;
                if (setjmp(vm->try_jmp[vm->try_depth]) == 0) {
                    vm->try_depth++;
                } else {
                    Lg8Valor ev;
                    int slot = vm->try_depth;
                    vm->sp = vm->try_info[slot].sp;
                    vm->fm = vm->try_info[slot].fm;
                    vm->fallo = 0;
                    ev = lg8_val_obj((Lg8Obj *)lg8_texto_cstr(vm->error));
                    if (!lg8_vm_push(vm, ev)) return 0;
                    ip = vm->try_info[slot].catch_ip;
                }
                break;
            }
            case LG8_OP_FIN_TRY:
                if (vm->try_depth > 0) vm->try_depth--;
                break;
            default:
                lg8_vm_error(vm, linea, "opcode desconocido: %d", (int)op);
                return 0;
        }
    }
}

static int lg8_correr_modulo(Lg8Modulo *m, int capturar, char **salida, char *err, size_t errcap) {
    Lg8VM *vm;
    Lg8VM *antes;
    int ok;
    if (salida) *salida = NULL;
    if (err && errcap) err[0] = 0;
    vm = (Lg8VM *)calloc(1, sizeof(Lg8VM));
    if (!vm) {
        if (err && errcap) snprintf(err, errcap, "sin memoria para la VM");
        return 0;
    }
    vm->mod = m;
    vm->fm = 1;
    vm->marcos[0].fn = NULL;
    vm->marcos[0].base = 0;
    vm->marcos[0].ret_ip = 0;
    vm->capturar = capturar;
    vm->max_pasos = LG8_MAX_PASOS;
    antes = lg8_vm_raiz;
    lg8_vm_raiz = vm;
    ok = lg8_vm_correr(vm);
    lg8_vm_raiz = antes;
    if (!ok) {
        if (err && errcap) snprintf(err, errcap, "%.*s", (int)(errcap - 1), vm->error[0] ? vm->error : "error de ejecucion");
        free(vm->salida);
        free(vm);
        return 0;
    }
    if (capturar) {
        if (salida) *salida = vm->salida;
        else free(vm->salida);
    } else {
        free(vm->salida);
    }
    free(vm);
    return 1;
}

/* ---------------------------------------------------------------------
 * 8) Desensamblador y bytecode portable (formato LGBYT1)
 * ------------------------------------------------------------------- */
static const char *lg8_op_nombre(int op) {
    switch ((Lg8Op)op) {
        case LG8_OP_CONST: return "CONST";
        case LG8_OP_NULO: return "NULO";
        case LG8_OP_POP: return "POP";
        case LG8_OP_GET_GLOBAL: return "GET_GLOBAL";
        case LG8_OP_SET_GLOBAL: return "SET_GLOBAL";
        case LG8_OP_GET_LOCAL: return "GET_LOCAL";
        case LG8_OP_SET_LOCAL: return "SET_LOCAL";
        case LG8_OP_ADD: return "ADD";
        case LG8_OP_SUB: return "SUB";
        case LG8_OP_MUL: return "MUL";
        case LG8_OP_DIV: return "DIV";
        case LG8_OP_MOD: return "MOD";
        case LG8_OP_NEG: return "NEG";
        case LG8_OP_NOT: return "NOT";
        case LG8_OP_BOOL: return "BOOL";
        case LG8_OP_EQ: return "EQ";
        case LG8_OP_NEQ: return "NEQ";
        case LG8_OP_LT: return "LT";
        case LG8_OP_GT: return "GT";
        case LG8_OP_LE: return "LE";
        case LG8_OP_GE: return "GE";
        case LG8_OP_JUMP: return "JUMP";
        case LG8_OP_JF: return "JF";
        case LG8_OP_JF_KEEP: return "JF_KEEP";
        case LG8_OP_JT_KEEP: return "JT_KEEP";
        case LG8_OP_LLAMA: return "LLAMA";
        case LG8_OP_RETURN: return "RETURN";
        case LG8_OP_IMPRIMIR: return "IMPRIMIR";
        case LG8_OP_LISTA: return "LISTA";
        case LG8_OP_INDICE_GET: return "INDICE_GET";
        case LG8_OP_INDICE_SET: return "INDICE_SET";
        case LG8_OP_LONGITUD: return "LONGITUD";
        case LG8_OP_DICT: return "DICT";
        case LG8_OP_PROPIEDAD_GET: return "PROPIEDAD_GET";
        case LG8_OP_PROPIEDAD_SET: return "PROPIEDAD_SET";
        case LG8_OP_METODO: return "METODO";
        case LG8_OP_NUEVO: return "NUEVO";
        case LG8_OP_ITERAR: return "ITERAR";
        case LG8_OP_TRY: return "TRY";
        case LG8_OP_FIN_TRY: return "FIN_TRY";
        default: return "??";
    }
}

static void lg8_const_repr(Lg8Modulo *m, int idx, char *out, size_t cap) {
    if (idx < 0 || idx >= m->nconst) {
        snprintf(out, cap, "<fuera de rango>");
        return;
    }
    if (m->consts[idx].tipo == LG8_T_NUM) snprintf(out, cap, "%.12g", m->consts[idx].num);
    else if (lg8_es_texto(m->consts[idx])) snprintf(out, cap, "\"%s\"", ((Lg8Texto *)m->consts[idx].obj)->datos);
    else snprintf(out, cap, "<valor>");
}

static char *lg8_desensamblar(Lg8Modulo *m) {
    Lg8Buf b = {0};
    int ip = 0;
    lg8_buf_printf(&b, "; PJScript bytecode LGBYT1  codigo=%d constantes=%d funciones=%d globales=%d\n",
                   m->ncodigo, m->nconst, m->nfns, m->nglob);
    while (ip < m->ncodigo) {
        int inicio = ip;
        int op = m->codigo[ip++];
        int linea = m->lineas[inicio];
        const char *nom = lg8_op_nombre(op);
        switch ((Lg8Op)op) {
            case LG8_OP_CONST: {
                int idx = ip + 1 < m->ncodigo ? (m->codigo[ip] << 8) | m->codigo[ip + 1] : -1;
                char rep[80];
                ip += 2;
                lg8_const_repr(m, idx, rep, sizeof(rep));
                lg8_buf_printf(&b, "%04d  %-13s %d  ; %s  (linea %d)\n", inicio, nom, idx, rep, linea);
                break;
            }
            case LG8_OP_GET_GLOBAL:
            case LG8_OP_SET_GLOBAL:
            case LG8_OP_JUMP:
            case LG8_OP_JF:
            case LG8_OP_JF_KEEP:
            case LG8_OP_JT_KEEP:
            case LG8_OP_TRY: {
                int v = ip + 1 < m->ncodigo ? (m->codigo[ip] << 8) | m->codigo[ip + 1] : -1;
                ip += 2;
                if (op == LG8_OP_GET_GLOBAL || op == LG8_OP_SET_GLOBAL)
                    lg8_buf_printf(&b, "%04d  %-13s %d  ; %s  (linea %d)\n", inicio, nom, v,
                                   (v >= 0 && v < m->nglob) ? m->gnombre[v] : "?", linea);
                else
                    lg8_buf_printf(&b, "%04d  %-13s -> %04d  (linea %d)\n", inicio, nom, v, linea);
                break;
            }
            case LG8_OP_GET_LOCAL:
            case LG8_OP_SET_LOCAL: {
                int v = ip < m->ncodigo ? m->codigo[ip] : -1;
                ip++;
                lg8_buf_printf(&b, "%04d  %-13s %d  (linea %d)\n", inicio, nom, v, linea);
                break;
            }
            case LG8_OP_LLAMA:
            case LG8_OP_METODO:
            case LG8_OP_NUEVO: {
                int ci = ip + 1 < m->ncodigo ? (m->codigo[ip] << 8) | m->codigo[ip + 1] : -1;
                int argc = ip + 2 < m->ncodigo ? m->codigo[ip + 2] : 0;
                char rep[80];
                ip += 3;
                lg8_const_repr(m, ci, rep, sizeof(rep));
                lg8_buf_printf(&b, "%04d  %-13s %s argc=%d  (linea %d)\n", inicio, nom, rep, argc, linea);
                break;
            }
            case LG8_OP_PROPIEDAD_GET:
            case LG8_OP_PROPIEDAD_SET: {
                int ci = ip + 1 < m->ncodigo ? (m->codigo[ip] << 8) | m->codigo[ip + 1] : -1;
                char rep[80];
                ip += 2;
                lg8_const_repr(m, ci, rep, sizeof(rep));
                lg8_buf_printf(&b, "%04d  %-13s %s  (linea %d)\n", inicio, nom, rep, linea);
                break;
            }
            case LG8_OP_IMPRIMIR: {
                int argc = ip < m->ncodigo ? m->codigo[ip] : 0;
                ip++;
                lg8_buf_printf(&b, "%04d  %-13s %d  (linea %d)\n", inicio, nom, argc, linea);
                break;
            }
            case LG8_OP_LISTA:
            case LG8_OP_DICT: {
                int cnt = ip + 1 < m->ncodigo ? (m->codigo[ip] << 8) | m->codigo[ip + 1] : -1;
                ip += 2;
                lg8_buf_printf(&b, "%04d  %-13s %d  (linea %d)\n", inicio, nom, cnt, linea);
                break;
            }
            default:
                lg8_buf_printf(&b, "%04d  %-13s  (linea %d)\n", inicio, nom, linea);
                break;
        }
    }
    lg8_buf_printf(&b, "; funciones:\n");
    for (int i = 0; i < m->nfns; i++) {
        Lg8Fn *f = m->fns[i];
        lg8_buf_printf(&b, ";   %s(%d) locales=%d  [%04d, %04d)\n", f->nombre, f->aridad, f->nlocales, f->inicio, f->fin);
    }
    if (m->nclases > 0) {
        lg8_buf_printf(&b, "; clases:\n");
        for (int i = 0; i < m->nclases; i++) {
            Lg8Clase *cl = m->clases[i];
            lg8_buf_printf(&b, ";   %s", cl->nombre);
            for (int j = 0; j < cl->nmetodos; j++) lg8_buf_printf(&b, " %s", cl->mnombre[j]);
            lg8_buf_addc(&b, '\n');
        }
    }
    return b.d ? b.d : (char *)calloc(1, 1);
}

typedef struct {
    unsigned char *d;
    size_t n;
    size_t cap;
} Lg8Bytes;

static void lg8_bs_reserva(Lg8Bytes *b, size_t extra) {
    if (b->n + extra > b->cap) {
        size_t nc = b->cap ? b->cap * 2 : 128;
        unsigned char *nd;
        while (nc < b->n + extra) nc *= 2;
        nd = (unsigned char *)realloc(b->d, nc);
        if (!nd) return;
        b->d = nd;
        b->cap = nc;
    }
}

static void lg8_bs_bytes(Lg8Bytes *b, const void *p, size_t n) {
    lg8_bs_reserva(b, n);
    if (!b->d) return;
    if (n > 0) memcpy(b->d + b->n, p, n);
    b->n += n;
}

static void lg8_bs_u8(Lg8Bytes *b, unsigned int v) {
    unsigned char c = (unsigned char)(v & 0xFF);
    lg8_bs_bytes(b, &c, 1);
}

static void lg8_bs_u32(Lg8Bytes *b, uint32_t v) {
    lg8_bs_u8(b, v & 0xFF);
    lg8_bs_u8(b, (v >> 8) & 0xFF);
    lg8_bs_u8(b, (v >> 16) & 0xFF);
    lg8_bs_u8(b, (v >> 24) & 0xFF);
}

static int lg8_fn_indice(Lg8Modulo *m, Lg8Fn *f) {
    int i;
    for (i = 0; i < m->nfns; i++)
        if (m->fns[i] == f) return i;
    return 0;
}

static int lg8_serializar(Lg8Modulo *m, Lg8Bytes *b) {
    int i;
    b->d = NULL;
    b->n = 0;
    b->cap = 0;
    lg8_bs_bytes(b, "LGBYT1", 6);
    lg8_bs_u32(b, (uint32_t)m->ncodigo);
    lg8_bs_bytes(b, m->codigo, (size_t)m->ncodigo);
    for (i = 0; i < m->ncodigo; i++) lg8_bs_u32(b, (uint32_t)m->lineas[i]);
    lg8_bs_u32(b, (uint32_t)m->nconst);
    for (i = 0; i < m->nconst; i++) {
        if (m->consts[i].tipo == LG8_T_NUM) {
            uint64_t bits = 0;
            memcpy(&bits, &m->consts[i].num, 8);
            lg8_bs_u8(b, 1);
            lg8_bs_bytes(b, &bits, 8);
        } else if (lg8_es_texto(m->consts[i])) {
            Lg8Texto *t = (Lg8Texto *)m->consts[i].obj;
            lg8_bs_u8(b, 2);
            lg8_bs_u32(b, (uint32_t)t->largo);
            lg8_bs_bytes(b, t->datos, (size_t)t->largo);
        } else {
            lg8_bs_u8(b, 0);
        }
    }
    lg8_bs_u32(b, (uint32_t)m->nfns);
    for (i = 0; i < m->nfns; i++) {
        Lg8Fn *f = m->fns[i];
        int l = (int)strlen(f->nombre);
        lg8_bs_u8(b, (unsigned int)l);
        lg8_bs_bytes(b, f->nombre, (size_t)l);
        lg8_bs_u32(b, (uint32_t)f->aridad);
        lg8_bs_u32(b, (uint32_t)f->nlocales);
        lg8_bs_u32(b, (uint32_t)f->inicio);
        lg8_bs_u32(b, (uint32_t)f->fin);
    }
    lg8_bs_u32(b, (uint32_t)m->nglob);
    for (i = 0; i < m->nglob; i++) {
        int l = (int)strlen(m->gnombre[i]);
        lg8_bs_u8(b, (unsigned int)l);
        lg8_bs_bytes(b, m->gnombre[i], (size_t)l);
    }
    lg8_bs_u32(b, (uint32_t)m->inicio_main);
    lg8_bs_u32(b, (uint32_t)m->nclases);
    for (i = 0; i < m->nclases; i++) {
        Lg8Clase *cl = m->clases[i];
        int l = (int)strlen(cl->nombre);
        int j;
        lg8_bs_u8(b, (unsigned int)l);
        lg8_bs_bytes(b, cl->nombre, (size_t)l);
        lg8_bs_u32(b, (uint32_t)cl->nmetodos);
        for (j = 0; j < cl->nmetodos; j++) {
            int lm = (int)strlen(cl->mnombre[j]);
            lg8_bs_u8(b, (unsigned int)lm);
            lg8_bs_bytes(b, cl->mnombre[j], (size_t)lm);
            lg8_bs_u32(b, (uint32_t)lg8_fn_indice(m, cl->metodos[j]));
        }
    }
    return b->d != NULL;
}

typedef struct {
    const unsigned char *d;
    size_t n;
    size_t pos;
} Lg8Lector;

static int lg8_le_u8(Lg8Lector *r, unsigned int *out) {
    if (r->pos + 1 > r->n) return 0;
    *out = r->d[r->pos++];
    return 1;
}

static int lg8_le_u32(Lg8Lector *r, uint32_t *out) {
    unsigned int a, b2, c, d;
    if (!lg8_le_u8(r, &a) || !lg8_le_u8(r, &b2) || !lg8_le_u8(r, &c) || !lg8_le_u8(r, &d)) return 0;
    *out = (uint32_t)a | ((uint32_t)b2 << 8) | ((uint32_t)c << 16) | ((uint32_t)d << 24);
    return 1;
}

static Lg8Modulo *lg8_cargar_bytes(const unsigned char *datos, size_t n, char *err, size_t errcap) {
    Lg8Lector r;
    Lg8Modulo *m;
    uint32_t v = 0;
    int i;
    r.d = datos;
    r.n = n;
    r.pos = 0;
    if (n < 6 || memcmp(datos, "LGBYT1", 6) != 0) {
        if (err && errcap) snprintf(err, errcap, "cabecera de bytecode no valida");
        return NULL;
    }
    r.pos = 6;
    m = (Lg8Modulo *)lg8_obj_nuevo(LG8_OBJ_MODULO, sizeof(Lg8Modulo));
    snprintf(m->origen, sizeof(m->origen), "bytecode");
    if (!lg8_le_u32(&r, &v) || v > LG8_MAX_CODIGO) { if (err) snprintf(err, errcap, "tamano de codigo no valido"); return NULL; }
    m->ncodigo = (int)v;
    if (r.n - r.pos < (size_t)m->ncodigo) { if (err) snprintf(err, errcap, "bytecode truncado"); return NULL; }
    m->codigo = (unsigned char *)lg8_memoria((size_t)m->ncodigo + 1);
    m->lineas = (int *)lg8_memoria(((size_t)m->ncodigo + 1) * sizeof(int));
    m->capcodigo = m->ncodigo + 1;
    if (m->ncodigo > 0) memcpy(m->codigo, r.d + r.pos, (size_t)m->ncodigo);
    r.pos += (size_t)m->ncodigo;
    for (i = 0; i < m->ncodigo; i++) {
        uint32_t ln;
        if (!lg8_le_u32(&r, &ln)) { if (err) snprintf(err, errcap, "lineas truncadas"); return NULL; }
        m->lineas[i] = (int)ln;
    }
    if (!lg8_le_u32(&r, &v) || v > LG8_MAX_CONST) { if (err) snprintf(err, errcap, "constantes no validas"); return NULL; }
    m->nconst = (int)v;
    if (m->nconst > 0) m->consts = (Lg8Valor *)lg8_memoria((size_t)m->nconst * sizeof(Lg8Valor));
    for (i = 0; i < m->nconst; i++) {
        unsigned int tp, largo;
        if (!lg8_le_u8(&r, &tp)) { if (err) snprintf(err, errcap, "constante truncada"); return NULL; }
        if (tp == 1) {
            uint64_t bits = 0;
            double d;
            if (r.n - r.pos < 8) { if (err) snprintf(err, errcap, "numero truncado"); return NULL; }
            memcpy(&bits, r.d + r.pos, 8);
            memcpy(&d, &bits, 8);
            r.pos += 8;
            m->consts[i] = lg8_val_num(d);
        } else if (tp == 2) {
            if (!lg8_le_u32(&r, &largo) || largo > (uint32_t)(r.n - r.pos)) { if (err) snprintf(err, errcap, "texto truncado"); return NULL; }
            m->consts[i] = lg8_val_obj((Lg8Obj *)lg8_nuevo_texto((const char *)r.d + r.pos, (int)largo));
            r.pos += largo;
        } else {
            if (err) snprintf(err, errcap, "tipo de constante no valido");
            return NULL;
        }
    }
    if (!lg8_le_u32(&r, &v) || v > LG8_MAX_FNS) { if (err) snprintf(err, errcap, "funciones no validas"); return NULL; }
    m->nfns = (int)v;
    if (m->nfns > 0) m->fns = (Lg8Fn **)lg8_memoria((size_t)m->nfns * sizeof(Lg8Fn *));
    for (i = 0; i < m->nfns; i++) {
        unsigned int l; uint32_t a, nl, ini, fin;
        Lg8Fn *f;
        if (!lg8_le_u8(&r, &l) || l > 31) { if (err) snprintf(err, errcap, "nombre de funcion no valido"); return NULL; }
        {
            char nom[32];
            size_t k;
            if (r.n - r.pos < l) { if (err) snprintf(err, errcap, "funcion truncada"); return NULL; }
            for (k = 0; k < l; k++) nom[k] = (char)r.d[r.pos + k];
            nom[l] = 0;
            r.pos += l;
            if (!lg8_le_u32(&r, &a) || !lg8_le_u32(&r, &nl) || !lg8_le_u32(&r, &ini) || !lg8_le_u32(&r, &fin)) { if (err) snprintf(err, errcap, "funcion truncada"); return NULL; }
            if (a > LG8_MAX_PARAMS || nl > LG8_MAX_LOCALES || ini > fin || (int)fin > m->ncodigo) { if (err) snprintf(err, errcap, "datos de funcion no validos"); return NULL; }
            f = lg8_nueva_fn(nom, (int)a);
            f->nlocales = (int)nl;
            f->inicio = (int)ini;
            f->fin = (int)fin;
            m->fns[i] = f;
        }
    }
    if (!lg8_le_u32(&r, &v) || v > LG8_MAX_GLOBALES) { if (err) snprintf(err, errcap, "globales no validas"); return NULL; }
    m->nglob = (int)v;
    for (i = 0; i < m->nglob; i++) {
        unsigned int l;
        if (!lg8_le_u8(&r, &l) || l > 31) { if (err) snprintf(err, errcap, "nombre global no valido"); return NULL; }
        if (r.n - r.pos < l) { if (err) snprintf(err, errcap, "global truncada"); return NULL; }
        {
            size_t k;
            for (k = 0; k < l; k++) m->gnombre[i][k] = (char)r.d[r.pos + k];
            m->gnombre[i][l] = 0;
            r.pos += l;
        }
    }
    if (!lg8_le_u32(&r, &v) || (int)v > m->ncodigo) { if (err) snprintf(err, errcap, "inicio de main no valido"); return NULL; }
    m->inicio_main = (int)v;
    if (r.pos < r.n) {
        if (!lg8_le_u32(&r, &v) || v > LG8_MAX_CLASES) { if (err) snprintf(err, errcap, "tabla de clases no valida"); return NULL; }
        m->nclases = (int)v;
        if (m->nclases > 0) m->clases = (Lg8Clase **)lg8_memoria((size_t)m->nclases * sizeof(Lg8Clase *));
        for (i = 0; i < m->nclases; i++) {
            unsigned int l, lm, nm;
            char nom[32], mnom[32];
            uint32_t fi;
            Lg8Clase *cl;
            size_t k;
            if (!lg8_le_u8(&r, &l) || l > 31) { if (err) snprintf(err, errcap, "nombre de clase no valido"); return NULL; }
            if (r.n - r.pos < l) { if (err) snprintf(err, errcap, "clase truncada"); return NULL; }
            for (k = 0; k < l; k++) nom[k] = (char)r.d[r.pos + k];
            nom[l] = 0;
            r.pos += l;
            if (!lg8_le_u32(&r, &nm) || nm > LG8_MAX_METODOS) { if (err) snprintf(err, errcap, "metodos de clase no validos"); return NULL; }
            cl = lg8_nueva_clase(nom);
            m->clases[i] = cl;
            for (unsigned int j = 0; j < nm; j++) {
                if (!lg8_le_u8(&r, &lm) || lm > 31) { if (err) snprintf(err, errcap, "nombre de metodo no valido"); return NULL; }
                if (r.n - r.pos < lm) { if (err) snprintf(err, errcap, "metodo truncado"); return NULL; }
                for (k = 0; k < lm; k++) mnom[k] = (char)r.d[r.pos + k];
                mnom[lm] = 0;
                r.pos += lm;
                if (!lg8_le_u32(&r, &fi) || fi >= (uint32_t)m->nfns) { if (err) snprintf(err, errcap, "indice de metodo no valido"); return NULL; }
                lg8_clase_metodo(cl, mnom, m->fns[fi]);
            }
        }
    }
    return m;
}

static int lg8_hex_val(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

static char *lg8_hex_codificar(const unsigned char *d, size_t n) {
    static const char *hx = "0123456789abcdef";
    char *s = (char *)malloc(n * 2 + 1);
    size_t i;
    if (!s) return NULL;
    for (i = 0; i < n; i++) {
        s[i * 2] = hx[(d[i] >> 4) & 15];
        s[i * 2 + 1] = hx[d[i] & 15];
    }
    s[n * 2] = 0;
    return s;
}

static int lg8_hex_decodificar(const char *hex, unsigned char **out, size_t *out_n) {
    size_t n = strlen(hex), i;
    unsigned char *d;
    if (n == 0 || (n & 1) || n > 2 * 1024 * 1024) return 0;
    d = (unsigned char *)malloc(n / 2);
    if (!d) return 0;
    for (i = 0; i < n; i += 2) {
        int a = lg8_hex_val(hex[i]);
        int b = lg8_hex_val(hex[i + 1]);
        if (a < 0 || b < 0) {
            free(d);
            return 0;
        }
        d[i / 2] = (unsigned char)((a << 4) | b);
    }
    *out = d;
    *out_n = n / 2;
    return 1;
}

/* ---------------------------------------------------------------------
 * 9) Funciones vm_* para PJScript y CLI (--vm, --bc)
 * ------------------------------------------------------------------- */
static int lg8_registrar(Lg8Modulo *m) {
    int i;
    for (i = 0; i < LG8_MAX_MODULOS; i++) {
        if (!lg8_modulos[i]) {
            lg8_modulos[i] = m;
            return i + 1;
        }
    }
    return 0;
}

static Lg8Modulo *lg8_modulo_id(int id) {
    if (id < 1 || id > LG8_MAX_MODULOS) return NULL;
    return lg8_modulos[id - 1];
}

static Valor lg8_dict_estado(void) {
    char *claves[] = {"objetos", "bytes", "umbral", "recolecciones", "liberados"};
    Valor vals[5];
    Valor r;
    int k;
    vals[0] = val_num(lg8_gc.objetos);
    vals[1] = val_num((double)lg8_gc.bytes);
    vals[2] = val_num((double)lg8_gc.umbral);
    vals[3] = val_num(lg8_gc.recolecciones);
    vals[4] = val_num(lg8_gc.liberados);
    r = val_dict(claves, vals, 5);
    for (k = 0; k < 5; k++) val_free(vals[k]);
    return r;
}

static Valor lg_nivel8_dispatch(const char *fn, int *manejado, int linea) {
    *manejado = 0;
    static const char *nombres[] = {
        "vm_evaluar", "vm_compilar", "vm_compilar_archivo", "vm_ejecutar",
        "vm_desensamblar", "vm_liberar", "vm_bytecode_hex", "vm_cargar_bytecode",
        "vm_info", "vm_gc_recolectar", "vm_gc_estado"
    };
    int conocido = 0;
    size_t k;
    Valor a[4];
    int n;
    Valor r = val_num(0);
    for (k = 0; k < sizeof(nombres) / sizeof(nombres[0]); k++)
        if (!strcmp(fn, nombres[k])) { conocido = 1; break; }
    if (!conocido) return val_num(0);
    *manejado = 1;
    n = lg_ext_parse_args(a, 4);
    if (!strcmp(fn, "vm_gc_estado")) {
        r = lg8_dict_estado();
    } else if (!strcmp(fn, "vm_gc_recolectar")) {
        r = val_num(lg8_gc_recolectar());
    } else if (!strcmp(fn, "vm_evaluar")) {
        if (n >= 1 && a[0].tipo == T_STR) {
            char err[256];
            Lg8Modulo *m = lg8_compilar(a[0].str ? a[0].str : "", "<memoria>", err, sizeof(err));
            if (!m) {
                lg_ext_liberar(a, n);
                error_suave(err, linea);
                return val_str("");
            }
            {
                char *salida = NULL;
                char rerr[256];
                if (!lg8_correr_modulo(m, 1, &salida, rerr, sizeof(rerr))) {
                    free(salida);
                    lg8_gc_recolectar();
                    lg_ext_liberar(a, n);
                    error_suave(rerr, linea);
                    return val_str("");
                }
                r = val_str(salida ? salida : "");
                free(salida);
            }
            lg8_gc_recolectar();
        } else {
            lg_ext_liberar(a, n);
            error_suave("vm_evaluar requiere texto", linea);
            return val_str("");
        }
    } else if (!strcmp(fn, "vm_compilar")) {
        if (n >= 1 && a[0].tipo == T_STR) {
            char err[256];
            Lg8Modulo *m = lg8_compilar(a[0].str ? a[0].str : "", "<memoria>", err, sizeof(err));
            int id;
            if (!m) {
                lg_ext_liberar(a, n);
                error_suave(err, linea);
                return val_num(0);
            }
            id = lg8_registrar(m);
            if (!id) {
                lg_ext_liberar(a, n);
                error_suave("demasiados modulos VM abiertos (max 16)", linea);
                return val_num(0);
            }
            r = val_num(id);
        } else {
            lg_ext_liberar(a, n);
            error_suave("vm_compilar requiere texto", linea);
            return val_num(0);
        }
    } else if (!strcmp(fn, "vm_compilar_archivo")) {
        if (n >= 1 && a[0].tipo == T_STR) {
            char *texto = lg_n6_leer_archivo_completo(a[0].str ? a[0].str : "", NULL);
            char err[256];
            Lg8Modulo *m;
            int id;
            if (!texto) {
                lg_ext_liberar(a, n);
                error_suave("vm_compilar_archivo: no se pudo leer el archivo", linea);
                return val_num(0);
            }
            m = lg8_compilar(texto, a[0].str ? a[0].str : "", err, sizeof(err));
            free(texto);
            if (!m) {
                lg_ext_liberar(a, n);
                error_suave(err, linea);
                return val_num(0);
            }
            id = lg8_registrar(m);
            if (!id) {
                lg_ext_liberar(a, n);
                error_suave("demasiados modulos VM abiertos (max 16)", linea);
                return val_num(0);
            }
            r = val_num(id);
        } else {
            lg_ext_liberar(a, n);
            error_suave("vm_compilar_archivo requiere ruta", linea);
            return val_num(0);
        }
    } else if (!strcmp(fn, "vm_ejecutar")) {
        Lg8Modulo *m = (n >= 1 && a[0].tipo == T_NUM) ? lg8_modulo_id((int)a[0].num) : NULL;
        if (!m) {
            lg_ext_liberar(a, n);
            error_suave("vm_ejecutar: id de modulo no valido", linea);
            return val_str("");
        }
        {
            char *salida = NULL;
            char rerr[256];
            if (!lg8_correr_modulo(m, 1, &salida, rerr, sizeof(rerr))) {
                free(salida);
                lg_ext_liberar(a, n);
                error_suave(rerr, linea);
                return val_str("");
            }
            r = val_str(salida ? salida : "");
            free(salida);
        }
    } else if (!strcmp(fn, "vm_desensamblar")) {
        Lg8Modulo *m = (n >= 1 && a[0].tipo == T_NUM) ? lg8_modulo_id((int)a[0].num) : NULL;
        if (!m) {
            lg_ext_liberar(a, n);
            error_suave("vm_desensamblar: id de modulo no valido", linea);
            return val_str("");
        }
        {
            char *t = lg8_desensamblar(m);
            r = val_str(t ? t : "");
            free(t);
        }
    } else if (!strcmp(fn, "vm_liberar")) {
        int id = (n >= 1 && a[0].tipo == T_NUM) ? (int)a[0].num : 0;
        if (lg8_modulo_id(id)) {
            lg8_modulos[id - 1] = NULL;
            r = val_num(1);
        } else {
            r = val_num(0);
        }
    } else if (!strcmp(fn, "vm_bytecode_hex")) {
        Lg8Modulo *m = (n >= 1 && a[0].tipo == T_NUM) ? lg8_modulo_id((int)a[0].num) : NULL;
        if (!m) {
            lg_ext_liberar(a, n);
            error_suave("vm_bytecode_hex: id de modulo no valido", linea);
            return val_str("");
        }
        {
            Lg8Bytes bs;
            char *hx;
            if (!lg8_serializar(m, &bs)) {
                free(bs.d);
                lg_ext_liberar(a, n);
                error_suave("vm_bytecode_hex: sin memoria", linea);
                return val_str("");
            }
            hx = lg8_hex_codificar(bs.d, bs.n);
            free(bs.d);
            r = val_str(hx ? hx : "");
            free(hx);
        }
    } else if (!strcmp(fn, "vm_cargar_bytecode")) {
        unsigned char *datos = NULL;
        size_t nd = 0;
        if (n >= 1 && a[0].tipo == T_STR && lg8_hex_decodificar(a[0].str ? a[0].str : "", &datos, &nd)) {
            char err[256];
            Lg8Modulo *m = lg8_cargar_bytes(datos, nd, err, sizeof(err));
            int id;
            free(datos);
            if (!m) {
                lg_ext_liberar(a, n);
                error_suave(err, linea);
                return val_num(0);
            }
            id = lg8_registrar(m);
            if (!id) {
                lg_ext_liberar(a, n);
                error_suave("demasiados modulos VM abiertos (max 16)", linea);
                return val_num(0);
            }
            r = val_num(id);
        } else {
            lg_ext_liberar(a, n);
            error_suave("vm_cargar_bytecode: hex no valido", linea);
            return val_num(0);
        }
    } else if (!strcmp(fn, "vm_info")) {
        Lg8Modulo *m = (n >= 1 && a[0].tipo == T_NUM) ? lg8_modulo_id((int)a[0].num) : NULL;
        if (!m) {
            lg_ext_liberar(a, n);
            error_suave("vm_info: id de modulo no valido", linea);
            return val_num(0);
        }
        {
            char *claves[] = {"codigo", "constantes", "funciones", "globales", "inicio", "clases"};
            Valor vals[6];
            int j;
            vals[0] = val_num(m->ncodigo);
            vals[1] = val_num(m->nconst);
            vals[2] = val_num(m->nfns);
            vals[3] = val_num(m->nglob);
            vals[4] = val_num(m->inicio_main);
            vals[5] = val_num(m->nclases);
            r = val_dict(claves, vals, 6);
            for (j = 0; j < 6; j++) val_free(vals[j]);
        }
    }
    lg_ext_liberar(a, n);
    return r;
}

static int lg8_cli(const char *ruta, int desensamblar) {
    char *texto = lg_n6_leer_archivo_completo(ruta, NULL);
    char err[256];
    Lg8Modulo *m;
    if (!texto) {
        fprintf(stderr, "no se pudo leer %s\n", ruta);
        return 1;
    }
    m = lg8_compilar(texto, ruta, err, sizeof(err));
    free(texto);
    if (!m) {
        fprintf(stderr, "error de compilacion: %s\n", err);
        return 1;
    }
    if (desensamblar) {
        char *t = lg8_desensamblar(m);
        if (t) {
            fputs(t, stdout);
            free(t);
        }
        return 0;
    }
    {
        char rerr[256];
        if (!lg8_correr_modulo(m, 0, NULL, rerr, sizeof(rerr))) {
            fprintf(stderr, "error de ejecucion: %s\n", rerr);
            lg8_gc_recolectar();
            return 1;
        }
    }
    lg8_gc_recolectar();
    return 0;
}

#endif /* LG_NIVEL8_H */
