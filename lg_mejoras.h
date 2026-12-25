#pragma GCC diagnostic ignored "-Wunused-function"
/* =====================================================================
 * LG / PJScript - Modulo "mejoras" (lg_mejoras.h)
 * Se incluye en lg.c despues de lg_extras.h, antes de llamar_funcion().
 * Contiene:
 *   - Texto y conversion: a_cadena (real), reemplazar, recortar, invertir,
 *     repetir, empieza_con, termina_con, contiene, formato
 *   - Listas y numeros: rango, ordenar, min, max, suma, redondear, piso,
 *     techo, aleatorio
 *   - Entrada y tiempo: leer_linea, hora, fecha
 *   - Cifrado autenticado moderno: cifrar_seguro, descifrar_seguro
 *     (PBKDF2-HMAC-SHA256 + ChaCha20-Poly1305, RFC 8018 y RFC 8439)
 * ===================================================================== */
#ifndef LG_MEJORAS_H
#define LG_MEJORAS_H

#include "lg_crypto.h"
#include <time.h>
#include <ctype.h>
#include <sys/stat.h>

/* ---------------------------------------------------------------------
 * Acumulador de texto dinamico
 * ------------------------------------------------------------------- */
typedef struct {
    char *d;
    size_t n, cap;
} LGMJStr;

static void lgstr_addn(LGMJStr *s, const char *t, size_t len) {
    if (s->n + len + 1 > s->cap) {
        size_t nc = s->cap ? s->cap * 2 : 128;
        while (nc < s->n + len + 1) nc *= 2;
        char *nd = realloc(s->d, nc);
        if (!nd) return;
        s->d = nd;
        s->cap = nc;
    }
    if (len) memcpy(s->d + s->n, t, len);
    s->n += len;
    s->d[s->n] = 0;
}

static void lgstr_add(LGMJStr *s, const char *t) {
    lgstr_addn(s, t ? t : "", t ? strlen(t) : 0);
}

static char *lgstr_tomar(LGMJStr *s) {
    if (!s->d) return strdup("");
    char *r = s->d;
    s->d = NULL;
    s->n = s->cap = 0;
    return r;
}

/* Convierte cualquier valor a texto legible (malloc). */
static char *lg_mj_texto(Valor v) {
    char tmp[64];
    switch (v.tipo) {
    case T_STR:
    case T_ADN:
        return strdup(v.str ? v.str : "");
    case T_NUM:
        snprintf(tmp, sizeof(tmp), "%.15g", v.num);
        return strdup(tmp);
    case T_LISTA:
    case T_DICT:
    case T_OBJ:
    case T_MATRIZ: {
        char *buf = malloc(65536);
        if (!buf) return strdup("");
        json_serialize(v, buf, 65536, 0);
        return buf;
    }
    default:
        return strdup("?");
    }
}

/* ---------------------------------------------------------------------
 * Texto
 * ------------------------------------------------------------------- */
static char *lg_mj_reemplazar(const char *t, const char *viejo, const char *nuevo) {
    if (!t || !viejo || !nuevo) return NULL;
    size_t lt = strlen(t), lv = strlen(viejo), ln = strlen(nuevo);
    if (lv == 0) return strdup(t);
    size_t count = 0;
    for (const char *q = t; (q = strstr(q, viejo)) != NULL; q += lv) count++;
    if (count > 200000) return NULL;
    if (lt > 50000000UL) return NULL;
    if (count > 0 && (ln > 50000000UL / count || lv > lt)) return NULL;
    size_t total = lt - count * lv + count * ln;
    if (total > 50000000UL) return NULL;
    char *out = malloc(total + 1);
    if (!out) return NULL;
    size_t o = 0;
    const char *q = t;
    while (1) {
        const char *hit = strstr(q, viejo);
        if (!hit) break;
        size_t chunk = (size_t)(hit - q);
        if (chunk) { memcpy(out + o, q, chunk); o += chunk; }
        if (ln) { memcpy(out + o, nuevo, ln); o += ln; }
        q = hit + lv;
    }
    strcpy(out + o, q);
    return out;
}

static char *lg_mj_recortar(const char *t) {
    if (!t) t = "";
    while (*t && isspace((unsigned char)*t)) t++;
    size_t l = strlen(t);
    while (l > 0 && isspace((unsigned char)t[l - 1])) l--;
    char *out = malloc(l + 1);
    if (!out) return NULL;
    memcpy(out, t, l);
    out[l] = 0;
    return out;
}

/* Invierte texto respetando caracteres UTF-8 (acentos, enie, simbolos). */
static char *lg_mj_invertir_texto(const char *s) {
    if (!s) s = "";
    size_t len = strlen(s);
    size_t *ini = malloc((len + 1) * sizeof(size_t));
    if (!ini) return NULL;
    size_t nc = 0;
    for (size_t i = 0; i < len; i++) {
        if (((unsigned char)s[i] & 0xC0) != 0x80) ini[nc++] = i;
    }
    ini[nc] = len;
    char *out = malloc(len + 1);
    if (!out) { free(ini); return NULL; }
    size_t o = 0;
    for (size_t k = nc; k > 0; k--) {
        size_t a = ini[k - 1], b = ini[k];
        memcpy(out + o, s + a, b - a);
        o += b - a;
    }
    out[o] = 0;
    free(ini);
    return out;
}

static char *lg_mj_repetir(const char *t, int veces) {
    if (!t) t = "";
    if (veces < 0) veces = 0;
    size_t lt = strlen(t);
    if ((double)lt * veces > 10000000.0) return NULL;
    char *out = malloc(lt * (size_t)veces + 1);
    if (!out) return NULL;
    size_t o = 0;
    for (int i = 0; i < veces; i++) { memcpy(out + o, t, lt); o += lt; }
    out[o] = 0;
    return out;
}

static char *lg_mj_formato(const char *plantilla, Valor *lista) {
    if (!plantilla) plantilla = "";
    LGMJStr s = {0};
    int idx = 0;
    for (size_t i = 0; plantilla[i]; ) {
        if (plantilla[i] == '{' && plantilla[i + 1] == '}' && lista &&
            lista->tipo == T_LISTA && idx < lista->tam_lista) {
            char *tx = lg_mj_texto(lista->lista[idx++]);
            lgstr_add(&s, tx);
            free(tx);
            i += 2;
        } else {
            lgstr_addn(&s, plantilla + i, 1);
            i++;
        }
    }
    return lgstr_tomar(&s);
}

/* ---------------------------------------------------------------------
 * Listas y numeros
 * ------------------------------------------------------------------- */
static int lg_mj_comparar(Valor a, Valor b) {
    if (a.tipo == T_NUM && b.tipo == T_NUM) return (a.num > b.num) - (a.num < b.num);
    if (a.tipo == T_STR && b.tipo == T_STR) return strcmp(a.str ? a.str : "", b.str ? b.str : "");
    if (a.tipo == T_NUM) return 1;
    if (b.tipo == T_NUM) return -1;
    if (a.tipo == T_STR) return 1;
    if (b.tipo == T_STR) return -1;
    return 0;
}

/* ---------------------------------------------------------------------
 * Cifrado autenticado
 *   Paquete = version(1)=1 || sal(16) || nonce(12) || texto cifrado(N)
 *             || etiqueta Poly1305(16). Codificado en hexadecimal.
 *   Clave de 32 bytes = PBKDF2-HMAC-SHA256(clave, sal, 600000 iteraciones).
 *   Cifrado y etiqueta = ChaCha20-Poly1305 (RFC 8439), nonce de 12 bytes.
 * ------------------------------------------------------------------- */
#define LG_MJ_ITER 600000
#define LG_MJ_VERSION 1
#define LG_MJ_SALT 16
#define LG_MJ_NONCE 12
#define LG_MJ_TAG 16
#define LG_MJ_CAB (1 + LG_MJ_SALT + LG_MJ_NONCE)
#define LG_MJ_MIN (LG_MJ_CAB + LG_MJ_TAG)

static int lg_mj_derivar(const char *clave, const uint8_t *salt, uint8_t k[32]) {
    int ok = lgc_pbkdf2_hmac_sha256(clave, strlen(clave), salt, LG_MJ_SALT, LG_MJ_ITER, k, 32);
    return ok;
}

static int lg_mj_hex_val(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

/* Decodifica hex ya validado con lg_mj_hex_ok; devuelve NULL si falta memoria. */
static uint8_t *lg_mj_hex_dec(const char *s, size_t bytes) {
    uint8_t *out = malloc(bytes ? bytes : 1);
    if (!out) return NULL;
    for (size_t i = 0; i < bytes; i++) {
        int hi = lg_mj_hex_val(s[i*2]), lo = lg_mj_hex_val(s[i*2+1]);
        out[i] = (uint8_t)((hi << 4) | lo);
    }
    return out;
}

static int lg_mj_hex_ok(const char *s, size_t *len_bytes) {
    size_t l = strlen(s);
    if (l == 0 || (l % 2) != 0 || l > 40000000UL) return 0;
    for (size_t i = 0; i < l; i++) {
        char c = s[i];
        if (!isxdigit((unsigned char)c)) return 0;
    }
    *len_bytes = l / 2;
    return 1;
}

static Valor lg_mj_cifrar_seguro(const char *texto, const char *clave, int linea) {
    size_t tl = strlen(texto);
    if (clave[0] == 0) { error_suave("cifrar_seguro: la clave no puede estar vacia", linea); return val_str(""); }
    if (tl > 10000000UL) { error_suave("cifrar_seguro: texto demasiado largo", linea); return val_str(""); }
    size_t total = (size_t)LG_MJ_CAB + tl + LG_MJ_TAG;
    uint8_t *pkt = malloc(total);
    if (!pkt) { error_suave("cifrar_seguro: sin memoria", linea); return val_str(""); }
    pkt[0] = LG_MJ_VERSION;
    if (!lgc_aleatorio(pkt + 1, LG_MJ_SALT + LG_MJ_NONCE)) {
        lg_wipe(pkt, total); free(pkt);
        error_suave("cifrar_seguro: no hay fuente de azar segura", linea);
        return val_str("");
    }
    uint8_t *salt = pkt + 1, *nonce = pkt + 1 + LG_MJ_SALT;
    uint8_t *ct = pkt + LG_MJ_CAB, *tag = ct + tl;
    uint8_t k[32];
    if (!lg_mj_derivar(clave, salt, k)) {
        lg_wipe(pkt, total); free(pkt);
        error_suave("cifrar_seguro: no se pudo derivar la clave", linea);
        return val_str("");
    }
    lgc_aead_seal(k, nonce, NULL, 0, (const uint8_t *)texto, tl, ct, tag);
    char *hex = lg_hex_enc(pkt, total);
    if (!hex) {
        lg_wipe(pkt, total); free(pkt);
        lg_wipe(k, sizeof(k));
        error_suave("cifrar_seguro: sin memoria", linea);
        return val_str("");
    }
    Valor r = val_str(hex);
    free(hex);
    lg_wipe(pkt, total); free(pkt);
    lg_wipe(k, sizeof(k));
    return r;
}

static Valor lg_mj_descifrar_seguro(const char *hex, const char *clave, int linea) {
    if (clave[0] == 0) { error_suave("descifrar_seguro: la clave no puede estar vacia", linea); return val_str(""); }
    /* Nota: una clave incorrecta o un paquete danado devuelven "" y avisan
       por stderr. No terminan el programa, asi se pueden pedir claves de nuevo. */
    size_t bytes = 0;
    if (!lg_mj_hex_ok(hex, &bytes) || bytes < LG_MJ_MIN) {
        fprintf(stderr, "aviso (linea %d): descifrar_seguro: paquete invalido\n", linea);
        return val_str("");
    }
    if (bytes > 10000000UL + LG_MJ_MIN) {
        fprintf(stderr, "aviso (linea %d): descifrar_seguro: paquete demasiado grande\n", linea);
        return val_str("");
    }
    uint8_t *pkt = lg_mj_hex_dec(hex, bytes);
    if (!pkt) { error_suave("descifrar_seguro: sin memoria", linea); return val_str(""); }
    if (pkt[0] != LG_MJ_VERSION) {
        lg_wipe(pkt, bytes); free(pkt);
        fprintf(stderr, "aviso (linea %d): descifrar_seguro: version desconocida\n", linea);
        return val_str("");
    }
    size_t tl = bytes - LG_MJ_MIN;
    uint8_t *salt = pkt + 1, *nonce = pkt + 1 + LG_MJ_SALT;
    uint8_t *ct = pkt + LG_MJ_CAB, *tag = ct + tl;
    uint8_t k[32];
    if (!lg_mj_derivar(clave, salt, k)) {
        lg_wipe(pkt, bytes); free(pkt);
        error_suave("descifrar_seguro: no se pudo derivar la clave", linea);
        return val_str("");
    }
    char *pt = malloc(tl + 1);
    if (!pt) {
        lg_wipe(pkt, bytes); free(pkt);
        lg_wipe(k, sizeof(k));
        error_suave("descifrar_seguro: sin memoria", linea);
        return val_str("");
    }
    if (!lgc_aead_open(k, nonce, NULL, 0, ct, tl, (uint8_t *)pt, tag)) {
        lg_wipe(pt, tl + 1); free(pt);
        lg_wipe(pkt, bytes); free(pkt);
        lg_wipe(k, sizeof(k));
        fprintf(stderr, "aviso (linea %d): descifrar_seguro: clave incorrecta o paquete danado\n", linea);
        return val_str("");
    }
    pt[tl] = 0;
    Valor r = val_str(pt);
    lg_wipe(pt, tl + 1); free(pt);
    lg_wipe(pkt, bytes); free(pkt);
    lg_wipe(k, sizeof(k));
    return r;
}

/* ---------------------------------------------------------------------
 * Despachador
 * ------------------------------------------------------------------- */
static Valor lg_mejoras_dispatch(const char *fn, int *manejado, int linea) {
    *manejado = 0;
    static const char *nombres[] = {
        "a_cadena", "reemplazar", "recortar", "invertir", "repetir",
        "empieza_con", "termina_con", "contiene", "formato",
        "rango", "ordenar", "min", "max", "suma",
        "redondear", "piso", "techo", "aleatorio",
        "leer_linea", "hora", "fecha",
        "cifrar_seguro", "descifrar_seguro"
    };
    int conocido = 0;
    for (size_t i = 0; i < sizeof(nombres)/sizeof(nombres[0]); i++) {
        if (!strcmp(fn, nombres[i])) { conocido = 1; break; }
    }
    if (!conocido) return val_num(0);
    *manejado = 1;

    Valor a[6];
    int n = lg_ext_parse_args(a, 6);
    Valor r = val_num(0);

    /* --- Conversion --- */
    if (!strcmp(fn, "a_cadena")) {
        if (!lg_ext_args_min(n, 1, linea)) { r = val_str(""); }
        else {
            char *t = lg_mj_texto(a[0]);
            r = val_str(t);
            free(t);
        }
    }
    /* --- Texto --- */
    else if (!strcmp(fn, "reemplazar")) {
        if (n < 3 || a[0].tipo != T_STR || a[1].tipo != T_STR || a[2].tipo != T_STR) {
            error_suave("reemplazar requiere texto, viejo y nuevo (strings)", linea);
            r = val_str("");
        } else {
            char *t = lg_mj_reemplazar(a[0].str, a[1].str, a[2].str);
            if (!t) { error_suave("reemplazar: resultado demasiado grande", linea); r = val_str(""); }
            else { r = val_str(t); free(t); }
        }
    }
    else if (!strcmp(fn, "recortar")) {
        if (n < 1 || a[0].tipo != T_STR) { error_suave("recortar requiere texto", linea); r = val_str(""); }
        else {
            char *t = lg_mj_recortar(a[0].str);
            if (!t) { error_suave("recortar: sin memoria", linea); r = val_str(""); }
            else { r = val_str(t); free(t); }
        }
    }
    else if (!strcmp(fn, "invertir")) {
        if (n >= 1 && a[0].tipo == T_LISTA) {
            int m = a[0].tam_lista;
            r = val_num(0); r.tipo = T_LISTA; r.tam_lista = m;
            r.lista = m > 0 ? lg_gc_malloc((size_t)m * sizeof(Valor)) : NULL;
            if (m > 0 && !r.lista) { error_suave("invertir: sin memoria", linea); r.tam_lista = 0; }
            else for (int i = 0; i < m; i++) r.lista[i] = val_copy(a[0].lista[m - 1 - i]);
        } else if (n >= 1 && a[0].tipo == T_STR) {
            char *t = lg_mj_invertir_texto(a[0].str ? a[0].str : "");
            if (!t) { error_suave("invertir: sin memoria", linea); r = val_str(""); }
            else { r = val_str(t); free(t); }
        } else {
            error_suave("invertir requiere texto o lista", linea);
            r = val_str("");
        }
    }
    else if (!strcmp(fn, "repetir")) {
        if (n < 2 || a[0].tipo != T_STR) { error_suave("repetir requiere texto y veces", linea); r = val_str(""); }
        else {
            int veces = (int)a[1].num;
            char *t = lg_mj_repetir(a[0].str ? a[0].str : "", veces);
            if (!t) { error_suave("repetir: resultado demasiado grande", linea); r = val_str(""); }
            else { r = val_str(t); free(t); }
        }
    }
    else if (!strcmp(fn, "empieza_con") || !strcmp(fn, "termina_con") || !strcmp(fn, "contiene")) {
        if (n < 2 || a[0].tipo != T_STR || a[1].tipo != T_STR) {
            error_suave("se requieren dos textos", linea);
            r = val_num(0);
        } else {
            const char *t = a[0].str ? a[0].str : "", *s = a[1].str ? a[1].str : "";
            int res = 0;
            if (!strcmp(fn, "empieza_con")) res = strncmp(t, s, strlen(s)) == 0;
            else if (!strcmp(fn, "termina_con")) {
                size_t lt = strlen(t), ls = strlen(s);
                res = (ls <= lt) && (strcmp(t + lt - ls, s) == 0);
            } else res = strstr(t, s) != NULL;
            r = val_num(res);
        }
    }
    else if (!strcmp(fn, "formato")) {
        if (n < 2 || a[0].tipo != T_STR) { error_suave("formato requiere plantilla y lista", linea); r = val_str(""); }
        else {
            char *t = lg_mj_formato(a[0].str, &a[1]);
            if (!t) { error_suave("formato: sin memoria", linea); r = val_str(""); }
            else { r = val_str(t); free(t); }
        }
    }
    /* --- Listas y numeros --- */
    else if (!strcmp(fn, "rango")) {
        if (n < 2) { error_suave("rango requiere inicio y fin", linea); r = val_num(0); r.tipo = T_LISTA; r.tam_lista = 0; r.lista = NULL; }
        else {
            double ini = a[0].num, fin = a[1].num, paso = (n >= 3) ? a[2].num : 1.0;
            if (paso == 0.0) {
                error_suave("rango: el paso no puede ser 0", linea);
                r = val_num(0); r.tipo = T_LISTA; r.tam_lista = 0; r.lista = NULL;
            } else {
                long long cnt = 0;
                if ((paso > 0 && ini < fin) || (paso < 0 && ini > fin)) {
                    double d = (fin - ini) / paso;
                    cnt = (long long)ceil(d - 1e-12);
                    if (cnt < 0) cnt = 0;
                }
                if (cnt > 1000000) {
                    error_suave("rango: demasiados elementos (max 1000000)", linea);
                    cnt = 0;
                }
                Valor *elems = cnt > 0 ? lg_gc_malloc((size_t)cnt * sizeof(Valor)) : NULL;
                if (cnt > 0 && !elems) { error_suave("rango: sin memoria", linea); cnt = 0; }
                for (long long i = 0; i < cnt; i++) elems[i] = val_num(ini + paso * (double)i);
                r = val_num(0); r.tipo = T_LISTA; r.tam_lista = (int)cnt; r.lista = elems;
            }
        }
    }
    else if (!strcmp(fn, "ordenar")) {
        if (n < 1 || a[0].tipo != T_LISTA) { error_suave("ordenar requiere una lista", linea); r = val_num(0); }
        else {
            int m = a[0].tam_lista;
            r = val_num(0); r.tipo = T_LISTA; r.tam_lista = m;
            r.lista = m > 0 ? lg_gc_malloc((size_t)m * sizeof(Valor)) : NULL;
            if (m > 0 && !r.lista) { error_suave("ordenar: sin memoria", linea); r.tam_lista = 0; }
            else {
            for (int i = 0; i < m; i++) r.lista[i] = val_copy(a[0].lista[i]);
            for (int i = 1; i < m; i++) {
                Valor clave = r.lista[i];
                int j = i - 1;
                while (j >= 0 && lg_mj_comparar(r.lista[j], clave) > 0) {
                    r.lista[j + 1] = r.lista[j];
                    j--;
                }
                r.lista[j + 1] = clave;
            }
            }
        }
    }
    else if (!strcmp(fn, "min") || !strcmp(fn, "max")) {
        int es_min = !strcmp(fn, "min");
        if (n == 1 && a[0].tipo == T_LISTA) {
            if (a[0].tam_lista < 1) { error_suave("lista vacia", linea); r = val_num(0); }
            else {
                Valor best = a[0].lista[0];
                for (int i = 1; i < a[0].tam_lista; i++) {
                    int c = lg_mj_comparar(a[0].lista[i], best);
                    if (es_min ? (c < 0) : (c > 0)) best = a[0].lista[i];
                }
                r = val_copy(best);
            }
        } else if (n >= 2 && a[0].tipo == T_NUM && a[1].tipo == T_NUM) {
            r = val_num(es_min ? (a[0].num < a[1].num ? a[0].num : a[1].num)
                               : (a[0].num > a[1].num ? a[0].num : a[1].num));
        } else {
            error_suave("min/max requieren una lista o dos numeros", linea);
            r = val_num(0);
        }
    }
    else if (!strcmp(fn, "suma")) {
        if (n == 1 && a[0].tipo == T_LISTA) {
            double s = 0;
            for (int i = 0; i < a[0].tam_lista; i++) s += a[0].lista[i].num;
            r = val_num(s);
        } else if (n >= 2) {
            double s = 0;
            for (int i = 0; i < n; i++) s += a[i].num;
            r = val_num(s);
        } else {
            error_suave("suma requiere una lista o numeros", linea);
            r = val_num(0);
        }
    }
    else if (!strcmp(fn, "redondear")) {
        if (n < 1) { error_suave("redondear requiere un numero", linea); r = val_num(0); }
        else {
            int dec = (n >= 2) ? (int)a[1].num : 0;
            if (dec < 0) dec = 0;
            if (dec > 10) dec = 10;
            double f = pow(10.0, dec);
            r = val_num(round(a[0].num * f) / f);
        }
    }
    else if (!strcmp(fn, "piso") || !strcmp(fn, "techo")) {
        if (n < 1) { error_suave("se requiere un numero", linea); r = val_num(0); }
        else r = val_num(!strcmp(fn, "piso") ? floor(a[0].num) : ceil(a[0].num));
    }
    else if (!strcmp(fn, "aleatorio")) {
        if (n < 2) { error_suave("aleatorio requiere minimo y maximo", linea); r = val_num(0); }
        else {
            long long lo = (long long)a[0].num, hi = (long long)a[1].num;
            if (lo > hi) { long long t = lo; lo = hi; hi = t; }
            if (hi - lo > 1000000000LL) hi = lo + 1000000000LL;
            r = val_num((double)(lo + (long long)(rand() % (int)(hi - lo + 1))));
        }
    }
    /* --- Entrada y tiempo --- */
    else if (!strcmp(fn, "leer_linea")) {
        if (n >= 1 && a[0].tipo == T_STR) { fputs(a[0].str ? a[0].str : "", stdout); fflush(stdout); }
        char buf[4096];
        if (!fgets(buf, sizeof(buf), stdin)) buf[0] = 0;
        size_t l = strlen(buf);
        while (l > 0 && (buf[l-1] == '\n' || buf[l-1] == '\r')) buf[--l] = 0;
        r = val_str(buf);
    }
    else if (!strcmp(fn, "hora")) {
        r = val_num((double)time(NULL));
    }
    else if (!strcmp(fn, "fecha")) {
        time_t ahora = time(NULL);
        struct tm *tm = localtime(&ahora);
        char buf[64] = "";
        if (tm) strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", tm);
        r = val_str(buf);
    }
    /* --- Cifrado autenticado --- */
    else if (!strcmp(fn, "cifrar_seguro")) {
        if (n < 2 || a[0].tipo != T_STR || a[1].tipo != T_STR) {
            error_suave("cifrar_seguro requiere texto y clave (strings)", linea);
            r = val_str("");
        } else {
            r = lg_mj_cifrar_seguro(a[0].str ? a[0].str : "", a[1].str ? a[1].str : "", linea);
        }
    }
    else if (!strcmp(fn, "descifrar_seguro")) {
        if (n < 2 || a[0].tipo != T_STR || a[1].tipo != T_STR) {
            error_suave("descifrar_seguro requiere paquete y clave (strings)", linea);
            r = val_str("");
        } else {
            r = lg_mj_descifrar_seguro(a[0].str ? a[0].str : "", a[1].str ? a[1].str : "", linea);
        }
    }

    lg_ext_liberar(a, n);
    return r;
}

#endif /* LG_MEJORAS_H */
