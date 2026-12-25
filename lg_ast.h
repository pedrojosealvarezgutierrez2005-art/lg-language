#define LG_COPY_STR(dst,src) do { size_t _lgcl=strlen(src); if (_lgcl >= sizeof(dst)) _lgcl = sizeof(dst)-1; memcpy(dst, src, _lgcl); (dst)[_lgcl]=0; } while(0)
#ifndef LG_AST_H
#define LG_AST_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

/* ============================================================
 * TOKENS
 * ============================================================ */
typedef enum {
    TOK_EOF, TOK_NL, TOK_NUM, TOK_STR, TOK_IDENT,
    TOK_SI, TOK_SINO, TOK_FIN, TOK_MIENTRAS, TOK_PARA, TOK_EN,
    TOK_FUNCION, TOK_RETORNAR, TOK_IMPRIMIR, TOK_ASINCRONA, TOK_ESPERAR,
    TOK_LPAREN, TOK_RPAREN, TOK_LBRACKET, TOK_RBRACKET,
    TOK_LBRACE, TOK_RBRACE, TOK_COMMA, TOK_COLON, TOK_ASSIGN,
    TOK_OP
} TokTipo;

typedef struct { TokTipo tipo; char texto[256]; double num; int linea; int columna; } Token;

/* ============================================================
 * AST
 * ============================================================ */
typedef enum {
    N_PROGRAMA, N_BLOQUE, N_ASIGN, N_IMPRIMIR, N_SI, N_MIENTRAS,
    N_PARA, N_RETORNAR, N_EXPR, N_FUNCION, N_EXPRSTMT
} NodoTipo;

typedef enum { E_NUM, E_STR, E_VAR, E_BIN, E_LLAMADA, E_LISTA, E_DICT, E_ESPERAR } ExprTipo;

typedef struct Expr {
    ExprTipo tipo;
    double num;
    char str[256];
    char var[64];
    char op[4];
    struct Expr *izq, *der;
    char fn[64];
    struct Expr **args;
    int nargs;
    struct Expr **elems;
    int nelems;
} Expr;

typedef struct Nodo {
    NodoTipo tipo;
    int linea;
    char nombre[64];
    Expr *expr;
    struct Nodo **stmts;
    int nstmts, capstmts;
    struct Nodo *cond, *entonces, *sino;
    struct Nodo *cuerpo;
    char var[64];
    Expr *iter;
    int es_async;
    Expr **params;
    Expr **pargs;
    int npargs;
    int nparams;
} Nodo;

/* ============================================================
 * LEXER
 * ============================================================ */
static Token *lg_tokens = NULL;
static __attribute__((unused)) int lg_ntok = 0, lg_tokpos = 0;

static __attribute__((unused)) int lg_es_palabra_clave(const char *s) {
    const char *kws[] = {"si","sino","fin","mientras","para","en","funcion","retornar","imprimir","asincrona","esperar",NULL};
    for (int i=0;kws[i];i++) if(!strcmp(s,kws[i])) return 1;
    return 0;
}

static TokTipo lg_kw_tipo(const char *s) {
    if(!strcmp(s,"si")) return TOK_SI;
    if(!strcmp(s,"sino")) return TOK_SINO;
    if(!strcmp(s,"fin")) return TOK_FIN;
    if(!strcmp(s,"mientras")) return TOK_MIENTRAS;
    if(!strcmp(s,"para")) return TOK_PARA;
    if(!strcmp(s,"en")) return TOK_EN;
    if(!strcmp(s,"funcion")) return TOK_FUNCION;
    if(!strcmp(s,"retornar")) return TOK_RETORNAR;
    if(!strcmp(s,"imprimir")) return TOK_IMPRIMIR;
    if(!strcmp(s,"asincrona")) return TOK_ASINCRONA;
    if(!strcmp(s,"esperar")) return TOK_ESPERAR;
    return TOK_IDENT;
}

static __attribute__((unused)) void lg_lex(const char *src) {
    /* contar tokens aproximado */
    int cap = 1 << 16;
    lg_tokens = calloc(cap, sizeof(Token));
    lg_ntok = 0;
    int i = 0, linea = 1, line_start = 0;
    while (src[i]) {
        if (src[i]=='\n') { if (lg_ntok>0 && lg_tokens[lg_ntok-1].tipo!=TOK_NL) { lg_tokens[lg_ntok].tipo=TOK_NL; lg_tokens[lg_ntok].linea=linea; lg_tokens[lg_ntok].columna=i-line_start+1; lg_ntok++; } line_start = i + 1; linea++; i++; continue; }
        if (src[i]==' '||src[i]=='\t'||src[i]=='\r') { i++; continue; }
        if (src[i]=='#') { while(src[i] && src[i]!='\n') i++; continue; }
        if (isdigit((unsigned char)src[i]) || (src[i]=='.' && isdigit((unsigned char)src[i+1]))) {
            char buf[64]; int j=0;
            while (isdigit((unsigned char)src[i])||src[i]=='.') { if(j<63) buf[j++]=src[i]; i++; }
            buf[j]=0;
            lg_tokens[lg_ntok].tipo=TOK_NUM; strcpy(lg_tokens[lg_ntok].texto,buf); lg_tokens[lg_ntok].num=strtod(buf,NULL); lg_tokens[lg_ntok].linea=linea; lg_tokens[lg_ntok].columna=i-line_start+1; lg_ntok++;
            continue;
        }
        if (src[i]=='"'||src[i]=='\'') {
            char q=src[i++];
            char buf[256]; int j=0;
            while (src[i] && src[i]!=q) {
                if (src[i]=='\\' && src[i+1]) {
                    i++;
                    switch(src[i]) {
                        case 'n': if(j<255) buf[j++]='\n'; break;
                        case 't': if(j<255) buf[j++]='\t'; break;
                        case 'r': if(j<255) buf[j++]='\r'; break;
                        case '\\': if(j<255) buf[j++]='\\'; break;
                        case '"': if(j<255) buf[j++]='"'; break;
                        case '\'': if(j<255) buf[j++]='\''; break;
                        default: if(j<255) buf[j++]='\\'; if(j<255) buf[j++]=src[i]; break;
                    }
                    i++;
                } else {
                    if(j<255){ buf[j++]=src[i]; } i++;
                }
            }
            if(src[i]==q) i++;
            buf[j]=0;
            lg_tokens[lg_ntok].tipo=TOK_STR; strcpy(lg_tokens[lg_ntok].texto,buf); lg_tokens[lg_ntok].linea=linea; lg_tokens[lg_ntok].columna=i-line_start+1; lg_ntok++;
            continue;
        }
        if (isalpha((unsigned char)src[i])||src[i]=='_') {
            char buf[64]; int j=0;
            while (isalnum((unsigned char)src[i])||src[i]=='_') { if(j<63) buf[j++]=src[i]; i++; }
            buf[j]=0;
            lg_tokens[lg_ntok].tipo = lg_es_palabra_clave(buf) ? lg_kw_tipo(buf) : TOK_IDENT;
            strcpy(lg_tokens[lg_ntok].texto,buf); lg_tokens[lg_ntok].linea=linea; lg_tokens[lg_ntok].columna=i-line_start+1; lg_ntok++;
            continue;
        }
        /* operadores de 2 chars */
        char two[3]={src[i],src[i+1],0};
        if (!strcmp(two,">=")||!strcmp(two,"<=")||!strcmp(two,"==")||!strcmp(two,"!=")||!strcmp(two,"->")||!strcmp(two,"&&")||!strcmp(two,"||")) {
            lg_tokens[lg_ntok].tipo=TOK_OP; strcpy(lg_tokens[lg_ntok].texto,two); lg_tokens[lg_ntok].linea=linea; lg_tokens[lg_ntok].columna=i-line_start+1; lg_ntok++; i+=2; continue;
        }
        if (src[i]=='+'||src[i]=='-'||src[i]=='*'||src[i]=='/'||src[i]=='%'||src[i]=='>'||src[i]=='<'||src[i]=='=') {
            if (src[i]=='=') lg_tokens[lg_ntok].tipo=TOK_ASSIGN;
            else lg_tokens[lg_ntok].tipo=TOK_OP;
            char buf[4]={src[i],0,0,0}; strcpy(lg_tokens[lg_ntok].texto,buf); lg_tokens[lg_ntok].linea=linea; lg_tokens[lg_ntok].columna=i-line_start+1; lg_ntok++; i++; continue;
        }
        if (src[i]=='(') { lg_tokens[lg_ntok].tipo=TOK_LPAREN; lg_tokens[lg_ntok].texto[0]='('; lg_tokens[lg_ntok].texto[1]=0; lg_tokens[lg_ntok].linea=linea; lg_tokens[lg_ntok].columna=i-line_start+1; lg_ntok++; i++; continue; }
        if (src[i]==')') { lg_tokens[lg_ntok].tipo=TOK_RPAREN; lg_tokens[lg_ntok].texto[0]=')'; lg_tokens[lg_ntok].texto[1]=0; lg_tokens[lg_ntok].linea=linea; lg_tokens[lg_ntok].columna=i-line_start+1; lg_ntok++; i++; continue; }
        if (src[i]=='[') { lg_tokens[lg_ntok].tipo=TOK_LBRACKET; lg_tokens[lg_ntok].texto[0]='['; lg_tokens[lg_ntok].texto[1]=0; lg_tokens[lg_ntok].linea=linea; lg_tokens[lg_ntok].columna=i-line_start+1; lg_ntok++; i++; continue; }
        if (src[i]==']') { lg_tokens[lg_ntok].tipo=TOK_RBRACKET; lg_tokens[lg_ntok].texto[0]=']'; lg_tokens[lg_ntok].texto[1]=0; lg_tokens[lg_ntok].linea=linea; lg_tokens[lg_ntok].columna=i-line_start+1; lg_ntok++; i++; continue; }
        if (src[i]=='{') { lg_tokens[lg_ntok].tipo=TOK_LBRACE; lg_tokens[lg_ntok].texto[0]='{'; lg_tokens[lg_ntok].texto[1]=0; lg_tokens[lg_ntok].linea=linea; lg_tokens[lg_ntok].columna=i-line_start+1; lg_ntok++; i++; continue; }
        if (src[i]=='}') { lg_tokens[lg_ntok].tipo=TOK_RBRACE; lg_tokens[lg_ntok].texto[0]='}'; lg_tokens[lg_ntok].texto[1]=0; lg_tokens[lg_ntok].linea=linea; lg_tokens[lg_ntok].columna=i-line_start+1; lg_ntok++; i++; continue; }
        if (src[i]==',') { lg_tokens[lg_ntok].tipo=TOK_COMMA; lg_tokens[lg_ntok].texto[0]=','; lg_tokens[lg_ntok].texto[1]=0; lg_tokens[lg_ntok].linea=linea; lg_tokens[lg_ntok].columna=i-line_start+1; lg_ntok++; i++; continue; }
        if (src[i]==':') { lg_tokens[lg_ntok].tipo=TOK_COLON; lg_tokens[lg_ntok].texto[0]=':'; lg_tokens[lg_ntok].texto[1]=0; lg_tokens[lg_ntok].linea=linea; lg_tokens[lg_ntok].columna=i-line_start+1; lg_ntok++; i++; continue; }
        fprintf(stderr, "error lexer (linea %d, columna %d): caracter no valido '%c'\n", linea, i - line_start + 1, src[i]); i++; /* skip unknown */
    }
    lg_tokens[lg_ntok].tipo=TOK_EOF; lg_tokens[lg_ntok].linea=linea; lg_tokens[lg_ntok].columna=i-line_start+1; lg_ntok++;
}

void *lg_pilares_programar_async(const char *fn, void *args, int nargs);
int lg_pilares_es_pilar(const char *fn);
Valor lg_pilares_esperar_promesa(void *pr);
int lg_pilares_imprimir_si_tensor(Valor v);
static Token lg_peek(void) { if (lg_tokpos < lg_ntok) return lg_tokens[lg_tokpos]; Token t; t.tipo=TOK_EOF; t.texto[0]=0; t.num=0; t.linea=0; t.columna=0; return t; }
static Token lg_next(void) { Token t = lg_peek();
if (lg_tokpos < lg_ntok) { lg_tokpos++; } return t; }
static __attribute__((unused)) int lg_match(TokTipo t) { (void)t;
if (lg_peek().tipo==t) { lg_next(); return 1; } return 0; }

/* ============================================================
 * AST FUNCTIONS REGISTRY
 * ============================================================ */
typedef struct { char nombre[64]; char params[10][64]; int nparams; struct Nodo *cuerpo; int es_async; } LgAstFunc;
static LgAstFunc *lg_ast_funcs = NULL;
static __attribute__((unused)) int lg_ast_nfuncs = 0;
static int lg_ast_funcs_cap = 0;

static LgAstFunc *lg_ast_buscar_func(const char *nombre) {
    for (int i = 0; i < lg_ast_nfuncs; i++) if (!strcmp(lg_ast_funcs[i].nombre, nombre)) return &lg_ast_funcs[i];
    return NULL;
}

/* ============================================================
 * PARSER (recursive descent) -> AST
 * ============================================================ */
static __attribute__((unused)) Nodo *lg_parse_expr(void);
static __attribute__((unused)) Nodo *lg_parse_stmt(void);
static Token lg_peek2(void);

static __attribute__((unused)) Nodo *lg_nodo_nuevo(NodoTipo t, int linea) {
    Nodo *n = calloc(1,sizeof(Nodo));
    n->tipo=t; n->linea=linea;
    return n;
}

static Expr *lg_expr_num(double v) { Expr *e=calloc(1,sizeof(Expr)); e->tipo=E_NUM; e->num=v; return e; }
static Expr *lg_expr_str(const char *s) { Expr *e=calloc(1,sizeof(Expr)); e->tipo=E_STR; LG_COPY_STR(e->str, s); return e; }
static Expr *lg_expr_var(const char *s) { Expr *e=calloc(1,sizeof(Expr)); e->tipo=E_VAR; LG_COPY_STR(e->var, s); return e; }

static __attribute__((unused)) Nodo *lg_parse_primary(void) {
    if (lg_peek().tipo == TOK_ESPERAR) {
        Token t = lg_next();
        Nodo *n = lg_nodo_nuevo(N_EXPR, t.linea);
        Expr *e = calloc(1,sizeof(Expr)); e->tipo = E_ESPERAR;
        Nodo *inner = lg_parse_expr();
        e->izq = inner ? inner->expr : NULL;
        if (inner) { inner->expr = NULL; free(inner); }
        n->expr = e;
        return n;
    }
    Token t = lg_peek();
    if (t.tipo==TOK_NUM) { lg_next(); Nodo *n=lg_nodo_nuevo(N_EXPR,t.linea); n->expr=lg_expr_num(t.num); return n; }
    if (t.tipo==TOK_STR) { lg_next(); Nodo *n=lg_nodo_nuevo(N_EXPR,t.linea); n->expr=lg_expr_str(t.texto); return n; }
    if (t.tipo==TOK_IDENT) { lg_next(); /* llamada? */ if (lg_peek().tipo==TOK_LPAREN) {
            lg_next();
            Expr *e=calloc(1,sizeof(Expr)); e->tipo=E_LLAMADA; LG_COPY_STR(e->fn, t.texto);
            int cap=0;
            while (lg_peek().tipo!=TOK_RPAREN && lg_peek().tipo!=TOK_EOF) {
                if (e->nargs>=cap) { cap=cap?cap*2:4; e->args=realloc(e->args,cap*sizeof(Expr*)); }
                Nodo *arg=lg_parse_expr(); e->args[e->nargs++]=arg?arg->expr:NULL;
if (arg) { arg->expr=NULL; free(arg); } if (lg_peek().tipo==TOK_COMMA) lg_next();
            }
            lg_match(TOK_RPAREN);
            Nodo *n=lg_nodo_nuevo(N_EXPR,t.linea); n->expr=e; return n;
        }
        Nodo *n=lg_nodo_nuevo(N_EXPR,t.linea); n->expr=lg_expr_var(t.texto); return n;
    }
    if (t.tipo==TOK_LPAREN) { lg_next(); Nodo *n=lg_parse_expr(); lg_match(TOK_RPAREN); return n; }
    if (t.tipo==TOK_LBRACKET) {
        lg_next();
        Expr *e=calloc(1,sizeof(Expr)); e->tipo=E_LISTA;
        while (lg_peek().tipo!=TOK_RBRACKET && lg_peek().tipo!=TOK_EOF) {
            if (e->nelems>= (e->nelems?0:0)+1) { /* grow */ }
            /* simple grow */
            e->elems=realloc(e->elems, (e->nelems+1)*sizeof(Expr*));
            Nodo *el=lg_parse_expr(); e->elems[e->nelems++]=el?el->expr:NULL;
if (el) { el->expr=NULL; free(el); }
            if (lg_peek().tipo==TOK_COMMA) lg_next();
        }
        lg_match(TOK_RBRACKET);
        Nodo *n=lg_nodo_nuevo(N_EXPR,t.linea); n->expr=e; return n;
    }
    return NULL;
}

static __attribute__((unused)) Nodo *lg_parse_mul(void) {
    Nodo *n=lg_parse_primary();
    while (lg_peek().tipo==TOK_OP && (!strcmp(lg_peek().texto,"*")||!strcmp(lg_peek().texto,"/")||!strcmp(lg_peek().texto,"%"))) {
        Token t=lg_next();
        Nodo *r=lg_parse_primary();
        Expr *e=calloc(1,sizeof(Expr)); e->tipo=E_BIN; strcpy(e->op,t.texto);
        e->izq=n?n->expr:NULL; e->der=r?r->expr:NULL;
        if (r) { r->expr=NULL; free(r); }
        if (n) { n->expr=NULL; /* ownership moved to e->izq */ }
        Nodo *nn=lg_nodo_nuevo(N_EXPR,t.linea); nn->expr=e;
        if (n) free(n);
        n=nn;
    }
    return n;
}

static __attribute__((unused)) Nodo *lg_parse_add(void) {
    Nodo *n=lg_parse_mul();
    while (lg_peek().tipo==TOK_OP && (!strcmp(lg_peek().texto,"+")||!strcmp(lg_peek().texto,"-"))) {
        Token t=lg_next();
        Nodo *r=lg_parse_mul();
        Expr *e=calloc(1,sizeof(Expr)); e->tipo=E_BIN; strcpy(e->op,t.texto);
        e->izq=n?n->expr:NULL; e->der=r?r->expr:NULL;
        if (r) { r->expr=NULL; free(r); }
        if (n) { n->expr=NULL; /* ownership moved to e->izq */ }
        Nodo *nn=lg_nodo_nuevo(N_EXPR,t.linea); nn->expr=e;
        if (n) free(n);
        n=nn;
    }
    return n;
}

static __attribute__((unused)) Nodo *lg_parse_cmp(void) {
    Nodo *n=lg_parse_add();
    while (lg_peek().tipo==TOK_OP && (!strcmp(lg_peek().texto,">")||!strcmp(lg_peek().texto,"<")||!strcmp(lg_peek().texto,">=")||!strcmp(lg_peek().texto,"<=")||!strcmp(lg_peek().texto,"==")||!strcmp(lg_peek().texto,"!="))) {
        Token t=lg_next();
        Nodo *r=lg_parse_add();
        Expr *e=calloc(1,sizeof(Expr)); e->tipo=E_BIN; strcpy(e->op,t.texto);
        e->izq=n?n->expr:NULL; e->der=r?r->expr:NULL;
        if (r) { r->expr=NULL; free(r); }
        if (n) { n->expr=NULL; /* ownership moved to e->izq */ }
        Nodo *nn=lg_nodo_nuevo(N_EXPR,t.linea); nn->expr=e;
        if (n) free(n);
        n=nn;
    }
    return n;
}

static __attribute__((unused)) Nodo *lg_parse_or(void);
static __attribute__((unused)) Nodo *lg_parse_and(void);
static __attribute__((unused)) Nodo *lg_parse_expr(void) { return lg_parse_or(); }
static __attribute__((unused)) Nodo *lg_parse_or(void) {
    Nodo *n = lg_parse_and();
    while (lg_peek().tipo==TOK_OP && !strcmp(lg_peek().texto,"||")) {
        Token t = lg_next();
        Nodo *r = lg_parse_and();
        Expr *e = calloc(1,sizeof(Expr)); e->tipo=E_BIN; strcpy(e->op,t.texto);
        e->izq = n ? n->expr : NULL; e->der = r ? r->expr : NULL;
        if (r) { r->expr = NULL; free(r); }
        if (n) { n->expr = NULL; }
        Nodo *nn = lg_nodo_nuevo(N_EXPR,t.linea); nn->expr = e;
        if (n) free(n);
        n = nn;
    }
    return n;
}
static __attribute__((unused)) Nodo *lg_parse_and(void) {
    Nodo *n = lg_parse_cmp();
    while (lg_peek().tipo==TOK_OP && !strcmp(lg_peek().texto,"&&")) {
        Token t = lg_next();
        Nodo *r = lg_parse_cmp();
        Expr *e = calloc(1,sizeof(Expr)); e->tipo=E_BIN; strcpy(e->op,t.texto);
        e->izq = n ? n->expr : NULL; e->der = r ? r->expr : NULL;
        if (r) { r->expr = NULL; free(r); }
        if (n) { n->expr = NULL; }
        Nodo *nn = lg_nodo_nuevo(N_EXPR,t.linea); nn->expr = e;
        if (n) free(n);
        n = nn;
    }
    return n;
}

static __attribute__((unused)) void lg_bloque_add(Nodo *bloque, Nodo *stmt) {
    if (bloque->nstmts>=bloque->capstmts) { bloque->capstmts=bloque->capstmts?bloque->capstmts*2:8; bloque->stmts=realloc(bloque->stmts,bloque->capstmts*sizeof(Nodo*)); }
    bloque->stmts[bloque->nstmts++]=stmt;
}

static __attribute__((unused)) Nodo *lg_parse_stmt(void) {
    Token t = lg_peek();
    if (t.tipo==TOK_NL) { lg_next(); return NULL; }
    if (t.tipo==TOK_IMPRIMIR) {
        lg_next();
        Nodo *n=lg_nodo_nuevo(N_IMPRIMIR,t.linea);
        n->expr=lg_parse_expr()? (lg_peek().tipo==TOK_NL?0:0), NULL : NULL;
        /* parse expr properly */
        /* redo: */
        return n;
    }
    /* placeholder handled below */
    return NULL;
}

/* We'll implement a cleaner statement parser instead: */
static __attribute__((unused)) Nodo *lg_parse_statement(void) {
    /* skip newlines */
    while (lg_peek().tipo==TOK_NL) lg_next();
    int es_async_flag = 0;
    if (lg_peek().tipo == TOK_ASINCRONA) { lg_next(); es_async_flag = 1; while (lg_peek().tipo==TOK_NL) lg_next(); }
    Token t = lg_peek();
    if (t.tipo==TOK_EOF) return NULL;
    if (t.tipo==TOK_FUNCION) {
        lg_next();
        Token tn = lg_peek();
        if (tn.tipo != TOK_IDENT) return NULL;
        lg_next();
        Nodo *n = lg_nodo_nuevo(N_FUNCION, t.linea);
        n->es_async = es_async_flag;
        LG_COPY_STR(n->nombre, tn.texto);
        if (lg_peek().tipo == TOK_LPAREN) {
            lg_next();
            while (lg_peek().tipo != TOK_RPAREN && lg_peek().tipo != TOK_EOF) {
                if (lg_peek().tipo == TOK_IDENT) {
                    Token tp = lg_next();
                    if (!n->params) n->params = calloc(4, sizeof(Expr*));
                    n->params = realloc(n->params, (n->nparams+1)*sizeof(Expr*));
                    Expr *e = calloc(1, sizeof(Expr)); e->tipo = E_VAR; LG_COPY_STR(e->var, tp.texto);
                    n->params[n->nparams++] = e;
                }
                if (lg_peek().tipo == TOK_COMMA) lg_next();
            }
            lg_match(TOK_RPAREN);
        }
        while (lg_peek().tipo == TOK_NL) lg_next();
        Nodo *b = lg_nodo_nuevo(N_BLOQUE, t.linea);
        while (lg_peek().tipo != TOK_FIN && lg_peek().tipo != TOK_EOF) {
            Nodo *s = lg_parse_statement();
            if (s) lg_bloque_add(b, s);
            while (lg_peek().tipo == TOK_NL) lg_next();
        }
        if (lg_peek().tipo == TOK_FIN) lg_next();
        n->cuerpo = b;
        return n;
    }
    if (t.tipo==TOK_RETORNAR) {
        lg_next();
        Nodo *n = lg_nodo_nuevo(N_RETORNAR, t.linea);
        Nodo *e = lg_parse_expr();
        n->expr = e ? e->expr : NULL;
        if (e) { e->expr = NULL; free(e); }
        return n;
    }
    if (t.tipo==TOK_IMPRIMIR) {
        lg_next();
        Nodo *n=lg_nodo_nuevo(N_IMPRIMIR,t.linea);
        /* parse one or more comma-separated expressions */
        while (1) {
            Nodo *e = lg_parse_expr();
            if (e && e->expr) {
                n->pargs = realloc(n->pargs, (n->npargs+1)*sizeof(Expr*));
                n->pargs[n->npargs++] = e->expr;
                e->expr = NULL;
            }
            if (e) free(e);
            if (lg_peek().tipo == TOK_COMMA) { lg_next(); continue; }
            break;
        }
        return n;
    }
    if (t.tipo==TOK_SI) {
        lg_next();
        Nodo *n=lg_nodo_nuevo(N_SI,t.linea);
        Nodo *c=lg_parse_expr();
        n->cond = c;
        /* expect newline then body until fin/sino */
        while (lg_peek().tipo==TOK_NL) lg_next();
        Nodo *b=lg_nodo_nuevo(N_BLOQUE,t.linea);
        while (lg_peek().tipo!=TOK_FIN && lg_peek().tipo!=TOK_SINO && lg_peek().tipo!=TOK_EOF) {
            Nodo *s=lg_parse_statement();
            if (s) lg_bloque_add(b,s);
            while (lg_peek().tipo==TOK_NL) lg_next();
        }
        n->entonces=b;
        if (lg_peek().tipo==TOK_SINO) {
            lg_next();
            while (lg_peek().tipo==TOK_NL) lg_next();
            Nodo *bs=lg_nodo_nuevo(N_BLOQUE,t.linea);
            while (lg_peek().tipo!=TOK_FIN && lg_peek().tipo!=TOK_EOF) {
                Nodo *s=lg_parse_statement();
                if (s) lg_bloque_add(bs,s);
                while (lg_peek().tipo==TOK_NL) lg_next();
            }
            n->sino=bs;
        }
        if (lg_peek().tipo==TOK_FIN) lg_next();
        return n;
    }
    if (t.tipo==TOK_MIENTRAS) {
        lg_next();
        Nodo *n=lg_nodo_nuevo(N_MIENTRAS,t.linea);
        Nodo *c=lg_parse_expr();
        n->cond=c;
        while (lg_peek().tipo==TOK_NL) lg_next();
        Nodo *b=lg_nodo_nuevo(N_BLOQUE,t.linea);
        while (lg_peek().tipo!=TOK_FIN && lg_peek().tipo!=TOK_EOF) {
            Nodo *s=lg_parse_statement();
            if (s) lg_bloque_add(b,s);
            while (lg_peek().tipo==TOK_NL) lg_next();
        }
        n->cuerpo=b;
        if (lg_peek().tipo==TOK_FIN) lg_next();
        return n;
    }
    if (t.tipo==TOK_PARA) {
        lg_next();
        Token tv = lg_peek();
        if (tv.tipo != TOK_IDENT) return NULL;
        lg_next();
        if (lg_peek().tipo == TOK_EN) lg_next();
        Nodo *n = lg_nodo_nuevo(N_PARA, t.linea);
        LG_COPY_STR(n->var, tv.texto);
        Nodo *e = lg_parse_expr();
        n->iter = e ? e->expr : NULL;
        if (e) { e->expr = NULL; free(e); }
        while (lg_peek().tipo == TOK_NL) lg_next();
        Nodo *b = lg_nodo_nuevo(N_BLOQUE, t.linea);
        while (lg_peek().tipo != TOK_FIN && lg_peek().tipo != TOK_EOF) {
            Nodo *s = lg_parse_statement();
            if (s) lg_bloque_add(b, s);
            while (lg_peek().tipo == TOK_NL) lg_next();
        }
        if (lg_peek().tipo == TOK_FIN) lg_next();
        n->cuerpo = b;
        return n;
    }
    if (t.tipo == TOK_IDENT && !strcmp(t.texto, "importar")) {
        /* skip rest of line */
        while (lg_peek().tipo != TOK_NL && lg_peek().tipo != TOK_EOF) lg_next();
        return NULL;
    }
    if (t.tipo == TOK_IDENT && !strcmp(t.texto, "clase")) {
        /* skip until matching fin */
        int d = 0;
        while (lg_peek().tipo != TOK_EOF) {
            if (lg_peek().tipo == TOK_FIN) { lg_next();
if (d == 0) { break; } d--; }
            else { if (lg_peek().tipo == TOK_SI || lg_peek().tipo == TOK_MIENTRAS || lg_peek().tipo == TOK_PARA || lg_peek().tipo == TOK_FUNCION) d++; lg_next(); }
        }
        return NULL;
    }
    if (t.tipo==TOK_IDENT && lg_peek2().tipo==TOK_ASSIGN) {
        /* need peek2 */
    }
    /* expression statement: func(...) */
    if (t.tipo==TOK_IDENT) {
        Token t2 = lg_tokens[lg_tokpos+1 < lg_ntok ? lg_tokpos+1 : lg_tokpos];
        if (t2.tipo==TOK_LPAREN) {
            Nodo *n = lg_nodo_nuevo(N_EXPRSTMT, t.linea);
            Nodo *e = lg_parse_expr();
            n->expr = e ? e->expr : NULL;
            if (e) { e->expr = NULL; free(e); }
            return n;
        }
    }
    /* assignment: ident = expr */
    if (t.tipo==TOK_IDENT) {
        Token t2 = lg_tokens[lg_tokpos+1 < lg_ntok ? lg_tokpos+1 : lg_tokpos];
        if (t2.tipo==TOK_ASSIGN) {
            lg_next(); /* ident */
            lg_next(); /* = */
            Nodo *n=lg_nodo_nuevo(N_ASIGN,t.linea);
            LG_COPY_STR(n->nombre, t.texto);
            Nodo *e=lg_parse_expr();
            n->expr = e ? e->expr : NULL;
            if (e) { e->expr=NULL; free(e); }
            return n;
        }
    }
    /* skip unknown token */
    lg_next();
    return NULL;
}

/* helper peek2 */
static Token lg_peek2(void) { if (lg_tokpos+1 < lg_ntok) return lg_tokens[lg_tokpos+1]; Token t; t.tipo=TOK_EOF; t.texto[0]=0; t.num=0; t.linea=0; t.columna=0; return t; }

static __attribute__((unused)) Nodo *lg_parse_programa(void) {
    Nodo *p=lg_nodo_nuevo(N_PROGRAMA,1);
    while (lg_peek().tipo!=TOK_EOF) {
        while (lg_peek().tipo==TOK_NL) lg_next();
        if (lg_peek().tipo==TOK_EOF) break;
        Nodo *s=lg_parse_statement();
        if (s) lg_bloque_add(p,s);
    }
    return p;
}

/* ============================================================
 * EVALUATOR (tree-walking on AST)
 * ============================================================ */
/* Reuse PJScript globals: scopes, buscar_var, set_var, val_* */
/* Forward decls provided by lg.c */
Valor val_num(double n);
Valor val_str(const char *s);
Valor val_copy(Valor orig);
int es_cierto(Valor v);
void val_free(Valor v);
Variable *buscar_var(const char *nombre);
void set_var(const char *nombre, Valor val);
void push_scope(void);
void pop_scope(void);
extern char *p;
extern int linea_actual;
extern int retornando;
extern Valor valor_retorno;
double expr_eval_placeholder(void);

/* We need expr evaluation. We'll implement a mini evaluator using existing val_* and buscar_var/set_var. */

static __attribute__((unused)) Valor lg_ast_eval_expr(Expr *e);
static __attribute__((unused)) void lg_ast_exec(Nodo *n);

static __attribute__((unused)) void lg_ast_val_src(Valor v, char *buf, size_t max) {
    size_t len = strlen(buf);
    if (v.tipo == T_NUM) {
        snprintf(buf + len, max - len, "%.15g", v.num);
    } else if (v.tipo == T_STR || v.tipo == T_ADN) {
        buf[len++] = '"';
        buf[len] = 0;
        for (const char *q = v.str ? v.str : ""; *q && len < max - 2; q++) {
            if (*q == '"' || *q == '\\') { buf[len++] = '\\'; buf[len++] = *q; }
            else if (*q == '\n') { buf[len++] = '\\'; buf[len++] = 'n'; }
            else if (*q == '\t') { buf[len++] = '\\'; buf[len++] = 't'; }
            else if (*q == '\r') { buf[len++] = '\\'; buf[len++] = 'r'; }
            else buf[len++] = *q;
        }
        buf[len++] = '"';
        buf[len] = 0;
    } else if (v.tipo == T_LISTA) {
        buf[len++] = '[';
        buf[len] = 0;
        for (int i = 0; i < v.tam_lista; i++) {
            if (i) strcat(buf, ", ");
            lg_ast_val_src(v.lista[i], buf, max);
        }
        len = strlen(buf);
        if (len < max - 1) { buf[len++] = ']'; buf[len] = 0; }
    } else if (v.tipo == T_DICT || v.tipo == T_OBJ) {
        buf[len++] = '{';
        buf[len] = 0;
        for (int i = 0; i < v.tam_dict; i++) {
            if (i) strcat(buf, ", ");
            char kb[256]; snprintf(kb, sizeof(kb), "\"%s\"", v.dict_claves[i] ? v.dict_claves[i] : "");
            strcat(buf, kb);
            strcat(buf, ": ");
            lg_ast_val_src(v.dict_vals[i], buf, max);
        }
        len = strlen(buf);
        if (len < max - 1) { buf[len++] = '}'; buf[len] = 0; }
    } else {
        strcat(buf, "0");
    }
}

static __attribute__((unused)) Valor lg_ast_llamar(const char *fn, Expr **args, int nargs) {
    LgAstFunc *f = lg_ast_buscar_func(fn);
    if (f && f->es_async) {
        /* programar corrutina y devolver promesa */
        Valor *avs = nargs>0 ? malloc(nargs*sizeof(Valor)) : NULL;
        for (int i=0;i<nargs;i++) avs[i] = lg_ast_eval_expr(args[i]);
        void *pr = lg_pilares_programar_async(fn, avs, nargs);
        free(avs);
        Valor v = val_num(0); v.tipo = T_PROMESA; v.promesa = pr; return v;
    }
    if (f) {
        if (lg_pila_n < LG_MAX_PILA) { lg_pila_fn[lg_pila_n] = f->nombre; lg_pila_linea[lg_pila_n] = 0; lg_pila_n++; }
        push_scope();
        for (int i = 0; i < f->nparams && i < nargs; i++) {
            Valor av = lg_ast_eval_expr(args[i]);
            Variable *v = crear_var(f->params[i]);
            if (v) v->val = av;
        }
        int ret_antes = retornando;
        Valor val_ret_antes = val_copy(valor_retorno);
        retornando = 0;
        valor_retorno = val_num(0);
        lg_ast_exec(f->cuerpo);
        Valor res = val_copy(valor_retorno);
        retornando = ret_antes;
        val_free(valor_retorno);
        valor_retorno = val_ret_antes;
        if (lg_pila_n > 0) lg_pila_n--;
        pop_scope();
        return res;
    }
    /* delegar a runtime nativo */
    char *buf = malloc(1 << 16);
    buf[0] = 0;
    strcat(buf, "(");
    if (lg_pilares_es_pilar(fn)) {
        for (int i = 0; i < nargs; i++) {
            if (i) strcat(buf, ", ");
            char vname[64]; snprintf(vname, sizeof(vname), "__pilar_arg_%d", i);
            Valor av = lg_ast_eval_expr(args[i]);
            /* store in global var */
            set_var(vname, av);
            strcat(buf, vname);
        }
    } else {
        for (int i = 0; i < nargs; i++) {
            if (i) strcat(buf, ", ");
            Valor v = lg_ast_eval_expr(args[i]);
            lg_ast_val_src(v, buf, 1 << 16);
            val_free(v);
        }
    }
    strcat(buf, ")");
    char *old_p = p;
    int old_linea = linea_actual;
    p = buf;
    linea_actual = 0;

    Valor r = llamar_funcion((char *)fn, 0);
    p = old_p;
    linea_actual = old_linea;
    free(buf);
    return r;
}

static __attribute__((unused)) Valor lg_ast_eval_expr(Expr *e) {
    if (!e) return val_num(0);
    switch (e->tipo) {
        case E_NUM: return val_num(e->num);
        case E_STR: return val_str(e->str);
        case E_VAR: {
            Variable *v = buscar_var(e->var);
            if (v) return val_copy(v->val);
            return val_num(0);
        }
        case E_BIN: {
            Valor l = lg_ast_eval_expr(e->izq);
            Valor r = lg_ast_eval_expr(e->der);
            if (!strcmp(e->op,"+")) {
                if (l.tipo==T_STR || r.tipo==T_STR) {
                    /* concat */
                    char buf[4096]; buf[0]=0;
                    if (l.tipo==T_STR) strcat(buf,l.str); else { char t[64]; snprintf(t,64,"%g",l.num); strcat(buf,t); }
                    if (r.tipo==T_STR) strcat(buf,r.str); else { char t[64]; snprintf(t,64,"%g",r.num); strcat(buf,t); }
                    val_free(l); val_free(r); return val_str(buf);
                }
                double res=l.num+r.num; val_free(l); val_free(r); return val_num(res);
            }
            if (!strcmp(e->op,"-")) { double res=l.num-r.num; val_free(l); val_free(r); return val_num(res); }
            if (!strcmp(e->op,"*")) { double res=l.num*r.num; val_free(l); val_free(r); return val_num(res); }
            if (!strcmp(e->op,"/")) { double res = r.num!=0 ? l.num/r.num : 0; val_free(l); val_free(r); return val_num(res); }
            if (!strcmp(e->op,"%")) { double res = r.num!=0 ? (int)l.num % (int)r.num : 0; val_free(l); val_free(r); return val_num(res); }
            if (!strcmp(e->op,">")) { int res=l.num>r.num; val_free(l); val_free(r); return val_num(res); }
            if (!strcmp(e->op,"<")) { int res=l.num<r.num; val_free(l); val_free(r); return val_num(res); }
            if (!strcmp(e->op,">=")) { int res=l.num>=r.num; val_free(l); val_free(r); return val_num(res); }
            if (!strcmp(e->op,"<=")) { int res=l.num<=r.num; val_free(l); val_free(r); return val_num(res); }
            if (!strcmp(e->op,"==")) { int res=(l.tipo==r.tipo && l.num==r.num && (l.tipo!=T_STR || !strcmp(l.str,r.str))); val_free(l); val_free(r); return val_num(res); }
            if (!strcmp(e->op,"!=")) { int res=!(l.tipo==r.tipo && l.num==r.num); val_free(l); val_free(r); return val_num(res); }
            if (!strcmp(e->op,"&&")) { int res=es_cierto(l) && es_cierto(r); val_free(l); val_free(r); return val_num(res); }
            if (!strcmp(e->op,"||")) { int res=es_cierto(l) || es_cierto(r); val_free(l); val_free(r); return val_num(res); }
            val_free(l); val_free(r); return val_num(0);
        }
        case E_LLAMADA: return lg_ast_llamar(e->fn, e->args, e->nargs);
        case E_ESPERAR: {
            Valor v = lg_ast_eval_expr(e->izq);
            if (v.tipo == T_PROMESA) {
                Valor r = lg_pilares_esperar_promesa(v.promesa);
                val_free(v);
                return r;
            }
            return v;
        }
        case E_LISTA: {
            Valor *vs = e->nelems>0 ? malloc(e->nelems*sizeof(Valor)) : NULL;
            for (int i=0;i<e->nelems;i++) vs[i]=lg_ast_eval_expr(e->elems[i]);
            Valor r = val_lista(vs, e->nelems);
            free(vs);
            return r;
        }
        default: return val_num(0);
    }
}

static __attribute__((unused)) void lg_ast_exec(Nodo *n) {
    if (!n) return;
    switch (n->tipo) {
        case N_PROGRAMA:
        case N_BLOQUE:
            for (int i=0;i<n->nstmts && !retornando;i++) lg_ast_exec(n->stmts[i]);
            break;
        case N_ASIGN: {
            Valor v = lg_ast_eval_expr(n->expr);
            set_var(n->nombre, v);
            break;
        }
        case N_IMPRIMIR: {
            int first = 1;
            if (n->npargs > 0) {
                for (int i = 0; i < n->npargs; i++) {
                    Valor v = lg_ast_eval_expr(n->pargs[i]);
                    if (!first) printf(" ");
                    first = 0;
                    if (v.tipo==T_TENSOR && v.tens) { printf("Tensor(%d dims, %d elems): [", v.tens->num_dims, v.tens->total_elementos); for(int k=0;k<v.tens->num_dims;k++){ if(k) printf(","); printf("%d",v.tens->dims[k]); } printf("]"); }
                    else if (v.tipo==T_STR) printf("%s", v.str);
                    else if (v.tipo==T_NUM) printf("%g", v.num);
                    else if (v.tipo==T_LISTA) { printf("["); for(int j=0;j<v.tam_lista;j++){ if(j) printf(", "); if(v.lista[j].tipo==T_NUM) printf("%g",v.lista[j].num); else if(v.lista[j].tipo==T_STR) printf("%s",v.lista[j].str); } printf("]"); }
                    else printf("[valor]");
                    val_free(v);
                }
                printf("\n");
            } else if (n->expr) {
                Valor v = lg_ast_eval_expr(n->expr);
                if (v.tipo==T_TENSOR && v.tens) { printf("Tensor(%d dims, %d elems): [", v.tens->num_dims, v.tens->total_elementos); for(int k=0;k<v.tens->num_dims;k++){ if(k) printf(","); printf("%d",v.tens->dims[k]); } printf("]\n"); }
                else if (v.tipo==T_STR) printf("%s\n", v.str);
                else if (v.tipo==T_NUM) printf("%g\n", v.num);
                else printf("[valor]\n");
                val_free(v);
            }
            break;
        }
        case N_SI: {
            Valor c = lg_ast_eval_expr(n->cond->expr);
            int truthy = (c.tipo==T_NUM && c.num!=0) || (c.tipo==T_STR && c.str && c.str[0]);
            val_free(c);
            if (truthy) lg_ast_exec(n->entonces);
            else if (n->sino) lg_ast_exec(n->sino);
            break;
        }
        case N_RETORNAR: {
            Valor v = lg_ast_eval_expr(n->expr);
            val_free(valor_retorno);
            valor_retorno = v;
            retornando = 1;
            break;
        }
        case N_MIENTRAS: {
            while (1) {
                Valor c = lg_ast_eval_expr(n->cond->expr);
                int truthy = (c.tipo==T_NUM && c.num!=0) || (c.tipo==T_STR && c.str && c.str[0]);
                val_free(c);
                if (!truthy) break;
                lg_ast_exec(n->cuerpo);
            }
            break;
        }
        case N_PARA: {
            Valor col = lg_ast_eval_expr(n->iter);
            if (col.tipo==T_LISTA) {
                for (int i=0;i<col.tam_lista;i++) {
                    set_var(n->var, val_copy(col.lista[i]));
                    lg_ast_exec(n->cuerpo);
                }
            }
            val_free(col);
            break;
        }
        case N_EXPRSTMT: {
            Valor v = lg_ast_eval_expr(n->expr);
            val_free(v);
            break;
        }
        case N_FUNCION: {
            if (lg_ast_nfuncs >= lg_ast_funcs_cap) {
                int nc = lg_ast_funcs_cap ? lg_ast_funcs_cap*2 : 16;
                LgAstFunc *tmp = realloc(lg_ast_funcs, nc*sizeof(LgAstFunc));
                if (!tmp) break;
                memset(tmp + lg_ast_funcs_cap, 0, (nc - lg_ast_funcs_cap)*sizeof(LgAstFunc));
                lg_ast_funcs = tmp;
                lg_ast_funcs_cap = nc;
            }
            {
                LgAstFunc *f = &lg_ast_funcs[lg_ast_nfuncs++];
                LG_COPY_STR(f->nombre, n->nombre);
                f->nparams = n->nparams;
                for (int i = 0; i < n->nparams && i < 10; i++) {
                    if (n->params && n->params[i] && n->params[i]->tipo == E_VAR) LG_COPY_STR(f->params[i], n->params[i]->var);
                }
                f->cuerpo = n->cuerpo;
                f->es_async = n->es_async;
                n->cuerpo = NULL;
            }
            break;
        }
        default: break;
    }
}

static __attribute__((unused)) void lg_ast_liberar_expr(Expr *e) {
    if (!e) return;
    if (e->args) { for (int i=0;i<e->nargs;i++) lg_ast_liberar_expr(e->args[i]); free(e->args); }
    if (e->elems) { for (int i=0;i<e->nelems;i++) lg_ast_liberar_expr(e->elems[i]); free(e->elems); }
    lg_ast_liberar_expr(e->izq);
    lg_ast_liberar_expr(e->der);
    free(e);
}
static __attribute__((unused)) void lg_ast_liberar_nodo(Nodo *n) {
    if (!n) return;
    lg_ast_liberar_expr(n->expr);
    if (n->pargs) free(n->pargs);
    lg_ast_liberar_expr(n->iter);
    for (int i=0;i<n->nparams;i++) lg_ast_liberar_expr(n->params[i]);
    free(n->params);
    lg_ast_liberar_nodo(n->cond);
    lg_ast_liberar_nodo(n->entonces);
    lg_ast_liberar_nodo(n->sino);
    lg_ast_liberar_nodo(n->cuerpo);
    for (int i=0;i<n->nstmts;i++) lg_ast_liberar_nodo(n->stmts[i]);
    free(n->stmts);
    free(n);
}
static __attribute__((unused)) Nodo *lg_ast_parse(const char *src) {
    lg_lex(src);
    lg_tokpos = 0;
    return lg_parse_programa();
}

static __attribute__((unused)) void lg_ast_exec_pub_wrapper(void *n) { (void)n;
if (n) lg_ast_exec((Nodo *)n); }
void lg_ast_ejecutar_nodo_pub(void *n) { lg_ast_exec_pub_wrapper(n); }
void *lg_ast_buscar_func_pub(const char *nombre) { return (void *)lg_ast_buscar_func(nombre); }
int lg_ast_func_es_async(void *f) { if (!f) return 0; return ((LgAstFunc *)f)->es_async; }
void *lg_ast_func_cuerpo(void *f) { if (!f) return NULL; return (void *)((LgAstFunc *)f)->cuerpo; }
int lg_ast_func_nparams(void *f) { if (!f) return 0; return ((LgAstFunc *)f)->nparams; }
const char *lg_ast_func_param(void *f, int i) { if (!f || i < 0 || i >= ((LgAstFunc *)f)->nparams) return NULL; return ((LgAstFunc *)f)->params[i]; }

#endif /* LG_AST_H */
