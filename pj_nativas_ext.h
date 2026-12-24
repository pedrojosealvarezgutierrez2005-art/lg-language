#ifndef PJSCRIPT_NATIVAS_EXT_H
#define PJSCRIPT_NATIVAS_EXT_H

#include "oficio.h"
#include "ia.h"

#define PJ_MAX_HANDLES 32

static OficioDoc *g_pj_docs[PJ_MAX_HANDLES];
static IaMLP *g_pj_mlps[PJ_MAX_HANDLES];

static int pj_parse_floats_csv(const char *csv, float *out, int max_n) {
    if (!csv || !out || max_n <= 0) return 0;
    int n = 0;
    const char *p = csv;
    while (*p && n < max_n) {
        while (*p == ' ' || *p == '\t' || *p == ',') p++;
        if (!*p) break;
        char *end = NULL;
        float v = strtof(p, &end);
        if (end == p) break;
        out[n++] = v;
        p = end;
        while (*p && *p != ',') p++;
        if (*p == ',') p++;
    }
    return n;
}

static int pj_parse_strs_csv(const char *csv, char out[][128], int max_n) {
    if (!csv || !out || max_n <= 0) return 0;
    int n = 0;
    const char *p = csv;
    while (*p && n < max_n) {
        while (*p == ' ' || *p == '\t') p++;
        int k = 0;
        while (*p && *p != ',' && k < 127) {
            out[n][k++] = *p++;
        }
        while (k > 0 && (out[n][k - 1] == ' ' || out[n][k - 1] == '\t')) k--;
        out[n][k] = '\0';
        n++;
        if (*p == ',') p++;
    }
    return n;
}

static int pj_oficio_crear(const char *titulo) {
    for (int i = 0; i < PJ_MAX_HANDLES; i++) {
        if (!g_pj_docs[i]) {
            g_pj_docs[i] = oficio_doc_nuevo(titulo);
            return g_pj_docs[i] ? (i + 1) : 0;
        }
    }
    return 0;
}

static OficioDoc *pj_oficio_get(int id) {
    if (id < 1 || id > PJ_MAX_HANDLES) return NULL;
    return g_pj_docs[id - 1];
}

static int pj_ia_mlp_crear(int in_d, int hid_d, int out_d) {
    for (int i = 0; i < PJ_MAX_HANDLES; i++) {
        if (!g_pj_mlps[i]) {
            g_pj_mlps[i] = ia_mlp_new(in_d, hid_d, out_d);
            return g_pj_mlps[i] ? (i + 1) : 0;
        }
    }
    return 0;
}

static IaMLP *pj_ia_mlp_get(int id) {
    if (id < 1 || id > PJ_MAX_HANDLES) return NULL;
    return g_pj_mlps[id - 1];
}

#endif
