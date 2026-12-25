/* =====================================================================
 * LG / PJScript - Modulo "nivel 7" (lg_nivel7.h)
 * Se incluye en lg.c despues de lg_nivel6.h, antes de llamar_funcion().
 * Motores propios, sin lenguajes ni bibliotecas externas:
 *   - Motor de expresiones regulares (NFA Thompson, sin retroceso)
 *   - Motor de compresion LZ propio (formato LZL1, con hex y archivos)
 *   - Base clave-valor en archivo propia (formato LGKV1, guardado atomico)
 *   - Analizador estatico de codigo .pj (bloques, parentesis, estilo)
 * ===================================================================== */
#ifndef LG_NIVEL7_H
#define LG_NIVEL7_H

#include <stdint.h>

/* ---------------------------------------------------------------------
 * 1) Motor de expresiones regulares propio (Thompson NFA)
 *    Soporta: literal, ., * + ?, |, (), [abc] [^abc] [a-z], \d \w \s
 *    (y sus negaciones), \n \t \r, escapes y anclas ^ $.
 * ------------------------------------------------------------------- */
#define LG7_RE_MAX_EST 2048

typedef struct {
    unsigned char tipo; /* 0=caracter/clase, 1=division, 2=aceptar, 3=inicio, 4=fin, 5=epsilon */
    unsigned char c;
    unsigned char any;
    unsigned char neg;
    unsigned char set[32];
    int out;
    int out1;
} Lg7EstadoRe;

typedef struct {
    Lg7EstadoRe est[LG7_RE_MAX_EST];
    int n;
    int inicio;
    const char *pat;
    int pos;
    int largo;
    int error;
} Lg7Re;

typedef struct {
    int inicio;
    int *p;
    int np;
    int cap;
} Lg7Frag;

static void lg7_frag_libera(Lg7Frag *f) {
    free(f->p);
    f->p = NULL;
    f->np = 0;
    f->cap = 0;
    f->inicio = -1;
}

static int lg7_frag_parche(Lg7Frag *f, int cod) {
    if (f->np >= f->cap) {
        int nc = f->cap ? f->cap * 2 : 8;
        int *np = realloc(f->p, (size_t)nc * sizeof(int));
        if (!np) return 0;
        f->p = np;
        f->cap = nc;
    }
    f->p[f->np++] = cod;
    return 1;
}

static int lg7_frag_une(Lg7Frag *dst, Lg7Frag *src) {
    for (int i = 0; i < src->np; i++)
        if (!lg7_frag_parche(dst, src->p[i])) return 0;
    lg7_frag_libera(src);
    return 1;
}

static int lg7_est_nuevo(Lg7Re *re, int tipo) {
    if (re->n >= LG7_RE_MAX_EST) {
        re->error = 1;
        return -1;
    }
    int i = re->n++;
    memset(&re->est[i], 0, sizeof(re->est[i]));
    re->est[i].tipo = (unsigned char)tipo;
    re->est[i].out = -1;
    re->est[i].out1 = -1;
    return i;
}

static void lg7_re_parchear(Lg7Re *re, int cod, int destino) {
    int idx = cod >> 1, slot = cod & 1;
    if (idx < 0 || idx >= re->n) return;
    if (slot == 0) re->est[idx].out = destino;
    else re->est[idx].out1 = destino;
}

static void lg7_re_parchear_todo(Lg7Re *re, Lg7Frag *f, int destino) {
    for (int i = 0; i < f->np; i++) lg7_re_parchear(re, f->p[i], destino);
    f->np = 0;
}

static void lg7_set_add(Lg7EstadoRe *e, unsigned char c) {
    e->set[c >> 3] |= (unsigned char)(1u << (c & 7));
}

static int lg7_set_tiene(const Lg7EstadoRe *e, unsigned char c) {
    return (e->set[c >> 3] >> (c & 7)) & 1;
}

static Lg7Frag lg7_re_vacio(Lg7Re *re) {
    Lg7Frag f = {-1, NULL, 0, 0};
    int s = lg7_est_nuevo(re, 5);
    if (re->error) return f;
    f.inicio = s;
    lg7_frag_parche(&f, s * 2);
    return f;
}

static Lg7Frag lg7_re_simple(Lg7Re *re, int tipo, unsigned char c, int any, int neg) {
    Lg7Frag f = {-1, NULL, 0, 0};
    int s = lg7_est_nuevo(re, tipo);
    if (re->error) return f;
    re->est[s].c = c;
    re->est[s].any = (unsigned char)any;
    re->est[s].neg = (unsigned char)neg;
    f.inicio = s;
    lg7_frag_parche(&f, s * 2);
    return f;
}

static Lg7Frag lg7_re_concat(Lg7Re *re, Lg7Frag a, Lg7Frag b) {
    if (a.inicio < 0) { lg7_frag_libera(&a); return b; }
    if (b.inicio < 0) { lg7_frag_libera(&b); return a; }
    int ini = a.inicio;
    lg7_re_parchear_todo(re, &a, b.inicio);
    lg7_frag_libera(&a);
    b.inicio = ini;
    return b;
}

static Lg7Frag lg7_re_alt(Lg7Re *re, Lg7Frag a, Lg7Frag b) {
    Lg7Frag r = {-1, NULL, 0, 0};
    if (a.inicio < 0) { lg7_frag_libera(&a); return b; }
    if (b.inicio < 0) { lg7_frag_libera(&b); return a; }
    int s = lg7_est_nuevo(re, 1);
    if (re->error) { lg7_frag_libera(&a); lg7_frag_libera(&b); return r; }
    re->est[s].out = a.inicio;
    re->est[s].out1 = b.inicio;
    r.inicio = s;
    if (!lg7_frag_une(&r, &a) || !lg7_frag_une(&r, &b)) {
        lg7_frag_libera(&a);
        lg7_frag_libera(&b);
        lg7_frag_libera(&r);
        r.inicio = -1;
    }
    return r;
}

static Lg7Frag lg7_re_estrella(Lg7Re *re, Lg7Frag a, int tipo) {
    /* tipo: 0 = *, 1 = +, 2 = ? */
    Lg7Frag r = {-1, NULL, 0, 0};
    int s = lg7_est_nuevo(re, 1);
    if (re->error) { lg7_frag_libera(&a); return r; }
    re->est[s].out = a.inicio;
    if (tipo == 0) { /* * */
        lg7_re_parchear_todo(re, &a, s);
        r.inicio = s;
        lg7_frag_parche(&r, s * 2 + 1);
    } else if (tipo == 1) { /* + */
        lg7_re_parchear_todo(re, &a, s);
        r.inicio = a.inicio;
        lg7_frag_parche(&r, s * 2 + 1);
    } else { /* ? */
        r.inicio = s;
        if (!lg7_frag_une(&r, &a)) { lg7_frag_libera(&a); lg7_frag_libera(&r); return r; }
        lg7_frag_parche(&r, s * 2 + 1);
    }
    lg7_frag_libera(&a);
    return r;
}

static void lg7_re_agrega_clase(Lg7EstadoRe *e, int tipo, int negar) {
    for (int k = 0; k < 256; k++) {
        int ok;
        if (tipo == 0) ok = isdigit(k) != 0;
        else if (tipo == 1) ok = (isalnum(k) != 0) || k == '_';
        else ok = isspace(k) != 0;
        if (negar) ok = !ok;
        if (ok) lg7_set_add(e, (unsigned char)k);
    }
}

static Lg7Frag lg7_re_parse_alt(Lg7Re *re);

static Lg7Frag lg7_re_parse_clase(Lg7Re *re) {
    Lg7Frag f = {-1, NULL, 0, 0};
    re->pos++; /* '[' */
    int s = lg7_est_nuevo(re, 0);
    if (re->error) return f;
    Lg7EstadoRe *e = &re->est[s];
    if (re->pos < re->largo && re->pat[re->pos] == '^') {
        e->neg = 1;
        re->pos++;
    }
    int primero = 1;
    int cerrado = 0;
    while (re->pos < re->largo) {
        char ch = re->pat[re->pos++];
        if (ch == ']' && !primero) { cerrado = 1; break; }
        primero = 0;
        unsigned char c;
        if (ch == '\\' && re->pos < re->largo) {
            char x = re->pat[re->pos++];
            if (x == 'd' || x == 'D' || x == 'w' || x == 'W' || x == 's' || x == 'S') {
                int tipo = (x == 'd' || x == 'D') ? 0 : (x == 'w' || x == 'W') ? 1 : 2;
                lg7_re_agrega_clase(e, tipo, (x == 'D' || x == 'W' || x == 'S'));
                continue;
            }
            c = (unsigned char)(x == 'n' ? '\n' : x == 't' ? '\t' : x == 'r' ? '\r' : x);
        } else {
            c = (unsigned char)ch;
        }
        if (re->pos + 1 < re->largo && re->pat[re->pos] == '-' && re->pat[re->pos + 1] != ']') {
            re->pos++;
            char y = re->pat[re->pos++];
            if (y == '\\' && re->pos < re->largo) y = re->pat[re->pos++];
            unsigned char fin = (unsigned char)y;
            if (fin < c) { re->error = 1; break; }
            for (int k = c; k <= fin; k++) lg7_set_add(e, (unsigned char)k);
        } else {
            lg7_set_add(e, c);
        }
    }
    if (!cerrado) re->error = 1;
    if (re->error) return f;
    f.inicio = s;
    lg7_frag_parche(&f, s * 2);
    return f;
}

static Lg7Frag lg7_re_parse_atomo(Lg7Re *re) {
    Lg7Frag f = {-1, NULL, 0, 0};
    if (re->pos >= re->largo) { re->error = 1; return f; }
    char ch = re->pat[re->pos];
    if (ch == '(') {
        re->pos++;
        f = lg7_re_parse_alt(re);
        if (re->error) { lg7_frag_libera(&f); return f; }
        if (re->pos >= re->largo || re->pat[re->pos] != ')') {
            re->error = 1;
            lg7_frag_libera(&f);
            return f;
        }
        re->pos++;
        return f;
    }
    if (ch == '[') return lg7_re_parse_clase(re);
    if (ch == '.') { re->pos++; return lg7_re_simple(re, 0, 0, 1, 0); }
    if (ch == '^') { re->pos++; return lg7_re_simple(re, 3, 0, 0, 0); }
    if (ch == '$') { re->pos++; return lg7_re_simple(re, 4, 0, 0, 0); }
    if (ch == '\\') {
        re->pos++;
        if (re->pos >= re->largo) { re->error = 1; return f; }
        char x = re->pat[re->pos++];
        if (x == 'd' || x == 'D' || x == 'w' || x == 'W' || x == 's' || x == 'S') {
            int s = lg7_est_nuevo(re, 0);
            if (re->error) return f;
            int tipo = (x == 'd' || x == 'D') ? 0 : (x == 'w' || x == 'W') ? 1 : 2;
            lg7_re_agrega_clase(&re->est[s], tipo, (x == 'D' || x == 'W' || x == 'S'));
            f.inicio = s;
            lg7_frag_parche(&f, s * 2);
            return f;
        }
        unsigned char c = (unsigned char)(x == 'n' ? '\n' : x == 't' ? '\t' : x == 'r' ? '\r' : x);
        return lg7_re_simple(re, 0, c, 0, 0);
    }
    if (ch == ')' || ch == '|' || ch == '*' || ch == '+' || ch == '?') {
        re->error = 1;
        return f;
    }
    re->pos++;
    return lg7_re_simple(re, 0, (unsigned char)ch, 0, 0);
}

static Lg7Frag lg7_re_parse_rep(Lg7Re *re) {
    Lg7Frag f = lg7_re_parse_atomo(re);
    while (!re->error && re->pos < re->largo) {
        char ch = re->pat[re->pos];
        if (ch == '*') { re->pos++; f = lg7_re_estrella(re, f, 0); }
        else if (ch == '+') { re->pos++; f = lg7_re_estrella(re, f, 1); }
        else if (ch == '?') { re->pos++; f = lg7_re_estrella(re, f, 2); }
        else break;
    }
    return f;
}

static Lg7Frag lg7_re_parse_concat(Lg7Re *re) {
    Lg7Frag total = lg7_re_vacio(re);
    int hay = 0;
    while (!re->error && re->pos < re->largo) {
        char ch = re->pat[re->pos];
        if (ch == '|' || ch == ')') break;
        Lg7Frag a = lg7_re_parse_rep(re);
        if (re->error) {
            lg7_frag_libera(&a);
            lg7_frag_libera(&total);
            Lg7Frag mal = {-1, NULL, 0, 0};
            return mal;
        }
        if (!hay) { lg7_frag_libera(&total); total = a; hay = 1; }
        else total = lg7_re_concat(re, total, a);
    }
    return total;
}

static Lg7Frag lg7_re_parse_alt(Lg7Re *re) {
    Lg7Frag f = lg7_re_parse_concat(re);
    while (!re->error && re->pos < re->largo && re->pat[re->pos] == '|') {
        re->pos++;
        Lg7Frag b = lg7_re_parse_concat(re);
        if (re->error) {
            lg7_frag_libera(&f);
            lg7_frag_libera(&b);
            Lg7Frag mal = {-1, NULL, 0, 0};
            return mal;
        }
        f = lg7_re_alt(re, f, b);
    }
    return f;
}

static int lg7_re_compilar(Lg7Re *re, const char *pat) {
    memset(re, 0, sizeof(*re));
    re->pat = pat ? pat : "";
    re->largo = (int)strlen(re->pat);
    re->pos = 0;
    re->error = 0;
    re->inicio = -1;
    Lg7Frag f = lg7_re_parse_alt(re);
    if (!re->error && re->pos != re->largo) re->error = 1;
    if (re->error) { lg7_frag_libera(&f); return -1; }
    int acc = lg7_est_nuevo(re, 2);
    if (re->error) { lg7_frag_libera(&f); return -1; }
    re->inicio = f.inicio;
    lg7_re_parchear_todo(re, &f, acc);
    lg7_frag_libera(&f);
    return 0;
}

static int lg7_re_cerrar(const Lg7Re *re, const int *entrada, int ne, int pos, int largo, int *salida) {
    unsigned char visto[LG7_RE_MAX_EST];
    int pila[LG7_RE_MAX_EST];
    memset(visto, 0, (size_t)re->n);
    int sp = 0, ns = 0;
    for (int i = 0; i < ne; i++) {
        int s = entrada[i];
        if (s >= 0 && s < re->n && !visto[s]) {
            visto[s] = 1;
            if (sp < LG7_RE_MAX_EST) pila[sp++] = s;
        }
    }
    while (sp > 0) {
        int s = pila[--sp];
        const Lg7EstadoRe *e = &re->est[s];
        if (e->tipo == 0 || e->tipo == 2) {
            if (ns < LG7_RE_MAX_EST) salida[ns++] = s;
            continue;
        }
        int sig1 = -1, sig2 = -1;
        if (e->tipo == 1) { sig1 = e->out; sig2 = e->out1; }
        else if (e->tipo == 3) { if (pos == 0) sig1 = e->out; }
        else if (e->tipo == 4) { if (pos == largo) sig1 = e->out; }
        else if (e->tipo == 5) { sig1 = e->out; }
        if (sig1 >= 0 && sig1 < re->n && !visto[sig1]) {
            visto[sig1] = 1;
            if (sp < LG7_RE_MAX_EST) pila[sp++] = sig1;
        }
        if (sig2 >= 0 && sig2 < re->n && !visto[sig2]) {
            visto[sig2] = 1;
            if (sp < LG7_RE_MAX_EST) pila[sp++] = sig2;
        }
    }
    return ns;
}

static int lg7_re_correr(const Lg7Re *re, const char *texto, int largo, int inicio, int *fin, int completo) {
    int cur[LG7_RE_MAX_EST], nxt[LG7_RE_MAX_EST], base[LG7_RE_MAX_EST];
    if (re->inicio < 0 || re->n <= 0) return 0;
    int ncur = lg7_re_cerrar(re, &re->inicio, 1, inicio, largo, cur);
    int hallado = 0, fin_ult = -1;
    for (int pos = inicio; ; pos++) {
        for (int i = 0; i < ncur; i++) {
            if (re->est[cur[i]].tipo == 2) {
                if (completo) {
                    if (pos == largo) { if (fin) *fin = pos; return 1; }
                } else {
                    hallado = 1;
                    fin_ult = pos;
                }
            }
        }
        if (pos >= largo) break;
        unsigned char ch = (unsigned char)texto[pos];
        int nb = 0;
        for (int i = 0; i < ncur; i++) {
            const Lg7EstadoRe *e = &re->est[cur[i]];
            if (e->tipo != 0) continue;
            int ok;
            if (e->any) ok = (ch != '\n');
            else if (e->c) ok = (e->c == ch);
            else if (e->neg) ok = !lg7_set_tiene(e, ch);
            else ok = lg7_set_tiene(e, ch);
            if (ok && e->out >= 0) base[nb++] = e->out;
        }
        if (nb == 0) break;
        ncur = lg7_re_cerrar(re, base, nb, pos + 1, largo, nxt);
        memcpy(cur, nxt, (size_t)ncur * sizeof(int));
    }
    if (!completo && hallado) { if (fin) *fin = fin_ult; return 1; }
    return 0;
}

static int lg7_re_buscar(const Lg7Re *re, const char *texto, int largo, int desde, int *ini, int *fin) {
    for (int s = desde; s <= largo; s++) {
        if (lg7_re_correr(re, texto, largo, s, fin, 0)) {
            if (ini) *ini = s;
            return 1;
        }
    }
    return 0;
}

/* ---------------------------------------------------------------------
 * 2) Motor de compresion LZ propio (formato LZL1)
 *    Flujo: ctrl=0 fin | ctrl 1..127 = literales | ctrl 128..255 =
 *    coincidencia (longitud = ctrl-128+3, offset de 2 bytes big-endian).
 * ------------------------------------------------------------------- */
typedef struct {
    unsigned char *d;
    int n;
    int cap;
} Lg7Buf;

static void lg7_buf_pone(Lg7Buf *b, unsigned char x) {
    if (b->n >= b->cap) {
        int nc = b->cap ? b->cap * 2 : 256;
        unsigned char *nd = realloc(b->d, (size_t)nc);
        if (!nd) return;
        b->d = nd;
        b->cap = nc;
    }
    b->d[b->n++] = x;
}

static int lg7_lz_mejor(const unsigned char *s, int n, int i, int *off) {
    int ini = i - 4096;
    if (ini < 0) ini = 0;
    int mejor = 0, mejor_off = 0;
    int lim = n - i;
    if (lim > 130) lim = 130;
    for (int j = ini; j < i; j++) {
        int l = 0;
        while (l < lim && s[j + l] == s[i + l]) l++;
        if (l > mejor) {
            mejor = l;
            mejor_off = i - j;
            if (l == lim) break;
        }
    }
    *off = mejor_off;
    return mejor >= 3 ? mejor : 0;
}

static unsigned char *lg7_lz_comprimir(const unsigned char *s, int n, int *n_out) {
    Lg7Buf b = {0};
    int i = 0;
    while (i < n) {
        int off = 0;
        int m = lg7_lz_mejor(s, n, i, &off);
        if (m >= 3) {
            lg7_buf_pone(&b, (unsigned char)(128 + (m - 3)));
            lg7_buf_pone(&b, (unsigned char)((off >> 8) & 255));
            lg7_buf_pone(&b, (unsigned char)(off & 255));
            i += m;
        } else {
            int ini = i;
            while (i < n && i - ini < 127) {
                int o2 = 0;
                if (lg7_lz_mejor(s, n, i, &o2) >= 3) break;
                i++;
            }
            int l = i - ini;
            lg7_buf_pone(&b, (unsigned char)l);
            for (int k = ini; k < i; k++) lg7_buf_pone(&b, s[k]);
        }
    }
    if (!b.d) b.d = malloc(1);
    *n_out = b.n;
    return b.d;
}

static unsigned char *lg7_lz_descomprimir(const unsigned char *s, int n, int *n_out) {
    Lg7Buf b = {0};
    const int limite = 64 * 1024 * 1024;
    int i = 0;
    while (i < n) {
        unsigned char ctrl = s[i++];
        if (ctrl == 0) break;
        if (ctrl < 128) {
            if (i + (int)ctrl > n) { free(b.d); return NULL; }
            for (int k = 0; k < (int)ctrl; k++) lg7_buf_pone(&b, s[i++]);
        } else {
            if (i + 2 > n) { free(b.d); return NULL; }
            int off = (s[i] << 8) | s[i + 1];
            i += 2;
            int l = (int)ctrl - 128 + 3;
            if (off <= 0 || off > b.n) { free(b.d); return NULL; }
            for (int k = 0; k < l; k++) {
                unsigned char x = b.d[b.n - off];
                lg7_buf_pone(&b, x);
                if (b.n > limite) { free(b.d); return NULL; }
            }
        }
    }
    if (!b.d) b.d = malloc(1);
    *n_out = b.n;
    return b.d;
}

static char *lg7_a_hex(const unsigned char *d, int n) {
    static const char *hx = "0123456789abcdef";
    char *r = malloc((size_t)n * 2 + 1);
    if (!r) return NULL;
    for (int i = 0; i < n; i++) {
        r[i * 2] = hx[d[i] >> 4];
        r[i * 2 + 1] = hx[d[i] & 15];
    }
    r[n * 2] = 0;
    return r;
}

static int lg7_hex_val(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

static unsigned char *lg7_de_hex(const char *t, int *n_out) {
    size_t l = strlen(t ? t : "");
    if (l % 2 != 0) return NULL;
    unsigned char *r = malloc(l / 2 + 1);
    if (!r) return NULL;
    for (size_t i = 0; i < l; i += 2) {
        int a = lg7_hex_val(t[i]), b = lg7_hex_val(t[i + 1]);
        if (a < 0 || b < 0) { free(r); return NULL; }
        r[i / 2] = (unsigned char)((a << 4) | b);
    }
    *n_out = (int)(l / 2);
    return r;
}

static unsigned char *lg7_leer_bytes(const char *ruta, int *n_out) {
    FILE *f = fopen(ruta ? ruta : "", "rb");
    if (!f) return NULL;
    if (fseek(f, 0, SEEK_END) != 0) { fclose(f); return NULL; }
    long t = ftell(f);
    if (t < 0 || t > 64L * 1024L * 1024L) { fclose(f); return NULL; }
    rewind(f);
    unsigned char *buf = malloc((size_t)t + 1);
    if (!buf) { fclose(f); return NULL; }
    size_t leido = fread(buf, 1, (size_t)t, f);
    fclose(f);
    *n_out = (int)leido;
    return buf;
}

/* ---------------------------------------------------------------------
 * 3) Base clave-valor propia en archivo (formato LGKV1)
 *    Cabecera "LGKV1" + registros [u32 largo_clave][u32 largo_valor]
 *    [clave bytes][valor bytes], enteros little-endian. Guardado atomico
 *    con archivo temporal y rename.
 * ------------------------------------------------------------------- */
#define LG7_KV_MAX 16

typedef struct {
    int abierto;
    char ruta[1024];
    char **k;
    char **v;
    int n;
    int cap;
} Lg7Kv;

static Lg7Kv lg7_kv[LG7_KV_MAX];

static void lg7_kv_u32(FILE *f, uint32_t x) {
    unsigned char b[4];
    b[0] = (unsigned char)(x & 255);
    b[1] = (unsigned char)((x >> 8) & 255);
    b[2] = (unsigned char)((x >> 16) & 255);
    b[3] = (unsigned char)((x >> 24) & 255);
    fwrite(b, 1, 4, f);
}

static int lg7_kv_leer_u32(const unsigned char **q, const unsigned char *fin, uint32_t *out) {
    if ((size_t)(fin - *q) < 4) return 0;
    const unsigned char *b = *q;
    *out = (uint32_t)b[0] | ((uint32_t)b[1] << 8) | ((uint32_t)b[2] << 16) | ((uint32_t)b[3] << 24);
    *q += 4;
    return 1;
}

static int lg7_kv_indice(Lg7Kv *db, const char *k) {
    for (int i = 0; i < db->n; i++)
        if (!strcmp(db->k[i], k)) return i;
    return -1;
}

static int lg7_kv_poner_mem(Lg7Kv *db, const char *k, const char *v) {
    int idx = lg7_kv_indice(db, k);
    if (idx >= 0) {
        char *nv = strdup(v ? v : "");
        if (!nv) return 0;
        free(db->v[idx]);
        db->v[idx] = nv;
        return 1;
    }
    if (db->n >= db->cap) {
        int nc = db->cap ? db->cap * 2 : 16;
        char **nk = realloc(db->k, (size_t)nc * sizeof(char *));
        if (!nk) return 0;
        db->k = nk;
        char **nv = realloc(db->v, (size_t)nc * sizeof(char *));
        if (!nv) return 0;
        db->v = nv;
        db->cap = nc;
    }
    char *ck = strdup(k ? k : "");
    char *cv = strdup(v ? v : "");
    if (!ck || !cv) { free(ck); free(cv); return 0; }
    db->k[db->n] = ck;
    db->v[db->n] = cv;
    db->n++;
    return 1;
}

static void lg7_kv_quitar_mem(Lg7Kv *db, const char *k) {
    int idx = lg7_kv_indice(db, k);
    if (idx < 0) return;
    free(db->k[idx]);
    free(db->v[idx]);
    for (int i = idx + 1; i < db->n; i++) {
        db->k[i - 1] = db->k[i];
        db->v[i - 1] = db->v[i];
    }
    db->n--;
}

static void lg7_kv_soltar(Lg7Kv *db) {
    for (int i = 0; i < db->n; i++) { free(db->k[i]); free(db->v[i]); }
    free(db->k);
    free(db->v);
    db->k = NULL;
    db->v = NULL;
    db->n = 0;
    db->cap = 0;
}

static int lg7_kv_cargar(Lg7Kv *db) {
    int tam = 0;
    unsigned char *buf = lg7_leer_bytes(db->ruta, &tam);
    if (!buf) return 1; /* archivo nuevo */
    if (tam < 5 || memcmp(buf, "LGKV1", 5) != 0) { free(buf); return 0; }
    const unsigned char *q = buf + 5;
    const unsigned char *fin = buf + tam;
    int ok = 1;
    while (q < fin && ok) {
        uint32_t lk = 0, lv = 0;
        if (!lg7_kv_leer_u32(&q, fin, &lk) || !lg7_kv_leer_u32(&q, fin, &lv)) { ok = 0; break; }
        if (lk > 16u * 1024u * 1024u || lv > 16u * 1024u * 1024u ||
            (uint64_t)(fin - q) < (uint64_t)lk + (uint64_t)lv) { ok = 0; break; }
        char *k = malloc((size_t)lk + 1);
        char *v = malloc((size_t)lv + 1);
        if (!k || !v) { free(k); free(v); ok = 0; break; }
        memcpy(k, q, lk); k[lk] = 0;
        q += lk;
        memcpy(v, q, lv); v[lv] = 0;
        q += lv;
        if (!lg7_kv_poner_mem(db, k, v)) ok = 0;
        free(k);
        free(v);
    }
    free(buf);
    return ok;
}

static int lg7_kv_guardar(Lg7Kv *db) {
    char tmp[1100];
    snprintf(tmp, sizeof(tmp), "%s.tmp", db->ruta);
    FILE *f = fopen(tmp, "wb");
    if (!f) return 0;
    fwrite("LGKV1", 1, 5, f);
    for (int i = 0; i < db->n; i++) {
        size_t lk = strlen(db->k[i]), lv = strlen(db->v[i]);
        if (lk > 16u * 1024u * 1024u || lv > 16u * 1024u * 1024u) { fclose(f); remove(tmp); return 0; }
        lg7_kv_u32(f, (uint32_t)lk);
        lg7_kv_u32(f, (uint32_t)lv);
        fwrite(db->k[i], 1, lk, f);
        fwrite(db->v[i], 1, lv, f);
    }
    int ok = !ferror(f);
    if (fclose(f) != 0) ok = 0;
    if (!ok) { remove(tmp); return 0; }
#ifdef _WIN32
    remove(db->ruta);
#endif
    if (rename(tmp, db->ruta) != 0) { remove(tmp); return 0; }
    return 1;
}

static int lg7_kv_abrir(const char *ruta) {
    if (!ruta || !*ruta) return -1;
    for (int i = 0; i < LG7_KV_MAX; i++)
        if (lg7_kv[i].abierto && !strcmp(lg7_kv[i].ruta, ruta)) return i;
    for (int i = 0; i < LG7_KV_MAX; i++) {
        if (lg7_kv[i].abierto) continue;
        memset(&lg7_kv[i], 0, sizeof(lg7_kv[i]));
        snprintf(lg7_kv[i].ruta, sizeof(lg7_kv[i].ruta), "%s", ruta);
        if (!lg7_kv_cargar(&lg7_kv[i])) {
            lg7_kv_soltar(&lg7_kv[i]);
            return -1;
        }
        lg7_kv[i].abierto = 1;
        return i;
    }
    return -1;
}

static int lg7_kv_valido(int id) {
    return id >= 0 && id < LG7_KV_MAX && lg7_kv[id].abierto;
}

static int lg7_kv_cerrar(int id) {
    if (!lg7_kv_valido(id)) return 0;
    lg7_kv_soltar(&lg7_kv[id]);
    lg7_kv[id].abierto = 0;
    lg7_kv[id].ruta[0] = 0;
    return 1;
}

/* ---------------------------------------------------------------------
 * 4) Analizador estatico propio de codigo .pj
 * ------------------------------------------------------------------- */
static int lg7_kw(const char *s, const char *k) {
    while (*s == ' ' || *s == '\t') s++;
    size_t l = strlen(k);
    return !strncmp(s, k, l) && !isalnum((unsigned char)s[l]) && s[l] != '_';
}

static void lg7_msg_add(char ***arr, int *n, int max, const char *msg) {
    if (*n >= max) return;
    char **na = realloc(*arr, (size_t)(*n + 1) * sizeof(char *));
    if (!na) return;
    *arr = na;
    (*arr)[*n] = strdup(msg);
    if ((*arr)[*n]) (*n)++;
}

static void lg7_revisar_parentesis(const char *s, int linea, char ***errs, int *ne) {
    int par = 0, cor = 0, llav = 0;
    char comilla = 0;
    for (const char *q = s; *q; q++) {
        char c = *q;
        if (comilla) {
            if (c == '\\' && q[1]) { q++; continue; }
            if (c == comilla) comilla = 0;
            continue;
        }
        if (c == '"' || c == '\'') { comilla = c; continue; }
        if (c == '#') break;
        if (c == '(') par++;
        else if (c == ')') { par--; if (par < 0) break; }
        else if (c == '[') cor++;
        else if (c == ']') { cor--; if (cor < 0) break; }
        else if (c == '{') llav++;
        else if (c == '}') { llav--; if (llav < 0) break; }
    }
    if (par != 0 || cor != 0 || llav != 0) {
        char m[128];
        snprintf(m, sizeof(m), "parentesis o corchetes sin cerrar (linea %d)", linea);
        lg7_msg_add(errs, ne, 512, m);
    }
}

static Valor lg7_analizar(const char *texto) {
    char **errs = NULL, **avisos = NULL;
    int ne = 0, na = 0;
    char **fns = NULL;
    int *fn_linea = NULL;
    int nf = 0;
    typedef struct { char kw[16]; int linea; } Bloque;
    Bloque pila[512];
    int np = 0;
    int linea = 0;
    const char *q = texto ? texto : "";
    char tipos_nombre[256][32]; int tipos_tipo[256]; int ntipos = 0;
    int vacio = (*q == 0);

    while (!vacio) {
        const char *nl = strchr(q, '\n');
        size_t l = nl ? (size_t)(nl - q) : strlen(q);
        char *lin = malloc(l + 1);
        if (!lin) break;
        memcpy(lin, q, l);
        lin[l] = 0;
        if (l > 0 && lin[l - 1] == '\r') lin[--l] = 0;
        linea++;

        /* Estilo: tabulador inicial y espacios al final. */
        const char *t = lin;
        int hay_tab = 0;
        while (*t == ' ' || *t == '\t') { if (*t == '\t') hay_tab = 1; t++; }
        if (hay_tab) {
            char m[128];
            snprintf(m, sizeof(m), "usa espacios en vez de tabulador (linea %d)", linea);
            lg7_msg_add(&avisos, &na, 512, m);
        }
        if (*t && l > (size_t)(t - lin)) {
            size_t fin = l;
            while (fin > (size_t)(t - lin) && (lin[fin - 1] == ' ' || lin[fin - 1] == '\t')) fin--;
            if (fin < l) {
                char m[128];
                snprintf(m, sizeof(m), "espacios al final de la linea %d", linea);
                lg7_msg_add(&avisos, &na, 512, m);
            }
        }
        if (l > 120) {
            char m[128];
            snprintf(m, sizeof(m), "linea larga (%d caracteres) en linea %d", (int)l, linea);
            lg7_msg_add(&avisos, &na, 512, m);
        }
        if (*t && *t != '#') {
            char m[160];
            /* Inferencia de tipos simple: avisa si una variable cambia de tipo. */
            {
                const char *u = t;
                char vname[32]; int vi = 0;
                while (*u && (isalnum((unsigned char)*u) || *u == '_')) { if (vi < 31) vname[vi++] = *u; u++; }
                vname[vi] = 0;
                while (*u == ' ') u++;
                if (vi > 0 && *u == '=' && u[1] != '=') {
                    const char *e = u + 1; while (*e == ' ') e++;
                    int tipo = 1;
                    if (*e == '"') tipo = 2;
                    else if (*e == '[') tipo = 3;
                    else if (*e == '{') tipo = 4;
                    else if (!strncmp(e, "secuencia_adn", 13)) tipo = 5;
                    int encontrado = 0;
                    for (int k = 0; k < ntipos; k++) {
                        if (!strcmp(tipos_nombre[k], vname)) {
                            if (tipos_tipo[k] != 0 && tipos_tipo[k] != tipo) {
                                char mm[128]; snprintf(mm, sizeof(mm), "posible cambio de tipo en '%s' (linea %d)", vname, linea);
                                lg7_msg_add(&avisos, &na, 512, mm);
                            }
                            tipos_tipo[k] = tipo; encontrado = 1; break;
                        }
                    }
                    if (!encontrado && ntipos < 256) { strcpy(tipos_nombre[ntipos], vname); tipos_tipo[ntipos] = tipo; ntipos++; }
                }
            }
            lg7_revisar_parentesis(t, linea, &errs, &ne);

            if (lg7_kw(t, "fin")) {
                if (np == 0) {
                    snprintf(m, sizeof(m), "fin sin bloque abierto (linea %d)", linea);
                    lg7_msg_add(&errs, &ne, 512, m);
                } else {
                    np--;
                }
            } else if (lg7_kw(t, "si") || lg7_kw(t, "mientras") || lg7_kw(t, "para") ||
                       lg7_kw(t, "intentar") || lg7_kw(t, "funcion") || lg7_kw(t, "clase")) {
                const char *nombre = NULL;
                if (lg7_kw(t, "si")) nombre = "si";
                else if (lg7_kw(t, "mientras")) nombre = "mientras";
                else if (lg7_kw(t, "para")) nombre = "para";
                else if (lg7_kw(t, "intentar")) nombre = "intentar";
                else if (lg7_kw(t, "funcion")) nombre = "funcion";
                else nombre = "clase";
                if (np < 512) {
                    snprintf(pila[np].kw, sizeof(pila[np].kw), "%s", nombre);
                    pila[np].linea = linea;
                    np++;
                }
                /* Validaciones propias de cada bloque. */
                if (lg7_kw(t, "si") || lg7_kw(t, "mientras")) {
                    const char *r = t + (lg7_kw(t, "si") ? 2 : 8);
                    while (*r == ' ' || *r == '\t') r++;
                    if (!*r) {
                        snprintf(m, sizeof(m), "%s sin condicion (linea %d)", nombre, linea);
                        lg7_msg_add(&errs, &ne, 512, m);
                    }
                }
                if (lg7_kw(t, "para")) {
                    const char *r = t + 4;
                    while (*r == ' ' || *r == '\t') r++;
                    if (!*r) {
                        snprintf(m, sizeof(m), "para sin variable (linea %d)", linea);
                        lg7_msg_add(&errs, &ne, 512, m);
                    }
                }
                if (lg7_kw(t, "funcion")) {
                    const char *r = t + 7;
                    while (*r == ' ' || *r == '\t') r++;
                    char fn[64];
                    int fl = 0;
                    while ((isalnum((unsigned char)*r) || *r == '_') && fl < 63) fn[fl++] = *r++;
                    fn[fl] = 0;
                    if (fl > 0) {
                        int dup = 0;
                        for (int i = 0; i < nf; i++)
                            if (!strcmp(fns[i], fn)) {
                                snprintf(m, sizeof(m), "funcion duplicada '%.60s' (linea %d, antes en linea %d)",
                                         fn, linea, fn_linea[i]);
                                lg7_msg_add(&errs, &ne, 512, m);
                                dup = 1;
                                break;
                            }
                        if (!dup) {
                            char **nfn = realloc(fns, (size_t)(nf + 1) * sizeof(char *));
                            int *nfl = realloc(fn_linea, (size_t)(nf + 1) * sizeof(int));
                            if (nfn) fns = nfn;
                            if (nfl) fn_linea = nfl;
                            if (nfn && nfl) {
                                fns[nf] = strdup(fn);
                                fn_linea[nf] = linea;
                                if (fns[nf]) nf++;
                            }
                        }
                    }
                }
            }
        }
        free(lin);
        if (!nl) break;
        q = nl + 1;
        if (*q == 0) break;
    }

    for (int i = 0; i < np; i++) {
        char m[160];
        snprintf(m, sizeof(m), "falta 'fin' para '%.15s' abierto en linea %d", pila[i].kw, pila[i].linea);
        lg7_msg_add(&errs, &ne, 512, m);
    }

    Valor *ve = NULL, *va = NULL;
    if (ne > 0) {
        ve = malloc((size_t)ne * sizeof(Valor));
        for (int i = 0; i < ne; i++) ve[i] = val_str(errs[i]);
    }
    if (na > 0) {
        va = malloc((size_t)na * sizeof(Valor));
        for (int i = 0; i < na; i++) va[i] = val_str(avisos[i]);
    }
    char *claves[] = {"ok", "lineas", "funciones", "errores", "avisos"};
    Valor vals[5];
    vals[0] = val_num(ne == 0 ? 1 : 0);
    vals[1] = val_num(linea);
    vals[2] = val_num(nf);
    vals[3] = val_lista(ve, ne);
    vals[4] = val_lista(va, na);
    Valor res = val_dict(claves, vals, 5);
    for (int i = 0; i < 5; i++) val_free(vals[i]);
    for (int i = 0; i < ne; i++) { val_free(ve[i]); free(errs[i]); }
    for (int i = 0; i < na; i++) { val_free(va[i]); free(avisos[i]); }
    free(ve); free(va); free(errs); free(avisos);
    for (int i = 0; i < nf; i++) free(fns[i]);
    free(fns); free(fn_linea);
    return res;
}

/* ---------------------------------------------------------------------
 * 5) Despachador de funciones del Nivel 7
 * ------------------------------------------------------------------- */
static Valor lg_nivel7_dispatch(const char *fn, int *manejado, int linea) {
    *manejado = 0;
    static const char *nombres[] = {
        "regex_coincide", "regex_buscar", "regex_todos", "regex_reemplazar",
        "comprimir_texto", "descomprimir_texto", "comprimir_archivo", "descomprimir_archivo",
        "kv_abrir", "kv_cerrar", "kv_poner", "kv_obtener", "kv_existe",
        "kv_borrar", "kv_listar", "kv_contar", "kv_limpiar", "kv_volcar",
        "analizar_texto", "analizar_archivo"
    };
    int conocido = 0;
    for (size_t i = 0; i < sizeof(nombres) / sizeof(nombres[0]); i++)
        if (!strcmp(fn, nombres[i])) { conocido = 1; break; }
    if (!conocido) return val_num(0);
    *manejado = 1;

    Valor a[6];
    int n = lg_ext_parse_args(a, 6);
    Valor r = val_num(0);

    /* --- Expresiones regulares --- */
    if (!strcmp(fn, "regex_coincide")) {
        if (n >= 2 && a[0].tipo == T_STR && a[1].tipo == T_STR) {
            static Lg7Re re;
            if (lg7_re_compilar(&re, a[1].str ? a[1].str : "") != 0) {
                error_suave("regex: patron no valido", linea);
                r = val_num(0);
            } else {
                const char *t = a[0].str ? a[0].str : "";
                r = val_num(lg7_re_correr(&re, t, (int)strlen(t), 0, NULL, 1));
            }
        } else { error_suave("regex_coincide requiere texto y patron", linea); r = val_num(0); }
    } else if (!strcmp(fn, "regex_buscar")) {
        if (n >= 2 && a[0].tipo == T_STR && a[1].tipo == T_STR) {
            static Lg7Re re;
            if (lg7_re_compilar(&re, a[1].str ? a[1].str : "") != 0) {
                error_suave("regex: patron no valido", linea);
                r = lg_n6_lista_vacia();
            } else {
                const char *t = a[0].str ? a[0].str : "";
                int ini = -1, fin = -1;
                if (lg7_re_buscar(&re, t, (int)strlen(t), 0, &ini, &fin)) {
                    Valor par[2];
                    par[0] = val_num(ini);
                    par[1] = val_num(fin);
                    r = val_lista(par, 2);
                    val_free(par[0]);
                    val_free(par[1]);
                } else r = lg_n6_lista_vacia();
            }
        } else { error_suave("regex_buscar requiere texto y patron", linea); r = lg_n6_lista_vacia(); }
    } else if (!strcmp(fn, "regex_todos")) {
        if (n >= 2 && a[0].tipo == T_STR && a[1].tipo == T_STR) {
            static Lg7Re re;
            const char *t = a[0].str ? a[0].str : "";
            int largo = (int)strlen(t);
            if (lg7_re_compilar(&re, a[1].str ? a[1].str : "") != 0) {
                error_suave("regex: patron no valido", linea);
                r = lg_n6_lista_vacia();
            } else {
                Valor *elems = NULL;
                int tam = 0, cap = 0;
                int desde = 0;
                while (desde <= largo) {
                    int ini = -1, fin = -1;
                    if (!lg7_re_buscar(&re, t, largo, desde, &ini, &fin)) break;
                    if (fin > ini) {
                        if (tam >= cap) {
                            int nc = cap ? cap * 2 : 8;
                            Valor *ne = realloc(elems, (size_t)nc * sizeof(Valor));
                            if (!ne) break;
                            elems = ne;
                            cap = nc;
                        }
                        char *sub = malloc((size_t)(fin - ini) + 1);
                        if (!sub) break;
                        memcpy(sub, t + ini, (size_t)(fin - ini));
                        sub[fin - ini] = 0;
                        elems[tam++] = val_str(sub);
                        free(sub);
                    }
                    desde = fin > ini ? fin : ini + 1;
                }
                if (tam > 0) {
                    r = val_lista(elems, tam);
                    for (int i = 0; i < tam; i++) val_free(elems[i]);
                    free(elems);
                } else { free(elems); r = lg_n6_lista_vacia(); }
            }
        } else { error_suave("regex_todos requiere texto y patron", linea); r = lg_n6_lista_vacia(); }
    } else if (!strcmp(fn, "regex_reemplazar")) {
        if (n >= 3 && a[0].tipo == T_STR && a[1].tipo == T_STR && a[2].tipo == T_STR) {
            static Lg7Re re;
            const char *t = a[0].str ? a[0].str : "";
            const char *nuevo = a[2].str ? a[2].str : "";
            int largo = (int)strlen(t);
            if (lg7_re_compilar(&re, a[1].str ? a[1].str : "") != 0) {
                error_suave("regex: patron no valido", linea);
                r = val_str("");
            } else {
                LGMJStr s = {0};
                int desde = 0, ultimo = 0;
                while (desde <= largo) {
                    int ini = -1, fin = -1;
                    if (!lg7_re_buscar(&re, t, largo, desde, &ini, &fin)) break;
                    if (ini > ultimo) lgstr_addn(&s, t + ultimo, (size_t)(ini - ultimo));
                    lgstr_add(&s, nuevo);
                    ultimo = fin;
                    if (fin > ini) desde = fin;
                    else {
                        if (ini < largo) lgstr_addn(&s, t + ini, 1);
                        ultimo = ini + 1;
                        desde = ini + 1;
                    }
                }
                if (ultimo < largo) lgstr_addn(&s, t + ultimo, (size_t)(largo - ultimo));
                char *res = lgstr_tomar(&s);
                r = val_str(res ? res : "");
                free(res);
            }
        } else { error_suave("regex_reemplazar requiere texto, patron y reemplazo", linea); r = val_str(""); }
    }
    /* --- Compresion LZ propia --- */
    else if (!strcmp(fn, "comprimir_texto")) {
        if (n >= 1 && a[0].tipo == T_STR) {
            const unsigned char *s = (const unsigned char *)(a[0].str ? a[0].str : "");
            int largo = (int)strlen((const char *)s);
            int ncomp = 0;
            unsigned char *comp = lg7_lz_comprimir(s, largo, &ncomp);
            if (!comp) { error_suave("comprimir_texto: sin memoria", linea); r = val_str(""); }
            else {
                char *hx = lg7_a_hex(comp, ncomp);
                free(comp);
                if (!hx) { error_suave("comprimir_texto: sin memoria", linea); r = val_str(""); }
                else { r = val_str(hx); free(hx); }
            }
        } else { error_suave("comprimir_texto requiere texto", linea); r = val_str(""); }
    } else if (!strcmp(fn, "descomprimir_texto")) {
        if (n >= 1 && a[0].tipo == T_STR) {
            int nbin = 0;
            unsigned char *bin = lg7_de_hex(a[0].str ? a[0].str : "", &nbin);
            if (!bin) { error_suave("descomprimir_texto: hex no valido", linea); r = val_str(""); }
            else {
                int nout = 0;
                unsigned char *out = lg7_lz_descomprimir(bin, nbin, &nout);
                free(bin);
                if (!out) { error_suave("descomprimir_texto: datos no validos", linea); r = val_str(""); }
                else {
                    char *z = malloc((size_t)nout + 1);
                    if (!z) { free(out); error_suave("descomprimir_texto: sin memoria", linea); r = val_str(""); }
                    else {
                        memcpy(z, out, (size_t)nout);
                        z[nout] = 0;
                        free(out);
                        r = val_str(z);
                        free(z);
                    }
                }
            }
        } else { error_suave("descomprimir_texto requiere texto hex", linea); r = val_str(""); }
    } else if (!strcmp(fn, "comprimir_archivo") || !strcmp(fn, "descomprimir_archivo")) {
        int es_comp = !strcmp(fn, "comprimir_archivo");
        if (n >= 2 && a[0].tipo == T_STR && a[1].tipo == T_STR) {
            const char *origen = a[0].str ? a[0].str : "";
            const char *destino = a[1].str ? a[1].str : "";
            int ntam = 0;
            unsigned char *datos = lg7_leer_bytes(origen, &ntam);
            if (!datos) { fprintf(stderr, "aviso: %s: no se pudo leer %s\n", fn, origen); r = val_num(0); }
            else {
                int nres = 0;
                unsigned char *res = es_comp ? lg7_lz_comprimir(datos, ntam, &nres)
                                            : lg7_lz_descomprimir(datos, ntam, &nres);
                free(datos);
                if (!res) { fprintf(stderr, "aviso: %s: datos no validos\n", fn); r = val_num(0); }
                else {
                    FILE *f = fopen(destino, "wb");
                    int ok = 0;
                    if (f) {
                        if (nres > 0 && fwrite(res, 1, (size_t)nres, f) != (size_t)nres) ok = 0;
                        else ok = 1;
                        if (fclose(f) != 0) ok = 0;
                    }
                    free(res);
                    r = val_num(ok);
                }
            }
        } else { error_suave("comprimir_archivo/descomprimir_archivo requieren origen y destino", linea); r = val_num(0); }
    }
    /* --- Base clave-valor propia --- */
    else if (!strcmp(fn, "kv_abrir")) {
        if (n >= 1 && a[0].tipo == T_STR) r = val_num(lg7_kv_abrir(a[0].str ? a[0].str : ""));
        else { error_suave("kv_abrir requiere ruta", linea); r = val_num(-1); }
    } else if (!strcmp(fn, "kv_cerrar")) {
        if (n >= 1) r = val_num(lg7_kv_cerrar((int)a[0].num));
        else { error_suave("kv_cerrar requiere id", linea); r = val_num(0); }
    } else if (!strcmp(fn, "kv_poner")) {
        int id = n >= 1 ? (int)a[0].num : -1;
        if (n >= 3 && a[1].tipo == T_STR && a[2].tipo == T_STR) {
            if (!lg7_kv_valido(id)) { error_suave("kv_poner: base no abierta", linea); r = val_num(0); }
            else {
                Lg7Kv *db = &lg7_kv[id];
                int ok = lg7_kv_poner_mem(db, a[1].str ? a[1].str : "", a[2].str ? a[2].str : "");
                if (ok) ok = lg7_kv_guardar(db);
                r = val_num(ok);
            }
        } else { error_suave("kv_poner requiere id, clave y valor", linea); r = val_num(0); }
    } else if (!strcmp(fn, "kv_obtener")) {
        int id = n >= 1 ? (int)a[0].num : -1;
        if (n >= 2 && a[1].tipo == T_STR) {
            if (!lg7_kv_valido(id)) { error_suave("kv_obtener: base no abierta", linea); r = val_str(""); }
            else {
                Lg7Kv *db = &lg7_kv[id];
                int idx = lg7_kv_indice(db, a[1].str ? a[1].str : "");
                r = val_str(idx >= 0 ? db->v[idx] : "");
            }
        } else { error_suave("kv_obtener requiere id y clave", linea); r = val_str(""); }
    } else if (!strcmp(fn, "kv_existe")) {
        int id = n >= 1 ? (int)a[0].num : -1;
        int ok = 0;
        if (n >= 2 && a[1].tipo == T_STR && lg7_kv_valido(id))
            ok = lg7_kv_indice(&lg7_kv[id], a[1].str ? a[1].str : "") >= 0;
        r = val_num(ok);
    } else if (!strcmp(fn, "kv_borrar")) {
        int id = n >= 1 ? (int)a[0].num : -1;
        if (n >= 2 && a[1].tipo == T_STR) {
            if (!lg7_kv_valido(id)) { error_suave("kv_borrar: base no abierta", linea); r = val_num(0); }
            else {
                Lg7Kv *db = &lg7_kv[id];
                const char *k = a[1].str ? a[1].str : "";
                int habia = lg7_kv_indice(db, k) >= 0;
                if (habia) { lg7_kv_quitar_mem(db, k); lg7_kv_guardar(db); }
                r = val_num(habia);
            }
        } else { error_suave("kv_borrar requiere id y clave", linea); r = val_num(0); }
    } else if (!strcmp(fn, "kv_listar")) {
        int id = n >= 1 ? (int)a[0].num : -1;
        if (!lg7_kv_valido(id)) { error_suave("kv_listar: base no abierta", linea); r = lg_n6_lista_vacia(); }
        else {
            Lg7Kv *db = &lg7_kv[id];
            r = lg_n6_lista_vacia();
            if (db->n > 0) {
                Valor *elems = malloc((size_t)db->n * sizeof(Valor));
                if (elems) {
                    for (int i = 0; i < db->n; i++) elems[i] = val_str(db->k[i]);
                    r = val_lista(elems, db->n);
                    for (int i = 0; i < db->n; i++) val_free(elems[i]);
                    free(elems);
                }
            }
        }
    } else if (!strcmp(fn, "kv_contar")) {
        int id = n >= 1 ? (int)a[0].num : -1;
        if (!lg7_kv_valido(id)) { error_suave("kv_contar: base no abierta", linea); r = val_num(0); }
        else r = val_num(lg7_kv[id].n);
    } else if (!strcmp(fn, "kv_limpiar")) {
        int id = n >= 1 ? (int)a[0].num : -1;
        if (!lg7_kv_valido(id)) { error_suave("kv_limpiar: base no abierta", linea); r = val_num(0); }
        else {
            Lg7Kv *db = &lg7_kv[id];
            lg7_kv_soltar(db);
            r = val_num(lg7_kv_guardar(db));
        }
    } else if (!strcmp(fn, "kv_volcar")) {
        int id = n >= 1 ? (int)a[0].num : -1;
        if (!lg7_kv_valido(id)) { error_suave("kv_volcar: base no abierta", linea); r = val_dict(NULL, NULL, 0); }
        else {
            Lg7Kv *db = &lg7_kv[id];
            char **claves = db->n > 0 ? malloc((size_t)db->n * sizeof(char *)) : NULL;
            Valor *vals = db->n > 0 ? malloc((size_t)db->n * sizeof(Valor)) : NULL;
            if (db->n > 0 && claves && vals) {
                for (int i = 0; i < db->n; i++) { claves[i] = db->k[i]; vals[i] = val_str(db->v[i]); }
                r = val_dict(claves, vals, db->n);
                for (int i = 0; i < db->n; i++) val_free(vals[i]);
            } else r = lg_n6_lista_vacia();
            free(claves);
            free(vals);
        }
    }
    /* --- Analizador estatico --- */
    else if (!strcmp(fn, "analizar_texto")) {
        if (n >= 1 && a[0].tipo == T_STR) r = lg7_analizar(a[0].str ? a[0].str : "");
        else { error_suave("analizar_texto requiere texto", linea); r = lg7_analizar(""); }
    } else if (!strcmp(fn, "analizar_archivo")) {
        if (n >= 1 && a[0].tipo == T_STR) {
            char *t = lg_n6_leer_archivo_completo(a[0].str ? a[0].str : "", NULL);
            if (!t) {
                char *claves[] = {"ok", "lineas", "funciones", "errores", "avisos"};
                Valor vals[5];
                vals[0] = val_num(0);
                vals[1] = val_num(0);
                vals[2] = val_num(0);
                vals[3] = lg_n6_lista_vacia();
                Valor msg = val_str("no se pudo leer el archivo");
                Valor *uno = lg_gc_malloc(sizeof(Valor));
                if (uno) {
                    uno[0] = msg;
                    vals[3] = val_lista(uno, 1);
                    val_free(uno[0]);
                    free(uno);
                } else val_free(msg);
                vals[4] = lg_n6_lista_vacia();
                r = val_dict(claves, vals, 5);
                for (int i = 0; i < 5; i++) val_free(vals[i]);
            } else {
                r = lg7_analizar(t);
                free(t);
            }
        } else { error_suave("analizar_archivo requiere ruta", linea); r = lg7_analizar(""); }
    }

    lg_ext_liberar(a, n);
    return r;
}

#endif /* LG_NIVEL7_H */
