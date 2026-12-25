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
    TOK_FUNCION, TOK_RETORNAR, TOK_IMPRIMIR,
    TOK_LPAREN, TOK_RPAREN, TOK_LBRACKET, TOK_RBRACKET,
    TOK_LBRACE, TOK_RBRACE, TOK_COMMA, TOK_COLON, TOK_ASSIGN,
    TOK_OP
} TokTipo;

typedef struct { TokTipo tipo; char texto[256]; double num; int linea; } Token;

/* ============================================================
 * AST
 * ============================================================ */
typedef enum {
    N_PROGRAMA, N_BLOQUE, N_ASIGN, N_IMPRIMIR, N_SI, N_MIENTRAS,
    N_PARA, N_RETORNAR, N_EXPR
} NodoTipo;

typedef enum { E_NUM, E_STR, E_VAR, E_BIN, E_LLAMADA, E_LISTA, E_DICT } ExprTipo;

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
    Expr **params;
    int nparams;
} Nodo;

/* ============================================================
 * LEXER
 * ============================================================ */
static Token *lg_tokens = NULL;
static int lg_ntok = 0, lg_tokpos = 0;

static int lg_es_palabra_clave(const char *s) {
    const char *kws[] = {"si","sino","fin","mientras","para","en","funcion","retornar","imprimir",NULL};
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
    return TOK_IDENT;
}

static void lg_lex(const char *src) {
    /* contar tokens aproximado */
    int cap = 1024;
    lg_tokens = calloc(cap, sizeof(Token));
    lg_ntok = 0;
    int i = 0, linea = 1;
    while (src[i]) {
        if (src[i]=='\n') { if (lg_ntok>0 && lg_tokens[lg_ntok-1].tipo!=TOK_NL) { lg_tokens[lg_ntok].tipo=TOK_NL; lg_tokens[lg_ntok].linea=linea; lg_ntok++; } linea++; i++; continue; }
        if (src[i]==' '||src[i]=='\t'||src[i]=='\r') { i++; continue; }
        if (src[i]=='#') { while(src[i] && src[i]!='\n') i++; continue; }
        if (isdigit((unsigned char)src[i]) || (src[i]=='.' && isdigit((unsigned char)src[i+1]))) {
            char buf[64]; int j=0;
            while (isdigit((unsigned char)src[i])||src[i]=='.') { if(j<63) buf[j++]=src[i]; i++; }
            buf[j]=0;
            lg_tokens[lg_ntok].tipo=TOK_NUM; strcpy(lg_tokens[lg_ntok].texto,buf); lg_tokens[lg_ntok].num=strtod(buf,NULL); lg_tokens[lg_ntok].linea=linea; lg_ntok++;
            continue;
        }
        if (src[i]=='"'||src[i]=='\'') {
            char q=src[i++];
            char buf[256]; int j=0;
            while (src[i] && src[i]!=q) { if(j<255) buf[j++]=src[i]; i++; }
            if(src[i]==q) i++;
            buf[j]=0;
            lg_tokens[lg_ntok].tipo=TOK_STR; strcpy(lg_tokens[lg_ntok].texto,buf); lg_tokens[lg_ntok].linea=linea; lg_ntok++;
            continue;
        }
        if (isalpha((unsigned char)src[i])||src[i]=='_') {
            char buf[64]; int j=0;
            while (isalnum((unsigned char)src[i])||src[i]=='_') { if(j<63) buf[j++]=src[i]; i++; }
            buf[j]=0;
            lg_tokens[lg_ntok].tipo = lg_es_palabra_clave(buf) ? lg_kw_tipo(buf) : TOK_IDENT;
            strcpy(lg_tokens[lg_ntok].texto,buf); lg_tokens[lg_ntok].linea=linea; lg_ntok++;
            continue;
        }
        /* operadores de 2 chars */
        char two[3]={src[i],src[i+1],0};
        if (!strcmp(two,">=")||!strcmp(two,"<=")||!strcmp(two,"==")||!strcmp(two,"!=")||!strcmp(two,"->")) {
            lg_tokens[lg_ntok].tipo=TOK_OP; strcpy(lg_tokens[lg_ntok].texto,two); lg_tokens[lg_ntok].linea=linea; lg_ntok++; i+=2; continue;
        }
        if (src[i]=='+'||src[i]=='-'||src[i]=='*'||src[i]=='/'||src[i]=='%'||src[i]=='>'||src[i]=='<'||src[i]=='=') {
            if (src[i]=='=') lg_tokens[lg_ntok].tipo=TOK_ASSIGN;
            else lg_tokens[lg_ntok].tipo=TOK_OP;
            char buf[4]={src[i],0,0,0}; strcpy(lg_tokens[lg_ntok].texto,buf); lg_tokens[lg_ntok].linea=linea; lg_ntok++; i++; continue;
        }
        if (src[i]=='(') { lg_tokens[lg_ntok].tipo=TOK_LPAREN; lg_tokens[lg_ntok].texto[0]='('; lg_tokens[lg_ntok].texto[1]=0; lg_tokens[lg_ntok].linea=linea; lg_ntok++; i++; continue; }
        if (src[i]==')') { lg_tokens[lg_ntok].tipo=TOK_RPAREN; lg_tokens[lg_ntok].texto[0]=')'; lg_tokens[lg_ntok].texto[1]=0; lg_tokens[lg_ntok].linea=linea; lg_ntok++; i++; continue; }
        if (src[i]=='[') { lg_tokens[lg_ntok].tipo=TOK_LBRACKET; lg_tokens[lg_ntok].texto[0]='['; lg_tokens[lg_ntok].texto[1]=0; lg_tokens[lg_ntok].linea=linea; lg_ntok++; i++; continue; }
        if (src[i]==']') { lg_tokens[lg_ntok].tipo=TOK_RBRACKET; lg_tokens[lg_ntok].texto[0]=']'; lg_tokens[lg_ntok].texto[1]=0; lg_tokens[lg_ntok].linea=linea; lg_ntok++; i++; continue; }
        if (src[i]=='{') { lg_tokens[lg_ntok].tipo=TOK_LBRACE; lg_tokens[lg_ntok].texto[0]='{'; lg_tokens[lg_ntok].texto[1]=0; lg_tokens[lg_ntok].linea=linea; lg_ntok++; i++; continue; }
        if (src[i]=='}') { lg_tokens[lg_ntok].tipo=TOK_RBRACE; lg_tokens[lg_ntok].texto[0]='}'; lg_tokens[lg_ntok].texto[1]=0; lg_tokens[lg_ntok].linea=linea; lg_ntok++; i++; continue; }
        if (src[i]==',') { lg_tokens[lg_ntok].tipo=TOK_COMMA; lg_tokens[lg_ntok].texto[0]=','; lg_tokens[lg_ntok].texto[1]=0; lg_tokens[lg_ntok].linea=linea; lg_ntok++; i++; continue; }
        if (src[i]==':') { lg_tokens[lg_ntok].tipo=TOK_COLON; lg_tokens[lg_ntok].texto[0]=':'; lg_tokens[lg_ntok].texto[1]=0; lg_tokens[lg_ntok].linea=linea; lg_ntok++; i++; continue; }
        i++; /* skip unknown */
    }
    lg_tokens[lg_ntok].tipo=TOK_EOF; lg_tokens[lg_ntok].linea=linea; lg_ntok++;
}

static Token lg_peek(void) { if (lg_tokpos < lg_ntok) return lg_tokens[lg_tokpos]; Token t; t.tipo=TOK_EOF; t.texto[0]=0; t.num=0; t.linea=0; return t; }
static Token lg_next(void) { Token t = lg_peek(); if (lg_tokpos < lg_ntok) lg_tokpos++; return t; }
static int lg_match(TokTipo t) { if (lg_peek().tipo==t) { lg_next(); return 1; } return 0; }

/* ============================================================
 * PARSER (recursive descent) -> AST
 * ============================================================ */
static Nodo *lg_parse_expr(void);
static Nodo *lg_parse_stmt(void);
static Token lg_peek2(void);

static Nodo *lg_nodo_nuevo(NodoTipo t, int linea) {
    Nodo *n = calloc(1,sizeof(Nodo));
    n->tipo=t; n->linea=linea;
    return n;
}

static Expr *lg_expr_num(double v) { Expr *e=calloc(1,sizeof(Expr)); e->tipo=E_NUM; e->num=v; return e; }
static Expr *lg_expr_str(const char *s) { Expr *e=calloc(1,sizeof(Expr)); e->tipo=E_STR; strncpy(e->str,s,255); return e; }
static Expr *lg_expr_var(const char *s) { Expr *e=calloc(1,sizeof(Expr)); e->tipo=E_VAR; strncpy(e->var,s,63); return e; }

static Nodo *lg_parse_primary(void) {
    Token t = lg_peek();
    if (t.tipo==TOK_NUM) { lg_next(); Nodo *n=lg_nodo_nuevo(N_EXPR,t.linea); n->expr=lg_expr_num(t.num); return n; }
    if (t.tipo==TOK_STR) { lg_next(); Nodo *n=lg_nodo_nuevo(N_EXPR,t.linea); n->expr=lg_expr_str(t.texto); return n; }
    if (t.tipo==TOK_IDENT) { lg_next(); /* llamada? */ if (lg_peek().tipo==TOK_LPAREN) {
            lg_next();
            Expr *e=calloc(1,sizeof(Expr)); e->tipo=E_LLAMADA; strncpy(e->fn,t.texto,63);
            int cap=0;
            while (lg_peek().tipo!=TOK_RPAREN && lg_peek().tipo!=TOK_EOF) {
                if (e->nargs>=cap) { cap=cap?cap*2:4; e->args=realloc(e->args,cap*sizeof(Expr*)); }
                Nodo *arg=lg_parse_expr(); e->args[e->nargs++]=arg?arg->expr:NULL; if (arg) { arg->expr=NULL; free(arg); } if (lg_peek().tipo==TOK_COMMA) lg_next();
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
            int cap = e->nelems+1;
            e->elems=realloc(e->elems, (e->nelems+1)*sizeof(Expr*));
            Nodo *el=lg_parse_expr(); e->elems[e->nelems++]=el?el->expr:NULL; if (el) { el->expr=NULL; free(el); }
            if (lg_peek().tipo==TOK_COMMA) lg_next();
        }
        lg_match(TOK_RBRACKET);
        Nodo *n=lg_nodo_nuevo(N_EXPR,t.linea); n->expr=e; return n;
    }
    return NULL;
}

static Nodo *lg_parse_mul(void) {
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

static Nodo *lg_parse_add(void) {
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

static Nodo *lg_parse_cmp(void) {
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

static Nodo *lg_parse_expr(void) { return lg_parse_cmp(); }

static void lg_bloque_add(Nodo *bloque, Nodo *stmt) {
    if (bloque->nstmts>=bloque->capstmts) { bloque->capstmts=bloque->capstmts?bloque->capstmts*2:8; bloque->stmts=realloc(bloque->stmts,bloque->capstmts*sizeof(Nodo*)); }
    bloque->stmts[bloque->nstmts++]=stmt;
}

static Nodo *lg_parse_stmt(void) {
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
static Nodo *lg_parse_statement(void) {
    /* skip newlines */
    while (lg_peek().tipo==TOK_NL) lg_next();
    Token t = lg_peek();
    if (t.tipo==TOK_EOF) return NULL;
    if (t.tipo==TOK_IMPRIMIR) {
        lg_next();
        Nodo *n=lg_nodo_nuevo(N_IMPRIMIR,t.linea);
        Nodo *e=lg_parse_expr();
        n->expr = e ? e->expr : NULL;
        if (e) { e->expr=NULL; free(e); }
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
    if (t.tipo==TOK_IDENT && lg_peek2().tipo==TOK_ASSIGN) {
        /* need peek2 */
    }
    /* assignment: ident = expr */
    if (t.tipo==TOK_IDENT) {
        Token t2 = lg_tokens[lg_tokpos+1 < lg_ntok ? lg_tokpos+1 : lg_tokpos];
        if (t2.tipo==TOK_ASSIGN) {
            lg_next(); /* ident */
            lg_next(); /* = */
            Nodo *n=lg_nodo_nuevo(N_ASIGN,t.linea);
            strncpy(n->nombre,t.texto,63);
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
static Token lg_peek2(void) { if (lg_tokpos+1 < lg_ntok) return lg_tokens[lg_tokpos+1]; Token t; t.tipo=TOK_EOF; t.texto[0]=0; t.num=0; t.linea=0; return t; }

static Nodo *lg_parse_programa(void) {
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
void val_free(Valor v);
Variable *buscar_var(const char *nombre);
void set_var(const char *nombre, Valor val);
double expr_eval_placeholder(void);

/* We need expr evaluation. We'll implement a mini evaluator using existing val_* and buscar_var/set_var. */

static Valor lg_ast_eval_expr(Expr *e);

static Valor lg_ast_llamar(const char *fn, Expr **args, int nargs) {
    /* Llamadas complejas se delegan al interprete por lineas (no implementado en AST todavia) */
    (void)fn; (void)args; (void)nargs;
    return val_num(0);
}

static Valor lg_ast_eval_expr(Expr *e) {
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
            val_free(l); val_free(r); return val_num(0);
        }
        case E_LLAMADA: return lg_ast_llamar(e->fn, e->args, e->nargs);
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

static void lg_ast_exec(Nodo *n) {
    if (!n) return;
    switch (n->tipo) {
        case N_PROGRAMA:
        case N_BLOQUE:
            for (int i=0;i<n->nstmts;i++) lg_ast_exec(n->stmts[i]);
            break;
        case N_ASIGN: {
            Valor v = lg_ast_eval_expr(n->expr);
            set_var(n->nombre, v);
            break;
        }
        case N_IMPRIMIR: {
            Valor v = lg_ast_eval_expr(n->expr);
            if (v.tipo==T_STR) printf("%s\n", v.str);
            else if (v.tipo==T_NUM) printf("%g\n", v.num);
            else printf("[valor]\n");
            val_free(v);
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
        default: break;
    }
}

static void lg_ast_liberar_expr(Expr *e) {
    if (!e) return;
    if (e->args) { for (int i=0;i<e->nargs;i++) lg_ast_liberar_expr(e->args[i]); free(e->args); }
    if (e->elems) { for (int i=0;i<e->nelems;i++) lg_ast_liberar_expr(e->elems[i]); free(e->elems); }
    lg_ast_liberar_expr(e->izq);
    lg_ast_liberar_expr(e->der);
    free(e);
}
static void lg_ast_liberar_nodo(Nodo *n) {
    if (!n) return;
    lg_ast_liberar_expr(n->expr);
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
static Nodo *lg_ast_parse(const char *src) {
    lg_lex(src);
    lg_tokpos = 0;
    return lg_parse_programa();
}

#endif /* LG_AST_H */
