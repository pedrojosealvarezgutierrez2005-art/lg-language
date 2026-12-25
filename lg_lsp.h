/* =====================================================================
 * LG / PJScript - Modulo LSP (lg_lsp.h)
 * Servidor Language Server Protocol minimo sobre stdin/stdout.
 * Se incluye en lg.c despues de lg_nivel7.h.
 * ===================================================================== */
#ifndef LG_LSP_H
#define LG_LSP_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

static char *lsp_doc_uri = NULL;
static char *lsp_doc_text = NULL;

static void lsp_wb_add(char **d, size_t *n, size_t *cap, const char *s) {
    size_t l = strlen(s);
    if (*n + l + 1 > *cap) {
        *cap = *cap ? *cap * 2 : 256;
        while (*n + l + 1 > *cap) *cap *= 2;
        *d = realloc(*d, *cap);
    }
    memcpy(*d + *n, s, l + 1);
    *n += l;
}

static void lsp_json_escape(char **d, size_t *n, size_t *cap, const char *s) {
    if (!s) s = "";
    lsp_wb_add(d, n, cap, "\"");
    for (const char *q = s; *q; q++) {
        char tmp[8];
        switch (*q) {
            case '"':  lsp_wb_add(d, n, cap, "\\\""); break;
            case '\\': lsp_wb_add(d, n, cap, "\\\\"); break;
            case '\n': lsp_wb_add(d, n, cap, "\\n"); break;
            case '\r': lsp_wb_add(d, n, cap, "\\r"); break;
            case '\t': lsp_wb_add(d, n, cap, "\\t"); break;
            default:
                if ((unsigned char)*q < 0x20) {
                    snprintf(tmp, sizeof(tmp), "\\u%04x", (unsigned char)*q);
                    lsp_wb_add(d, n, cap, tmp);
                } else {
                    tmp[0] = *q; tmp[1] = 0;
                    lsp_wb_add(d, n, cap, tmp);
                }
                break;
        }
    }
    lsp_wb_add(d, n, cap, "\"");
}

static void lsp_send(const char *json) {
    printf("Content-Length: %d\r\n\r\n%s", (int)strlen(json), json);
    fflush(stdout);
}

static char *lsp_read_message(void) {
    char header[512];
    int content_length = 0;
    int found = 0;
    while (fgets(header, sizeof(header), stdin)) {
        if (header[0] == '\r' || header[0] == '\n') { found = 1; break; }
        if (strncasecmp(header, "Content-Length:", 15) == 0) {
            content_length = atoi(header + 15);
        }
    }
    if (!found || content_length <= 0) return NULL;
    char *buf = (char *)malloc((size_t)content_length + 1);
    if (!buf) return NULL;
    size_t got = fread(buf, 1, (size_t)content_length, stdin);
    buf[got] = 0;
    return buf;
}

static Valor lsp_json_get(Valor v, const char *key) {
    if (v.tipo != T_DICT) return val_num(0);
    int idx = buscar_clave_dict(&v, key);
    if (idx < 0) return val_num(0);
    return v.dict_vals[idx];
}

static char *lsp_json_get_str(Valor v, const char *key) {
    Valor x = lsp_json_get(v, key);
    if (x.tipo == T_STR && x.str) return x.str;
    return NULL;
}

static int lsp_json_get_int(Valor v, const char *key, int def) {
    Valor x = lsp_json_get(v, key);
    if (x.tipo == T_NUM) return (int)x.num;
    return def;
}

static void lsp_publish_diagnostics(const char *uri) {
    Valor an = lg7_analizar(lsp_doc_text ? lsp_doc_text : "");
    char *out = NULL; size_t n = 0, cap = 0;
    lsp_wb_add(&out, &n, &cap, "{\"jsonrpc\":\"2.0\",\"method\":\"textDocument/publishDiagnostics\",\"params\":{\"uri\":");
    lsp_json_escape(&out, &n, &cap, uri);
    lsp_wb_add(&out, &n, &cap, ",\"diagnostics\":[");
    int first = 1;
    /* errores */
    Valor verr = lsp_json_get(an, "errores");
    if (verr.tipo == T_LISTA) {
        for (int i = 0; i < verr.tam_lista; i++) {
            if (verr.lista[i].tipo != T_STR) continue;
            const char *msg = verr.lista[i].str ? verr.lista[i].str : "";
            int line = 1;
            const char *pl = strstr(msg, "linea ");
            if (pl) sscanf(pl, "linea %d", &line);
            if (line < 1) line = 1;
            if (!first) lsp_wb_add(&out, &n, &cap, ",");
            first = 0;
            char tmp[64];
            snprintf(tmp, sizeof(tmp), "{\"range\":{\"start\":{\"line\":%d,\"character\":0},\"end\":{\"line\":%d,\"character\":0}},\"severity\":1,\"message\":", line - 1, line - 1);
            lsp_wb_add(&out, &n, &cap, tmp);
            lsp_json_escape(&out, &n, &cap, msg);
            lsp_wb_add(&out, &n, &cap, "}");
        }
    }
    /* avisos */
    Valor vav = lsp_json_get(an, "avisos");
    if (vav.tipo == T_LISTA) {
        for (int i = 0; i < vav.tam_lista; i++) {
            if (vav.lista[i].tipo != T_STR) continue;
            const char *msg = vav.lista[i].str ? vav.lista[i].str : "";
            int line = 1;
            const char *pl = strstr(msg, "linea ");
            if (pl) sscanf(pl, "linea %d", &line);
            if (line < 1) line = 1;
            if (!first) lsp_wb_add(&out, &n, &cap, ",");
            first = 0;
            char tmp[64];
            snprintf(tmp, sizeof(tmp), "{\"range\":{\"start\":{\"line\":%d,\"character\":0},\"end\":{\"line\":%d,\"character\":0}},\"severity\":2,\"message\":", line - 1, line - 1);
            lsp_wb_add(&out, &n, &cap, tmp);
            lsp_json_escape(&out, &n, &cap, msg);
            lsp_wb_add(&out, &n, &cap, "}");
        }
    }
    lsp_wb_add(&out, &n, &cap, "]}");
    val_free(an);
    lsp_send(out);
    free(out);
}

static void lsp_run(void) {
    setbuf(stdout, NULL);
    setbuf(stdin, NULL);
    for (;;) {
        char *msg = lsp_read_message();
        if (!msg) break;
        json_ptr = msg;
        Valor v = json_parse_value();
        char *method = lsp_json_get_str(v, "method");
        Valor idv = lsp_json_get(v, "id");
        int has_id = (idv.tipo == T_NUM) || (idv.tipo == T_STR);

        if (method && !strcmp(method, "initialize")) {
            char *out = NULL; size_t n = 0, cap = 0;
            lsp_wb_add(&out, &n, &cap, "{\"jsonrpc\":\"2.0\"");
            if (has_id) {
                char tmp[64];
                if (idv.tipo == T_NUM) snprintf(tmp, sizeof(tmp), ",\"id\":%g", idv.num);
                else { /* str id */ lsp_wb_add(&out, &n, &cap, ",\"id\":"); lsp_json_escape(&out, &n, &cap, idv.str); tmp[0]=0; }
                if (tmp[0]) lsp_wb_add(&out, &n, &cap, tmp);
            }
            lsp_wb_add(&out, &n, &cap, ",\"result\":{\"capabilities\":{\"textDocumentSync\":1,\"completionProvider\":{\"triggerCharacters\":[\".\"]},\"hoverProvider\":true,\"definitionProvider\":true}}}");
            lsp_wb_add(&out, &n, &cap, "}");
            lsp_send(out);
            free(out);
        } else if (method && !strcmp(method, "initialized")) {
            /* nothing */
        } else if (method && !strcmp(method, "textDocument/didOpen")) {
            Valor params = lsp_json_get(v, "params");
            Valor td = lsp_json_get(params, "textDocument");
            char *uri = lsp_json_get_str(td, "uri");
            char *text = lsp_json_get_str(td, "text");
            free(lsp_doc_uri); free(lsp_doc_text);
            lsp_doc_uri = uri ? strdup(uri) : NULL;
            lsp_doc_text = text ? strdup(text) : NULL;
            if (lsp_doc_uri) lsp_publish_diagnostics(lsp_doc_uri);
        } else if (method && !strcmp(method, "textDocument/didChange")) {
            Valor params = lsp_json_get(v, "params");
            Valor changes = lsp_json_get(params, "contentChanges");
            if (changes.tipo == T_LISTA && changes.tam_lista > 0) {
                Valor last = changes.lista[changes.tam_lista - 1];
                char *text = lsp_json_get_str(last, "text");
                if (text) { free(lsp_doc_text); lsp_doc_text = strdup(text); }
            }
            if (lsp_doc_uri) lsp_publish_diagnostics(lsp_doc_uri);
        } else if (method && !strcmp(method, "textDocument/didClose")) {
            /* nothing */
        } else if (method && !strcmp(method, "textDocument/completion")) {
            char *out = NULL; size_t n = 0, cap = 0;
            lsp_wb_add(&out, &n, &cap, "{\"jsonrpc\":\"2.0\"");
            if (has_id) {
                char tmp[64];
                if (idv.tipo == T_NUM) { snprintf(tmp, sizeof(tmp), ",\"id\":%g", idv.num); lsp_wb_add(&out, &n, &cap, tmp); }
                else { lsp_wb_add(&out, &n, &cap, ",\"id\":"); lsp_json_escape(&out, &n, &cap, idv.str); }
            }
            lsp_wb_add(&out, &n, &cap, ",\"result\":[");
            const char *items[] = {
                "si", "sino", "sino si", "mientras", "para", "fin", "funcion",
                "retornar", "intentar", "capturar", "imprimir", "importar",
                "secuencia_adn", "transcribir", "traducir", "mutar", "cuerpo",
                "integrar", "aprender", "sugerencias", "realidades", "version"
            };
            int ni = sizeof(items) / sizeof(items[0]);
            for (int i = 0; i < ni; i++) {
                if (i) lsp_wb_add(&out, &n, &cap, ",");
                lsp_wb_add(&out, &n, &cap, "{\"label\":");
                lsp_json_escape(&out, &n, &cap, items[i]);
                lsp_wb_add(&out, &n, &cap, "}");
            }
            lsp_wb_add(&out, &n, &cap, "]}");
            lsp_send(out);
            free(out);
        } else if (method && !strcmp(method, "textDocument/hover")) {
            char *out = NULL; size_t n = 0, cap = 0;
            lsp_wb_add(&out, &n, &cap, "{\"jsonrpc\":\"2.0\"");
            if (has_id) {
                if (idv.tipo == T_NUM) { char tmp[64]; snprintf(tmp, sizeof(tmp), ",\"id\":%g", idv.num); lsp_wb_add(&out, &n, &cap, tmp); }
                else { lsp_wb_add(&out, &n, &cap, ",\"id\":"); lsp_json_escape(&out, &n, &cap, idv.str); }
            }
            lsp_wb_add(&out, &n, &cap, ",\"result\":{\"contents\":\"PJScript\"}}");
            lsp_send(out);
            free(out);
        } else if (method && !strcmp(method, "shutdown")) {
            char *out = NULL; size_t n = 0, cap = 0;
            lsp_wb_add(&out, &n, &cap, "{\"jsonrpc\":\"2.0\"");
            if (has_id) {
                if (idv.tipo == T_NUM) { char tmp[64]; snprintf(tmp, sizeof(tmp), ",\"id\":%g", idv.num); lsp_wb_add(&out, &n, &cap, tmp); }
                else { lsp_wb_add(&out, &n, &cap, ",\"id\":"); lsp_json_escape(&out, &n, &cap, idv.str); }
            }
            lsp_wb_add(&out, &n, &cap, ",\"result\":null}");
            lsp_send(out);
            free(out);
        } else if (method && !strcmp(method, "exit")) {
            val_free(v);
            free(msg);
            free(lsp_doc_uri);
            free(lsp_doc_text);
            exit(0);
        }
        val_free(v);
        free(msg);
    }
    free(lsp_doc_uri);
    free(lsp_doc_text);
}

#endif /* LG_LSP_H */
