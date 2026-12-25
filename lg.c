#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <math.h>
#include <time.h>
#include <curl/curl.h>
#include <sqlite3.h>
#include "lg_dynarray.h"
#include "lg_hashtable.h"
#include "lg_gc.h"
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <setjmp.h>
#include <signal.h>
#include <ncurses.h>
#include <fcntl.h>

// === PARCHES DE SEGURIDAD ===
typedef struct { char *d; size_t n, cap; } WBuf;

static void wb_add(WBuf *b, const char *s) {
    size_t len = strlen(s);
    if (b->n + len + 1 > b->cap) {
        b->cap = b->cap ? b->cap * 2 : 64;
        b->d = realloc(b->d, b->cap);
    }
    memcpy(b->d + b->n, s, len + 1);
    b->n += len;
}

#define MAX_TRY_DEPTH 64
static jmp_buf try_stack[MAX_TRY_DEPTH];
static int try_depth = 0;
// === FIN PARCHES ===
#define MAX_SCOPES 5000
#define MAX_VARS_PER_SCOPE 200
typedef struct { char nombre[32]; char metodos[20][32]; char params[20][5][32]; int nparams[20]; int lineas_inicio[20]; int lineas_fin[20]; int nmetodos; } Clase;
Clase *g_clases = NULL; int g_clases_cap = 0;
int nclases = 0;
typedef enum { T_NUM, T_STR, T_ADN, T_LISTA, T_DICT, T_ARCH, T_SQL, T_MATRIZ, T_OBJ, T_ESCENA, T_NODO, T_TENSOR, T_PROMESA } Tipo;
typedef struct Matriz { double *data; int filas; int cols; } Matriz;
typedef struct Tensor Tensor;
typedef struct Tensor { double *data; int *dims; int num_dims; int total_elementos; void *grad_node; int refcount; } Tensor;
typedef struct Valor { Tipo tipo; double num; char *str; struct Valor *lista; int tam_lista; char **dict_claves; struct Valor *dict_vals; int tam_dict; int arch_idx; int sql_idx; Matriz *mat; Tensor *tens; void *promesa; char *clase_nombre; int escena_idx; int nodo_idx; } Valor;
typedef struct { char nombre[32]; Valor val; } Variable;
typedef struct { 
    char nombre[32]; 
    char params[5][32]; 
    char param_tipos[5][32];
    char tipo_retorno[32];
    int nparams; 
    int linea_inicio; 
    int linea_fin; 
    int scope_definicion;
    Variable closure_vars[MAX_VARS_PER_SCOPE];
    int closure_nvars;
} Funcion;

/* ✅ NUEVO: Sistema de scopes anidados */
typedef struct {
    LgHashTable *vars;
} Scope;
LgDynArray *scopes_da = NULL;
#define scopes ((Scope *)scopes_da->data)
int nscopes = 1;  // Scope 0 = global, siempre existe

LgDynArray *funcs_da = NULL; /* reemplaza Funcion funcs[MAXF] */

Valor val_num(double n);
Valor val_str(const char *s);
Valor val_copy(Valor orig);
void val_free(Valor v);
Variable *crear_var(const char *nombre);
Variable *buscar_var(const char *nombre);
void set_var(const char *nombre, Valor val);
void push_scope(void);
void pop_scope(void);
void ejecutar_bloque(int inicio, int fin_linea, int es_funcion);
int comparar_valores(Valor a, Valor b);
int buscar_clave_dict(Valor *dict, const char *clave);
Valor expr(void);
Valor term(void);
Valor atomo(void);
Valor suma(void);

// Forward declarations
Valor val_num(double n);
Valor val_str(const char *s);
Valor val_copy(Valor orig);
void val_free(Valor v);
Variable *crear_var(const char *nombre);
Variable *buscar_var(const char *nombre);
void set_var(const char *nombre, Valor val);
void push_scope(void);
void pop_scope(void);
void ejecutar_bloque(int inicio, int fin_linea, int es_funcion);
int comparar_valores(Valor a, Valor b);
int buscar_clave_dict(Valor *dict, const char *clave);
Valor expr(void);
Valor term(void);
Valor atomo(void);
Valor suma(void);
char **g_L = NULL; int g_L_cap = 0;
char *g_es_modulo = NULL; int g_es_modulo_cap = 0;
int n = 0;
char *p;
int retornando = 0;
Valor valor_retorno;
#define LG_MAX_PILA 64
static const char *lg_pila_fn[LG_MAX_PILA];
static int lg_pila_linea[LG_MAX_PILA];
static int lg_pila_n = 0;
static int lg_traza_activa = 0;
FILE **g_archivos = NULL; int g_archivos_cap = 0;
int narch = 0;
sqlite3 **g_dbs = NULL; int g_dbs_cap = 0;
int ndbs = 0;
int *g_servidores = NULL; int g_servidores_cap = 0;
int nserv = 0;

typedef struct { char name[64]; long calls; double seconds; } LgPerfEntry;
LgDynArray *lg_perf_da = NULL;
static void lg_perf_record(const char *name, clock_t start) {
    if (!getenv("PJ_PERFIL")) return;
    if (!lg_perf_da) lg_perf_da = lg_da_crear(sizeof(LgPerfEntry), 16);
    LgPerfEntry *e = NULL;
    for (size_t i = 0; i < lg_perf_da->count; i++) {
        LgPerfEntry *x = (LgPerfEntry *)lg_da_obtener(lg_perf_da, i);
        if (x && !strcmp(x->name, name)) { e = x; break; }
    }
    if (!e) {
        LgPerfEntry z; memset(&z, 0, sizeof(z)); snprintf(z.name, sizeof(z.name), "%s", name ? name : "");
        lg_da_agregar(lg_perf_da, &z);
        e = (LgPerfEntry *)lg_da_obtener(lg_perf_da, lg_perf_da->count - 1);
    }
    if (e) {
        e->calls++;
        e->seconds += (double)(clock() - start) / CLOCKS_PER_SEC;
    }
}
static void lg_perf_report(void) {
    if (!getenv("PJ_PERFIL") || !lg_perf_da) return;
    fprintf(stderr, "\n--- PERFIL PJScript ---\n");
    for (size_t i = 0; i < lg_perf_da->count; i++) {
        LgPerfEntry *e = (LgPerfEntry *)lg_da_obtener(lg_perf_da, i);
        if (e) fprintf(stderr, "%s: llamadas=%ld tiempo=%.6f\n", e->name, e->calls, e->seconds);
    }
}

/* Debugger */
int lg_debug_activo = 0;
int lg_debug_step = 0;
int lg_debug_breaks[64];
int lg_debug_nbreaks = 0;
static int lg_debug_es_break(int linea) {
    for (int i = 0; i < lg_debug_nbreaks; i++) if (lg_debug_breaks[i] == linea) return 1;
    return 0;
}
/* === MOTOR GRÁFICO UNIVERSAL (FASE 1: TUI) === */
#define MAX_ESCENAS 10
#define MAX_NODOS 1000

typedef enum { NODO_RECT, NODO_TEXT, NODO_BTN } TipoNodo;

typedef struct {
    TipoNodo tipo;
    int x, y, w, h;
    char texto[256];
    char color[32];
    int activo;
} NodoUI;

typedef struct {
    int ancho, alto;
    int nodos[MAX_NODOS];
    int n_nodos;
    int activo;
} EscenaUI;

LgDynArray *escenas_da = NULL;
#define escenas ((EscenaUI *)escenas_da->data)
int n_escenas = 0;
LgDynArray *nodos_ui_da = NULL;
#define nodos_ui ((NodoUI *)nodos_ui_da->data)
int n_nodos_ui = 0;
// // #include "motor_tui.h"
// // #include "pj_nativas_ext.h"
// // #include "net_ext.h"

int ultimo_cliente_fd = -1;

// === STUBS PARA TERMUX ===
static Valor m_iniciar_tui(void){  return val_num(0); }
static Valor m_terminar_tui(void){  return val_num(0); }
static Valor m_crear_escena(int w,int h){ (void)w;(void)h; return val_num(0); }
static Valor m_crear_rectangulo(int x,int y,int w,int h,char*c){ (void)x;(void)y;(void)w;(void)h;(void)c; return val_num(0); }
static Valor m_crear_texto(int x,int y,char*t,char*c){ (void)x;(void)y;(void)t;(void)c; return val_num(0); }
static Valor m_agregar_nodo(int e,int n){ (void)e;(void)n; return val_num(0); }
static Valor m_renderizar(int e){ (void)e; return val_num(0); }
static Valor m_esperar_tecla(void){  return val_num(0); }
static Valor m_tecla(int ms){ (void)ms; return val_num(0); }
static Valor m_leer_tecla_especial(int ms){ (void)ms; return val_num(0); }
static Valor m_cambiar_texto(int n,char*t){ (void)n;(void)t; return val_num(0); }
static Valor m_mover_nodo(int n,int x,int y){ (void)n;(void)x;(void)y; return val_num(0); }
static Valor m_pausar(int ms){ (void)ms; return val_num(0); }
static Valor m_animar_mover(int e,int n,int x,int y,int ps,int ms){ (void)e;(void)n;(void)x;(void)y;(void)ps;(void)ms; return val_num(0); }
static Valor m_a_cadena(Valor v){ (void)v;return val_str("stub");}
static Valor m_demo_cubo3d(int e){ (void)e; return val_num(0); }
static Valor m_demo_cubo3d_solido(int e){ (void)e; return val_num(0); }
static Valor m_exportar_svg(Valor r){ (void)r;return val_str("stub");}
static Valor m_servir_grafica(Valor r,Valor pt){ (void)r;(void)pt; return val_num(0); }
static Valor m_animar_suave(int e,int n,int x,int y,int ps,int ms,char*es){ (void)e;(void)n;(void)x;(void)y;(void)ps;(void)ms;(void)es; return val_num(0); }
static Valor m_animar_secuencia(int e,int n,int nk,Valor*lista){ (void)e;(void)n;(void)nk;(void)lista; return val_num(0); }
static Valor m_ret_num(double n){ (void)n;return val_num(n);}

typedef struct { int dummy; } OficioDoc;
typedef struct { double *out_data; } IaMLP;
static OficioDoc* pj_oficio_get(int id) { (void)id; return NULL; }
static int pj_oficio_crear(const char *t) { (void)t; return 0; }
static int oficio_doc_titulo(OficioDoc *d, const char *t) { (void)d;(void)t; return 0; }
static int oficio_doc_parrafo(OficioDoc *d, const char *t) { (void)d;(void)t; return 0; }
static int oficio_doc_slide(OficioDoc *d, const char *ti, const char *cu) { (void)d;(void)ti;(void)cu; return 0; }
static int oficio_doc_tabla_nueva(OficioDoc *d, const char **ptrs, int nc) { (void)d;(void)ptrs;(void)nc; return 0; }
static int oficio_doc_agregar_fila_tabla(OficioDoc *d, int tb, const char **ptrs, int nc) { (void)d;(void)tb;(void)ptrs;(void)nc; return 0; }
static int oficio_exportar(OficioDoc *d, const char *r) { (void)d;(void)r; return 0; }
static int pj_parse_strs_csv(const char *s, char cols[][128], int max) { (void)s;(void)cols;(void)max; return 0; }
static int pj_ia_mlp_crear(int a, int b, int c) { (void)a;(void)b;(void)c; return 0; }
static IaMLP* pj_ia_mlp_get(int id) { (void)id; return NULL; }
static float ia_mlp_train_sample(IaMLP *m, float *x, float *y, float lr) { (void)m;(void)x;(void)y;(void)lr; return 0.0f; }
static void ia_mlp_forward(IaMLP *m, float *x) { (void)m;(void)x;}
static int pj_parse_floats_csv(const char *s, float *f, int max) { (void)s;(void)f;(void)max; return 0; }
static int ia_mem_guardar(const char *k, const char *v) { (void)k;(void)v; return 0; }
static const char* ia_mem_buscar(const char *k) { (void)k; return ""; }
#define OFICIO_MAX_COLS 10
// === FIN STUBS ===

// === SERVIDOR NO-BLOQUEANTE ===
static int *g_clientes = NULL; static int g_clientes_cap = 0;
static int nclientes = 0;
static int servidor_fd __attribute__((unused)) = -1;
// === FIN SERVIDOR NO-BLOQUEANTE ===

char *http_buf = NULL; size_t http_buf_len = 0; long http_codigo = 0;
jmp_buf jmp_errores; int en_intentar = 0; int linea_error = 0; char mensaje_error[1024] = "";
int linea_actual = 0;

int es_sino_si(char *linea) {
    char *p = linea;
    while(*p == ' ' || *p == '\t') p++;
    if(!strncmp(p, "sino", 4) && !isalnum(p[4]) && p[4] != '_') {
        p += 4;
        while(*p == ' ' || *p == '\t') p++;
        if(!strncmp(p, "si", 2) && !isalnum(p[2]) && p[2] != '_') {
            return 1;
        }
    }
    return 0;
}

void ejecutar_bloque(int inicio, int fin_linea, int es_funcion);
Valor val_str(const char *s);
static void _html_esc(const char *s, char *out, int max){
    int j=strlen(out);
    for(int i=0;s[i]&&j<max-8;i++){
        switch(s[i]){
            case '<':strcpy(out+j,"&lt;");j+=4;break;
            case '>':strcpy(out+j,"&gt;");j+=4;break;
            case '&':strcpy(out+j,"&amp;");j+=5;break;
            case '"':strcpy(out+j,"&quot;");j+=6;break;
            default:out[j++]=s[i];
        }
    }
    out[j]=0;
}
static void _html_render_raw(Valor *v, char *buf, int max){
    int len=strlen(buf); if(len>=max-2) return;
    if(v->tipo==T_STR){
        const char *s = v->str?v->str:"";
        int slen=strlen(s);
        if(len+slen < max-2) strcpy(buf+len, s);
    }
    else if(v->tipo==T_NUM){ snprintf(buf+len,max-len,"%g",v->num); }
    else if(v->tipo==T_LISTA){ for(int i=0;i<v->tam_lista;i++) _html_render_raw(&v->lista[i],buf,max); }
    else if(v->tipo==T_DICT){
        for(int i=0;i<v->tam_dict;i++){
            char tag[128]={0},attrs[512]={0};
            const char*key=v->dict_claves[i]; const char*at=strchr(key,'@');
            if(at){int tl=at-key; if(tl>=128)tl=127; strncpy(tag,key,tl); strncpy(attrs,at+1,511);
                   for(int k=0;attrs[k];k++) if(attrs[k]=='\'') attrs[k]='"';}
            else strncpy(tag,key,127);
            int blen=strlen(buf);
            if(attrs[0]) snprintf(buf+blen,max-blen,"<%s %s>",tag,attrs);
            else         snprintf(buf+blen,max-blen,"<%s>",tag);
            _html_render_raw(&v->dict_vals[i],buf,max);
            blen=strlen(buf); snprintf(buf+blen,max-blen,"</%s>",tag);
        }
    }
}
static void _html_render_text(Valor *v, char *buf, int max){
    int len=strlen(buf); if(len>=max-2) return;
    if(v->tipo==T_STR){ _html_esc(v->str?v->str:"",buf,max); }
    else if(v->tipo==T_NUM){ snprintf(buf+len,max-len,"%g",v->num); }
    else if(v->tipo==T_LISTA){ for(int i=0;i<v->tam_lista;i++) _html_render_text(&v->lista[i],buf,max); }
    else if(v->tipo==T_DICT){ _html_render_raw(v,buf,max); }
}
static void _html_tag(char *buf,int max,const char*tag,const char*attrs,Valor*children){
    int len=strlen(buf);
    if(attrs&&*attrs) snprintf(buf+len,max-len,"<%s %s>",tag,attrs);
    else              snprintf(buf+len,max-len,"<%s>",tag);
    if(children) _html_render_raw(children,buf,max);
    len=strlen(buf); snprintf(buf+len,max-len,"</%s>",tag);
}
static Valor _html_simple(const char*tag,Valor*c){
    char buf[4096]={0};
    int len=strlen(buf); snprintf(buf+len,sizeof(buf)-len,"<%s>",tag);
    _html_render_text(c,buf,sizeof(buf));
    len=strlen(buf); snprintf(buf+len,sizeof(buf)-len,"</%s>",tag);
    return val_str(buf);
}
static Valor _html_attr(const char*tag,const char*an,const char*av,Valor*c){
    char buf[65536]={0},attrs[2048]={0},esc[1024]={0};
    _html_esc(av?av:"",esc,sizeof(esc));
    snprintf(attrs,sizeof(attrs),"%s=\"%s\"",an,esc);
    int len=strlen(buf);
    snprintf(buf+len,sizeof(buf)-len,"<%s %s>",tag,attrs);
    _html_render_text(c,buf,sizeof(buf));
    len=strlen(buf); snprintf(buf+len,sizeof(buf)-len,"</%s>",tag);
    return val_str(buf);
}


// Forward declarations para OOP
void error_suave(const char *m, int l);
Valor val_num(double n);
Valor val_copy(Valor orig);
void val_free(Valor v);
void push_scope(void);
void pop_scope(void);
Variable *crear_var(const char *nombre);
Variable *buscar_var(const char *nombre);
void ejecutar_bloque(int inicio, int fin_linea, int es_funcion);
int buscar_clave_dict(Valor *dict, const char *clave);

Valor llamar_metodo(Valor *obj_ptr, const char *nombre_metodo, int linea_llamada) {
    Valor obj = *obj_ptr;
    if (obj.tipo != T_OBJ || !obj.clase_nombre) {
        error_suave("no es un objeto valido", linea_llamada);
        return val_num(0);
    }
    
    // Buscar la clase
    Clase *c = NULL;
    for(int i=0; i<nclases; i++) {
        if(strcmp(g_clases[i].nombre, obj.clase_nombre) == 0) {
            c = &g_clases[i];
            break;
        }
    }
    
    if (!c) {
        error_suave("clase no encontrada", linea_llamada);
        return val_num(0);
    }
    
    // Buscar el método
    int idx_metodo = -1;
    for(int i=0; i<c->nmetodos; i++) {
        if(strcmp(c->metodos[i], nombre_metodo) == 0) {
            idx_metodo = i;
            break;
        }
    }
    
    if (idx_metodo == -1) {
        error_suave("metodo no encontrado en la clase", linea_llamada);
        return val_num(0);
    }
    
    // Preparar el scope con 'esto'
    push_scope();
    Variable *v_esto = crear_var("esto");
    v_esto->val = val_copy(obj);
    
    int ret_antes = retornando;
    Valor val_ret_antes = val_copy(valor_retorno);
    retornando = 0;
    valor_retorno = val_num(0);
    
    ejecutar_bloque(c->lineas_inicio[idx_metodo], c->lineas_fin[idx_metodo], 1);

    // ACTUALIZAR el objeto original con los cambios hechos a 'esto'
    Variable *v_esto_final = buscar_var("esto");
    if (v_esto_final) {
        val_free(*obj_ptr);
        *obj_ptr = val_copy(v_esto_final->val);
    }
    
    Valor res = val_copy(valor_retorno);
    
    retornando = ret_antes;
    val_free(valor_retorno);
    valor_retorno = val_ret_antes;
    pop_scope();
    
    return res;
}

Valor llamar_funcion(char *nombre_func, int linea_llamada);
static Valor lg9_pipeline_etapa(Valor izquierda, int linea);
void leer_nombre(char *s);

int buscar_clave_dict(Valor *dict, const char *clave);
int comparar_valores(Valor a, Valor b) {
    if (a.tipo != b.tipo) return 0;
    if (a.tipo == T_NUM) return a.num == b.num;
    if (a.tipo == T_STR || a.tipo == T_ADN) return (a.str && b.str) ? strcmp(a.str, b.str) == 0 : (a.str == b.str);
    if (a.tipo == T_LISTA) {
        if (a.tam_lista != b.tam_lista) return 0;
        for (int i = 0; i < a.tam_lista; i++) if (!comparar_valores(a.lista[i], b.lista[i])) return 0;
        return 1;
    }
    if (a.tipo == T_DICT) {
        if (a.tam_dict != b.tam_dict) return 0;
        for (int i = 0; i < a.tam_dict; i++) {
            int j = buscar_clave_dict(&b, a.dict_claves[i]);
            if (j < 0) return 0;
            if (!comparar_valores(a.dict_vals[i], b.dict_vals[j])) return 0;
        }
        return 1;
    }
    return 0;
}

Valor expr(void);
Valor atomo(void);
int procesar_modulo(const char *ruta);
Valor val_num(double n);
Valor val_str(const char *s);
Valor val_lista(Valor *elems, int tam);
Valor val_dict(char **claves, Valor *vals, int tam);
Valor val_copy(Valor orig);
void val_free(Valor v);
void error_suave(const char *m, int l);
Variable *buscar_var(const char *nombre);
Variable *crear_var(const char *nombre);
void set_var(const char *nombre, Valor val);
void push_scope(void);
void pop_scope(void);

void error_suave(const char *m, int l) {
    if (try_depth > 0) {
        strncpy(mensaje_error, m, 1023);
        mensaje_error[1023] = 0;
        linea_error = l;
        longjmp(try_stack[try_depth - 1], 1);
    } else {
        fprintf(stderr, "error (linea %d): %s\n", l, m);
        for (int i = lg_pila_n - 1; i >= 0; i--)
            fprintf(stderr, "  en %s (llamada en linea %d)\n", lg_pila_fn[i], lg_pila_linea[i]);
        exit(1);
    }
}
Valor val_num(double n) { Valor v; v.tipo=T_NUM; v.num=n; v.str=NULL; v.lista=NULL; v.tam_lista=0; v.dict_claves=NULL; v.dict_vals=NULL; v.tam_dict=0; v.arch_idx=-1; v.sql_idx=-1; v.mat=NULL; return v; }
Valor val_str(const char *s) { Valor v; v.tipo=T_STR; v.num=0; v.str=lg_gc_strdup(s?s:""); v.lista=NULL; v.tam_lista=0; v.dict_claves=NULL; v.dict_vals=NULL; v.tam_dict=0; v.arch_idx=-1; v.sql_idx=-1; v.mat=NULL; return v; }
Valor val_lista(Valor *elems, int tam) { Valor v=val_num(0); v.tipo=T_LISTA; v.tam_lista=tam; v.lista=lg_gc_malloc(tam*sizeof(Valor)); for(int i=0;i<tam;i++) v.lista[i]=val_copy(elems[i]); return v; }
Valor val_dict(char **claves, Valor *vals, int tam) { Valor v=val_num(0); v.tipo=T_DICT; v.tam_dict=tam; v.dict_claves=lg_gc_malloc(tam*sizeof(char*)); v.dict_vals=lg_gc_malloc(tam*sizeof(Valor)); for(int i=0;i<tam;i++){v.dict_claves[i]=lg_gc_strdup(claves[i]); v.dict_vals[i]=val_copy(vals[i]);} return v; }
void leer_string(char *buf, int max, char quote) { int i = 0; while (*p && *p != quote && i < max-1) { if (*p == '\\' && p[1]) { p++; switch(*p) { case 'n': buf[i++] = '\n'; break; case 't': buf[i++] = '\t'; break; case 'r': buf[i++] = '\r'; break; case '\\': buf[i++] = '\\'; break; case '\'': buf[i++] = '\''; break; case '"': buf[i++] = '"'; break; default: buf[i++] = '\\'; buf[i++] = *p; break; } p++; } else { buf[i++] = *p++; } } buf[i] = 0; if (*p == quote) p++; }
Valor val_copy(Valor orig) { Valor v; v.tipo=orig.tipo; v.num=orig.num; v.lista=NULL; v.tam_lista=0; v.dict_claves=NULL; v.dict_vals=NULL; v.tam_dict=0; v.arch_idx=orig.arch_idx; v.sql_idx=orig.sql_idx; v.escena_idx=orig.escena_idx; v.nodo_idx=orig.nodo_idx; v.mat=NULL; v.tens=NULL; v.promesa=NULL; v.str=NULL; v.clase_nombre = (orig.tipo==T_OBJ && orig.clase_nombre) ? strdup(orig.clase_nombre) : NULL; if (orig.tipo==T_STR || orig.tipo==T_ADN) v.str = orig.str ? lg_gc_strdup(orig.str) : NULL; else if (orig.tipo==T_LISTA) { v.tam_lista=orig.tam_lista; v.lista=lg_gc_malloc(v.tam_lista*sizeof(Valor)); for(int i=0;i<v.tam_lista;i++) v.lista[i]=val_copy(orig.lista[i]); } else if (orig.tipo==T_DICT || orig.tipo==T_OBJ) {
        v.tam_dict=orig.tam_dict; v.dict_claves=lg_gc_malloc(v.tam_dict*sizeof(char*)); v.dict_vals=lg_gc_malloc(v.tam_dict*sizeof(Valor)); for(int i=0;i<v.tam_dict;i++){v.dict_claves[i]=lg_gc_strdup(orig.dict_claves[i]); v.dict_vals[i]=val_copy(orig.dict_vals[i]);} } else if (orig.tipo==T_MATRIZ && orig.mat) { v.mat = malloc(sizeof(Matriz)); v.mat->filas=orig.mat->filas; v.mat->cols=orig.mat->cols; v.mat->data = malloc(v.mat->filas * v.mat->cols * sizeof(double)); memcpy(v.mat->data, orig.mat->data, v.mat->filas * v.mat->cols * sizeof(double)); } else if (orig.tipo==T_TENSOR && orig.tens) { v.tens = orig.tens; if (v.tens) v.tens->refcount++; } v.promesa = orig.promesa; return v; }
void val_free(Valor v) { /* GC gestiona str/lista/dict/claves; solo liberamos manuales */ if(v.tipo==T_ESCENA||v.tipo==T_NODO) return; if (v.tipo==T_OBJ && v.clase_nombre) free(v.clase_nombre); if (v.tipo==T_MATRIZ && v.mat) { free(v.mat->data); free(v.mat); } if (v.tipo==T_TENSOR && v.tens) { v.tens->refcount--; if (v.tens->refcount <= 0) { free(v.tens->data); free(v.tens->dims); free(v.tens); } } }

void lg_gc_marcar_valor(void *vp) {
    Valor *v = (Valor *)vp;
    if (!v) return;
    if (v->tipo == T_STR || v->tipo == T_ADN) {
        LgGcHdr *h = lg_gc_hdr(v->str);
        if (h && !h->marcado) h->marcado = 1;
    } else if (v->tipo == T_LISTA) {
        LgGcHdr *h = lg_gc_hdr(v->lista);
        if (h && !h->marcado) h->marcado = 1;
        for (int i = 0; i < v->tam_lista; i++) lg_gc_marcar_valor(&v->lista[i]);
    } else if (v->tipo == T_DICT || v->tipo == T_OBJ) {
        LgGcHdr *h1 = lg_gc_hdr(v->dict_claves);
        if (h1 && !h1->marcado) h1->marcado = 1;
        LgGcHdr *h2 = lg_gc_hdr(v->dict_vals);
        if (h2 && !h2->marcado) h2->marcado = 1;
        for (int i = 0; i < v->tam_dict; i++) {
            LgGcHdr *hc = lg_gc_hdr(v->dict_claves[i]);
            if (hc && !hc->marcado) hc->marcado = 1;
            lg_gc_marcar_valor(&v->dict_vals[i]);
        }
    }
}

static void lg_gc_marcar_roots_impl(void) {
    /* scopes */
    for (int s = 0; s < nscopes; s++) {
        if (!scopes[s].vars) continue;
        LgHtIter it; lg_ht_iter_inicio(&it, scopes[s].vars);
        const char *k; void *v;
        while (lg_ht_iter_siguiente(&it, &k, &v)) {
            Variable *var = (Variable *)v;
            if (var) lg_gc_marcar_valor(&var->val);
        }
    }
    /* funcs closures */
    if (funcs_da) {
        for (size_t i = 0; i < funcs_da->count; i++) {
            Funcion *f = (Funcion *)lg_da_obtener(funcs_da, i);
            if (!f) continue;
            for (int j = 0; j < f->closure_nvars; j++) {
                lg_gc_marcar_valor(&f->closure_vars[j].val);
            }
        }
    }
    /* valor_retorno */
    lg_gc_marcar_valor(&valor_retorno);
}


/* ✅ NUEVO: Funciones de scope */
void push_scope(void) {
    if (!scopes_da || nscopes >= (int)scopes_da->count) {
        Scope z = {0}; z.vars = lg_ht_crear(64);
        lg_da_agregar(scopes_da, &z);
    }
    if (scopes[nscopes].vars) lg_ht_liberar(scopes[nscopes].vars, NULL);
    scopes[nscopes].vars = lg_ht_crear(64);
    nscopes++;
}
void pop_scope(void) {
    if (nscopes <= 1) return;
    nscopes--;
    if (scopes[nscopes].vars) {
        LgHtIter it; lg_ht_iter_inicio(&it, scopes[nscopes].vars);
        const char *k; void *v;
        while (lg_ht_iter_siguiente(&it, &k, &v)) { Variable *vv = (Variable *)v; if (vv) { val_free(vv->val); free(vv); } }
        lg_ht_liberar(scopes[nscopes].vars, NULL);
        scopes[nscopes].vars = NULL;
    }
}

Variable *buscar_var(const char *nombre) {
    for (int s = nscopes - 1; s >= 0; s--) {
        if (!scopes[s].vars) continue;
        LgHtIter it; lg_ht_iter_inicio(&it, scopes[s].vars);
        const char *k; void *v;
        while (lg_ht_iter_siguiente(&it, &k, &v)) {
            Variable *var = (Variable *)v;
            if (var && !strcmp(var->nombre, nombre)) return var;
        }
    }
    return NULL;
}

Variable *crear_var(const char *nombre) {
    Scope *scope = &scopes[nscopes - 1];
    if (!scope->vars) scope->vars = lg_ht_crear(64);
    Variable *var = (Variable *)malloc(sizeof(Variable));
    if (!var) return NULL;
    strncpy(var->nombre, nombre, 31); var->nombre[31] = 0;
    var->val = val_num(0);
    lg_ht_set(scope->vars, nombre, var);
    return var;
}

void set_var(const char *nombre, Valor val) {
    /* Buscar variable existente y actualizar, o crear si no existe */
    Variable *v = buscar_var(nombre);
    if (v) {
        val_free(v->val); v->val = val;
    } else {
        Variable *nv = crear_var(nombre);
        if (nv) nv->val = val;
    }
}

int kw(char *s, char *k) { int l=strlen(k); return !strncmp(s,k,l)&&!isalnum((unsigned char)s[l])&&s[l]!='_'; }
int kw_linea(char *linea, char *k) {
    char *s = linea;
    while(*s == ' ' || *s == '\t') s++;
    int l = strlen(k);
    return !strncmp(s, k, l) && !isalnum((unsigned char)s[l]) && s[l] != '_';
}

Funcion *buscar_func(const char *nombre) { if (!funcs_da) return NULL; size_t nf = funcs_da->count; for (size_t i = 0; i < nf; i++) { Funcion *f = (Funcion *)lg_da_obtener(funcs_da, i); if (f && !strcmp(f->nombre, nombre)) return f; } return NULL; }
void sp(void) { while(*p==' '||*p=='\t'||*p=='\n'||*p=='\r') p++; }
void leer_nombre(char *s) { int i=0; while((isalnum((unsigned char)*p)||*p=='_')&&i<31) s[i++]=*p++; s[i]=0; }
int buscar_clave_dict(Valor *dict, const char *clave) { for(int i=0;i<dict->tam_dict;i++) if(!strcmp(dict->dict_claves[i],clave)) return i; return -1; }
char *json_ptr;
void json_sp() { while(*json_ptr==' '||*json_ptr=='\t'||*json_ptr=='\n'||*json_ptr=='\r') json_ptr++; }
Valor json_parse_value();
Valor json_parse_string() { json_ptr++; char buf[4096]; int i=0; while (*json_ptr && *json_ptr != '"' && i < 4095) { if (*json_ptr == '\\' && json_ptr[1]) { json_ptr++; switch(*json_ptr) { case 'n': buf[i++] = '\n'; break; case 't': buf[i++] = '\t'; break; case 'r': buf[i++] = '\r'; break; case '\\': buf[i++] = '\\'; break; case '"': buf[i++] = '"'; break; case '/': buf[i++] = '/'; break; default: buf[i++] = '\\'; buf[i++] = *json_ptr; break; } json_ptr++; } else { buf[i++] = *json_ptr++; } } buf[i] = 0; if (*json_ptr == '"') json_ptr++; return val_str(buf); }
Valor json_parse_number() { char *end; double v = strtod(json_ptr, &end); json_ptr = end; return val_num(v); }
Valor json_parse_array() { json_ptr++; Valor elems[500]; int tam = 0; json_sp(); if (*json_ptr != ']') { while(1) { json_sp(); if(tam>=500){error_suave("lista muy larga",linea_actual); break;} elems[tam++] = json_parse_value(); json_sp(); if (*json_ptr == ',') json_ptr++; else break; } } json_sp(); if (*json_ptr == ']') json_ptr++; return val_lista(elems, tam); }
Valor json_parse_object() { json_ptr++; char *claves[100]; Valor vals[100]; int tam = 0; json_sp(); if (*json_ptr != '}') { while(1) { json_sp(); if (*json_ptr != '"') error_suave("JSON: clave debe ser string", linea_actual); Valor clave_val = json_parse_string(); claves[tam] = lg_gc_strdup(clave_val.str); val_free(clave_val); json_sp(); if (*json_ptr != ':') error_suave("JSON: se esperaba ':'", linea_actual); json_ptr++; json_sp(); vals[tam] = json_parse_value(); tam++; if(tam>=100){error_suave("objeto muy grande",linea_actual); break;} json_sp(); if (*json_ptr == ',') json_ptr++; else break; } } json_sp(); if (*json_ptr == '}') json_ptr++; return val_dict(claves, vals, tam); }
Valor json_parse_value() { json_sp(); if (*json_ptr == '"') return json_parse_string(); if (*json_ptr == '[') return json_parse_array(); if (*json_ptr == '{') return json_parse_object(); if (*json_ptr == '-' || isdigit((unsigned char)*json_ptr)) return json_parse_number(); if (!strncmp(json_ptr, "true", 4)) { json_ptr += 4; return val_num(1); } if (!strncmp(json_ptr, "false", 5)) { json_ptr += 5; return val_num(0); } if (!strncmp(json_ptr, "null", 4)) { json_ptr += 4; return val_str(""); } error_suave("JSON: valor no valido", linea_actual); return val_num(0); }

// === NUEVO JSON SEGURO CON WBuf ===
static void json_ser(Valor v, WBuf *b) {
    char t[64];
    switch (v.tipo) {
    case T_NUM: snprintf(t, sizeof t, "%.15g", v.num); wb_add(b, t); break;
    case T_STR:
        wb_add(b, "\"");
        for (const char *q = v.str ? v.str : ""; *q; q++) {
            if (*q == '"') wb_add(b, "\\\"");
            else if (*q == '\\') wb_add(b, "\\\\");
            else if (*q == '\n') wb_add(b, "\\n");
            else if (*q == '\t') wb_add(b, "\\t");
            else { char c[2] = {*q, 0}; wb_add(b, c); }
        }
        wb_add(b, "\"");
        break;
    case T_LISTA:
        wb_add(b, "[");
        for (int i = 0; i < v.tam_lista; i++) { if (i) wb_add(b, ","); json_ser(v.lista[i], b); }
        wb_add(b, "]");
        break;
    case T_DICT:
        wb_add(b, "{");
        for (int i = 0; i < v.tam_dict; i++) {
            if (i) wb_add(b, ",");
            Valor k = val_str(v.dict_claves[i]);
            json_ser(k, b); val_free(k);
            wb_add(b, ":");
            json_ser(v.dict_vals[i], b);
        }
        wb_add(b, "}");
        break;
    default: wb_add(b, "null");
    }
}

void json_serialize(Valor v, char *buf, int max, int indent) { (void)indent;
    WBuf jb = {0};
    json_ser(v, &jb);
    if (jb.d) { strncpy(buf, jb.d, max - 1); buf[max - 1] = 0; free(jb.d); }
    else { buf[0] = 0; }
}
// === FIN NUEVO JSON ===
size_t curl_callback(void *contents, size_t size, size_t nmemb, void *userp) { (void)userp; size_t total = size * nmemb; char *new_buf = realloc(http_buf, http_buf_len + total + 1); if (!new_buf) return 0; http_buf = new_buf; memcpy(http_buf + http_buf_len, contents, total); http_buf_len += total; http_buf[http_buf_len] = 0; return total; }
typedef struct { Valor *filas; int nfilas; char **columnas; int ncols; } ResultadoSQL;
int sql_callback(void *data, int ncols, char **values, char **colnames) { ResultadoSQL *r = (ResultadoSQL*)data; if (r->nfilas == 0) { r->ncols = ncols; r->columnas = malloc(ncols * sizeof(char*)); for (int i = 0; i < ncols; i++) r->columnas[i] = strdup(colnames[i]); } if(r->nfilas >= 10000){error_suave("consulta devuelve demasiadas filas",linea_actual); return 1;} Valor *cols = lg_gc_malloc(ncols * sizeof(Valor)); for (int i = 0; i < ncols; i++) cols[i] = val_str(values[i] ? values[i] : ""); char **claves = lg_gc_malloc(ncols * sizeof(char*)); for (int i = 0; i < ncols; i++) claves[i] = lg_gc_strdup(r->columnas[i]); r->filas[r->nfilas] = val_dict(claves, cols, ncols); r->nfilas++; return 0; }
Valor aplicar_acceso(Valor base) { 
    while (*p == '.' || *p == '[') { 
        if (*p == '.') {
            p++;
            char nombre_metodo[32];
            leer_nombre(nombre_metodo);
            sp();
            if (*p == '(') {
                // Es una llamada a método
                base = llamar_metodo(&base, nombre_metodo, linea_actual);
            } else {
                // Es acceso a propiedad
                if (base.tipo != T_OBJ) { error_suave("no es un objeto", linea_actual); }
                int idx = buscar_clave_dict(&base, nombre_metodo);
                if (idx < 0) { error_suave("propiedad no existe", linea_actual); }
                Valor temp = val_copy(base.dict_vals[idx]);
                val_free(base);
                base = temp;
            }
        } else if (*p == '[') { p++; if (*p == '"' || *p == '\'') { char q = *p; p++; char clave[256]; int i = 0; while (*p && *p != q && i < 255) clave[i++] = *p++; clave[i] = 0; if (*p == q) p++; sp(); if (*p == ']') p++; if (base.tipo != T_DICT) { val_free(base); error_suave("no es diccionario", linea_actual); } int idx = buscar_clave_dict(&base, clave); if (idx < 0) { val_free(base); error_suave("clave no existe", linea_actual); } Valor temp = val_copy(base.dict_vals[idx]); val_free(base); base = temp; } else { Valor idx_val = expr(); sp(); if (*p == ']') p++; int idx = (int)idx_val.num; val_free(idx_val); if (base.tipo != T_LISTA) { val_free(base); error_suave("no es lista", linea_actual); } if (idx < 0 || idx >= base.tam_lista) { val_free(base); error_suave("indice fuera de rango", linea_actual); } Valor temp = val_copy(base.lista[idx]); val_free(base); base = temp; } sp(); 
        } 
    } 
    return base; 
}

Valor atomo(void) { sp(); if (*p=='(') { p++; Valor v=expr(); sp(); if(*p==')') p++; return v; } if (*p=='[') { p++; Valor *elems=NULL; int tam=0; int cap=0; sp(); if(*p!=']'){while(1){if(tam>=cap){cap=cap?cap*2:16; elems=realloc(elems,cap*sizeof(Valor));} elems[tam++]=expr(); sp(); if(*p==',') p++; else break;}} sp(); if(*p==']') p++; Valor _r = val_lista(elems,tam); free(elems); return _r; } if (*p=='{') { p++; char **claves=NULL; Valor *vals=NULL; int tam=0; int cap=0; sp(); if(*p!='}'){while(1){sp(); if(*p!='"') error_suave("clave debe ser string",linea_actual); p++; char buf[256]; leer_string(buf,256,'"'); if(tam>=cap){cap=cap?cap*2:16; claves=realloc(claves,cap*sizeof(char*)); vals=realloc(vals,cap*sizeof(Valor));} claves[tam]=strdup(buf); sp(); if(*p!=':') error_suave("se esperaba ':'",linea_actual); p++; vals[tam]=expr(); tam++; sp(); if(*p==',') p++; else break;}} sp(); if(*p=='}') p++; Valor _r = val_dict(claves,vals,tam); if (claves) { for (int i=0;i<tam;i++) free(claves[i]); free(claves); } free(vals); return _r; } if (*p=='"' || *p=='\'') { char q = *p; p++; char buf[1024]; leer_string(buf,1024,q); return val_str(buf); } if (*p=='-') { p++; Valor v=term(); if(v.tipo!=T_NUM){val_free(v); error_suave("no se puede negar texto",linea_actual); return val_num(0);} double n=-v.num; val_free(v); return val_num(n); } if (isdigit((unsigned char)*p)||*p=='.') { double v=strtod(p,&p); return val_num(v); } if (isalpha((unsigned char)*p)||*p=='_') { 
    char s[32]; 
    leer_nombre(s); 
    sp(); 
    if (strcmp(s, "nuevo") == 0) {
        sp();
        char nombre_clase[32];
        leer_nombre(nombre_clase);
        sp();
        if (*p == '(') {
            p++;
            // Buscar la clase
            Clase *c = NULL;
            for(int i=0; i<nclases; i++) {
                if(strcmp(g_clases[i].nombre, nombre_clase) == 0) { c = &g_clases[i]; break; }
            }
            if (!c) { error_suave("clase no encontrada", linea_actual); return val_num(0); }
            
            // Crear el objeto
            Valor obj;
            obj.tipo = T_OBJ;
            obj.num = 0;
            obj.str = NULL;
            obj.lista = NULL;
            obj.tam_lista = 0;
            obj.dict_claves = NULL;
            obj.dict_vals = NULL;
            obj.tam_dict = 0;
            obj.arch_idx = -1;
            obj.sql_idx = -1;
            obj.mat = NULL;
            obj.clase_nombre = strdup(nombre_clase);
            
            // Buscar método 'crear' y ejecutarlo
            int idx_crear = -1;
            for(int i=0; i<c->nmetodos; i++) {
                if(strcmp(c->metodos[i], "crear") == 0) { idx_crear = i; break; }
            }
            
            if (idx_crear != -1) {
                push_scope();
                Variable *v_esto = crear_var("esto");
                v_esto->val = val_copy(obj);
                
                int arg_idx = 0;
                // El '(' ya fue consumido por el primer if (*p == '(')
                while (*p && *p != ')') {
                    sp();
                    if (*p == ')') break;
                    Valor arg = expr();                    if (arg_idx < c->nparams[idx_crear]) {
                        Variable *v_param = crear_var(c->params[idx_crear][arg_idx]);
                        if (v_param) v_param->val = arg;
                    } else {
                        val_free(arg);
                    }
                    arg_idx++;
                    sp();
                    if (*p == ',') p++;
                }
                if (*p == ')') p++;
                
                // Ejecutar crear
                int ret_antes = retornando;
                Valor val_ret_antes = val_copy(valor_retorno);
                retornando = 0;
                valor_retorno = val_num(0);
                
                ejecutar_bloque(c->lineas_inicio[idx_crear], c->lineas_fin[idx_crear], 1);
                
                // El método crear debe haber modificado 'esto'
                Variable *v_esto_final = buscar_var("esto");
                if (v_esto_final) {
                    val_free(obj);
                    obj = val_copy(v_esto_final->val);
                }
                
                retornando = ret_antes;
                val_free(valor_retorno);
                valor_retorno = val_ret_antes;
                pop_scope();
            }
            
            return obj;
        }
    }
    if (*p=='(') { return llamar_funcion(s, linea_actual); } Variable *v=buscar_var(s); if(!v){ error_suave("variable no definida", linea_actual); return val_num(0); } Valor base = val_copy(v->val); return aplicar_acceso(base); } error_suave("expresion no valida",linea_actual); return val_num(0); }

Valor term(void) { Valor v=atomo(); for(;;){sp(); if(*p=='*'){p++; Valor b=atomo(); if(v.tipo==T_NUM&&b.tipo==T_NUM) v.num*=b.num; else error_suave("no se puede multiplicar texto",linea_actual);} else if(*p=='/'){p++; Valor b=atomo(); if(v.tipo==T_NUM&&b.tipo==T_NUM){if(b.num==0) error_suave("division por cero",linea_actual); v.num/=b.num;} else error_suave("no se puede dividir texto",linea_actual);} else if(*p=='%'){p++; Valor b=atomo(); if(v.tipo==T_NUM&&b.tipo==T_NUM){long d=(long)b.num; if(d==0) error_suave("modulo por cero",linea_actual); v.num=d?(long)v.num%d:0;} else error_suave("no se puede aplicar modulo a texto",linea_actual);} else break;} return v; }
Valor suma(void) { Valor v=term(); for(;;){sp(); if(*p=='+'){p++; Valor b=term(); if(v.tipo==T_NUM&&b.tipo==T_NUM) v.num+=b.num; else {char buf[2048]; char s1[1024],s2[1024]; if(v.tipo==T_NUM) snprintf(s1,1024,"%.15g",v.num); else strncpy(s1,v.str?v.str:"",1023); if(b.tipo==T_NUM) snprintf(s2,1024,"%.15g",b.num); else snprintf(s2,1024,"%s",b.str?b.str:""); snprintf(buf,2048,"%s%s",s1,s2); val_free(v); v=val_str(buf);}} else if(*p=='-'){p++; Valor b=term(); if(v.tipo==T_NUM&&b.tipo==T_NUM) v.num-=b.num; else error_suave("no se puede restar texto",linea_actual);} else break;} return v; }
int cmp_val(Valor a, Valor b) {
    if ((a.tipo==T_STR || a.tipo==T_ADN) && (b.tipo==T_STR || b.tipo==T_ADN)) return strcmp(a.str?a.str:"", b.str?b.str:"");
    return (a.num<b.num) ? -1 : (a.num>b.num) ? 1 : 0;
}
int es_cierto(Valor v) {
    if (v.tipo==T_STR || v.tipo==T_ADN) return v.str && *v.str;
    return v.num != 0;
}
Valor expr_cmp(void) {
    Valor a=suma(); sp();
    if(!strncmp(p,"==",2)){p+=2; Valor b=suma(); int r=comparar_valores(a,b)?1:0; val_free(a); val_free(b); a=val_num(r);}
    else if(!strncmp(p,"!=",2)){p+=2; Valor b=suma(); int r=comparar_valores(a,b)?0:1; val_free(a); val_free(b); a=val_num(r);}
    else if(!strncmp(p,"<=",2)){p+=2; Valor b=suma(); int r=cmp_val(a,b)<=0; val_free(a); val_free(b); a=val_num(r);}
    else if(!strncmp(p,">=",2)){p+=2; Valor b=suma(); int r=cmp_val(a,b)>=0; val_free(a); val_free(b); a=val_num(r);}
    else if(*p=='<'){p++; Valor b=suma(); int r=cmp_val(a,b)<0; val_free(a); val_free(b); a=val_num(r);}
    else if(*p=='>'){p++; Valor b=suma(); int r=cmp_val(a,b)>0; val_free(a); val_free(b); a=val_num(r);}
    // Operador in
    if(!strncmp(p, "in ", 3)){
        p += 2; sp();
        Valor b = suma();
        int r = 0;
        if(b.tipo == T_LISTA){
            for(int i=0; i<b.tam_lista; i++){
                if(comparar_valores(a, b.lista[i])){ r=1; break; }
            }
        } else if(b.tipo == T_DICT){
            if(a.tipo == T_STR){
                for(int i=0; i<b.tam_dict; i++){
                    if(!strcmp(a.str, b.dict_claves[i])){ r=1; break; }
                }
            }
        } else if(b.tipo == T_STR && a.tipo == T_STR){
            if(a.str && b.str && strstr(b.str, a.str)){ r=1; }
        }
        val_free(a); val_free(b); a = val_num(r);
        sp();
    }
    return a;
}
Valor expr_and(void) {
    Valor a=expr_cmp(); sp();
    while(!strncmp(p,"&&",2)){
        p+=2; Valor b=expr_cmp();
        int r = es_cierto(a) && es_cierto(b);
        val_free(a); val_free(b); a=val_num(r); sp();
    }
    return a;
}
Valor expr_sin_pipe(void) {
    Valor a=expr_and(); sp();
    while(!strncmp(p,"||",2)){
        p+=2; Valor b=expr_and();
        int r = es_cierto(a) || es_cierto(b);
        val_free(a); val_free(b); a=val_num(r); sp();
    }
    return a;
}
Valor expr(void) {
    Valor a = expr_sin_pipe();
    sp();
    while (!strncmp(p, "|>", 2)) {
        Valor tmp = a;
        p += 2;
        a = lg9_pipeline_etapa(tmp, linea_actual);
        val_free(tmp);
        sp();
    }
    return a;
}

int buscar_fin(int i, int sino) { int d=0; for(int j=i+1;j<n;j++){char *s=g_L[j]; if(kw(s,"si")||kw(s,"mientras")||kw(s,"funcion")||kw(s,"para")||kw(s,"intentar")) d++; else if(kw(s,"fin")){if(d==0) return j; d--;} else if(sino&&d==0&&kw(s,"sino")) return j; else if(sino&&d==0&&kw(s,"capturar")) return j;} error_suave("falta 'fin'",i+1); return 0; }

void imprimir_valor(Valor v) { if(v.tipo==T_NUM) printf("%.10g",v.num); else if(v.tipo==T_STR || v.tipo==T_ADN) printf("%s",v.str?v.str:""); else if(v.tipo==T_LISTA){printf("["); for(int i=0;i<v.tam_lista;i++){if(i>0) printf(", "); imprimir_valor(v.lista[i]);} printf("]");} else if(v.tipo==T_DICT){printf("{"); for(int i=0;i<v.tam_dict;i++){if(i>0) printf(", "); printf("%s: ",v.dict_claves[i]); imprimir_valor(v.dict_vals[i]);} printf("}");} else if(v.tipo==T_ARCH) printf("<archivo %d>",v.arch_idx); else if(v.tipo==T_SQL) printf("<db %d>",v.sql_idx); else if(v.tipo==T_ESCENA) printf("<escena %d>",v.escena_idx); else if(v.tipo==T_NODO) printf("<nodo %d>",v.nodo_idx); else if(v.tipo==T_MATRIZ && v.mat) { printf("Matriz(%dx%d):\n", v.mat->filas, v.mat->cols); for(int i=0; i<v.mat->filas; i++) { for(int j=0; j<v.mat->cols; j++) printf("%8.4g ", v.mat->data[i*v.mat->cols + j]); printf("\n"); } } }
void imprimir(void) { int primero=1; for(;;){sp(); if(*p=='\0') break; Valor v=expr(); if(!primero) printf(" "); primero=0; imprimir_valor(v); val_free(v); sp(); if(*p==',') p++; else break;} putchar('\n'); }


static Valor pj_bridge_get_global(const char *name, int *ok) {
    Variable *v = buscar_var(name);
    if (!v) { *ok = 0; return val_num(0); }
    *ok = 1;
    return v->val;
}

static int pj_bridge_set_global(const char *name, Valor val) {
    set_var(name, val);
    return 1;
}

int procesar_modulo(const char *ruta) { FILE *f = fopen(ruta, "r"); if (!f) { error_suave("no se pudo importar archivo", linea_actual); return 0; } int n_antes = n; char b[8192]; while (fgets(b, 8192, f)) { char *s = b; while (*s == ' ' || *s == '\t') s++; s[strcspn(s, "\r\n")] = 0; if (!*s || *s == '#') continue; if (n + 1 > g_L_cap) { int _nc = g_L_cap?g_L_cap:8; while (_nc < n+1) _nc*=2; g_L = realloc(g_L, _nc*sizeof(char*)); memset(g_L+g_L_cap,0,(_nc-g_L_cap)*sizeof(char*)); g_L_cap=_nc; } if (n + 1 > g_es_modulo_cap) { int _nc = g_es_modulo_cap?g_es_modulo_cap:8; while (_nc < n+1) _nc*=2; g_es_modulo = realloc(g_es_modulo, _nc); memset(g_es_modulo+g_es_modulo_cap,0,_nc-g_es_modulo_cap); g_es_modulo_cap=_nc; } g_L[n] = strdup(s); g_es_modulo[n] = 1; n++; } fclose(f); for (int i = n_antes; i < n; i++) { char *line = g_L[i]; if (kw(line, "funcion")) { char *old_p = p; p = line; p += 7; sp(); char nom[32]; leer_nombre(nom); Funcion _zf = {0}; lg_da_agregar(funcs_da, &_zf); Funcion *func = (Funcion *)lg_da_obtener(funcs_da, funcs_da->count - 1); strcpy(func->nombre, nom); func->nparams = 0; sp(); if (*p == '(') { p++; while (*p && *p != ')') { sp(); if (*p == ')') break; char _pname2[32]; leer_nombre(_pname2); snprintf(func->params[func->nparams],32,"%s",_pname2); func->param_tipos[func->nparams][0]=0; sp(); if (*p == ':') { p++; sp(); leer_nombre(func->param_tipos[func->nparams]); } else snprintf(func->param_tipos[func->nparams],32,"%s","any"); func->nparams++; sp(); if (*p == ',') p++; } if (*p == ')') p++; } sp(); func->tipo_retorno[0]=0; if (*p == ':') { p++; sp(); leer_nombre(func->tipo_retorno); } int d = 0; int fin_func = i; for (int j = i + 1; j < n; j++) { if (kw(g_L[j], "si") || kw(g_L[j], "mientras") || kw(g_L[j], "funcion") || kw(g_L[j], "para") || kw(g_L[j], "intentar")) d++; else if (kw(g_L[j], "fin")) { if (d == 0) { fin_func = j; break; } d--; } } func->linea_inicio = i + 1; func->linea_fin = fin_func; p = old_p; } } int pc_mod = n_antes; while (pc_mod < n) { p = g_L[pc_mod]; sp(); if (kw(p, "funcion")) { int d = 0; int fin_func = pc_mod; for (int j = pc_mod + 1; j < n; j++) { if (kw(g_L[j], "si") || kw(g_L[j], "mientras") || kw(g_L[j], "funcion") || kw(g_L[j], "para") || kw(g_L[j], "intentar")) d++; else if (kw(g_L[j], "fin")) { if (d == 0) { fin_func = j; break; } d--; } } pc_mod = fin_func + 1; } else if (kw(p, "si") || kw(p, "mientras") || kw(p, "para") || kw(p, "intentar")) { int fin_bloque = buscar_fin(pc_mod, 0) + 1; ejecutar_bloque(pc_mod, fin_bloque, 0); pc_mod = fin_bloque; } else { ejecutar_bloque(pc_mod, pc_mod + 1, 0); pc_mod++; } } return n - n_antes; }

#include "lg_extras.h"
#include "lg_mejoras.h"
#include "lg_nivel6.h"
#include "lg_nivel7.h"
#include "lg_lsp.h"
#include "lg_dynarray.h"
#include "lg_ast.h"
#include "lg_pilares.h"
#include "lg_graficos.h"
#include "lg_nivel8.h"
#include "lg_nivel9.h"
#include "lg_nivel10.h"

static const char *lg_tipo_nombre(Valor v) {
    switch (v.tipo) {
        case T_NUM: return "numero";
        case T_STR: return "texto";
        case T_LISTA: return "lista";
        case T_DICT: return "diccionario";
        case T_ADN: return "adn";
        case T_OBJ: return "objeto";
        case T_TENSOR: return "tensor";
        case T_PROMESA: return "promesa";
        default: return "desconocido";
    }
}

Valor llamar_funcion(char *nombre_func, int linea_llamada) {
    { int _lg_gf_m = 0; Valor _lg_gf_r = lg_graficos_dispatch(nombre_func, &_lg_gf_m, linea_llamada); if (_lg_gf_m) return _lg_gf_r; }
    { int _lg_ext_m = 0; Valor _lg_ext_r = lg_extras_dispatch(nombre_func, &_lg_ext_m, linea_llamada); if (_lg_ext_m) return _lg_ext_r; }
    { int _lg_mj_m = 0; Valor _lg_mj_r = lg_mejoras_dispatch(nombre_func, &_lg_mj_m, linea_llamada); if (_lg_mj_m) return _lg_mj_r; }
    { int _lg_n6_m = 0; Valor _lg_n6_r = lg_nivel6_dispatch(nombre_func, &_lg_n6_m, linea_llamada); if (_lg_n6_m) return _lg_n6_r; }
    { int _lg_n7_m = 0; Valor _lg_n7_r = lg_nivel7_dispatch(nombre_func, &_lg_n7_m, linea_llamada); if (_lg_n7_m) return _lg_n7_r; }
    { int _lg_n8_m = 0; Valor _lg_n8_r = lg_nivel8_dispatch(nombre_func, &_lg_n8_m, linea_llamada); if (_lg_n8_m) return _lg_n8_r; }
    { int _lg_n9_m = 0; Valor _lg_n9_r = lg_nivel9_dispatch(nombre_func, &_lg_n9_m, linea_llamada); if (_lg_n9_m) return _lg_n9_r; }
    { int _lg_n10_m = 0; Valor _lg_n10_r = lg_nivel10_dispatch(nombre_func, &_lg_n10_m, linea_llamada); if (_lg_n10_m) return _lg_n10_r; }
    if(!strcmp(nombre_func,"exp")){ sp(); if(*p=='(') p++; Valor a=expr(); sp(); if(*p==')') p++; if(a.tipo!=T_NUM){val_free(a); error_suave("exp requiere numero",linea_llamada);} double r=exp(a.num); val_free(a); return val_num(r); }
    if(!strcmp(nombre_func,"log")){ sp(); if(*p=='(') p++; Valor a=expr(); sp(); if(*p==')') p++; if(a.tipo!=T_NUM){val_free(a); error_suave("log requiere numero",linea_llamada);} double r=log(a.num); val_free(a); return val_num(r); }
    if(!strcmp(nombre_func,"sqrt")){ sp(); if(*p=='(') p++; Valor a=expr(); sp(); if(*p==')') p++; if(a.tipo!=T_NUM){val_free(a); error_suave("sqrt requiere numero",linea_llamada);} double r=sqrt(a.num); val_free(a); return val_num(r); }
    if(!strcmp(nombre_func,"pow")){ sp(); if(*p=='(') p++; Valor a=expr(); sp(); if(*p==',') p++; Valor b=expr(); sp(); if(*p==')') p++; double r=pow(a.num,b.num); val_free(a); val_free(b); return val_num(r); }
    if(!strcmp(nombre_func,"abs")){ sp(); if(*p=='(') p++; Valor a=expr(); sp(); if(*p==')') p++; double r=fabs(a.num); val_free(a); return val_num(r); }
    if(!strcmp(nombre_func,"sin")){ sp(); if(*p=='(') p++; Valor a=expr(); sp(); if(*p==')') p++; double r=sin(a.num); val_free(a); return val_num(r); }
    if(!strcmp(nombre_func,"cos")){ sp(); if(*p=='(') p++; Valor a=expr(); sp(); if(*p==')') p++; if(a.tipo!=T_NUM){val_free(a); error_suave("cos requiere numero",linea_llamada);} double r=cos(a.num); val_free(a); return val_num(r); }

    // === FUNCIONES DE TEXTO ===
    
    if(!strcmp(nombre_func,"mayusculas")){ sp(); if(*p=='(') p++; Valor a=expr(); sp(); if(*p==')') p++; if(a.tipo!=T_STR){val_free(a); error_suave("mayusculas requiere string",linea_llamada);} char *s=strdup(a.str); for(int i=0;s[i];i++) s[i]=toupper(s[i]); val_free(a); Valor r=val_str(s); free(s); return r; }
    if(!strcmp(nombre_func,"minusculas")){ sp(); if(*p=='(') p++; Valor a=expr(); sp(); if(*p==')') p++; if(a.tipo!=T_STR){val_free(a); error_suave("minusculas requiere string",linea_llamada);} char *s=strdup(a.str); for(int i=0;s[i];i++) s[i]=tolower(s[i]); val_free(a); Valor r=val_str(s); free(s); return r; }
    if(!strcmp(nombre_func,"subtexto")){ sp(); if(*p=='(') p++; Valor a=expr(); sp(); if(*p==',') p++; Valor ini=expr(); sp(); if(*p==',') p++; Valor fin=expr(); sp(); if(*p==')') p++; if(a.tipo!=T_STR){val_free(a); val_free(ini); val_free(fin); error_suave("subtexto requiere string",linea_llamada);} int i=(int)ini.num, f=(int)fin.num; if(i<0) i=0; if(f>(int)strlen(a.str)) f=(int)strlen(a.str); char *s=malloc(f-i+1); strncpy(s, a.str+i, f-i); s[f-i]=0; val_free(a); val_free(ini); val_free(fin); Valor r=val_str(s); free(s); return r; }
    if(!strcmp(nombre_func,"dividir")){ sp(); if(*p=='(') p++; Valor a=expr(); sp(); if(*p==',') p++; Valor sep=expr(); sp(); if(*p==')') p++; if(a.tipo!=T_STR || sep.tipo!=T_STR){val_free(a); val_free(sep); error_suave("dividir requiere strings",linea_llamada);} char *s=strdup(a.str); char *delim=strdup(sep.str); int count=1; for(char *t=s; *t; t++) if(*t==delim[0]) count++; Valor *elems=lg_gc_malloc(count*sizeof(Valor)); int idx=0; char *token=strtok(s, delim); while(token && idx<count){elems[idx++]=val_str(token); token=strtok(NULL, delim);} val_free(a); val_free(sep); free(s); free(delim); Valor r=val_lista(elems, idx); return r; }
    if(!strcmp(nombre_func,"unir")){ sp(); if(*p=='(') p++; Valor a=expr(); sp(); if(*p==',') p++; Valor sep=expr(); sp(); if(*p==')') p++; if(a.tipo!=T_LISTA || sep.tipo!=T_STR){val_free(a); val_free(sep); error_suave("unir requiere lista y string",linea_llamada);} WBuf wb={0}; for(int i=0;i<a.tam_lista;i++){ if(i>0) wb_add(&wb, sep.str); if(a.lista[i].tipo==T_STR) wb_add(&wb, a.lista[i].str?a.lista[i].str:""); else { char t[64]; snprintf(t,64,"%.15g",a.lista[i].num); wb_add(&wb, t); } } val_free(a); val_free(sep); Valor r=val_str(wb.d?wb.d:""); free(wb.d); return r; }
    // === FIN FUNCIONES DE TEXTO ===

    // === FUNCIONES DE LISTA ===
    if(!strcmp(nombre_func,"agregar")){ sp(); if(*p=='(') p++; Valor a=expr(); sp(); if(*p==',') p++; Valor elem=expr(); sp(); if(*p==')') p++; if(a.tipo!=T_LISTA){val_free(a); val_free(elem); error_suave("agregar requiere lista",linea_llamada);} Valor r=val_num(0); r.tipo=T_LISTA; r.tam_lista=a.tam_lista+1; r.lista=lg_gc_malloc(r.tam_lista*sizeof(Valor)); for(int i=0;i<a.tam_lista;i++) r.lista[i]=val_copy(a.lista[i]); r.lista[a.tam_lista]=val_copy(elem); /* No liberar a ni elem: set_var gestionará la memoria */ return r; }
    
    // === FIN FUNCIONES DE LISTA ===

    if(!strcmp(nombre_func,"tan")){ sp(); if(*p=='(') p++; Valor a=expr(); sp(); if(*p==')') p++; double r=tan(a.num); val_free(a); return val_num(r); }
    if(!strcmp(nombre_func,"rand")){ sp(); if(*p=='(') p++; if(*p==')') p++; return val_num((double)rand()/RAND_MAX); }
    if(!strcmp(nombre_func,"semilla")){ sp(); if(*p=='(') p++; Valor a=expr(); sp(); if(*p==')') p++; srand((unsigned int)a.num); val_free(a); return val_num(0); }
    if(!strcmp(nombre_func,"crear_matriz")){ sp(); if(*p=='(') p++; Valor af=expr(); sp(); if(*p==',') p++; Valor ac=expr(); sp(); if(*p==')') p++; int f=(int)af.num, c=(int)ac.num; val_free(af); val_free(ac); if(f<=0||c<=0) error_suave("dimensiones invalidas",linea_llamada); Valor v=val_num(0); v.tipo=T_MATRIZ; v.mat=malloc(sizeof(Matriz)); v.mat->filas=f; v.mat->cols=c; v.mat->data=calloc(f*c, sizeof(double)); return v; }
    if(!strcmp(nombre_func,"matriz_zeros")){ sp(); if(*p=='(') p++; Valor af=expr(); sp(); if(*p==',') p++; Valor ac=expr(); sp(); if(*p==')') p++; int f=(int)af.num, c=(int)ac.num; val_free(af); val_free(ac); Valor v=val_num(0); v.tipo=T_MATRIZ; v.mat=malloc(sizeof(Matriz)); v.mat->filas=f; v.mat->cols=c; v.mat->data=calloc(f*c, sizeof(double)); return v; }
    if(!strcmp(nombre_func,"matriz_unos")){ sp(); if(*p=='(') p++; Valor af=expr(); sp(); if(*p==',') p++; Valor ac=expr(); sp(); if(*p==')') p++; int f=(int)af.num, c=(int)ac.num; val_free(af); val_free(ac); Valor v=val_num(0); v.tipo=T_MATRIZ; v.mat=malloc(sizeof(Matriz)); v.mat->filas=f; v.mat->cols=c; v.mat->data=malloc(f*c*sizeof(double)); for(int i=0;i<f*c;i++) v.mat->data[i]=1.0; return v; }
    if(!strcmp(nombre_func,"matriz_random")){ sp(); if(*p=='(') p++; Valor af=expr(); sp(); if(*p==',') p++; Valor ac=expr(); sp(); if(*p==')') p++; int f=(int)af.num, c=(int)ac.num; val_free(af); val_free(ac); Valor v=val_num(0); v.tipo=T_MATRIZ; v.mat=malloc(sizeof(Matriz)); v.mat->filas=f; v.mat->cols=c; v.mat->data=malloc(f*c*sizeof(double)); for(int i=0;i<f*c;i++) v.mat->data[i]=(double)rand()/RAND_MAX; return v; }
    if(!strcmp(nombre_func,"matriz_clone")){ sp(); if(*p=='(') p++; Valor a=expr(); sp(); if(*p==')') p++; if(a.tipo!=T_MATRIZ){val_free(a); error_suave("no es matriz",linea_llamada);} Valor r=val_copy(a); val_free(a); return r; }
    if(!strcmp(nombre_func,"matriz_shape")){ sp(); if(*p=='(') p++; Valor a=expr(); sp(); if(*p==')') p++; if(a.tipo!=T_MATRIZ){val_free(a); error_suave("no es matriz",linea_llamada);} Valor elems[2]; elems[0]=val_num(a.mat->filas); elems[1]=val_num(a.mat->cols); val_free(a); return val_lista(elems, 2); }
    if(!strcmp(nombre_func,"matriz_set")){ sp(); if(*p=='(') p++; if(*p!='"' && *p!='\'') { error_suave("matriz_set requiere nombre entre comillas",linea_llamada); return val_num(0); } char q = *p; p++; char vname[64]; int vi=0; while(*p && *p!=q && vi<63) vname[vi++]=*p++; vname[vi]=0; if(*p==q) p++; sp(); if(*p==',') p++; Valor ai=expr(); sp(); if(*p==',') p++; Valor aj=expr(); sp(); if(*p==',') p++; Valor av=expr(); sp(); if(*p==')') p++; Variable *var = buscar_var(vname); if(!var || var->val.tipo!=T_MATRIZ) { val_free(ai);val_free(aj);val_free(av); error_suave("variable no es matriz",linea_llamada); } int i=(int)ai.num, j=(int)aj.num; val_free(ai); val_free(aj); if(i<0||i>=var->val.mat->filas||j<0||j>=var->val.mat->cols) { val_free(av); error_suave("indice matriz fuera de rango",linea_llamada); } var->val.mat->data[i*var->val.mat->cols + j] = av.num; val_free(av); return val_num(1); }
    if(!strcmp(nombre_func,"matriz_get")){ sp(); if(*p=='(') p++; Valor am=expr(); sp(); if(*p==',') p++; Valor ai=expr(); sp(); if(*p==',') p++; Valor aj=expr(); sp(); if(*p==')') p++; if(am.tipo!=T_MATRIZ) { val_free(am);val_free(ai);val_free(aj); error_suave("no es matriz",linea_llamada); } int i=(int)ai.num, j=(int)aj.num; val_free(ai); val_free(aj); if(i<0||i>=am.mat->filas||j<0||j>=am.mat->cols) { val_free(am); error_suave("indice matriz fuera de rango",linea_llamada); } double val = am.mat->data[i*am.mat->cols + j]; val_free(am); return val_num(val); }
    if(!strcmp(nombre_func,"matriz_sum")){ sp(); if(*p=='(') p++; Valor a=expr(); sp(); if(*p==',') p++; Valor b=expr(); sp(); if(*p==')') p++; if(a.tipo!=T_MATRIZ||b.tipo!=T_MATRIZ||a.mat->filas!=b.mat->filas||a.mat->cols!=b.mat->cols) { val_free(a);val_free(b); error_suave("dimensiones no coinciden para suma",linea_llamada); } Valor r=val_num(0); r.tipo=T_MATRIZ; r.mat=malloc(sizeof(Matriz)); r.mat->filas=a.mat->filas; r.mat->cols=a.mat->cols; r.mat->data=malloc(a.mat->filas*a.mat->cols*sizeof(double)); for(int i=0;i<a.mat->filas*a.mat->cols;i++) r.mat->data[i]=a.mat->data[i]+b.mat->data[i]; val_free(a); val_free(b); return r; }
    if(!strcmp(nombre_func,"matriz_sub")){ sp(); if(*p=='(') p++; Valor a=expr(); sp(); if(*p==',') p++; Valor b=expr(); sp(); if(*p==')') p++; if(a.tipo!=T_MATRIZ||b.tipo!=T_MATRIZ||a.mat->filas!=b.mat->filas||a.mat->cols!=b.mat->cols) { val_free(a);val_free(b); error_suave("dimensiones no coinciden para resta",linea_llamada); } Valor r=val_num(0); r.tipo=T_MATRIZ; r.mat=malloc(sizeof(Matriz)); r.mat->filas=a.mat->filas; r.mat->cols=a.mat->cols; r.mat->data=malloc(a.mat->filas*a.mat->cols*sizeof(double)); for(int i=0;i<a.mat->filas*a.mat->cols;i++) r.mat->data[i]=a.mat->data[i]-b.mat->data[i]; val_free(a); val_free(b); return r; }
    if(!strcmp(nombre_func,"matriz_mul")){ sp(); if(*p=='(') p++; Valor a=expr(); sp(); if(*p==',') p++; Valor b=expr(); sp(); if(*p==')') p++; if(a.tipo!=T_MATRIZ||b.tipo!=T_MATRIZ||a.mat->cols!=b.mat->filas) { val_free(a);val_free(b); error_suave("dimensiones no coinciden para multiplicacion",linea_llamada); } Valor r=val_num(0); r.tipo=T_MATRIZ; r.mat=malloc(sizeof(Matriz)); r.mat->filas=a.mat->filas; r.mat->cols=b.mat->cols; r.mat->data=calloc(a.mat->filas*b.mat->cols, sizeof(double)); for(int i=0;i<a.mat->filas;i++) for(int j=0;j<b.mat->cols;j++) { double s=0; for(int k=0;k<a.mat->cols;k++) s+=a.mat->data[i*a.mat->cols+k]*b.mat->data[k*b.mat->cols+j]; r.mat->data[i*r.mat->cols+j]=s; } val_free(a); val_free(b); return r; }
    if(!strcmp(nombre_func,"matriz_dot")){ sp(); if(*p=='(') p++; Valor a=expr(); sp(); if(*p==',') p++; Valor b=expr(); sp(); if(*p==')') p++; if(a.tipo!=T_MATRIZ||b.tipo!=T_MATRIZ||a.mat->cols!=b.mat->filas) { val_free(a);val_free(b); error_suave("dimensiones no coinciden",linea_llamada); } Valor r=val_num(0); r.tipo=T_MATRIZ; r.mat=malloc(sizeof(Matriz)); r.mat->filas=a.mat->filas; r.mat->cols=b.mat->cols; r.mat->data=calloc(a.mat->filas*b.mat->cols, sizeof(double)); for(int i=0;i<a.mat->filas;i++) for(int j=0;j<b.mat->cols;j++) { double s=0; for(int k=0;k<a.mat->cols;k++) s+=a.mat->data[i*a.mat->cols+k]*b.mat->data[k*b.mat->cols+j]; r.mat->data[i*r.mat->cols+j]=s; } val_free(a); val_free(b); return r; }
    if(!strcmp(nombre_func,"matriz_trans")){ sp(); if(*p=='(') p++; Valor a=expr(); sp(); if(*p==')') p++; if(a.tipo!=T_MATRIZ) { val_free(a); error_suave("no es matriz",linea_llamada); } Valor r=val_num(0); r.tipo=T_MATRIZ; r.mat=malloc(sizeof(Matriz)); r.mat->filas=a.mat->cols; r.mat->cols=a.mat->filas; r.mat->data=malloc(a.mat->cols*a.mat->filas*sizeof(double)); for(int i=0;i<a.mat->filas;i++) for(int j=0;j<a.mat->cols;j++) r.mat->data[j*r.mat->cols+i]=a.mat->data[i*a.mat->cols+j]; val_free(a); return r; }
    if(!strcmp(nombre_func,"matriz_escalar")){ sp(); if(*p=='(') p++; Valor a=expr(); sp(); if(*p==',') p++; Valor s=expr(); sp(); if(*p==')') p++; if(a.tipo!=T_MATRIZ) { val_free(a);val_free(s); error_suave("no es matriz",linea_llamada); } Valor r=val_num(0); r.tipo=T_MATRIZ; r.mat=malloc(sizeof(Matriz)); r.mat->filas=a.mat->filas; r.mat->cols=a.mat->cols; r.mat->data=malloc(a.mat->filas*a.mat->cols*sizeof(double)); double sv=s.num; for(int i=0;i<a.mat->filas*a.mat->cols;i++) r.mat->data[i]=a.mat->data[i]*sv; val_free(a); val_free(s); return r; }
    if(!strcmp(nombre_func,"matriz_suma_escalar")){ sp(); if(*p=='(') p++; Valor a=expr(); sp(); if(*p==',') p++; Valor s=expr(); sp(); if(*p==')') p++; if(a.tipo!=T_MATRIZ) { val_free(a);val_free(s); error_suave("no es matriz",linea_llamada); } Valor r=val_num(0); r.tipo=T_MATRIZ; r.mat=malloc(sizeof(Matriz)); r.mat->filas=a.mat->filas; r.mat->cols=a.mat->cols; r.mat->data=malloc(a.mat->filas*a.mat->cols*sizeof(double)); double sv=s.num; for(int i=0;i<a.mat->filas*a.mat->cols;i++) r.mat->data[i]=a.mat->data[i]+sv; val_free(a); val_free(s); return r; }
    if(!strcmp(nombre_func,"matriz_neg")){ sp(); if(*p=='(') p++; Valor a=expr(); sp(); if(*p==')') p++; if(a.tipo!=T_MATRIZ) { val_free(a); error_suave("no es matriz",linea_llamada); } Valor r=val_num(0); r.tipo=T_MATRIZ; r.mat=malloc(sizeof(Matriz)); r.mat->filas=a.mat->filas; r.mat->cols=a.mat->cols; r.mat->data=malloc(a.mat->filas*a.mat->cols*sizeof(double)); for(int i=0;i<a.mat->filas*a.mat->cols;i++) r.mat->data[i]=-a.mat->data[i]; val_free(a); return r; }
    if(!strcmp(nombre_func,"matriz_abs")){ sp(); if(*p=='(') p++; Valor a=expr(); sp(); if(*p==')') p++; if(a.tipo!=T_MATRIZ) { val_free(a); error_suave("no es matriz",linea_llamada); } Valor r=val_num(0); r.tipo=T_MATRIZ; r.mat=malloc(sizeof(Matriz)); r.mat->filas=a.mat->filas; r.mat->cols=a.mat->cols; r.mat->data=malloc(a.mat->filas*a.mat->cols*sizeof(double)); for(int i=0;i<a.mat->filas*a.mat->cols;i++) r.mat->data[i]=fabs(a.mat->data[i]); val_free(a); return r; }
    if(!strcmp(nombre_func,"matriz_exp")){ sp(); if(*p=='(') p++; Valor a=expr(); sp(); if(*p==')') p++; if(a.tipo!=T_MATRIZ) { val_free(a); error_suave("no es matriz",linea_llamada); } Valor r=val_num(0); r.tipo=T_MATRIZ; r.mat=malloc(sizeof(Matriz)); r.mat->filas=a.mat->filas; r.mat->cols=a.mat->cols; r.mat->data=malloc(a.mat->filas*a.mat->cols*sizeof(double)); for(int i=0;i<a.mat->filas*a.mat->cols;i++) r.mat->data[i]=exp(a.mat->data[i]); val_free(a); return r; }
    if(!strcmp(nombre_func,"matriz_log")){ sp(); if(*p=='(') p++; Valor a=expr(); sp(); if(*p==')') p++; if(a.tipo!=T_MATRIZ) { val_free(a); error_suave("no es matriz",linea_llamada); } Valor r=val_num(0); r.tipo=T_MATRIZ; r.mat=malloc(sizeof(Matriz)); r.mat->filas=a.mat->filas; r.mat->cols=a.mat->cols; r.mat->data=malloc(a.mat->filas*a.mat->cols*sizeof(double)); for(int i=0;i<a.mat->filas*a.mat->cols;i++) r.mat->data[i]=log(a.mat->data[i]); val_free(a); return r; }
    if(!strcmp(nombre_func,"matriz_sqrt")){ sp(); if(*p=='(') p++; Valor a=expr(); sp(); if(*p==')') p++; if(a.tipo!=T_MATRIZ) { val_free(a); error_suave("no es matriz",linea_llamada); } Valor r=val_num(0); r.tipo=T_MATRIZ; r.mat=malloc(sizeof(Matriz)); r.mat->filas=a.mat->filas; r.mat->cols=a.mat->cols; r.mat->data=malloc(a.mat->filas*a.mat->cols*sizeof(double)); for(int i=0;i<a.mat->filas*a.mat->cols;i++) r.mat->data[i]=sqrt(a.mat->data[i]); val_free(a); return r; }
    if(!strcmp(nombre_func,"matriz_relu")){ sp(); if(*p=='(') p++; Valor a=expr(); sp(); if(*p==')') p++; if(a.tipo!=T_MATRIZ) { val_free(a); error_suave("no es matriz",linea_llamada); } Valor r=val_num(0); r.tipo=T_MATRIZ; r.mat=malloc(sizeof(Matriz)); r.mat->filas=a.mat->filas; r.mat->cols=a.mat->cols; r.mat->data=malloc(a.mat->filas*a.mat->cols*sizeof(double)); for(int i=0;i<a.mat->filas*a.mat->cols;i++) r.mat->data[i]=a.mat->data[i]>0?a.mat->data[i]:0; val_free(a); return r; }
    if(!strcmp(nombre_func,"matriz_sigmoide")){ sp(); if(*p=='(') p++; Valor a=expr(); sp(); if(*p==')') p++; if(a.tipo!=T_MATRIZ) { val_free(a); error_suave("no es matriz",linea_llamada); } Valor r=val_num(0); r.tipo=T_MATRIZ; r.mat=malloc(sizeof(Matriz)); r.mat->filas=a.mat->filas; r.mat->cols=a.mat->cols; r.mat->data=malloc(a.mat->filas*a.mat->cols*sizeof(double)); for(int i=0;i<a.mat->filas*a.mat->cols;i++) r.mat->data[i]=1.0/(1.0+exp(-a.mat->data[i])); val_free(a); return r; }
    if(!strcmp(nombre_func,"matriz_tanh")){ sp(); if(*p=='(') p++; Valor a=expr(); sp(); if(*p==')') p++; if(a.tipo!=T_MATRIZ) { val_free(a); error_suave("no es matriz",linea_llamada); } Valor r=val_num(0); r.tipo=T_MATRIZ; r.mat=malloc(sizeof(Matriz)); r.mat->filas=a.mat->filas; r.mat->cols=a.mat->cols; r.mat->data=malloc(a.mat->filas*a.mat->cols*sizeof(double)); for(int i=0;i<a.mat->filas*a.mat->cols;i++) r.mat->data[i]=tanh(a.mat->data[i]); val_free(a); return r; }
    if(!strcmp(nombre_func,"matriz_softmax")){ sp(); if(*p=='(') p++; Valor a=expr(); sp(); if(*p==')') p++; if(a.tipo!=T_MATRIZ) { val_free(a); error_suave("no es matriz",linea_llamada); } Valor r=val_num(0); r.tipo=T_MATRIZ; r.mat=malloc(sizeof(Matriz)); r.mat->filas=a.mat->filas; r.mat->cols=a.mat->cols; r.mat->data=malloc(a.mat->filas*a.mat->cols*sizeof(double)); for(int i=0;i<a.mat->filas;i++) { double maxv=a.mat->data[i*a.mat->cols]; for(int j=1;j<a.mat->cols;j++) if(a.mat->data[i*a.mat->cols+j]>maxv) maxv=a.mat->data[i*a.mat->cols+j]; double sum=0; for(int j=0;j<a.mat->cols;j++) { r.mat->data[i*a.mat->cols+j]=exp(a.mat->data[i*a.mat->cols+j]-maxv); sum+=r.mat->data[i*a.mat->cols+j]; } for(int j=0;j<a.mat->cols;j++) r.mat->data[i*a.mat->cols+j]/=sum; } val_free(a); return r; }
    if(!strcmp(nombre_func,"matriz_relu_grad")){ sp(); if(*p=='(') p++; Valor a=expr(); sp(); if(*p==')') p++; if(a.tipo!=T_MATRIZ) { val_free(a); error_suave("no es matriz",linea_llamada); } Valor r=val_num(0); r.tipo=T_MATRIZ; r.mat=malloc(sizeof(Matriz)); r.mat->filas=a.mat->filas; r.mat->cols=a.mat->cols; r.mat->data=malloc(a.mat->filas*a.mat->cols*sizeof(double)); for(int i=0;i<a.mat->filas*a.mat->cols;i++) r.mat->data[i]=a.mat->data[i]>0?1.0:0.0; val_free(a); return r; }
    if(!strcmp(nombre_func,"matriz_sigmoide_grad")){ sp(); if(*p=='(') p++; Valor a=expr(); sp(); if(*p==')') p++; if(a.tipo!=T_MATRIZ) { val_free(a); error_suave("no es matriz",linea_llamada); } Valor r=val_num(0); r.tipo=T_MATRIZ; r.mat=malloc(sizeof(Matriz)); r.mat->filas=a.mat->filas; r.mat->cols=a.mat->cols; r.mat->data=malloc(a.mat->filas*a.mat->cols*sizeof(double)); for(int i=0;i<a.mat->filas*a.mat->cols;i++) { double s=1.0/(1.0+exp(-a.mat->data[i])); r.mat->data[i]=s*(1.0-s); } val_free(a); return r; }
    if(!strcmp(nombre_func,"matriz_tanh_grad")){ sp(); if(*p=='(') p++; Valor a=expr(); sp(); if(*p==')') p++; if(a.tipo!=T_MATRIZ) { val_free(a); error_suave("no es matriz",linea_llamada); } Valor r=val_num(0); r.tipo=T_MATRIZ; r.mat=malloc(sizeof(Matriz)); r.mat->filas=a.mat->filas; r.mat->cols=a.mat->cols; r.mat->data=malloc(a.mat->filas*a.mat->cols*sizeof(double)); for(int i=0;i<a.mat->filas*a.mat->cols;i++) { double t=tanh(a.mat->data[i]); r.mat->data[i]=1.0-t*t; } val_free(a); return r; }
    if(!strcmp(nombre_func,"matriz_gradiente_mse")){ sp(); if(*p=='(') p++; Valor pred=expr(); sp(); if(*p==',') p++; Valor real=expr(); sp(); if(*p==')') p++; if(pred.tipo!=T_MATRIZ||real.tipo!=T_MATRIZ||pred.mat->filas!=real.mat->filas||pred.mat->cols!=real.mat->cols) { val_free(pred);val_free(real); error_suave("dimensiones no coinciden",linea_llamada); } int total=pred.mat->filas*pred.mat->cols; Valor r=val_num(0); r.tipo=T_MATRIZ; r.mat=malloc(sizeof(Matriz)); r.mat->filas=pred.mat->filas; r.mat->cols=pred.mat->cols; r.mat->data=malloc(total*sizeof(double)); for(int i=0;i<total;i++) r.mat->data[i]=2.0*(pred.mat->data[i]-real.mat->data[i])/total; val_free(pred); val_free(real); return r; }
    if(!strcmp(nombre_func,"matriz_actualizar")){ sp(); if(*p=='(') p++; if(*p!='"' && *p!='\'') { error_suave("matriz_actualizar requiere nombre entre comillas",linea_llamada); return val_num(0); } char q = *p; p++; char vname[64]; int vi=0; while(*p && *p!=q && vi<63) vname[vi++]=*p++; vname[vi]=0; if(*p==q) p++; sp(); if(*p==',') p++; Valor grad=expr(); sp(); if(*p==',') p++; Valor lr=expr(); sp(); if(*p==')') p++; Variable *var = buscar_var(vname); if(!var || var->val.tipo!=T_MATRIZ) { val_free(grad);val_free(lr); error_suave("variable no es matriz",linea_llamada); } if(grad.tipo!=T_MATRIZ) { val_free(grad);val_free(lr); error_suave("gradiente no es matriz",linea_llamada); } if(var->val.mat->filas!=grad.mat->filas||var->val.mat->cols!=grad.mat->cols) { val_free(grad);val_free(lr); error_suave("dimensiones no coinciden",linea_llamada); } double learning_rate = lr.num; int total = var->val.mat->filas * var->val.mat->cols; for(int i=0;i<total;i++) var->val.mat->data[i] -= learning_rate * grad.mat->data[i]; val_free(grad); val_free(lr); return val_num(1); }
    if(!strcmp(nombre_func,"matriz_mse")){ sp(); if(*p=='(') p++; Valor a=expr(); sp(); if(*p==',') p++; Valor b=expr(); sp(); if(*p==')') p++; if(a.tipo!=T_MATRIZ||b.tipo!=T_MATRIZ||a.mat->filas!=b.mat->filas||a.mat->cols!=b.mat->cols) { val_free(a);val_free(b); error_suave("dimensiones no coinciden para MSE",linea_llamada); } int total=a.mat->filas*a.mat->cols; double sum=0; for(int i=0;i<total;i++) { double diff=a.mat->data[i]-b.mat->data[i]; sum+=diff*diff; } val_free(a); val_free(b); return val_num(sum/total); }
    if(!strcmp(nombre_func,"matriz_imprimir")){ sp(); if(*p=='(') p++; Valor a=expr(); sp(); if(*p==')') p++; if(a.tipo!=T_MATRIZ) { val_free(a); error_suave("no es matriz",linea_llamada); } imprimir_valor(a); val_free(a); return val_num(0); }
    if(!strcmp(nombre_func,"longitud")){sp(); if(*p=='(') p++; Valor arg=expr(); sp(); if(*p==')') p++; int r=0; if(arg.tipo==T_LISTA) r=arg.tam_lista; else if(arg.tipo==T_STR){
    int l=0; const char *s=arg.str;
    while(*s){ if((*s & 0xC0) != 0x80) l++; s++; }
    r=l;
} else if(arg.tipo==T_DICT) r=arg.tam_dict; val_free(arg); return val_num(r);}

    if(!strcmp(nombre_func,"memoria")){
        sp(); if(*p=='(') p++; if(*p==')') p++;
        FILE *f = fopen("/proc/self/statm", "r");
        double mb = 0;
        if(f){
            long size, resident;
            if(fscanf(f, "%ld %ld", &size, &resident) == 2){
                // resident está en páginas. Una página en Android suele ser 4096 bytes.
                mb = (resident * 4096.0) / (1024.0 * 1024.0);
            }
            fclose(f);
        }
        return val_num(mb);
    }

    if(!strcmp(nombre_func,"claves")){sp(); if(*p=='(') p++; Valor arg=expr(); sp(); if(*p==')') p++; if(arg.tipo!=T_DICT){val_free(arg); error_suave("no es diccionario",linea_llamada);} Valor *elems = arg.tam_dict > 0 ? malloc(arg.tam_dict * sizeof(Valor)) : malloc(sizeof(Valor)); for(int i=0;i<arg.tam_dict;i++) elems[i]=val_str(arg.dict_claves[i]); int t=arg.tam_dict; val_free(arg); Valor r = val_lista(elems, t); free(elems); return r;}
    if(!strcmp(nombre_func,"abrir")){sp(); if(*p=='(') p++; Valor a=expr(); sp(); if(*p==',') p++; Valor m=expr(); sp(); if(*p==')') p++; if(a.tipo!=T_STR||m.tipo!=T_STR){val_free(a);val_free(m);error_suave("abrir requiere strings",linea_llamada);} if (narch + 1 > g_archivos_cap) { int _nc = g_archivos_cap?g_archivos_cap:8; while (_nc < narch+1) _nc*=2; g_archivos = realloc(g_archivos, _nc*sizeof(FILE*)); memset(g_archivos+g_archivos_cap,0,(_nc-g_archivos_cap)*sizeof(FILE*)); g_archivos_cap=_nc; } FILE *f=fopen(a.str,m.str); val_free(a); val_free(m); if(!f) error_suave("no se pudo abrir archivo",linea_llamada); g_archivos[narch]=f; Valor v=val_num(0); v.tipo=T_ARCH; v.arch_idx=narch++; return v;}
    if(!strcmp(nombre_func,"leer_archivo")){sp(); if(*p=='(') p++; Valor arg=expr(); sp(); if(*p==')') p++; if(arg.tipo!=T_ARCH){val_free(arg);error_suave("no es archivo",linea_llamada);} FILE *f=g_archivos[arg.arch_idx]; fseek(f,0,SEEK_END); long t=ftell(f); fseek(f,0,SEEK_SET); char *buf=malloc(t+1); size_t leido=fread(buf,1,t,f); buf[leido]=0; val_free(arg); return val_str(buf);}
    if(!strcmp(nombre_func,"escribir_archivo")){sp(); if(*p=='(') p++; Valor a=expr(); sp(); if(*p==',') p++; Valor t=expr(); sp(); if(*p==')') p++; if(a.tipo!=T_ARCH||t.tipo!=T_STR){val_free(a);val_free(t);error_suave("parametros invalidos",linea_llamada);} fputs(t.str,g_archivos[a.arch_idx]); fflush(g_archivos[a.arch_idx]); val_free(a); val_free(t); return val_num(1);}
    if(!strcmp(nombre_func,"cerrar_archivo")){sp(); if(*p=='(') p++; Valor arg=expr(); sp(); if(*p==')') p++; if(arg.tipo!=T_ARCH){val_free(arg);error_suave("no es archivo",linea_llamada);} fclose(g_archivos[arg.arch_idx]); val_free(arg); return val_num(0);}
    if(!strcmp(nombre_func,"json_a_dict")){sp(); if(*p=='(') p++; Valor arg=expr(); sp(); if(*p==')') p++; if(arg.tipo!=T_STR){val_free(arg); error_suave("json_a_dict requiere string",linea_llamada);} json_ptr = arg.str; Valor resultado = json_parse_value(); val_free(arg); return resultado;}
    if(!strcmp(nombre_func,"dict_a_json")){sp(); if(*p=='(') p++; Valor arg=expr(); sp(); if(*p==')') p++; char buf[8192]; json_serialize(arg, buf, 8192, 0); val_free(arg); return val_str(buf);}
    if(!strcmp(nombre_func,"a_json")){sp(); if(*p=='(') p++; Valor arg=expr(); sp(); if(*p==')') p++; char buf[8192]; json_serialize(arg, buf, 8192, 0); val_free(arg); return val_str(buf);}
    if(!strcmp(nombre_func,"desde_json")){sp(); if(*p=='(') p++; Valor arg=expr(); sp(); if(*p==')') p++; if(arg.tipo!=T_STR){val_free(arg); error_suave("desde_json requiere string",linea_llamada);} json_ptr = arg.str; Valor resultado = json_parse_value(); val_free(arg); return resultado;}
    if(!strcmp(nombre_func,"http_get")){ sp(); if(*p=='(') p++; Valor arg=expr(); long t_seg=10L; if(*p==','){ p++; sp(); Valor tv=expr(); if(tv.tipo==T_NUM && tv.num>0 && tv.num<=60) t_seg=(long)tv.num; val_free(tv); } sp(); if(*p==')') p++; if(arg.tipo!=T_STR){val_free(arg); error_suave("http_get requiere URL",linea_llamada);} if (http_buf) { free(http_buf); http_buf = NULL; } http_buf_len = 0; http_codigo = 0; CURL *curl = curl_easy_init(); if(!curl){val_free(arg); error_suave("error inicializando curl",linea_llamada);} curl_easy_setopt(curl, CURLOPT_URL, arg.str); curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, curl_callback); curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L); curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 1L);
 curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 2L); curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT, 5L);
 curl_easy_setopt(curl, CURLOPT_TIMEOUT, t_seg); curl_easy_setopt(curl, CURLOPT_USERAGENT, "lg-language/1.0"); CURLcode res = curl_easy_perform(curl); if(res != CURLE_OK){fprintf(stderr, "error HTTP: %s\n", curl_easy_strerror(res)); curl_easy_cleanup(curl); val_free(arg); return val_str("");} curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &http_codigo); curl_easy_cleanup(curl); val_free(arg); return val_str(http_buf ? http_buf : ""); }
    if(!strcmp(nombre_func,"http_post")){ sp(); if(*p=='(') p++; Valor arg_url=expr(); sp(); if(*p==',') p++; Valor arg_datos=expr(); sp(); if(*p==')') p++; if(arg_url.tipo!=T_STR||arg_datos.tipo!=T_STR){val_free(arg_url);val_free(arg_datos); error_suave("http_post requiere URL y datos",linea_llamada);} if (http_buf) { free(http_buf); http_buf = NULL; } http_buf_len = 0; http_codigo = 0; CURL *curl = curl_easy_init(); if(!curl){val_free(arg_url);val_free(arg_datos); error_suave("error inicializando curl",linea_llamada);} curl_easy_setopt(curl, CURLOPT_URL, arg_url.str); curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, curl_callback); curl_easy_setopt(curl, CURLOPT_POSTFIELDS, arg_datos.str); curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L); curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 1L);
 curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 2L); curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT, 5L);
 curl_easy_setopt(curl, CURLOPT_TIMEOUT, 30L); curl_easy_setopt(curl, CURLOPT_USERAGENT, "lg-language/1.0"); struct curl_slist *headers = NULL; headers = curl_slist_append(headers, "Content-Type: application/json"); curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers); CURLcode res = curl_easy_perform(curl); curl_slist_free_all(headers); if(res != CURLE_OK){fprintf(stderr, "error HTTP POST: %s\n", curl_easy_strerror(res)); curl_easy_cleanup(curl); val_free(arg_url);val_free(arg_datos); return val_str("");} curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &http_codigo); curl_easy_cleanup(curl); val_free(arg_url);val_free(arg_datos); return val_str(http_buf ? http_buf : ""); }
    if(!strcmp(nombre_func,"http_codigo")){ return val_num((double)http_codigo); }
    if(!strcmp(nombre_func,"http_estado")){ sp(); if(*p=='(')p++; if(*p==')')p++; return val_num((double)http_codigo); }
    if(!strcmp(nombre_func,"sql_abrir")){ sp(); if(*p=='(') p++; Valor arg=expr(); sp(); if(*p==')') p++; if(arg.tipo!=T_STR){val_free(arg); error_suave("sql_abrir requiere string",linea_llamada);} if (ndbs + 1 > g_dbs_cap) { int _nc = g_dbs_cap?g_dbs_cap:8; while (_nc < ndbs+1) _nc*=2; g_dbs = realloc(g_dbs, _nc*sizeof(sqlite3*)); memset(g_dbs+g_dbs_cap,0,(_nc-g_dbs_cap)*sizeof(sqlite3*)); g_dbs_cap=_nc; } sqlite3 *db; int rc = sqlite3_open(arg.str, &db); val_free(arg); if(rc!=SQLITE_OK){fprintf(stderr, "error SQL: %s\n", sqlite3_errmsg(db)); sqlite3_close(db); return val_num(0);} g_dbs[ndbs] = db; Valor v = val_num(0); v.tipo = T_SQL; v.sql_idx = ndbs++; return v; }
    if(!strcmp(nombre_func,"sql_ejecutar")){ sp(); if(*p=='(') p++; Valor arg_db=expr(); sp(); if(*p==',') p++; Valor arg_sql=expr(); sp(); if(*p==')') p++; if(arg_db.tipo!=T_SQL||arg_sql.tipo!=T_STR){val_free(arg_db);val_free(arg_sql); error_suave("parametros invalidos",linea_llamada);} char *errmsg = NULL; int rc = sqlite3_exec(g_dbs[arg_db.sql_idx], arg_sql.str, NULL, NULL, &errmsg); val_free(arg_db); val_free(arg_sql); if(rc!=SQLITE_OK){val_free(arg_db); val_free(arg_sql); error_suave(errmsg?errmsg:"error SQL",linea_llamada);} return val_num(1); }
    if(!strcmp(nombre_func,"sql_consultar")){ sp(); if(*p=='(') p++; Valor arg_db=expr(); sp(); if(*p==',') p++; Valor arg_sql=expr(); sp(); if(*p==')') p++; if(arg_db.tipo!=T_SQL||arg_sql.tipo!=T_STR){val_free(arg_db);val_free(arg_sql); error_suave("parametros invalidos",linea_llamada);} ResultadoSQL res; res.filas = lg_gc_malloc(10000 * sizeof(Valor)); res.nfilas = 0; res.columnas = NULL; res.ncols = 0; char *errmsg = NULL; int rc = sqlite3_exec(g_dbs[arg_db.sql_idx], arg_sql.str, sql_callback, &res, &errmsg); val_free(arg_db); val_free(arg_sql); if(rc!=SQLITE_OK){fprintf(stderr, "error SQL: %s\n", errmsg?errmsg:""); sqlite3_free(errmsg); return val_lista(NULL, 0);} Valor resultado = val_lista(res.filas, res.nfilas); if(res.columnas){for(int i=0;i<res.ncols;i++) free(res.columnas[i]); free(res.columnas);} return resultado; }
    if(!strcmp(nombre_func,"sql_cerrar")){ sp(); if(*p=='(') p++; Valor arg=expr(); sp(); if(*p==')') p++; if(arg.tipo!=T_SQL){val_free(arg); error_suave("no es base de datos",linea_llamada);} sqlite3_close(g_dbs[arg.sql_idx]); val_free(arg); return val_num(0); }
    if(!strcmp(nombre_func,"servidor_iniciar")){ sp(); if(*p=='(') p++; Valor arg=expr(); sp(); if(*p==')') p++; int puerto = (int)arg.num; val_free(arg); if (nserv + 1 > g_servidores_cap) { int _nc = g_servidores_cap?g_servidores_cap:8; while (_nc < nserv+1) _nc*=2; g_servidores = realloc(g_servidores, _nc*sizeof(int)); memset(g_servidores+g_servidores_cap,0,(_nc-g_servidores_cap)*sizeof(int)); g_servidores_cap=_nc; } int sockfd = socket(AF_INET6, SOCK_STREAM, 0); int opt = 1; setsockopt(sockfd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)); int v6only = 0; setsockopt(sockfd, IPPROTO_IPV6, IPV6_V6ONLY, &v6only, sizeof(v6only)); struct sockaddr_in6 addr6; memset(&addr6, 0, sizeof(addr6)); addr6.sin6_family = AF_INET6; addr6.sin6_addr = in6addr_any; addr6.sin6_port = htons(puerto); if(bind(sockfd, (struct sockaddr*)&addr6, sizeof(addr6))<0){perror("bind"); close(sockfd); error_suave("bind fallo",linea_llamada);} if(listen(sockfd, 5)<0){perror("listen"); close(sockfd); error_suave("listen fallo",linea_llamada);} g_servidores[nserv] = sockfd; return val_num(nserv++); }
    if(!strcmp(nombre_func,"servidor_aceptar")){ sp(); if(*p=='(') p++; Valor arg=expr(); sp(); if(*p==')') p++; int idx = (int)arg.num; val_free(arg); fd_set readfds; FD_ZERO(&readfds); int max_fd = g_servidores[idx]; FD_SET(g_servidores[idx], &readfds); for(int i=0;i<nclientes;i++) { FD_SET(g_clientes[i], &readfds); if(g_clientes[i] > max_fd) max_fd = g_clientes[i]; } struct timeval tv; tv.tv_sec = 1; tv.tv_usec = 0; int activity = select(max_fd + 1, &readfds, NULL, NULL, &tv); if(activity < 0) { perror("SELECT_FALLÓ"); error_suave("error en select", linea_actual); } if(FD_ISSET(g_servidores[idx], &readfds)) { struct sockaddr_storage client_addr; socklen_t len = sizeof(client_addr); int client_fd = accept(g_servidores[idx], (struct sockaddr*)&client_addr, &len); if (client_fd >= 0) { if (nclientes + 1 > g_clientes_cap) { int _nc = g_clientes_cap?g_clientes_cap:8; while (_nc < nclientes+1) _nc*=2; g_clientes = realloc(g_clientes, _nc*sizeof(int)); memset(g_clientes+g_clientes_cap,0,(_nc-g_clientes_cap)*sizeof(int)); g_clientes_cap=_nc; } g_clientes[nclientes++] = client_fd; ultimo_cliente_fd = client_fd; } } for(int i=0;i<nclientes;i++) { if(FD_ISSET(g_clientes[i], &readfds)) { char buf[4096] = {0}; int bytes = recv(g_clientes[i], buf, sizeof(buf)-1, 0); if(bytes <= 0) { close(g_clientes[i]); g_clientes[i] = g_clientes[--nclientes]; i--; continue; } ultimo_cliente_fd = g_clientes[i]; char metodo[16] = {0}, ruta[256] = {0}; sscanf(buf, "%15s %255s", metodo, ruta); char *claves[3] = {"metodo", "ruta", "cuerpo"}; Valor vals[3]; vals[0] = val_str(metodo); vals[1] = val_str(ruta); char *body = strstr(buf, "\r\n\r\n"); vals[2] = val_str(body ? body + 4 : ""); Valor resultado = val_dict(claves, vals, 3); for(int j=0;j<3;j++) val_free(vals[j]); return resultado; } } char *claves_vacias[3] = {"metodo", "ruta", "cuerpo"}; Valor vals_vacios[3]; vals_vacios[0] = val_str(""); vals_vacios[1] = val_str(""); vals_vacios[2] = val_str(""); Valor resultado_vacio = val_dict(claves_vacias, vals_vacios, 3); for(int j=0;j<3;j++) val_free(vals_vacios[j]); return resultado_vacio; }
    if(!strcmp(nombre_func,"servidor_responder")){ sp(); if(*p=='(') p++; Valor arg_id=expr(); sp(); if(*p==',') p++; Valor arg_cod=expr(); sp(); if(*p==',') p++; Valor arg_tipo=expr(); sp(); if(*p==',') p++; Valor arg_cuerpo=expr(); sp(); if(*p==')') p++; int cod = (int)arg_cod.num; const char *status = (cod==200)?"OK":(cod==404)?"Not Found":"Error"; char header[2048]; snprintf(header, sizeof(header), "HTTP/1.1 %d %s\r\nContent-Type: %s; charset=utf-8\r\nContent-Length: %d\r\nConnection: close\r\n\r\n", cod, status, arg_tipo.str, (int)strlen(arg_cuerpo.str)); char response[4096]; snprintf(response, sizeof(response), "%s%s", header, arg_cuerpo.str); send(ultimo_cliente_fd, response, strlen(response), 0); close(ultimo_cliente_fd); for(int _i=0;_i<nclientes;_i++){if(g_clientes[_i]==ultimo_cliente_fd){g_clientes[_i]=g_clientes[--nclientes];_i--;}} val_free(arg_id); val_free(arg_cod); val_free(arg_tipo); val_free(arg_cuerpo); return val_num(1); }
    if(!strcmp(nombre_func,"servidor_cerrar")){ sp(); if(*p=='(') p++; Valor arg=expr(); sp(); if(*p==')') p++; close(g_servidores[(int)arg.num]); val_free(arg); return val_num(0); }
    
    /* ✅ FIX 4: Funciones con scope local */
    
    /* ====== HTML NATIVO LG ====== */
    if(!strcmp(nombre_func,"render_html")){sp();if(*p=='(')p++;Valor arg=expr();sp();if(*p==')')p++;char buf[4096]={0};_html_render_raw(&arg,buf,sizeof(buf));val_free(arg);return val_str(buf);}
    if(!strcmp(nombre_func,"h1")||!strcmp(nombre_func,"h2")||!strcmp(nombre_func,"h3")||!strcmp(nombre_func,"h4")||!strcmp(nombre_func,"h5")||!strcmp(nombre_func,"h6")||!strcmp(nombre_func,"parrafo")||!strcmp(nombre_func,"span")||!strcmp(nombre_func,"negrita")||!strcmp(nombre_func,"cursiva")||!strcmp(nombre_func,"codigo")||!strcmp(nombre_func,"titulo")||!strcmp(nombre_func,"estilo")){sp();if(*p=='(')p++;Valor arg=expr();sp();if(*p==')')p++;const char*tag=nombre_func;if(!strcmp(nombre_func,"parrafo"))tag="p";else if(!strcmp(nombre_func,"negrita"))tag="b";else if(!strcmp(nombre_func,"cursiva"))tag="i";else if(!strcmp(nombre_func,"codigo"))tag="code";else if(!strcmp(nombre_func,"titulo"))tag="title";else if(!strcmp(nombre_func,"estilo"))tag="style";Valor r=_html_simple(tag,&arg);val_free(arg);return r;}
    if(!strcmp(nombre_func,"pagina")||!strcmp(nombre_func,"cabeza")||!strcmp(nombre_func,"cuerpo")||!strcmp(nombre_func,"div")||!strcmp(nombre_func,"seccion")){sp();if(*p=='(')p++;Valor arg=expr();sp();if(*p==')')p++;char buf[4096]={0};if(!strcmp(nombre_func,"pagina")){strcpy(buf,"<!DOCTYPE html>");_html_tag(buf,sizeof(buf),"html",NULL,&arg);}else if(!strcmp(nombre_func,"cabeza"))_html_tag(buf,sizeof(buf),"head",NULL,&arg);else if(!strcmp(nombre_func,"cuerpo"))_html_tag(buf,sizeof(buf),"body",NULL,&arg);else if(!strcmp(nombre_func,"seccion"))_html_tag(buf,sizeof(buf),"section",NULL,&arg);else _html_tag(buf,sizeof(buf),"div",NULL,&arg);val_free(arg);return val_str(buf);}
    if(!strcmp(nombre_func,"lista")||!strcmp(nombre_func,"lista_ord")){sp();if(*p=='(')p++;Valor arg=expr();sp();if(*p==')')p++;char buf[4096]={0};strcpy(buf,!strcmp(nombre_func,"lista")?"<ul>":"<ol>");if(arg.tipo==T_LISTA){for(int i=0;i<arg.tam_lista;i++)_html_tag(buf,sizeof(buf),"li",NULL,&arg.lista[i]);}else _html_tag(buf,sizeof(buf),"li",NULL,&arg);strcat(buf,!strcmp(nombre_func,"lista")?"</ul>":"</ol>");val_free(arg);return val_str(buf);}
    if(!strcmp(nombre_func,"enlace")){sp();if(*p=='(')p++;Valor h=expr();sp();if(*p==',')p++;Valor t=expr();sp();if(*p==')')p++;Valor r=_html_attr("a","href",h.str?h.str:"",&t);val_free(h);val_free(t);return r;}
    if(!strcmp(nombre_func,"imagen")){sp();if(*p=='(')p++;Valor s=expr();sp();if(*p==',')p++;Valor a=expr();sp();if(*p==')')p++;char buf[65536]={0},es[1024]={0},ea[1024]={0};_html_esc(s.str?s.str:"",es,sizeof(es));_html_esc(a.str?a.str:"",ea,sizeof(ea));snprintf(buf,sizeof(buf),"<img src=\"%s\" alt=\"%s\">",es,ea);val_free(s);val_free(a);return val_str(buf);}
    if(!strcmp(nombre_func,"boton")){sp();if(*p=='(')p++;Valor t=expr();sp();if(*p==')')p++;Valor r=_html_simple("button",&t);val_free(t);return r;}
    if(!strcmp(nombre_func,"entrada")){sp();if(*p=='(')p++;Valor t=expr();sp();if(*p==',')p++;Valor n=expr();sp();if(*p==')')p++;char buf[65536]={0},et[512]={0},en[512]={0};_html_esc(t.str?t.str:"text",et,sizeof(et));_html_esc(n.str?n.str:"",en,sizeof(en));snprintf(buf,sizeof(buf),"<input type=\"%s\" name=\"%s\">",et,en);val_free(t);val_free(n);return val_str(buf);}
    if(!strcmp(nombre_func,"tabla")){sp();if(*p=='(')p++;Valor arg=expr();sp();if(*p==')')p++;char buf[4096]={0};strcpy(buf,"<table>");if(arg.tipo==T_LISTA){for(int i=0;i<arg.tam_lista;i++){strcat(buf,"<tr>");if(arg.lista[i].tipo==T_LISTA){for(int j=0;j<arg.lista[i].tam_lista;j++)_html_tag(buf,sizeof(buf),"td",NULL,&arg.lista[i].lista[j]);}else _html_tag(buf,sizeof(buf),"td",NULL,&arg.lista[i]);strcat(buf,"</tr>");}}strcat(buf,"</table>");val_free(arg);return val_str(buf);}

    
    if(!strcmp(nombre_func,"div_id")){sp();if(*p=='(')p++;Valor id=expr();sp();if(*p==',')p++;Valor children=expr();sp();if(*p==')')p++;char buf[4096]={0};char attrs[1024];snprintf(attrs,sizeof(attrs),"id=\"%s\"",id.str?id.str:"");_html_tag(buf,sizeof(buf),"div",attrs,&children);val_free(id);val_free(children);return val_str(buf);}
    if(!strcmp(nombre_func,"boton_ajax")){sp();if(*p=='(')p++;Valor txt=expr();sp();if(*p==',')p++;Valor url=expr();sp();if(*p==',')p++;Valor tid=expr();sp();if(*p==')')p++;char buf[4096]={0};snprintf(buf,sizeof(buf),"<button onclick=\"fetch('%s').then(r=>r.text()).then(t=>document.getElementById('%s').innerHTML=t)\">%s</button>",url.str?url.str:"",tid.str?tid.str:"",txt.str?txt.str:"");val_free(txt);val_free(url);val_free(tid);return val_str(buf);}

    // === EJECUCIÓN DE FUNCIONES DE USUARIO ===
        /* === MOTOR TUI (dispatch a motor_tui.h) === */
    if(!strcmp(nombre_func,"iniciar_tui")){ sp(); if(*p=='(') p++; if(*p==')') p++; return m_iniciar_tui(); }
    if(!strcmp(nombre_func,"terminar_tui")){ sp(); if(*p=='(') p++; if(*p==')') p++; return m_terminar_tui(); }
    if(!strcmp(nombre_func,"crear_escena")){ sp(); if(*p=='(') p++; Valor w=expr(); sp(); if(*p==',') p++; Valor h=expr(); sp(); if(*p==')') p++; Valor r=m_crear_escena((int)w.num,(int)h.num); val_free(w); val_free(h); return r; }
    if(!strcmp(nombre_func,"crear_rectangulo")){ sp(); if(*p=='(') p++; Valor x=expr(); sp(); if(*p==',') p++; Valor y=expr(); sp(); if(*p==',') p++; Valor w=expr(); sp(); if(*p==',') p++; Valor h=expr(); sp(); if(*p==',') p++; Valor cc=expr(); sp(); if(*p==')') p++; Valor r=m_crear_rectangulo((int)x.num,(int)y.num,(int)w.num,(int)h.num,cc.str); val_free(x);val_free(y);val_free(w);val_free(h);val_free(cc); return r; }
    if(!strcmp(nombre_func,"crear_texto")){ sp(); if(*p=='(') p++; Valor x=expr(); sp(); if(*p==',') p++; Valor y=expr(); sp(); if(*p==',') p++; Valor t=expr(); sp(); if(*p==',') p++; Valor cc=expr(); sp(); if(*p==')') p++; Valor r=m_crear_texto((int)x.num,(int)y.num,t.str,cc.str); val_free(x);val_free(y);val_free(t);val_free(cc); return r; }
    if(!strcmp(nombre_func,"agregar_nodo")){ sp(); if(*p=='(') p++; Valor e=expr(); sp(); if(*p==',') p++; Valor n=expr(); sp(); if(*p==')') p++; Valor r=m_agregar_nodo(e.escena_idx,n.nodo_idx); val_free(e); val_free(n); return r; }
    if(!strcmp(nombre_func,"renderizar")){ sp(); if(*p=='(') p++; Valor e=expr(); sp(); if(*p==')') p++; Valor r=m_renderizar(e.escena_idx); val_free(e); return r; }
    if(!strcmp(nombre_func,"esperar_tecla")){ sp(); if(*p=='(') p++; if(*p==')') p++; return m_esperar_tecla(); }
    if(!strcmp(nombre_func,"tecla")){ sp(); if(*p=='(') p++; Valor ms=expr(); sp(); if(*p==')') p++; Valor r=m_tecla((int)ms.num); val_free(ms); return r; }
    if(!strcmp(nombre_func,"leer_tecla_especial")){ sp(); if(*p=='(') p++;
      Valor ms=expr(); sp(); if(*p==')') p++;
      Valor r=m_leer_tecla_especial((int)ms.num); val_free(ms); return r; }
    if(!strcmp(nombre_func,"cambiar_texto")){ sp(); if(*p=='(') p++;
      Valor n=expr(); sp(); if(*p==',') p++; Valor t=expr(); sp(); if(*p==')') p++;
      Valor r=m_cambiar_texto(n.nodo_idx,t.str); val_free(n); val_free(t); return r; }
    if(!strcmp(nombre_func,"mover")){ sp(); if(*p=='(') p++; Valor n=expr(); sp(); if(*p==',') p++; Valor x=expr(); sp(); if(*p==',') p++; Valor y=expr(); sp(); if(*p==')') p++; Valor r=m_mover_nodo(n.nodo_idx,(int)x.num,(int)y.num); val_free(n); val_free(x); val_free(y); return r; }
    if(!strcmp(nombre_func,"pausar")){ sp(); if(*p=='(') p++; Valor ms=expr(); sp(); if(*p==')') p++; Valor r=m_pausar((int)ms.num); val_free(ms); return r; }
    if(!strcmp(nombre_func,"animar_mover")){ sp(); if(*p=='(') p++; Valor e=expr(); sp(); if(*p==',') p++; Valor n=expr(); sp(); if(*p==',') p++; Valor x=expr(); sp(); if(*p==',') p++; Valor y=expr(); sp(); if(*p==',') p++; Valor ps=expr(); sp(); if(*p==',') p++; Valor ms=expr(); sp(); if(*p==')') p++; Valor r=m_animar_mover(e.escena_idx,n.nodo_idx,(int)x.num,(int)y.num,(int)ps.num,(int)ms.num); val_free(e);val_free(n);val_free(x);val_free(y);val_free(ps);val_free(ms); return r; }
        if(!strcmp(nombre_func,"a_cadena")){sp();if(*p=='(')p++;Valor v=expr();sp();if(*p==')')p++;Valor r=m_a_cadena(v);val_free(v);return r;}
        if(!strcmp(nombre_func,"demo_cubo3d")){sp();if(*p=='(')p++;Valor e=expr();sp();if(*p==')')p++;Valor r=m_demo_cubo3d(e.escena_idx);val_free(e);return r;}
        if(!strcmp(nombre_func,"demo_cubo3d_solido")){sp();if(*p=='(')p++;Valor e=expr();sp();if(*p==')')p++;Valor r=m_demo_cubo3d_solido(e.escena_idx);val_free(e);return r;}
        if(!strcmp(nombre_func,"exportar_svg")){sp();if(*p=='(')p++;Valor r=expr();sp();if(*p==')')p++;Valor res=m_exportar_svg(r);val_free(r);return res;}
        if(!strcmp(nombre_func,"servir_grafica")){sp();if(*p=='(')p++;Valor r=expr();sp();if(*p==',')p++;sp();Valor pt=expr();sp();if(*p==')')p++;Valor res=m_servir_grafica(r,pt);val_free(r);val_free(pt);return res;}
    if(!strcmp(nombre_func,"animar_suave")){ sp(); if(*p=='(') p++; Valor e=expr(); sp(); if(*p==',') p++; Valor n=expr(); sp(); if(*p==',') p++; Valor x=expr(); sp(); if(*p==',') p++; Valor y=expr(); sp(); if(*p==',') p++; Valor ps=expr(); sp(); if(*p==',') p++; Valor ms=expr(); sp(); if(*p==',') p++; Valor es=expr(); sp(); if(*p==')') p++; Valor r=m_animar_suave(e.escena_idx,n.nodo_idx,(int)x.num,(int)y.num,(int)ps.num,(int)ms.num, es.str); val_free(e);val_free(n);val_free(x);val_free(y);val_free(ps);val_free(ms);val_free(es); return r; }
    if(!strcmp(nombre_func,"animar_secuencia")){ sp(); if(*p=='(') p++;
      Valor e=expr(); sp(); if(*p==',') p++; Valor n=expr(); sp(); if(*p==',') p++;
      Valor nk=expr(); sp(); if(*p==',') p++; Valor lista=expr(); sp(); if(*p==')') p++;
      int nkf=(int)nk.num;
      Valor r=m_animar_secuencia(e.escena_idx,n.nodo_idx,nkf,lista.lista);
      val_free(e);val_free(n);val_free(nk);val_free(lista); return r; }
    
    /* === OFICIO (suite ofimatica) === */
    if(!strcmp(nombre_func,"oficio_crear")){ sp(); if(*p=='(')p++; Valor t=expr(); sp(); if(*p==')')p++; int id=pj_oficio_crear(t.str?t.str:"Documento"); val_free(t); return m_ret_num(id); }
    if(!strcmp(nombre_func,"oficio_titulo")){ sp(); if(*p=='(')p++; Valor id=expr(); sp(); if(*p==',')p++; sp(); Valor t=expr(); sp(); if(*p==')')p++; OficioDoc *d=pj_oficio_get((int)id.num); int ok=d?oficio_doc_titulo(d,t.str?t.str:""):0; val_free(id); val_free(t); return m_ret_num(ok); }
    if(!strcmp(nombre_func,"oficio_parrafo")){ sp(); if(*p=='(')p++; Valor id=expr(); sp(); if(*p==',')p++; sp(); Valor t=expr(); sp(); if(*p==')')p++; OficioDoc *d=pj_oficio_get((int)id.num); int ok=d?oficio_doc_parrafo(d,t.str?t.str:""):0; val_free(id); val_free(t); return m_ret_num(ok); }
    if(!strcmp(nombre_func,"oficio_slide")){ sp(); if(*p=='(')p++; Valor id=expr(); sp(); if(*p==',')p++; sp(); Valor ti=expr(); sp(); if(*p==',')p++; sp(); Valor cu=expr(); sp(); if(*p==')')p++; OficioDoc *d=pj_oficio_get((int)id.num); int ok=d?oficio_doc_slide(d,ti.str?ti.str:"",cu.str?cu.str:""):0; val_free(id); val_free(ti); val_free(cu); return m_ret_num(ok); }
    if(!strcmp(nombre_func,"oficio_tabla")){ sp(); if(*p=='(')p++; Valor id=expr(); sp(); if(*p==',')p++; sp(); Valor csv=expr(); sp(); if(*p==')')p++; OficioDoc *d=pj_oficio_get((int)id.num); int idx=-1; if(d){ char cols[OFICIO_MAX_COLS][128]; int nc=pj_parse_strs_csv(csv.str?csv.str:"",cols,OFICIO_MAX_COLS); const char *ptrs[OFICIO_MAX_COLS]; for(int i=0;i<nc;i++) ptrs[i]=cols[i]; idx=oficio_doc_tabla_nueva(d,ptrs,nc); } val_free(id); val_free(csv); return m_ret_num(idx); }
    if(!strcmp(nombre_func,"oficio_fila")){ sp(); if(*p=='(')p++; Valor id=expr(); sp(); if(*p==',')p++; sp(); Valor tb=expr(); sp(); if(*p==',')p++; sp(); Valor csv=expr(); sp(); if(*p==')')p++; OficioDoc *d=pj_oficio_get((int)id.num); int ok=0; if(d){ char cols[OFICIO_MAX_COLS][128]; int nc=pj_parse_strs_csv(csv.str?csv.str:"",cols,OFICIO_MAX_COLS); const char *ptrs[OFICIO_MAX_COLS]; for(int i=0;i<nc;i++) ptrs[i]=cols[i]; ok=oficio_doc_agregar_fila_tabla(d,(int)tb.num,ptrs,nc); } val_free(id); val_free(tb); val_free(csv); return m_ret_num(ok); }
    if(!strcmp(nombre_func,"oficio_exportar")){ sp(); if(*p=='(')p++; Valor id=expr(); sp(); if(*p==',')p++; sp(); Valor r=expr(); sp(); if(*p==')')p++; OficioDoc *d=pj_oficio_get((int)id.num); int ok=d?oficio_exportar(d,r.str?r.str:"salida.txt"):0; val_free(id); val_free(r); return m_ret_num(ok); }

    /* === IA NATIVA (MLP + memoria) === */
    if(!strcmp(nombre_func,"ia_mlp_crear")){ sp(); if(*p=='(')p++; Valor a=expr(); sp(); if(*p==',')p++; sp(); Valor b=expr(); sp(); if(*p==',')p++; sp(); Valor c=expr(); sp(); if(*p==')')p++; int id=pj_ia_mlp_crear((int)a.num,(int)b.num,(int)c.num); val_free(a); val_free(b); val_free(c); return m_ret_num(id); }
    if(!strcmp(nombre_func,"ia_mlp_entrenar")){ sp(); if(*p=='(')p++; Valor id=expr(); sp(); if(*p==',')p++; sp(); Valor x=expr(); sp(); if(*p==',')p++; sp(); Valor y=expr(); sp(); if(*p==',')p++; sp(); Valor lr=expr(); sp(); if(*p==')')p++; IaMLP *m=pj_ia_mlp_get((int)id.num); float loss=0.0f; if(m){ float fx[64],fy[64]; pj_parse_floats_csv(x.str?x.str:"",fx,64); pj_parse_floats_csv(y.str?y.str:"",fy,64); loss=ia_mlp_train_sample(m,fx,fy,(float)(lr.num>0?lr.num:0.5)); } val_free(id); val_free(x); val_free(y); val_free(lr); return m_ret_num((double)loss); }
    if(!strcmp(nombre_func,"ia_mlp_predecir")){ sp(); if(*p=='(')p++; Valor id=expr(); sp(); if(*p==',')p++; sp(); Valor x=expr(); sp(); if(*p==')')p++; IaMLP *m=pj_ia_mlp_get((int)id.num); double out=0.0; if(m){ float fx[64]; pj_parse_floats_csv(x.str?x.str:"",fx,64); ia_mlp_forward(m,fx); out=(double)m->out_data[0]; } val_free(id); val_free(x); return m_ret_num(out); }
    if(!strcmp(nombre_func,"ia_mem_guardar")){ sp(); if(*p=='(')p++; Valor k=expr(); sp(); if(*p==',')p++; sp(); Valor v=expr(); sp(); if(*p==')')p++; int ok=ia_mem_guardar(k.str?k.str:"",v.str?v.str:""); val_free(k); val_free(v); return m_ret_num(ok); }
    if(!strcmp(nombre_func,"ia_mem_buscar")){ sp(); if(*p=='(')p++; Valor k=expr(); sp(); if(*p==')')p++; const char *res=ia_mem_buscar(k.str?k.str:""); Valor r=m_ret_num(0); r.tipo=T_STR; r.str=lg_gc_strdup(res?res:""); val_free(k); return r; }

    /* ========================================= */

    /* === MOTOR TUI (dispatch) === */
    if(!strcmp(nombre_func,"iniciar_tui")){ sp(); if(*p=='(') p++; if(*p==')') p++; return m_iniciar_tui(); }
    if(!strcmp(nombre_func,"terminar_tui")){ sp(); if(*p=='(') p++; if(*p==')') p++; return m_terminar_tui(); }
    if(!strcmp(nombre_func,"crear_escena")){ sp(); if(*p=='(') p++; Valor w=expr(); sp(); if(*p==',') p++; Valor h=expr(); sp(); if(*p==')') p++; Valor r=m_crear_escena((int)w.num,(int)h.num); val_free(w); val_free(h); return r; }
    if(!strcmp(nombre_func,"crear_rectangulo")){ sp(); if(*p=='(') p++; Valor x=expr(); sp(); if(*p==',') p++; Valor y=expr(); sp(); if(*p==',') p++; Valor w=expr(); sp(); if(*p==',') p++; Valor h=expr(); sp(); if(*p==',') p++; Valor cc=expr(); sp(); if(*p==')') p++; Valor r=m_crear_rectangulo((int)x.num,(int)y.num,(int)w.num,(int)h.num,cc.str); val_free(x);val_free(y);val_free(w);val_free(h);val_free(cc); return r; }
    if(!strcmp(nombre_func,"crear_texto")){ sp(); if(*p=='(') p++; Valor x=expr(); sp(); if(*p==',') p++; Valor y=expr(); sp(); if(*p==',') p++; Valor t=expr(); sp(); if(*p==',') p++; Valor cc=expr(); sp(); if(*p==')') p++; Valor r=m_crear_texto((int)x.num,(int)y.num,t.str,cc.str); val_free(x);val_free(y);val_free(t);val_free(cc); return r; }
    if(!strcmp(nombre_func,"esperar_tecla")){ sp(); if(*p=='(') p++; if(*p==')') p++; return m_esperar_tecla(); }
    /* =============================== */
    
    if(!strcmp(nombre_func,"afirmar")){
        sp(); if(*p=='(') p++;
        Valor cond = expr();
        sp();
        const char *msg = "afirmacion fallida";
        if(*p==','){
            p++; sp();
            if(*p=='"' || *p=='\''){
                char q = *p; p++;
                char buf[512]; int i=0;
                while(*p && *p!=q && i<511) buf[i++] = *p++;
                buf[i]=0;
                if(*p==q) p++;
                msg = strdup(buf);
            }
        }
        sp(); if(*p==')') p++;
        if(!cond.num){
            fprintf(stderr, "error: %s (linea %d)\n", msg, linea_llamada);
            exit(1);
        }
        val_free(cond);
        return val_num(1);
    }

    Funcion *f_user = buscar_func(nombre_func);
    if (f_user) {
        sp();
        Valor args[8]; int nargs = 0;
        if (*p == '(') {
            p++;
            while (*p && *p != ')') {
                sp();
                if (*p == ')') break;
                Valor arg = expr();
                if (nargs < f_user->nparams && nargs < 8) args[nargs++] = arg;
                else val_free(arg);
                sp();
                if (*p == ',') p++;
            }
            if (*p == ')') p++;
        }
        for (int _ti = 0; _ti < nargs && _ti < f_user->nparams; _ti++) {
            const char *exp = f_user->param_tipos[_ti];
            if (exp && exp[0] && strcmp(exp, "any")) {
                const char *got = lg_tipo_nombre(args[_ti]);
                if (strcmp(exp, got)) {
                    char _msg[256];
                    snprintf(_msg, sizeof(_msg), "Error en linea %d: se esperaba '%s' para '%s', pero se recibio '%s'", linea_llamada, exp, f_user->params[_ti], got);
                    error_suave(_msg, linea_llamada);
                }
            }
        }
        int ret_antes = retornando;
        Valor val_ret_antes = val_copy(valor_retorno);
        char *p_antes = p;
        retornando = 0;
        valor_retorno = val_num(0);
        clock_t _perf_start = clock();
        push_scope();
        for (int i2 = 0; i2 < nargs; i2++) {
            Variable *v = crear_var(f_user->params[i2]);
            if (v) v->val = args[i2];
            else val_free(args[i2]);
        }
        // Restaurar variables del closure permanente
        for(int i=0; i<f_user->closure_nvars; i++){
            Variable *v = buscar_var(f_user->closure_vars[i].nombre);
            if(!v){
                Variable *nv = crear_var(f_user->closure_vars[i].nombre);
                if(nv) nv->val = val_copy(f_user->closure_vars[i].val);
            }
        }
        if (lg_pila_n < LG_MAX_PILA) { lg_pila_fn[lg_pila_n] = f_user->nombre; lg_pila_linea[lg_pila_n] = linea_llamada; lg_pila_n++; }
        ejecutar_bloque(f_user->linea_inicio, f_user->linea_fin, 1);
        if (lg_pila_n > 0) lg_pila_n--;
        pop_scope();
        Valor res = val_copy(valor_retorno);
        retornando = ret_antes;
        val_free(valor_retorno);
        valor_retorno = val_ret_antes;
        p = p_antes;
        lg_perf_record(f_user->nombre, _perf_start);
        return res;
    }
    
    Funcion *f=buscar_func(nombre_func); if(!f) error_suave("funcion no definida",linea_llamada);
    sp(); if(*p=='(') p++;
    
    /* ✅ NUEVO: Crear scope local para la función */
    clock_t _perf_start2 = clock();
    push_scope();
    
    /* Crear parámetros en el scope local */
    for(int i=0;i<f->nparams;i++){
        if(i>0){sp(); if(*p==',') p++;}
        Valor arg=expr();
        if (i < f->nparams) {
            const char *exp = f->param_tipos[i];
            if (exp && exp[0] && strcmp(exp, "any")) {
                const char *got = lg_tipo_nombre(arg);
                if (strcmp(exp, got)) {
                    char _msg[256];
                    snprintf(_msg, sizeof(_msg), "Error en linea %d: se esperaba '%s' para '%s', pero se recibio '%s'", linea_llamada, exp, f->params[i], got);
                    error_suave(_msg, linea_llamada);
                }
            }
        }
        Variable *v = crear_var(f->params[i]);
        if (v) v->val = arg;
    }
    sp(); if(*p==')') p++;
    
    char *p_despues_args = p;
    retornando=0; valor_retorno=val_num(0);
    if (lg_pila_n < LG_MAX_PILA) { lg_pila_fn[lg_pila_n] = f->nombre; lg_pila_linea[lg_pila_n] = linea_llamada; lg_pila_n++; }
    ejecutar_bloque(f->linea_inicio,f->linea_fin,1);
    if (lg_pila_n > 0) lg_pila_n--;
    p = p_despues_args;
    
    /* ✅ NUEVO: Destruir scope local (libera todas las variables locales) */
    Valor r=retornando?val_copy(valor_retorno):val_num(0);
    pop_scope();
    retornando=0;
    lg_perf_record(f->nombre, _perf_start2);
    return r;
}

void ejecutar_bloque(int inicio, int fin_linea, int es_funcion) { int st[256],t=0,pc=inicio; while(pc<fin_linea&&!retornando){ int cur=pc++; linea_actual=cur+1; if (lg_debug_activo && (lg_debug_step || lg_debug_es_break(linea_actual))) { lg_debug_step = 0; /* pause */ char _dbg[256]; for (;;) { fputs("(dbg) ", stdout); fflush(stdout); if (!fgets(_dbg, sizeof(_dbg), stdin)) return; if (!strncmp(_dbg, "paso", 4) || !strncmp(_dbg, "s", 1)) { lg_debug_step = 1; break; } if (!strncmp(_dbg, "continuar", 9) || !strncmp(_dbg, "c", 1)) { break; } if (!strncmp(_dbg, "pila", 4)) { for (int i = lg_pila_n - 1; i >= 0; i--) fprintf(stderr, "  %s linea %d\n", lg_pila_fn[i], lg_pila_linea[i]); continue; } if (!strncmp(_dbg, "imprimir ", 9)) { char _v[32]; sscanf(_dbg+9, "%31s", _v); Variable *_vv = buscar_var(_v); if (_vv) { imprimir_valor(_vv->val); putchar('\n'); } else fprintf(stderr, "variable no definida\n"); continue; } if (!strncmp(_dbg, "breakpoint ", 11)) { int _ln = 0; sscanf(_dbg+11, "%d", &_ln); if (lg_debug_nbreaks < 64) lg_debug_breaks[lg_debug_nbreaks++] = _ln; continue; } fputs("comandos: paso, continuar, imprimir VAR, breakpoint N, pila\n", stdout); } } p=g_L[cur]; if(lg_traza_activa){ fprintf(stderr, "[traza] %s:%d | %s\n", lg_archivo_actual?lg_archivo_actual:"-", cur+1, g_L[cur]); } sp(); if(kw(p,"imprimir")){p+=8; imprimir();} else if(kw(p,"leer")){p+=4; sp(); char s[32]; leer_nombre(s); char buf[1024]; char *_fg=fgets(buf,1024,stdin); (void)_fg; buf[strcspn(buf,"\n")]=0; set_var(s, val_str(buf));} else if(kw(p,"retornar")){p+=8; sp(); valor_retorno=expr(); retornando=1; return;} else if(kw(p,"para")){ p+=4; sp(); char var_iter[32]; leer_nombre(var_iter); sp(); if(!kw(p,"en")){error_suave("se esperaba 'en' despues de variable",linea_actual); return;} p+=2; sp(); Valor col = expr(); int fin_bloque = buscar_fin(cur, 0); if(col.tipo==T_LISTA){ for(int i=0;i<col.tam_lista;i++){ set_var(var_iter, val_copy(col.lista[i])); ejecutar_bloque(cur+1, fin_bloque, 0); if(retornando) break; } } else if(col.tipo==T_DICT){ for(int i=0;i<col.tam_dict;i++){ set_var(var_iter, val_str(col.dict_claves[i])); ejecutar_bloque(cur+1, fin_bloque, 0); if(retornando) break; } } else { error_suave("'para' requiere lista o diccionario",linea_actual); } val_free(col); pc = fin_bloque + 1; } else if(kw(p,"intentar")){ volatile int fin_intent = buscar_fin(cur, 1); volatile int hay_captura = 0; volatile int linea_captura = fin_intent; if(kw(g_L[fin_intent],"capturar")){ hay_captura = 1; linea_captura = fin_intent; fin_intent = buscar_fin(fin_intent, 0); } volatile int nscopes_antes = nscopes; volatile int pila_antes = lg_pila_n; if (try_depth < MAX_TRY_DEPTH && setjmp(try_stack[try_depth]) == 0){ try_depth++; int en_intentar_antes = en_intentar; en_intentar = 1; ejecutar_bloque(cur+1, linea_captura, 0); en_intentar = en_intentar_antes; try_depth--; pc = fin_intent + 1; } else { try_depth--; if(hay_captura){ while(nscopes > nscopes_antes) pop_scope(); lg_pila_n = pila_antes; set_var("error", val_str(mensaje_error)); ejecutar_bloque(linea_captura+1, fin_intent, 0); } pc = fin_intent + 1; } } else if(kw(p,"coincidir")) {
        p += 10; sp();
        Valor _cv = expr();
        const char *_ctipo = lg_tipo_nombre(_cv);
        val_free(_cv);
        int _fin = buscar_fin(cur, 0);
        int _depth = 0;
        int _match_start = -1, _match_end = -1;
        int _sino_start = -1;
        for (int _j = cur + 1; _j < _fin; _j++) {
            char *_line = g_L[_j];
            /* track depth */
            if (kw(_line,"si")||kw(_line,"mientras")||kw(_line,"funcion")||kw(_line,"para")||kw(_line,"intentar")||kw(_line,"coincidir")) _depth++;
            else if (kw(_line,"fin")) { if (_depth > 0) _depth--; }
            if (_depth != 0) continue;
            if (kw(_line,"cuando")) {
                /* parse type */
                /* advance pointer manually */
                char *_q = _line;
                while (*_q == ' ' || *_q == '\t') _q++;
                _q += 6; /* cuando */
                while (*_q == ' ' || *_q == '\t') _q++;
                if (!strncmp(_q, "es", 2)) _q += 2;
                while (*_q == ' ' || *_q == '\t') _q++;
                char _tipo[32]; int _ti = 0;
                while (isalnum((unsigned char)*_q) && _ti < 31) _tipo[_ti++] = *_q++;
                _tipo[_ti] = 0;
                if (!strcmp(_tipo, _ctipo)) {
                    _match_start = _j + 1;
                    /* find end: next branch or fin */
                    int _d2 = 0;
                    for (int _k = _j + 1; _k < _fin; _k++) {
                        if (kw(g_L[_k],"si")||kw(g_L[_k],"mientras")||kw(g_L[_k],"funcion")||kw(g_L[_k],"para")||kw(g_L[_k],"intentar")||kw(g_L[_k],"coincidir")) _d2++;
                        else if (kw(g_L[_k],"fin")) { if (_d2 > 0) _d2--; }
                        if (_d2 == 0 && (kw(g_L[_k],"cuando") || kw(g_L[_k],"sino"))) { _match_end = _k; break; }
                    }
                    if (_match_end < 0) _match_end = _fin;
                    break;
                }
            } else if (kw(_line,"sino")) {
                if (_sino_start < 0) _sino_start = _j;
            }
        }
        if (_match_start >= 0) {
            ejecutar_bloque(_match_start, _match_end, 0);
        } else if (_sino_start >= 0) {
            /* sino block until fin */
            int _sino_end = _fin;
            ejecutar_bloque(_sino_start + 1, _sino_end, 0);
        }
        pc = _fin + 1;
    } else if(kw(p,"si")||kw(p,"mientras")){int w=kw(p,"mientras"); p+=w?8:2; Valor c=expr(); if(c.num){if(t>=256) error_suave("bloques muy anidados",linea_actual); st[t++]=cur;} else if(w) pc=buscar_fin(cur,0)+1; else {int j=buscar_fin(cur,1); if(kw(g_L[j],"sino")){if(es_sino_si(g_L[j])){st[t++]=cur; pc=j;} else {st[t++]=cur; pc=j+1;}} else pc=j+1;}} else if(kw(p,"sino")){
        if(!t) error_suave("'sino' sin 'si'",linea_actual);
        int s0=st[--t];
        p += 4; sp();
        if(kw(p,"si")){
            p += 2;
            Valor c=expr();
            if(c.num){
                if(t>=256) error_suave("bloques muy anidados",linea_actual);
                st[t++]=cur;
            } else {
                int j=buscar_fin(cur,1);
                if(kw(g_L[j],"sino")){
                    if(es_sino_si(g_L[j])){
                        st[t++]=j;
                        pc=j;
                    } else {
                        st[t++]=j;
                        pc=j+1;
                    }
                } else pc=j+1;
            }
        } else {
            pc=buscar_fin(s0,0)+1;
        }
    } else if(kw(p,"funcion")){
        p += 7; sp();
        char nom[32]; leer_nombre(nom);
        Funcion _zf2 = {0};
        lg_da_agregar(funcs_da, &_zf2);
        Funcion *f = (Funcion *)lg_da_obtener(funcs_da, funcs_da->count - 1);
        strcpy(f->nombre, nom);
        f->nparams = 0;
        sp();
        if(*p=='('){
            p++;
            while(*p && *p!=')'){
                sp();
                if(*p==')') break;
                leer_nombre(f->params[f->nparams++]);
                sp();
                if(*p==',') p++;
            }
            if(*p==')') p++;
        }
        f->linea_inicio = pc + 1;
        f->linea_fin = buscar_fin(pc, 0);
        f->scope_definicion = nscopes - 1;
        // Copiar variables del scope actual al closure permanente
        f->closure_nvars = 0;
        Scope *scope_actual = &scopes[nscopes - 1];
        if (scope_actual->vars) {
            LgHtIter it; lg_ht_iter_inicio(&it, scope_actual->vars);
            const char *k; void *v;
            while (lg_ht_iter_siguiente(&it, &k, &v) && f->closure_nvars < MAX_VARS_PER_SCOPE) {
                Variable *var = (Variable *)v;
                f->closure_vars[f->closure_nvars] = *var;
                f->closure_vars[f->closure_nvars].val = val_copy(var->val);
                f->closure_nvars++;
            }
        }
        pc = f->linea_fin + 1;
    } else if(kw(p,"fin")){if(es_funcion&&t==0) return; if(!t) error_suave("'fin' sobrante",linea_actual); int s0=st[--t]; if(kw(g_L[s0],"mientras")) pc=s0;} else{char s[32]; leer_nombre(s); sp(); if(s[0]&&*p=='['){ p++; if(*p=='"' || *p=='\''){ char q = *p; p++; char clave[256]; leer_string(clave,256,q); sp(); if(*p==']') p++; sp(); if(*p=='='&&p[1]!='='){ p++; Valor v=expr(); Variable *var=buscar_var(s); if(!var||var->val.tipo!=T_DICT) error_suave("no es diccionario",linea_actual); int idx=buscar_clave_dict(&var->val,clave); if(idx<0){var->val.tam_dict++; var->val.dict_claves=realloc(var->val.dict_claves,var->val.tam_dict*sizeof(char*)); var->val.dict_vals=realloc(var->val.dict_vals,var->val.tam_dict*sizeof(Valor)); var->val.dict_claves[var->val.tam_dict-1]=strdup(clave); var->val.dict_vals[var->val.tam_dict-1]=v;} else {val_free(var->val.dict_vals[idx]); var->val.dict_vals[idx]=v;} } else error_suave("se esperaba '='",linea_actual); } else { Valor idx_val=expr(); sp(); if(*p==']') p++; sp(); if(*p=='='&&p[1]!='='){p++; Valor v=expr(); int idx=(int)idx_val.num; Variable *var=buscar_var(s); if(!var||var->val.tipo!=T_LISTA) error_suave("no es lista",linea_actual); if(idx<0||idx>=var->val.tam_lista) error_suave("indice fuera de rango",linea_actual); val_free(var->val.lista[idx]); var->val.lista[idx]=v;} else error_suave("se esperaba '='",linea_actual); } } else if(s[0]&&*p=='.'){ 
    p++; 
    char k[32]; 
    leer_nombre(k); 
    sp(); 
    if(*p=='(') {
        Variable *o=buscar_var(s); 
        if(!o||(o->val.tipo!=T_OBJ && o->val.tipo!=T_DICT)) error_suave("no es objeto",linea_actual); 
        Valor res = llamar_metodo(&o->val, k, linea_actual);
        val_free(res);
    } else if(*p=='=' && p[1]!='=') { 
        p++; 
        Valor v=expr(); 
        Variable *o=buscar_var(s); 
        if(!o||(o->val.tipo!=T_OBJ && o->val.tipo!=T_DICT)) error_suave("no es objeto",linea_actual); 
        int i=buscar_clave_dict(&o->val,k); 
        if(i<0){ 
            i=o->val.tam_dict++; 
            o->val.dict_claves=realloc(o->val.dict_claves,o->val.tam_dict*sizeof(char*)); 
            o->val.dict_vals=realloc(o->val.dict_vals,o->val.tam_dict*sizeof(Valor)); 
            o->val.dict_claves[i]=strdup(k); 
        } else {
            val_free(o->val.dict_vals[i]); 
        }
        o->val.dict_vals[i]=v; 
    } else {
        error_suave("se esperaba '=' o '(' despues de '.'", linea_actual);
    }
} else if(s[0]&&*p=='='&&p[1]!='='){p++; Valor v=expr(); set_var(s, v);} else if(*p=='('){Valor ret=llamar_funcion(s, linea_actual); val_free(ret);} else error_suave("no entiendo esta linea",linea_actual); } } }
void run(void) { int pc=0; while(pc<n){ lg_gc_collect(); if (g_es_modulo[pc]) { pc++; continue; } linea_actual=pc+1; p=g_L[pc]; sp(); if(kw(p,"funcion")){ p+=7; sp(); char nom[32]; leer_nombre(nom); Funcion _zf2 = {0}; lg_da_agregar(funcs_da, &_zf2); Funcion *f = (Funcion *)lg_da_obtener(funcs_da, funcs_da->count - 1); strcpy(f->nombre,nom); f->nparams=0; sp(); if(*p=='('){p++; while(*p&&*p!=')'){sp(); if(*p==')') break; char _pname[32]; leer_nombre(_pname); snprintf(f->params[f->nparams],32,"%s",_pname); f->param_tipos[f->nparams][0]=0; sp(); if(*p==':'){p++;sp();leer_nombre(f->param_tipos[f->nparams]);} else snprintf(f->param_tipos[f->nparams],32,"%s","any"); f->nparams++; sp(); if(*p==',') p++;} if(*p==')') p++;} sp(); f->tipo_retorno[0]=0; if(*p==':'){p++;sp();leer_nombre(f->tipo_retorno);} f->linea_inicio=pc+1; f->linea_fin=buscar_fin(pc,0); f->scope_definicion=nscopes-1; pc=f->linea_fin+1; } else if(kw(p,"importar")){ p+=8; sp(); if(*p=='"' || *p=='\''){ char q = *p; p++; char ruta[256]; leer_string(ruta,256,q); procesar_modulo(ruta); } else { error_suave("importar requiere ruta entre comillas",linea_actual); } pc++; } else if(kw(p,"clase")){
    p+=5; sp();
    char nombre_clase[32];
    leer_nombre(nombre_clase);
    if (nclases + 1 > g_clases_cap) { int _nc = g_clases_cap?g_clases_cap:8; while (_nc < nclases+1) _nc*=2; g_clases = realloc(g_clases, _nc*sizeof(Clase)); memset(g_clases+g_clases_cap,0,(_nc-g_clases_cap)*sizeof(Clase)); g_clases_cap=_nc; } Clase *c=&g_clases[nclases++];
    strcpy(c->nombre,nombre_clase);
    c->nmetodos=0;
    int d=0, m=-1, fin_clase=-1;
    for(int j=pc+1;j<n;j++){
        if(kw_linea(g_L[j],"funcion")||kw_linea(g_L[j],"si")||kw_linea(g_L[j],"mientras")||kw_linea(g_L[j],"intentar")||kw_linea(g_L[j],"para")){
            if(d==0 && kw_linea(g_L[j],"funcion")){
                p=g_L[j]; sp(); p+=7; sp();
                m=c->nmetodos++;
                leer_nombre(c->metodos[m]);
                c->lineas_inicio[m]=j+1;
                c->nparams[m] = 0;
                sp();
                if(*p=='('){
                    p++;
                    while(*p && *p!=')'){
                        sp();
                        if(*p==')') break;
                        leer_nombre(c->params[m][c->nparams[m]++]);
                        sp();
                        if(*p==',') p++;
                    }
                    if(*p==')') p++;
                }
            }
            d++;
        } else if(kw_linea(g_L[j],"fin")){
            if(d==0){ fin_clase=j; break; }
            if(--d==0 && m>=0){ c->lineas_fin[m]=j; m=-1; }
        }
    }
    pc = fin_clase<0 ? n : fin_clase+1;
}
else if(kw(p,"mientras")||kw(p,"si")||kw(p,"para")||kw(p,"intentar")||kw(p,"coincidir")){ int fin_linea = buscar_fin(pc, 0) + 1; ejecutar_bloque(pc, fin_linea, 0); pc = fin_linea; } else { ejecutar_bloque(pc,pc+1,0); pc++; } } }

#include "vm.h"
#include "emitter.h"
#include "terminal_pj.h"

static int pj_vm_demo(void) {
    Chunk ch;
    chunk_init(&ch);

    /* (2 + 3) * 4 = 20 */
    int c2 = chunk_add_constant(&ch, val_num(2.0));
    int c3 = chunk_add_constant(&ch, val_num(3.0));
    int c4 = chunk_add_constant(&ch, val_num(4.0));

    chunk_write(&ch, OP_CONST, 1); chunk_write(&ch, (uint8_t)c2, 1);
    chunk_write(&ch, OP_CONST, 1); chunk_write(&ch, (uint8_t)c3, 1);
    chunk_write(&ch, OP_ADD,   1);
    chunk_write(&ch, OP_CONST, 1); chunk_write(&ch, (uint8_t)c4, 1);
    chunk_write(&ch, OP_MUL,   1);
    chunk_write(&ch, OP_PRINT, 1);

    /* 20 > 10 -> 1 */
    int c20 = chunk_add_constant(&ch, val_num(20.0));
    int c10 = chunk_add_constant(&ch, val_num(10.0));
    chunk_write(&ch, OP_CONST, 2); chunk_write(&ch, (uint8_t)c20, 2);
    chunk_write(&ch, OP_CONST, 2); chunk_write(&ch, (uint8_t)c10, 2);
    chunk_write(&ch, OP_GT,    2);
    chunk_write(&ch, OP_PRINT, 2);

    chunk_write(&ch, OP_RETURN, 3);

    VM vm;
    vm_init(&vm, &ch);
    vm.get_global = pj_bridge_get_global;
    vm.set_global = pj_bridge_set_global;
    int ok = vm_run(&vm);
    chunk_free(&ch);
    return ok;
}

static int ejecutar_linea_pj(const char *linea) {
    if (!linea || !*linea) return 1;
    const char *s = linea;
    while (*s == ' ' || *s == '\t') s++;
    if (!*s || *s == '#') return 1;

    /* Soporte directo para correr <archivo.pj> desde terminal_pj.h */
    if (strncmp(s, "cargar(\"", 8) == 0) {
        char ruta[512];
        size_t i = 0;
        const char *q = s + 8;
        while (*q && !(*q == '"' && *(q + 1) == ')') && i + 1 < sizeof(ruta)) {
            if (*q == '\\' && *(q + 1)) q++;
            ruta[i++] = *q++;
        }
        ruta[i] = '\0';
        if (ruta[0]) {
            procesar_modulo(ruta);
            return 1;
        }
    }

    if (n > 100000) {
        for (int i = 0; i < n; i++) {
            free(g_L[i]);
            g_L[i] = NULL;
            g_es_modulo[i] = 0;
        }
        n = 0;
    }

    int inicio = n;
    g_L[n] = strdup(s);
    if (!g_L[inicio]) {
        perror("ejecutar_linea_pj");
        return 1;
    }
    g_es_modulo[n] = 0;
    n++;

    /* Evita re-ejecutar lineas previas marcandolas temporalmente como modulo */
    int *prev_mod = calloc(inicio > 0 ? inicio : 1, sizeof(int));
    for (int i = 0; i < inicio; i++) {
        prev_mod[i] = g_es_modulo[i];
        g_es_modulo[i] = 1;
    }
    run();
    for (int i = 0; i < inicio; i++) {
        g_es_modulo[i] = prev_mod[i];
    }
    free(prev_mod);
    return 1;
}

static int pj_eval_linea_es(const char *linea) {
    if (!linea || !*linea) return 1;
#if defined(PJ_HAS_EVAL_LINEA)
    return ejecutar_linea_pj(linea);
#else
    FILE *tmp = fopen("/tmp/.pj_repl_linea.pj", "w");
    if (!tmp) {
        perror("terminal");
        return 1;
    }
    fprintf(tmp, "%s\n", linea);
    fclose(tmp);
    char cmd[1024];
    snprintf(cmd, sizeof(cmd), "./lg /tmp/.pj_repl_linea.pj");
    return system(cmd) == 0 ? 1 : 1;
#endif
}
int main(int argc, char **argv) { lg_argc_global = argc; lg_argv_global = argv; if (argc > 0 && argv[0]) snprintf(lg_ejecutable_ruta, sizeof(lg_ejecutable_ruta), "%s", argv[0]); signal(SIGPIPE, SIG_IGN); srand(time(NULL)); curl_global_init(CURL_GLOBAL_DEFAULT); g_L_cap = 64; g_L = calloc(g_L_cap, sizeof(char *)); g_es_modulo_cap = 64; g_es_modulo = calloc(g_es_modulo_cap, 1); scopes_da = lg_da_crear(sizeof(Scope), 64); g_clases_cap = 16; g_clases = calloc(g_clases_cap, sizeof(Clase)); g_archivos_cap = 16; g_archivos = calloc(g_archivos_cap, sizeof(FILE *)); g_dbs_cap = 16; g_dbs = calloc(g_dbs_cap, sizeof(sqlite3 *)); g_servidores_cap = 16; g_servidores = calloc(g_servidores_cap, sizeof(int)); g_clientes_cap = 16; g_clientes = calloc(g_clientes_cap, sizeof(int)); { Scope z = {0}; z.vars = lg_ht_crear(64); lg_da_agregar(scopes_da, &z); } funcs_da = lg_da_crear(sizeof(Funcion), 16); lg_gc_marcar_roots = lg_gc_marcar_roots_impl; if(argc<2){puts("uso: pj archivo.pj [args] | pj --vm-demo | pj --vm archivo.pj | pj --bc archivo.pj | pj --dbg archivo.pj | pj --debug archivo.pj | pj --terminal | pj --lsp | pj --version"); curl_global_cleanup(); return 1;} if(!strcmp(argv[1],"--version")){puts("PJScript 10.0"); curl_global_cleanup(); return 0;} if(getenv("LG_TRAZA")) lg_traza_activa = 1; lg_archivo_actual = argv[1]; if(!strcmp(argv[1],"--terminal")){pj_terminal_bucle(pj_eval_linea_es); curl_global_cleanup(); return 0;} if(!strcmp(argv[1],"--vm-demo")){int ok=pj_vm_demo(); curl_global_cleanup(); return ok?0:1;} if(!strcmp(argv[1],"--vm")||!strcmp(argv[1],"--bc")||!strcmp(argv[1],"--dbg")){if(argc<3){fprintf(stderr,"falta el archivo .pj\n"); curl_global_cleanup(); return 1;} if(!strcmp(argv[1],"--dbg")) { lg8_dbg_activo = 1; lg8_dbg_step = 1; } int ok8=lg8_cli(argv[2], !strcmp(argv[1],"--bc")); curl_global_cleanup(); return ok8;} if(!strcmp(argv[1],"--lsp")){lsp_run(); curl_global_cleanup(); return 0;} if(!strcmp(argv[1],"--ast")){ if(argc<3){fprintf(stderr,"falta archivo .pj\n"); curl_global_cleanup(); return 1;} FILE *fa=fopen(argv[2],"r"); if(!fa){perror(argv[2]); curl_global_cleanup(); return 1;} char *buf=malloc(1<<20); size_t bn=0,cap=1<<20; char line[16384]; while(fgets(line,sizeof(line),fa)){ size_t ln=strlen(line); if(bn+ln+1>=cap){cap*=2; buf=realloc(buf,cap);} memcpy(buf+bn,line,ln); bn+=ln; } buf[bn]=0; fclose(fa); Nodo *prog=lg_ast_parse(buf); lg_ast_exec(prog); lg_ast_liberar_nodo(prog); free(buf); curl_global_cleanup(); return 0; }
if (!strcmp(argv[1],"--debug")) { if (argc<3){fprintf(stderr,"falta el archivo .pj\n"); curl_global_cleanup(); return 1;} lg_debug_activo=1; lg_debug_step=1; argv[1]=argv[2]; } FILE *f=fopen(argv[1],"r"); if(!f){perror(argv[1]); curl_global_cleanup(); return 1;} char b[16384]; while(fgets(b,16384,f)){char *s=b; while(*s==' '||*s=='\t') s++; s[strcspn(s,"\r\n")]=0; if(!*s||*s=='#') continue; if (n + 1 > g_L_cap) { int _nc = g_L_cap?g_L_cap:8; while (_nc < n+1) _nc*=2; g_L = realloc(g_L, _nc*sizeof(char*)); memset(g_L+g_L_cap,0,(_nc-g_L_cap)*sizeof(char*)); g_L_cap=_nc; } if (n + 1 > g_es_modulo_cap) { int _nc = g_es_modulo_cap?g_es_modulo_cap:8; while (_nc < n+1) _nc*=2; g_es_modulo = realloc(g_es_modulo, _nc); memset(g_es_modulo+g_es_modulo_cap,0,_nc-g_es_modulo_cap); g_es_modulo_cap=_nc; } g_L[n]=strdup(s); g_es_modulo[n]=0; n++;} fclose(f); run(); lg_perf_report(); for(int i=0;i<ndbs;i++) sqlite3_close(g_dbs[i]); for(int i=0;i<nserv;i++) close(g_servidores[i]); if (http_buf) free(http_buf); curl_global_cleanup(); return 0; }
