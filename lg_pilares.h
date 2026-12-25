#ifndef LG_PILARES_H
#define LG_PILARES_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>

/* Externos de lg.c */
extern Valor val_num(double n);
extern Valor val_str(const char *s);
extern Valor val_copy(Valor orig);
extern void val_free(Valor v);
extern Variable *buscar_var(const char *nombre);
extern void set_var(const char *nombre, Valor val);
extern void push_scope(void);
extern void pop_scope(void);
extern Variable *crear_var(const char *nombre);
extern Valor llamar_funcion(char *nombre_func, int linea_llamada);
extern int retornando;
extern Valor valor_retorno;
extern int linea_actual;
extern char *p;
extern Valor expr(void);
extern void sp(void);
extern void error_suave(const char *m, int l);

/* Forward de lg_ast (definido en lg_ast.h) */


/* Wrapper para ejecutar nodo AST */
extern void lg_ast_ejecutar_nodo_pub(void *n);

/* Declaracion de Nodo/LgAstFunc acceso */

extern void *lg_ast_buscar_func_pub(const char *nombre);
extern int lg_ast_func_es_async(void *f);
extern void *lg_ast_func_cuerpo(void *f);
extern int lg_ast_func_nparams(void *f);
extern const char *lg_ast_func_param(void *f, int i);

/* ===================== PROMESA / ASYNC ===================== */
typedef struct Promesa {
    int estado; /* 0 pendiente, 1 resuelta, 2 rechazada */
    Valor valor;
} Promesa;

typedef struct TareaAsync {
    char fn[64];
    Valor *args;
    int nargs;
    Promesa *promesa;
    int ejecutada;
} TareaAsync;

static TareaAsync **tareas_async = NULL;
static __attribute__((unused)) int n_tareas_async = 0;
static __attribute__((unused)) int cap_tareas_async = 0;

static __attribute__((unused)) void encolar_tarea(TareaAsync *t) {
    if (n_tareas_async >= cap_tareas_async) {
        cap_tareas_async = cap_tareas_async ? cap_tareas_async * 2 : 8;
        tareas_async = realloc(tareas_async, cap_tareas_async * sizeof(TareaAsync *));
    }
    tareas_async[n_tareas_async++] = t;
}

static __attribute__((unused)) void ejecutar_tarea(TareaAsync *t) {
    if (t->ejecutada) return;
    t->ejecutada = 1;
    void *f = lg_ast_buscar_func_pub(t->fn);
    void *cuerpo = lg_ast_func_cuerpo(f);
    int np = lg_ast_func_nparams(f);
    push_scope();
    for (int i = 0; i < np && i < t->nargs; i++) {
        const char *pname = lg_ast_func_param(f, i);
        if (pname) {
            Variable *v = crear_var(pname);
            if (v) v->val = val_copy(t->args[i]);
        }
    }
    int ret_antes = retornando;
    Valor val_ret_antes = val_copy(valor_retorno);
    retornando = 0;
    valor_retorno = val_num(0);
    if (cuerpo) lg_ast_ejecutar_nodo_pub(cuerpo);
    t->promesa->valor = val_copy(valor_retorno);
    t->promesa->estado = 1;
    retornando = ret_antes;
    val_free(valor_retorno);
    valor_retorno = val_ret_antes;
    pop_scope();
}

static __attribute__((unused)) void bombear_planificador(void) {
    for (int i = 0; i < n_tareas_async; i++) {
        if (!tareas_async[i]->ejecutada) {
            ejecutar_tarea(tareas_async[i]);
        }
    }
}

void *lg_pilares_programar_async(const char *fn, void *args, int nargs) {
    TareaAsync *t = calloc(1, sizeof(TareaAsync));
    strncpy(t->fn, fn, 63);
    t->args = (Valor *)args;
    t->nargs = nargs;
    t->promesa = calloc(1, sizeof(Promesa));
    t->promesa->estado = 0;
    t->promesa->valor = val_num(0);
    encolar_tarea(t);
    return (void *)t->promesa;
}

Valor lg_pilares_esperar_promesa(void *pr) {
    Promesa *p = (Promesa *)pr;
    if (!p) return val_num(0);
    while (p->estado == 0) {
        bombear_planificador();
        if (p->estado == 0) {
            /* evitar bucle infinito: ejecutar una tarea pendiente */
            int progressed = 0;
            for (int i = 0; i < n_tareas_async; i++) {
                if (!tareas_async[i]->ejecutada) { ejecutar_tarea(tareas_async[i]); progressed = 1; break; }
            }
            if (!progressed) break;
        }
    }
    return val_copy(p->valor);
}


/* ===================== TENSORES ===================== */

static Tensor *tensor_nuevo(int *dims, int nd) {
    Tensor *t = calloc(1, sizeof(Tensor));
    t->num_dims = nd;
    t->dims = malloc(nd * sizeof(int));
    int total = 1;
    for (int i = 0; i < nd; i++) { t->dims[i] = dims[i]; total *= dims[i]; }
    t->total_elementos = total;
    t->data = calloc(total, sizeof(double));
    t->grad_node = NULL;
    t->refcount = 1;
    return t;
}

static __attribute__((unused)) int tensor_flat_index(Tensor *t, int *idxs) {
    int flat = 0;
    for (int i = 0; i < t->num_dims; i++) flat = flat * t->dims[i] + idxs[i];
    return flat;
}

static __attribute__((unused)) void tensor_indices_from_flat(Tensor *t, int flat, int *idxs) {
    int rem = flat;
    for (int i = t->num_dims - 1; i >= 0; i--) {
        idxs[i] = rem % t->dims[i];
        rem /= t->dims[i];
    }
}

static Tensor *tensor_copiar(Tensor *src) {
    if (!src) return NULL;
    Tensor *t = calloc(1, sizeof(Tensor));
    t->num_dims = src->num_dims;
    t->total_elementos = src->total_elementos;
    t->dims = malloc(src->num_dims * sizeof(int));
    memcpy(t->dims, src->dims, src->num_dims * sizeof(int));
    t->data = malloc(src->total_elementos * sizeof(double));
    memcpy(t->data, src->data, src->total_elementos * sizeof(double));
    t->grad_node = NULL;
    t->refcount = 1;
    return t;
}

static __attribute__((unused)) Valor tensor_a_valor(Tensor *t) {
    Valor v = val_num(0);
    v.tipo = T_TENSOR;
    v.tens = t;
    return v;
}

/* broadcast shape calc */
static __attribute__((unused)) int *broadcast_shapes(int *a, int na, int *b, int nb, int *out_nd) {
    int n = na > nb ? na : nb;
    int *res = malloc(n * sizeof(int));
    for (int i = 0; i < n; i++) {
        int da = (i < n - na) ? 1 : a[i - (n - na)];
        int db = (i < n - nb) ? 1 : b[i - (n - nb)];
        int d = da > db ? da : db;
        res[i] = d;
    }
    *out_nd = n;
    return res;
}

static __attribute__((unused)) int broadcast_index(Tensor *t, int *full_idxs, int full_nd) {
    /* map full index to t flat, treating size-1 dims as 0 */
    int idxs[16];
    int off = full_nd - t->num_dims;
    for (int i = 0; i < t->num_dims; i++) {
        int fi = i + off;
        int d = t->dims[i];
        idxs[i] = (d == 1) ? 0 : full_idxs[fi];
    }
    return tensor_flat_index(t, idxs);
}

static Tensor *tensor_broadcast(Tensor *src, int *target_dims, int target_nd) {
    if (!src) return NULL;
    Tensor *t = tensor_nuevo(target_dims, target_nd);
    int full_idxs[16];
    for (int flat = 0; flat < t->total_elementos; flat++) {
        tensor_indices_from_flat(t, flat, full_idxs);
        int si = broadcast_index(src, full_idxs, target_nd);
        t->data[flat] = src->data[si];
    }
    return t;
}

static Tensor *tensor_sumar(Tensor *a, Tensor *b) {
    if (!a || !b) return NULL;
    int nd;
    int *sh = broadcast_shapes(a->dims, a->num_dims, b->dims, b->num_dims, &nd);
    Tensor *ta = (a->num_dims == nd && memcmp(a->dims, sh, nd*sizeof(int))==0) ? a : tensor_broadcast(a, sh, nd);
    Tensor *tb = (b->num_dims == nd && memcmp(b->dims, sh, nd*sizeof(int))==0) ? b : tensor_broadcast(b, sh, nd);
    Tensor *r = tensor_nuevo(sh, nd);
    for (int i = 0; i < r->total_elementos; i++) r->data[i] = ta->data[i] + tb->data[i];
    if (ta != a) { free(ta->data); free(ta->dims); free(ta); }
    if (tb != b) { free(tb->data); free(tb->dims); free(tb); }
    free(sh);
    return r;
}

static Tensor *tensor_multiplicar_elem(Tensor *a, Tensor *b) {
    if (!a || !b) return NULL;
    int nd;
    int *sh = broadcast_shapes(a->dims, a->num_dims, b->dims, b->num_dims, &nd);
    Tensor *ta = (a->num_dims == nd && memcmp(a->dims, sh, nd*sizeof(int))==0) ? a : tensor_broadcast(a, sh, nd);
    Tensor *tb = (b->num_dims == nd && memcmp(b->dims, sh, nd*sizeof(int))==0) ? b : tensor_broadcast(b, sh, nd);
    Tensor *r = tensor_nuevo(sh, nd);
    for (int i = 0; i < r->total_elementos; i++) r->data[i] = ta->data[i] * tb->data[i];
    if (ta != a) { free(ta->data); free(ta->dims); free(ta); }
    if (tb != b) { free(tb->data); free(tb->dims); free(tb); }
    free(sh);
    return r;
}

static Tensor *tensor_matmul(Tensor *a, Tensor *b) {
    if (!a || !b || a->num_dims < 2 || b->num_dims < 2) return tensor_multiplicar_elem(a, b);
    int m = a->dims[a->num_dims-2];
    int k = a->dims[a->num_dims-1];
    int n = b->dims[b->num_dims-1];
    if (b->dims[b->num_dims-2] != k) return tensor_multiplicar_elem(a, b);
    int dims[2] = {m, n};
    Tensor *r = tensor_nuevo(dims, 2);
    for (int i = 0; i < m; i++)
        for (int j = 0; j < n; j++) {
            double s = 0;
            for (int t = 0; t < k; t++) s += a->data[i*k + t] * b->data[t*n + j];
            r->data[i*n + j] = s;
        }
    return r;
}

static Tensor *tensor_reshape(Tensor *src, int *new_dims, int new_nd) {
    if (!src) return NULL;
    int total = 1;
    for (int i = 0; i < new_nd; i++) total *= new_dims[i];
    if (total != src->total_elementos) return NULL;
    Tensor *t = calloc(1, sizeof(Tensor));
    t->num_dims = new_nd;
    t->dims = malloc(new_nd * sizeof(int));
    memcpy(t->dims, new_dims, new_nd * sizeof(int));
    t->total_elementos = total;
    t->data = malloc(total * sizeof(double));
    memcpy(t->data, src->data, total * sizeof(double));
    t->grad_node = NULL;
    t->refcount = 1;
    return t;
}

static Tensor *tensor_transponer(Tensor *src, int *perm, int perm_nd) {
    if (!src || perm_nd != src->num_dims) return NULL;
    int new_dims[16];
    for (int i = 0; i < src->num_dims; i++) new_dims[i] = src->dims[perm[i]];
    Tensor *r = tensor_nuevo(new_dims, src->num_dims);
    /* iterate all source flats */
    int idxs[16];
    for (int flat = 0; flat < src->total_elementos; flat++) {
        tensor_indices_from_flat(src, flat, idxs);
        int nidxs[16];
        for (int i = 0; i < src->num_dims; i++) nidxs[perm[i]] = idxs[i];
        /* compute new flat */
        int nflat = 0;
        for (int i = 0; i < src->num_dims; i++) nflat = nflat * new_dims[i] + nidxs[i];
        r->data[nflat] = src->data[flat];
    }
    return r;
}

static Tensor *tensor_sigmoide(Tensor *src) {
    if (!src) return NULL;
    Tensor *r = tensor_copiar(src);
    for (int i = 0; i < r->total_elementos; i++) r->data[i] = 1.0/(1.0+exp(-r->data[i]));
    return r;
}

static Tensor *tensor_relu(Tensor *src) {
    if (!src) return NULL;
    Tensor *r = tensor_copiar(src);
    for (int i = 0; i < r->total_elementos; i++) if (r->data[i] < 0) r->data[i] = 0;
    return r;
}

static Tensor *tensor_mse_t(Tensor *a, Tensor *b) {
    if (!a || !b || a->total_elementos != b->total_elementos) return NULL;
    double s = 0;
    for (int i = 0; i < a->total_elementos; i++) { double d = a->data[i]-b->data[i]; s += d*d; }
    s /= a->total_elementos;
    int dims[1] = {1};
    Tensor *r = tensor_nuevo(dims, 1);
    r->data[0] = s;
    return r;
}

static __attribute__((unused)) Valor tensor_a_lista(Tensor *t) {
    if (!t) return val_lista(NULL, 0);
    Valor *vs = malloc(t->total_elementos * sizeof(Valor));
    for (int i = 0; i < t->total_elementos; i++) vs[i] = val_num(t->data[i]);
    Valor r = val_lista(vs, t->total_elementos);
    free(vs);
    return r;
}

/* ===================== AUTOGRAD ===================== */

typedef struct NodoGrad NodoGrad;
struct NodoGrad {
    Tensor *valor;
    char *operacion;
    NodoGrad **padres;
    int num_padres;
    Tensor *gradiente;
    void (*backward)(NodoGrad *nodo);
};

typedef struct CintaGrad {
    NodoGrad **nodos;
    int num_nodos;
    int capacidad;
} CintaGrad;

static CintaGrad *cinta_global = NULL;
static __attribute__((unused)) int grad_activo = 0;

static __attribute__((unused)) void cinta_agregar(NodoGrad *n) {
    if (!cinta_global) { cinta_global = calloc(1, sizeof(CintaGrad)); }
    if (cinta_global->num_nodos >= cinta_global->capacidad) {
        cinta_global->capacidad = cinta_global->capacidad ? cinta_global->capacidad * 2 : 16;
        cinta_global->nodos = realloc(cinta_global->nodos, cinta_global->capacidad * sizeof(NodoGrad *));
    }
    cinta_global->nodos[cinta_global->num_nodos++] = n;
}

static Tensor *tensor_zeros_like(Tensor *src) {
    if (!src) return NULL;
    Tensor *t = calloc(1, sizeof(Tensor));
    t->num_dims = src->num_dims;
    t->total_elementos = src->total_elementos;
    t->dims = malloc(src->num_dims * sizeof(int));
    memcpy(t->dims, src->dims, src->num_dims * sizeof(int));
    t->data = calloc(src->total_elementos, sizeof(double));
    t->grad_node = NULL;
    t->refcount = 1;
    return t;
}

static __attribute__((unused)) void tensor_sumar_en_lugar(Tensor *a, Tensor *b) {
    if (!a || !b || a->total_elementos != b->total_elementos) return;
    for (int i = 0; i < a->total_elementos; i++) a->data[i] += b->data[i];
}

static __attribute__((unused)) int broadcast_flat_index(Tensor *in, Tensor *out, int out_flat) {
    if (!in || !out) return 0;
    if (in->total_elementos == 1) return 0;
    int *oc = malloc(out->num_dims * sizeof(int));
    tensor_indices_from_flat(out, out_flat, oc);
    int *ic = calloc(in->num_dims, sizeof(int));
    int offset = out->num_dims - in->num_dims;
    for (int i = 0; i < in->num_dims; i++) {
        int oi = i + offset;
        if (in->dims[i] == 1) ic[i] = 0;
        else ic[i] = (oi >= 0 && oi < out->num_dims) ? oc[oi] : 0;
    }
    int flat = tensor_flat_index(in, ic);
    free(oc); free(ic);
    return flat;
}

static __attribute__((unused)) void backward_suma(NodoGrad *nodo) {
    if (!nodo->gradiente) return;
    for (int i = 0; i < nodo->num_padres; i++) {
        NodoGrad *p = nodo->padres[i];
        if (!p || !p->valor) continue;
        if (!p->gradiente) p->gradiente = tensor_zeros_like(p->valor);
        int gn = nodo->gradiente->total_elementos;
        for (int j = 0; j < gn; j++) {
            int pj = broadcast_flat_index(p->valor, nodo->gradiente, j);
            p->gradiente->data[pj] += nodo->gradiente->data[j];
        }
    }
}

static __attribute__((unused)) void backward_mse(NodoGrad *nodo) {
    if (nodo->num_padres < 1) return;
    NodoGrad *ppred = nodo->padres[0];
    if (!ppred || !ppred->valor) return;
    if (!ppred->gradiente) ppred->gradiente = tensor_zeros_like(ppred->valor);
    Tensor *pred = ppred->valor;
    Tensor *target = (nodo->num_padres > 1 && nodo->padres[1]) ? nodo->padres[1]->valor : NULL;
    double go = (nodo->gradiente && nodo->gradiente->total_elementos>0) ? nodo->gradiente->data[0] : 1.0;
    int N = pred->total_elementos;
    for (int i = 0; i < N; i++) {
        int ti = target ? broadcast_flat_index(target, pred, i) : 0;
        double diff = pred->data[i] - (target ? target->data[ti] : 0.0);
        ppred->gradiente->data[i] += (2.0 * diff / N) * go;
    }
}

static __attribute__((unused)) void backward_mul(NodoGrad *nodo) {
    if (nodo->num_padres < 2) return;
    NodoGrad *pa = nodo->padres[0];
    NodoGrad *pb = nodo->padres[1];
    if (!pa || !pb || !pa->valor || !pb->valor) return;
    if (!pa->gradiente) pa->gradiente = tensor_zeros_like(pa->valor);
    if (!pb->gradiente) pb->gradiente = tensor_zeros_like(pb->valor);
    if (!nodo->gradiente) return;
    int N = nodo->gradiente->total_elementos;
    for (int i = 0; i < N; i++) {
        double g = nodo->gradiente->data[i];
        int pai = broadcast_flat_index(pa->valor, nodo->gradiente, i);
        int pbi = broadcast_flat_index(pb->valor, nodo->gradiente, i);
        pa->gradiente->data[pai] += g * pb->valor->data[pbi];
        pb->gradiente->data[pbi] += g * pa->valor->data[pai];
    }
}

static __attribute__((unused)) void iniciar_grad(void) {
    if (cinta_global) {
        /* liberar nodos anteriores */
        for (int i = 0; i < cinta_global->num_nodos; i++) {
            NodoGrad *n = cinta_global->nodos[i];
            if (n) {
                if (n->valor) { n->valor->refcount--; if (n->valor->refcount <= 0) { free(n->valor->data); free(n->valor->dims); free(n->valor); } }
                if (n->gradiente) { n->gradiente->refcount--; if (n->gradiente->refcount <= 0) { free(n->gradiente->data); free(n->gradiente->dims); free(n->gradiente); } }
                free(n->padres); free(n->operacion); free(n);
            }
        }
        free(cinta_global->nodos);
        free(cinta_global);
        cinta_global = NULL;
    }
    cinta_global = calloc(1, sizeof(CintaGrad));
    grad_activo = 1;
}

static __attribute__((unused)) void detener_grad(void) {
    grad_activo = 0;
}

static __attribute__((unused)) void tensor_con_grad(Valor t) {
    if (t.tipo != T_TENSOR || !t.tens) return;
    if (t.tens->grad_node) return;
    NodoGrad *n = calloc(1, sizeof(NodoGrad));
    n->valor = t.tens;
    if (n->valor) n->valor->refcount++;
    n->operacion = strdup("hoja");
    n->padres = NULL;
    n->num_padres = 0;
    n->gradiente = tensor_zeros_like(t.tens);
    n->backward = NULL;
    t.tens->grad_node = n;
    cinta_agregar(n);
}

static __attribute__((unused)) void backward(Valor res) {
    if (res.tipo != T_TENSOR || !res.tens || !res.tens->grad_node) return;
    NodoGrad *root = res.tens->grad_node;
    if (!root->gradiente) root->gradiente = tensor_zeros_like(root->valor);
    /* set gradient to ones */
    for (int i = 0; i < root->gradiente->total_elementos; i++) root->gradiente->data[i] = 1.0;
    if (!cinta_global) return;
    for (int i = cinta_global->num_nodos - 1; i >= 0; i--) {
        NodoGrad *n = cinta_global->nodos[i];
        if (n && n->backward) n->backward(n);
    }
}

static __attribute__((unused)) Valor gradiente_de(Valor t) {
    if (t.tipo != T_TENSOR || !t.tens || !t.tens->grad_node) return val_num(0);
    NodoGrad *n = t.tens->grad_node;
    if (!n->gradiente) return val_num(0);
    Tensor *c = tensor_copiar(n->gradiente);
    return tensor_a_valor(c);
}


/* ===================== DISPATCH ===================== */

int lg_pilares_imprimir_si_tensor(Valor v) {
    if (v.tipo == T_TENSOR && v.tens) {
        printf("Tensor(%d dims, %d elems): [", v.tens->num_dims, v.tens->total_elementos);
        for (int i = 0; i < v.tens->num_dims; i++) { if (i) printf(","); printf("%d", v.tens->dims[i]); }
        printf("]\n");
        return 1;
    }
    return 0;
}

static __attribute__((unused)) int valor_a_dims(Valor v, int *dims, int *nd) {
    if (v.tipo != T_LISTA) return 0;
    *nd = v.tam_lista;
    for (int i = 0; i < v.tam_lista; i++) dims[i] = (int)v.lista[i].num;
    return 1;
}

Valor lg_pilares_dispatch(const char *fn, int *matched, int linea_llamada) {
    *matched = 0;
    /* crear_tensor */
    if (!strcmp(fn, "crear_tensor")) {
        *matched = 1;
        sp(); if (*p == '(') p++;
        Valor arg = expr();
        sp();
        int dims[16]; int nd = 0;
        if (!valor_a_dims(arg, dims, &nd)) { val_free(arg); error_suave("crear_tensor requiere lista", linea_llamada); return val_num(0); }
        Tensor *t = tensor_nuevo(dims, nd);
        val_free(arg);
        if (*p == ')') p++;
        return tensor_a_valor(t);
    }
    if (!strcmp(fn, "tensor_get")) {
        *matched = 1;
        sp(); if (*p == '(') p++;
        Valor tv = expr();
        if (tv.tipo != T_TENSOR || !tv.tens) { val_free(tv); error_suave("no es tensor", linea_llamada); return val_num(0); }
        int idxs[16]; int nidx = 0;
        while (*p != ')') {
            sp();
            if (*p == ',') { p++; sp(); }
            if (*p == ')') break;
            Valor iv = expr();
            idxs[nidx++] = (int)iv.num;
            val_free(iv);
            sp();
        }
        if (*p == ')') p++;
        int flat = 0;
        for (int i = 0; i < nidx; i++) flat = flat * tv.tens->dims[i] + idxs[i];
        double val = tv.tens->data[flat];
        val_free(tv);
        return val_num(val);
    }
    if (!strcmp(fn, "tensor_set")) {
        *matched = 1;
        sp(); if (*p == '(') p++;
        Valor tv = expr();
        if (tv.tipo != T_TENSOR || !tv.tens) { val_free(tv); error_suave("no es tensor", linea_llamada); return val_num(0); }
        /* parse remaining args */
        Valor args[32]; int nargs = 0;
        args[nargs++] = tv;
        while (*p != ')') {
            sp();
            if (*p == ',') { p++; sp(); }
            if (*p == ')') break;
            Valor v = expr();
            args[nargs++] = v;
            sp();
        }
        if (*p == ')') p++;
        /* last is value */
        Valor valv = args[nargs-1];
        /* indices are args[1..nargs-2] */
        int idxs[16]; int nidx = 0;
        for (int i = 1; i < nargs-1; i++) idxs[nidx++] = (int)args[i].num;
        int flat = 0;
        for (int i = 0; i < nidx; i++) flat = flat * tv.tens->dims[i] + idxs[i];
        tv.tens->data[flat] = valv.num;
        for (int i = 0; i < nargs; i++) val_free(args[i]);
        return val_num(0);
    }
    if (!strcmp(fn, "tensor_reshape")) {
        *matched = 1;
        sp(); if (*p == '(') p++;
        Valor tv = expr();
        sp(); if (*p == ',') p++;
        Valor dv = expr();
        sp(); if (*p == ')') p++;
        int dims[16]; int nd = 0;
        valor_a_dims(dv, dims, &nd);
        Tensor *r = tensor_reshape(tv.tens, dims, nd);
        val_free(tv); val_free(dv);
        if (!r) return val_num(0);
        return tensor_a_valor(r);
    }
    if (!strcmp(fn, "tensor_transponer")) {
        *matched = 1;
        sp(); if (*p == '(') p++;
        Valor tv = expr();
        sp(); if (*p == ',') p++;
        Valor pv = expr();
        sp(); if (*p == ')') p++;
        int perm[16]; int pn = 0;
        valor_a_dims(pv, perm, &pn);
        Tensor *r = tensor_transponer(tv.tens, perm, pn);
        val_free(tv); val_free(pv);
        if (!r) return val_num(0);
        return tensor_a_valor(r);
    }
    if (!strcmp(fn, "tensor_broadcast")) {
        *matched = 1;
        sp(); if (*p == '(') p++;
        Valor tv = expr();
        sp(); if (*p == ',') p++;
        Valor dv = expr();
        sp(); if (*p == ')') p++;
        int dims[16]; int nd = 0;
        valor_a_dims(dv, dims, &nd);
        Tensor *r = tensor_broadcast(tv.tens, dims, nd);
        val_free(tv); val_free(dv);
        if (!r) return val_num(0);
        return tensor_a_valor(r);
    }
    if (!strcmp(fn, "tensor_sumar")) {
        *matched = 1;
        sp(); if (*p == '(') p++;
        Valor a = expr();
        sp(); if (*p == ',') p++;
        Valor b = expr();
        sp(); if (*p == ')') p++;
        Tensor *r = tensor_sumar(a.tens, b.tens);
        if (grad_activo) { tensor_con_grad(a); tensor_con_grad(b); }
        /* autograd tracking */
        if (grad_activo && r) {
            NodoGrad *ng = calloc(1, sizeof(NodoGrad));
            ng->valor = r;
            if (ng->valor) ng->valor->refcount++;
            ng->operacion = strdup("suma");
            ng->num_padres = 2;
            ng->padres = malloc(2 * sizeof(NodoGrad *));
            ng->padres[0] = a.tens ? a.tens->grad_node : NULL;
            ng->padres[1] = b.tens ? b.tens->grad_node : NULL;
            ng->gradiente = tensor_zeros_like(r);
            ng->backward = backward_suma;
            r->grad_node = ng;
            cinta_agregar(ng);
        }
        val_free(a); val_free(b);
        if (!r) return val_num(0);
        return tensor_a_valor(r);
    }
    if (!strcmp(fn, "tensor_multiplicar")) {
        *matched = 1;
        sp(); if (*p == '(') p++;
        Valor a = expr();
        sp(); if (*p == ',') p++;
        Valor b = expr();
        sp(); if (*p == ')') p++;
        Tensor *r = tensor_matmul(a.tens, b.tens);
        if (grad_activo) { tensor_con_grad(a); tensor_con_grad(b); }
        if (grad_activo && r) {
            NodoGrad *ng = calloc(1, sizeof(NodoGrad));
            ng->valor = r;
            if (ng->valor) ng->valor->refcount++;
            ng->operacion = strdup("mul");
            ng->num_padres = 2;
            ng->padres = malloc(2 * sizeof(NodoGrad *));
            ng->padres[0] = a.tens ? a.tens->grad_node : NULL;
            ng->padres[1] = b.tens ? b.tens->grad_node : NULL;
            ng->gradiente = tensor_zeros_like(r);
            ng->backward = backward_mul;
            r->grad_node = ng;
            cinta_agregar(ng);
        }
        val_free(a); val_free(b);
        if (!r) return val_num(0);
        return tensor_a_valor(r);
    }
    if (!strcmp(fn, "tensor_a_lista")) {
        *matched = 1;
        sp(); if (*p == '(') p++;
        Valor a = expr();
        sp(); if (*p == ')') p++;
        Valor r = tensor_a_lista(a.tens);
        val_free(a);
        return r;
    }
    if (!strcmp(fn, "tensor_sigmoide")) {
        *matched = 1;
        sp(); if (*p == '(') p++;
        Valor a = expr();
        sp(); if (*p == ')') p++;
        Tensor *r = tensor_sigmoide(a.tens);
        val_free(a);
        if (!r) return val_num(0);
        return tensor_a_valor(r);
    }
    if (!strcmp(fn, "tensor_relu")) {
        *matched = 1;
        sp(); if (*p == '(') p++;
        Valor a = expr();
        sp(); if (*p == ')') p++;
        Tensor *r = tensor_relu(a.tens);
        val_free(a);
        if (!r) return val_num(0);
        return tensor_a_valor(r);
    }
    if (!strcmp(fn, "tensor_mse")) {
        *matched = 1;
        sp(); if (*p == '(') p++;
        Valor a = expr();
        sp(); if (*p == ',') p++;
        Valor b = expr();
        sp(); if (*p == ')') p++;
        if (grad_activo) { tensor_con_grad(a); tensor_con_grad(b); }
        Tensor *r = tensor_mse_t(a.tens, b.tens);
        if (grad_activo && r) {
            NodoGrad *ng = calloc(1, sizeof(NodoGrad));
            ng->valor = r;
            if (ng->valor) ng->valor->refcount++;
            ng->operacion = strdup("mse");
            ng->num_padres = 2;
            ng->padres = malloc(2 * sizeof(NodoGrad *));
            ng->padres[0] = a.tens ? a.tens->grad_node : NULL;
            ng->padres[1] = b.tens ? b.tens->grad_node : NULL;
            ng->gradiente = tensor_zeros_like(r);
            /* backward handled specially via closure capturing a,b */
            /* store a,b tensors in grad_node? We'll compute in a generic backward_mse */
            ng->backward = backward_mse;
            r->grad_node = ng;
            cinta_agregar(ng);
        }
        val_free(a); val_free(b);
        if (!r) return val_num(0);
        return tensor_a_valor(r);
    }
    if (!strcmp(fn, "iniciar_grad")) {
        *matched = 1;
        sp(); if (*p == '(') p++;
        sp(); if (*p == ')') p++;
        iniciar_grad();
        return val_num(0);
    }
    if (!strcmp(fn, "detener_grad")) {
        *matched = 1;
        sp(); if (*p == '(') p++;
        sp(); if (*p == ')') p++;
        detener_grad();
        return val_num(0);
    }
    if (!strcmp(fn, "tensor_con_grad")) {
        *matched = 1;
        sp(); if (*p == '(') p++;
        Valor a = expr();
        sp(); if (*p == ')') p++;
        tensor_con_grad(a);
        return val_copy(a);
    }
    if (!strcmp(fn, "backward")) {
        *matched = 1;
        sp(); if (*p == '(') p++;
        Valor a = expr();
        sp(); if (*p == ')') p++;
        backward(a);
        val_free(a);
        return val_num(0);
    }
    if (!strcmp(fn, "gradiente_de")) {
        *matched = 1;
        sp(); if (*p == '(') p++;
        Valor a = expr();
        sp(); if (*p == ')') p++;
        Valor r = gradiente_de(a);
        val_free(a);
        return r;
    }
    /* async native helpers */
    if (!strcmp(fn, "leer_archivo_async")) {
        *matched = 1;
        sp(); if (*p == '(') p++;
        Valor a = expr();
        sp(); if (*p == ')') p++;
        /* read file synchronously into promise */
        Promesa *pr = calloc(1, sizeof(Promesa));
        pr->estado = 0;
        FILE *f = fopen(a.str, "r");
        char buf[1<<16]; buf[0]=0;
        if (f) { size_t _fr=fread(buf,1,(1<<16)-1,f); (void)_fr; fclose(f); }
        pr->valor = val_str(buf);
        pr->estado = 1;
        val_free(a);
        Valor v = val_num(0); v.tipo = T_PROMESA; v.promesa = pr; return v;
    }
    if (!strcmp(fn, "http_get_async")) {
        *matched = 1;
        sp(); if (*p == '(') p++;
        Valor a = expr();
        sp(); if (*p == ')') p++;
        Promesa *pr = calloc(1, sizeof(Promesa));
        pr->estado = 1;
        pr->valor = val_str("");
        val_free(a);
        Valor v = val_num(0); v.tipo = T_PROMESA; v.promesa = pr; return v;
    }
    if (!strcmp(fn, "dormir_async")) {
        *matched = 1;
        sp(); if (*p == '(') p++;
        Valor a = expr();
        sp(); if (*p == ')') p++;
        Promesa *pr = calloc(1, sizeof(Promesa));
        pr->estado = 1;
        pr->valor = val_num(0);
        val_free(a);
        Valor v = val_num(0); v.tipo = T_PROMESA; v.promesa = pr; return v;
    }
    if (!strcmp(fn, "esperar_todas")) {
        *matched = 1;
        sp(); if (*p == '(') p++;
        Valor a = expr();
        sp(); if (*p == ')') p++;
        Promesa *pr = calloc(1, sizeof(Promesa));
        pr->estado = 1;
        pr->valor = val_num(0);
        if (a.tipo == T_LISTA) {
            /* wait all */
            for (int i = 0; i < a.tam_lista; i++) {
                if (a.lista[i].tipo == T_PROMESA) {
                    Valor r = lg_pilares_esperar_promesa(a.lista[i].promesa);
                    val_free(r);
                }
            }
        }
        val_free(a);
        Valor v = val_num(0); v.tipo = T_PROMESA; v.promesa = pr; return v;
    }

    if (!strcmp(fn, "desde_json")) {
        *matched = 1;
        sp(); if (*p == '(') p++;
        Valor arg = expr();
        sp(); if (*p == ')') p++;
        if (arg.tipo != T_STR) { val_free(arg); error_suave("desde_json requiere string", linea_llamada); return val_num(0); }
        json_ptr = arg.str;
        Valor resultado = json_parse_value();
        val_free(arg);
        return resultado;
    }
    return val_num(0);
}

#endif /* LG_PILARES_H */

int lg_pilares_es_pilar(const char *fn) {
    if (!fn) return 0;
    if (!strcmp(fn,"crear_tensor")) return 1;
    if (!strncmp(fn,"tensor_",7)) return 1;
    if (!strcmp(fn,"iniciar_grad")) return 1;
    if (!strcmp(fn,"detener_grad")) return 1;
    if (!strcmp(fn,"tensor_con_grad")) return 1;
    if (!strcmp(fn,"backward")) return 1;
    if (!strcmp(fn,"gradiente_de")) return 1;
    if (!strcmp(fn,"desde_json")) return 1;
    if (!strcmp(fn,"leer_archivo_async")) return 1;
    if (!strcmp(fn,"http_get_async")) return 1;
    if (!strcmp(fn,"dormir_async")) return 1;
    if (!strcmp(fn,"esperar_todas")) return 1;
    return 0;
}

extern char *json_ptr;
extern Valor json_parse_value(void);


