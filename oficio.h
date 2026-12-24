#ifndef PJSCRIPT_OFICIO_H
#define PJSCRIPT_OFICIO_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define OFICIO_MAX_BLOQUES 256
#define OFICIO_MAX_FILAS 128
#define OFICIO_MAX_COLS 32
#define OFICIO_MAX_FORMATOS 64

typedef enum {
    OFICIO_BLOQUE_TITULO = 1,
    OFICIO_BLOQUE_PARRAFO = 2,
    OFICIO_BLOQUE_TABLA = 3,
    OFICIO_BLOQUE_SLIDE = 4
} OficioBloqueTipo;

typedef struct {
    OficioBloqueTipo tipo;
    char *texto;
    char *subtexto;
    char *celdas[OFICIO_MAX_FILAS][OFICIO_MAX_COLS];
    int filas;
    int cols;
} OficioBloque;

typedef struct {
    char *titulo;
    OficioBloque bloques[OFICIO_MAX_BLOQUES];
    int num_bloques;
} OficioDoc;

typedef int (*OficioExportFn)(const OficioDoc *doc, const char *ruta);

typedef struct {
    char ext[24];
    OficioExportFn fn;
    int activo;
} OficioFormatoEntry;

static OficioFormatoEntry g_oficio_formatos[OFICIO_MAX_FORMATOS];
static int g_oficio_num_formatos = 0;
static int g_oficio_init_done = 0;

static char *oficio_strdup(const char *s) {
    if (!s) s = "";
    size_t n = strlen(s);
    char *p = (char *)malloc(n + 1);
    if (p) memcpy(p, s, n + 1);
    return p;
}

static void oficio_tolower_str(const char *in, char *out, size_t cap) {
    size_t i = 0;
    if (!in) in = "";
    while (in[i] && i + 1 < cap) {
        char c = in[i];
        if (c >= 'A' && c <= 'Z') c = (char)(c - 'A' + 'a');
        out[i] = c;
        i++;
    }
    out[i] = '\0';
}

static void oficio_extraer_ext(const char *ruta, char *out, size_t cap) {
    const char *dot = ruta ? strrchr(ruta, '.') : NULL;
    if (!dot || dot[1] == '\0') {
        if (cap > 0) out[0] = '\0';
        return;
    }
    oficio_tolower_str(dot + 1, out, cap);
}

static void oficio_escribir_escapado_xml(FILE *fp, const char *s) {
    if (!fp || !s) return;
    for (const unsigned char *p = (const unsigned char *)s; *p; p++) {
        switch (*p) {
            case '&':  fputs("&amp;", fp); break;
            case '<':  fputs("&lt;", fp); break;
            case '>':  fputs("&gt;", fp); break;
            case '"':  fputs("&quot;", fp); break;
            case '\'': fputs("&apos;", fp); break;
            default:
                if (*p >= 32 || *p == '\n' || *p == '\t') fputc(*p, fp);
                break;
        }
    }
}

static void oficio_escribir_escapado_pdf(FILE *fp, const char *s) {
    if (!fp || !s) return;
    for (const unsigned char *p = (const unsigned char *)s; *p; p++) {
        unsigned char c = *p;
        if (c == '\\' || c == '(' || c == ')') {
            fputc('\\', fp);
            fputc(c, fp);
        } else if (c >= 32 && c < 127) {
            fputc(c, fp);
        } else if (c == 0xC3 && p[1]) {
            /* Mapeo basico UTF-8 acentuado comun a Latin-1 para fuentes PDF base */
            unsigned char n = (unsigned char)p[1];
            if (n == 0xA1) fputc(0xE1, fp);      /* a aguda */
            else if (n == 0xA9) fputc(0xE9, fp); /* e aguda */
            else if (n == 0xAD) fputc(0xED, fp); /* i aguda */
            else if (n == 0xB3) fputc(0xF3, fp); /* o aguda */
            else if (n == 0xBA) fputc(0xFA, fp); /* u aguda */
            else if (n == 0xB1) fputc(0xF1, fp); /* n tilde */
            else if (n == 0x81) fputc(0xC1, fp); /* A aguda */
            else if (n == 0x89) fputc(0xC9, fp); /* E aguda */
            else if (n == 0x8D) fputc(0xCD, fp); /* I aguda */
            else if (n == 0x93) fputc(0xD3, fp); /* O aguda */
            else if (n == 0x9A) fputc(0xDA, fp); /* U aguda */
            else if (n == 0x91) fputc(0xD1, fp); /* N tilde */
            else fputc('?', fp);
            p++;
        } else if (c == '\n' || c == '\r' || c == '\t') {
            fputc(' ', fp);
        }
    }
}

static void oficio_escribir_csv_campo(FILE *fp, const char *s) {
    if (!fp) return;
    if (!s) s = "";
    fputc('"', fp);
    for (const char *p = s; *p; p++) {
        if (*p == '"') fputs("\"\"", fp);
        else fputc(*p, fp);
    }
    fputc('"', fp);
}

static OficioDoc *oficio_doc_nuevo(const char *titulo) {
    OficioDoc *d = (OficioDoc *)calloc(1, sizeof(OficioDoc));
    if (!d) return NULL;
    d->titulo = oficio_strdup((titulo && titulo[0]) ? titulo : "Documento PJScript");
    d->num_bloques = 0;
    return d;
}

static int oficio_doc_titulo(OficioDoc *d, const char *texto) {
    if (!d || d->num_bloques >= OFICIO_MAX_BLOQUES) return 0;
    OficioBloque *b = &d->bloques[d->num_bloques++];
    memset(b, 0, sizeof(*b));
    b->tipo = OFICIO_BLOQUE_TITULO;
    b->texto = oficio_strdup(texto);
    return 1;
}

static int oficio_doc_parrafo(OficioDoc *d, const char *texto) {
    if (!d || d->num_bloques >= OFICIO_MAX_BLOQUES) return 0;
    OficioBloque *b = &d->bloques[d->num_bloques++];
    memset(b, 0, sizeof(*b));
    b->tipo = OFICIO_BLOQUE_PARRAFO;
    b->texto = oficio_strdup(texto);
    return 1;
}

static int oficio_doc_slide(OficioDoc *d, const char *titulo_slide, const char *cuerpo_slide) {
    if (!d || d->num_bloques >= OFICIO_MAX_BLOQUES) return 0;
    OficioBloque *b = &d->bloques[d->num_bloques++];
    memset(b, 0, sizeof(*b));
    b->tipo = OFICIO_BLOQUE_SLIDE;
    b->texto = oficio_strdup(titulo_slide);
    b->subtexto = oficio_strdup(cuerpo_slide);
    return 1;
}

static int oficio_doc_agregar_fila_tabla(OficioDoc *d, int idx_bloque, const char **cols, int ncols) {
    if (!d || idx_bloque < 0 || idx_bloque >= d->num_bloques) return 0;
    OficioBloque *b = &d->bloques[idx_bloque];
    if (b->tipo != OFICIO_BLOQUE_TABLA || b->filas >= OFICIO_MAX_FILAS) return 0;
    int r = b->filas++;
    int n = ncols < OFICIO_MAX_COLS ? ncols : OFICIO_MAX_COLS;
    if (n > b->cols) b->cols = n;
    for (int c = 0; c < n; c++) {
        b->celdas[r][c] = oficio_strdup(cols[c]);
    }
    return 1;
}

static int oficio_doc_tabla_nueva(OficioDoc *d, const char **cols, int ncols) {
    if (!d || d->num_bloques >= OFICIO_MAX_BLOQUES) return -1;
    int idx = d->num_bloques++;
    OficioBloque *b = &d->bloques[idx];
    memset(b, 0, sizeof(*b));
    b->tipo = OFICIO_BLOQUE_TABLA;
    b->filas = 0;
    b->cols = 0;
    if (cols && ncols > 0) {
        oficio_doc_agregar_fila_tabla(d, idx, cols, ncols);
    }
    return idx;
}

static void oficio_doc_liberar(OficioDoc *d) {
    if (!d) return;
    free(d->titulo);
    for (int i = 0; i < d->num_bloques; i++) {
        OficioBloque *b = &d->bloques[i];
        free(b->texto);
        free(b->subtexto);
        for (int r = 0; r < b->filas; r++) {
            for (int c = 0; c < b->cols; c++) {
                free(b->celdas[r][c]);
            }
        }
    }
    free(d);
}

/* --- Exportadores nativos --- */

static int oficio_exp_txt(const OficioDoc *doc, const char *ruta) {
    FILE *fp = fopen(ruta, "w");
    if (!fp) return 0;
    fprintf(fp, "%s\n", doc->titulo);
    fprintf(fp, "========================================\n\n");
    for (int i = 0; i < doc->num_bloques; i++) {
        const OficioBloque *b = &doc->bloques[i];
        if (b->tipo == OFICIO_BLOQUE_TITULO) {
            fprintf(fp, "\n# %s\n", b->texto ? b->texto : "");
        } else if (b->tipo == OFICIO_BLOQUE_PARRAFO) {
            fprintf(fp, "%s\n\n", b->texto ? b->texto : "");
        } else if (b->tipo == OFICIO_BLOQUE_SLIDE) {
            fprintf(fp, "[Diapositiva] %s\n%s\n\n",
                    b->texto ? b->texto : "",
                    b->subtexto ? b->subtexto : "");
        } else if (b->tipo == OFICIO_BLOQUE_TABLA) {
            for (int r = 0; r < b->filas; r++) {
                for (int c = 0; c < b->cols; c++) {
                    if (c > 0) fputs(" | ", fp);
                    fputs(b->celdas[r][c] ? b->celdas[r][c] : "", fp);
                }
                fputc('\n', fp);
            }
            fputc('\n', fp);
        }
    }
    fclose(fp);
    return 1;
}

static int oficio_exp_csv(const OficioDoc *doc, const char *ruta) {
    FILE *fp = fopen(ruta, "w");
    if (!fp) return 0;
    int wrote_table = 0;
    for (int i = 0; i < doc->num_bloques; i++) {
        const OficioBloque *b = &doc->bloques[i];
        if (b->tipo == OFICIO_BLOQUE_TABLA) {
            wrote_table = 1;
            for (int r = 0; r < b->filas; r++) {
                for (int c = 0; c < b->cols; c++) {
                    if (c > 0) fputc(',', fp);
                    oficio_escribir_csv_campo(fp, b->celdas[r][c]);
                }
                fputc('\n', fp);
            }
        }
    }
    if (!wrote_table) {
        oficio_escribir_csv_campo(fp, "Titulo");
        fputc(',', fp);
        oficio_escribir_csv_campo(fp, "Contenido");
        fputc('\n', fp);
        for (int i = 0; i < doc->num_bloques; i++) {
            const OficioBloque *b = &doc->bloques[i];
            const char *txt = b->texto ? b->texto : "";
            oficio_escribir_csv_campo(fp, doc->titulo);
            fputc(',', fp);
            oficio_escribir_csv_campo(fp, txt);
            fputc('\n', fp);
        }
    }
    fclose(fp);
    return 1;
}

static int oficio_exp_md(const OficioDoc *doc, const char *ruta) {
    FILE *fp = fopen(ruta, "w");
    if (!fp) return 0;
    fprintf(fp, "# %s\n\n", doc->titulo);
    for (int i = 0; i < doc->num_bloques; i++) {
        const OficioBloque *b = &doc->bloques[i];
        if (b->tipo == OFICIO_BLOQUE_TITULO) {
            fprintf(fp, "## %s\n\n", b->texto ? b->texto : "");
        } else if (b->tipo == OFICIO_BLOQUE_PARRAFO) {
            fprintf(fp, "%s\n\n", b->texto ? b->texto : "");
        } else if (b->tipo == OFICIO_BLOQUE_SLIDE) {
            fprintf(fp, "---\n### %s\n\n%s\n\n",
                    b->texto ? b->texto : "",
                    b->subtexto ? b->subtexto : "");
        } else if (b->tipo == OFICIO_BLOQUE_TABLA && b->filas > 0 && b->cols > 0) {
            for (int r = 0; r < b->filas; r++) {
                fputc('|', fp);
                for (int c = 0; c < b->cols; c++) {
                    fputc(' ', fp);
                    fputs(b->celdas[r][c] ? b->celdas[r][c] : "", fp);
                    fputs(" |", fp);
                }
                fputc('\n', fp);
                if (r == 0) {
                    fputc('|', fp);
                    for (int c = 0; c < b->cols; c++) fputs(" --- |", fp);
                    fputc('\n', fp);
                }
            }
            fputc('\n', fp);
        }
    }
    fclose(fp);
    return 1;
}

static int oficio_exp_html(const OficioDoc *doc, const char *ruta) {
    FILE *fp = fopen(ruta, "w");
    if (!fp) return 0;
    fputs("<!doctype html><html><head><meta charset=\"utf-8\"><title>", fp);
    oficio_escribir_escapado_xml(fp, doc->titulo);
    fputs("</title><style>body{font-family:sans-serif;max-width:860px;margin:2rem auto;padding:0 1rem;line-height:1.5}table{border-collapse:collapse;width:100%;margin:1rem 0}th,td{border:1px solid #888;padding:6px 10px}section.slide{border:1px solid #aaa;padding:1rem;margin:1rem 0;border-radius:6px}</style></head><body>\n<h1>", fp);
    oficio_escribir_escapado_xml(fp, doc->titulo);
    fputs("</h1>\n", fp);
    for (int i = 0; i < doc->num_bloques; i++) {
        const OficioBloque *b = &doc->bloques[i];
        if (b->tipo == OFICIO_BLOQUE_TITULO) {
            fputs("<h2>", fp);
            oficio_escribir_escapado_xml(fp, b->texto);
            fputs("</h2>\n", fp);
        } else if (b->tipo == OFICIO_BLOQUE_PARRAFO) {
            fputs("<p>", fp);
            oficio_escribir_escapado_xml(fp, b->texto);
            fputs("</p>\n", fp);
        } else if (b->tipo == OFICIO_BLOQUE_SLIDE) {
            fputs("<section class=\"slide\"><h3>", fp);
            oficio_escribir_escapado_xml(fp, b->texto);
            fputs("</h3><p>", fp);
            oficio_escribir_escapado_xml(fp, b->subtexto);
            fputs("</p></section>\n", fp);
        } else if (b->tipo == OFICIO_BLOQUE_TABLA) {
            fputs("<table>\n", fp);
            for (int r = 0; r < b->filas; r++) {
                fputs("<tr>", fp);
                const char *tag = (r == 0) ? "th" : "td";
                for (int c = 0; c < b->cols; c++) {
                    fprintf(fp, "<%s>", tag);
                    oficio_escribir_escapado_xml(fp, b->celdas[r][c]);
                    fprintf(fp, "</%s>", tag);
                }
                fputs("</tr>\n", fp);
            }
            fputs("</table>\n", fp);
        }
    }
    fputs("</body></html>\n", fp);
    fclose(fp);
    return 1;
}

static int oficio_exp_pdf(const OficioDoc *doc, const char *ruta) {
    /* Construye un PDF 1.4 valido con tabla xref exacta */
    char *stream_buf = (char *)malloc(16384);
    if (!stream_buf) return 0;
    size_t cap = 16384, len = 0;
    stream_buf[0] = '\0';

    #define PDF_APPEND(lit) do { \
        size_t _l = strlen(lit); \
        if (len + _l + 1 > cap) { cap = (cap + _l + 4096) * 2; stream_buf = (char *)realloc(stream_buf, cap); } \
        memcpy(stream_buf + len, (lit), _l + 1); len += _l; \
    } while (0)

    FILE *tmp = tmpfile();
    if (!tmp) { free(stream_buf); return 0; }

    fputs("BT\n/F1 16 Tf\n50 750 Td\n(", tmp);
    oficio_escribir_escapado_pdf(tmp, doc->titulo);
    fputs(") Tj\n/F1 11 Tf\n0 -28 Td\n", tmp);

    int line_count = 0;
    for (int i = 0; i < doc->num_bloques && line_count < 36; i++) {
        const OficioBloque *b = &doc->bloques[i];
        if (b->tipo == OFICIO_BLOQUE_TITULO) {
            fputs("/F1 13 Tf\n0 -18 Td\n(", tmp);
            oficio_escribir_escapado_pdf(tmp, b->texto);
            fputs(") Tj\n/F1 11 Tf\n0 -16 Td\n", tmp);
            line_count += 2;
        } else if (b->tipo == OFICIO_BLOQUE_PARRAFO) {
            fputs("(", tmp);
            oficio_escribir_escapado_pdf(tmp, b->texto);
            fputs(") Tj\n0 -16 Td\n", tmp);
            line_count++;
        } else if (b->tipo == OFICIO_BLOQUE_SLIDE) {
            fputs("[Slide] (", tmp);
            oficio_escribir_escapado_pdf(tmp, b->texto);
            fputs(" - ", tmp);
            oficio_escribir_escapado_pdf(tmp, b->subtexto);
            fputs(") Tj\n0 -16 Td\n", tmp);
            line_count++;
        } else if (b->tipo == OFICIO_BLOQUE_TABLA) {
            for (int r = 0; r < b->filas && line_count < 36; r++) {
                fputs("(", tmp);
                for (int c = 0; c < b->cols; c++) {
                    if (c > 0) fputs(" | ", tmp);
                    oficio_escribir_escapado_pdf(tmp, b->celdas[r][c]);
                }
                fputs(") Tj\n0 -15 Td\n", tmp);
                line_count++;
            }
        }
    }
    fputs("ET\n", tmp);

    long stream_len = ftell(tmp);
    rewind(tmp);
    char *content = (char *)malloc((size_t)stream_len + 1);
    if (!content) { fclose(tmp); free(stream_buf); return 0; }
    size_t rd = fread(content, 1, (size_t)stream_len, tmp);
    content[rd] = '\0';
    fclose(tmp);

    FILE *fp = fopen(ruta, "wb");
    if (!fp) { free(content); free(stream_buf); return 0; }

    long offsets[6] = {0};
    fputs("%PDF-1.4\n", fp);

    offsets[1] = ftell(fp);
    fputs("1 0 obj\n<< /Type /Catalog /Pages 2 0 R >>\nendobj\n", fp);

    offsets[2] = ftell(fp);
    fputs("2 0 obj\n<< /Type /Pages /Kids [3 0 R] /Count 1 >>\nendobj\n", fp);

    offsets[3] = ftell(fp);
    fputs("3 0 obj\n<< /Type /Page /Parent 2 0 R /MediaBox [0 0 612 792] /Contents 4 0 R /Resources << /Font << /F1 5 0 R >> >> >>\nendobj\n", fp);

    offsets[4] = ftell(fp);
    fprintf(fp, "4 0 obj\n<< /Length %zu >>\nstream\n%sendstream\nendobj\n", rd, content);

    offsets[5] = ftell(fp);
    fputs("5 0 obj\n<< /Type /Font /Subtype /Type1 /BaseFont /Helvetica >>\nendobj\n", fp);

    long xref_pos = ftell(fp);
    fputs("xref\n0 6\n0000000000 65535 f \n", fp);
    for (int k = 1; k <= 5; k++) {
        fprintf(fp, "%010ld 00000 n \n", offsets[k]);
    }
    fprintf(fp, "trailer\n<< /Size 6 /Root 1 0 R >>\nstartxref\n%ld\n%%%%EOF\n", xref_pos);

    fclose(fp);
    free(content);
    free(stream_buf);
    #undef PDF_APPEND
    return 1;
}













static int oficio_empaquetar_zip_o_carpeta(const char *dir_temp, const char *ruta_final, const char *fallback_ext) {
    char cmd[1024];
    int has_zip = (system("command -v zip >/dev/null 2>&1") == 0);
    if (has_zip) {
        char zip_tmp[512];
        snprintf(zip_tmp, sizeof(zip_tmp), "%s.zip", dir_temp);
        snprintf(cmd, sizeof(cmd), "cd \"%s\" && zip -qr \"%s\" . && mv \"%s\" \"%s\"",
                 dir_temp, zip_tmp, zip_tmp, ruta_final);
        if (system(cmd) == 0) {
            snprintf(cmd, sizeof(cmd), "rm -rf \"%s\"", dir_temp);
            system(cmd);
            return 1;
        }
    }
    /* Fallback directo: mover carpeta XML a <ruta_final>.<fallback_ext>.dir */
    char out_dir[512];
    snprintf(out_dir, sizeof(out_dir), "%s.%s.dir", ruta_final, fallback_ext);
    snprintf(cmd, sizeof(cmd), "rm -rf \"%s\" && mv \"%s\" \"%s\"", out_dir, dir_temp, out_dir);
    if (system(cmd) == 0) {
        fprintf(stderr, "[oficio] 'zip' no disponible: estructura XML guardada en %s\n", out_dir);
        return 1;
    }
    return 0;
}

static int oficio_exp_docx(const OficioDoc *doc, const char *ruta) {
    char tmp_dir[] = "/tmp/pj_docx_XXXXXX";
    if (!mkdtemp(tmp_dir)) {
        char local_dir[] = "./pj_docx_XXXXXX";
        if (!mkdtemp(local_dir)) return 0;
        snprintf(tmp_dir, sizeof(tmp_dir), "%s", local_dir);
    }

    char sub1[512], sub2[512], fp_path[512];
    snprintf(sub1, sizeof(sub1), "%s/_rels", tmp_dir);
    snprintf(sub2, sizeof(sub2), "%s/word", tmp_dir);
    mkdir(sub1, 0755);
    mkdir(sub2, 0755);

    snprintf(fp_path, sizeof(fp_path), "%s/[Content_Types].xml", tmp_dir);
    FILE *fp = fopen(fp_path, "w");
    if (!fp) return 0;
    fputs("<?xml version=\"1.0\" encoding=\"UTF-8\"?><Types xmlns=\"http://schemas.openxmlformats.org/package/2006/content-types\"><Default ContentType=\"application/vnd.openxmlformats-package.relationships+xml\" Extension=\"rels\"/><Default ContentType=\"application/xml\" Extension=\"xml\"/><Override ContentType=\"application/vnd.openxmlformats-officedocument.wordprocessingml.document.main+xml\" PartName=\"/word/document.xml\"/></Types>", fp);
    fclose(fp);

    snprintf(fp_path, sizeof(fp_path), "%s/_rels/.rels", tmp_dir);
    fp = fopen(fp_path, "w");
    if (!fp) return 0;
    fputs("<?xml version=\"1.0\" encoding=\"UTF-8\"?><Relationships xmlns=\"http://schemas.openxmlformats.org/package/2006/2006/relationships\"><Relationship Id=\"rId1\" Target=\"word/document.xml\" Type=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships/officeDocument\"/></Relationships>", fp);
    fclose(fp);

    snprintf(fp_path, sizeof(fp_path), "%s/word/document.xml", tmp_dir);
    fp = fopen(fp_path, "w");
    if (!fp) return 0;
    fputs("<?xml version=\"1.0\" encoding=\"UTF-8\"?><w:document xmlns:w=\"http://schemas.openxmlformats.org/wordprocessingml/2006/main\"><w:body>", fp);

    fputs("<w:p><w:r><w:t>", fp);
    oficio_escribir_escapado_xml(fp, doc->titulo);
    fputs("</w:t></w:r></w:p>", fp);

    for (int i = 0; i < doc->num_bloques; i++) {
        const OficioBloque *b = &doc->bloques[i];
        if (b->tipo == OFICIO_BLOQUE_TITULO || b->tipo == OFICIO_BLOQUE_PARRAFO) {
            fputs("<w:p><w:r><w:t>", fp);
            oficio_escribir_escapado_xml(fp, b->texto);
            fputs("</w:t></w:r></w:p>", fp);
        } else if (b->tipo == OFICIO_BLOQUE_SLIDE) {
            fputs("<w:p><w:r><w:t>", fp);
            oficio_escribir_escapado_xml(fp, b->texto);
            fputs(": ", fp);
            oficio_escribir_escapado_xml(fp, b->subtexto);
            fputs("</w:t></w:r></w:p>", fp);
        } else if (b->tipo == OFICIO_BLOQUE_TABLA) {
            fputs("<w:tbl>", fp);
            for (int r = 0; r < b->filas; r++) {
                fputs("<w:tr>", fp);
                for (int c = 0; c < b->cols; c++) {
                    fputs("<w:tc><w:p><w:r><w:t>", fp);
                    oficio_escribir_escapado_xml(fp, b->celdas[r][c]);
                    fputs("</w:t></w:r></w:p></w:tc>", fp);
                }
                fputs("</w:tr>", fp);
            }
            fputs("</w:tbl>", fp);
        }
    }
    fputs("</w:body></w:document>", fp);
    fclose(fp);

    return oficio_empaquetar_zip_o_carpeta(tmp_dir, ruta, "docx");
}

static int oficio_exp_pptx(const OficioDoc *doc, const char *ruta) {
    char tmp_dir[] = "/tmp/pj_pptx_XXXXXX";
    if (!mkdtemp(tmp_dir)) {
        char local_dir[] = "./pj_pptx_XXXXXX";
        if (!mkdtemp(local_dir)) return 0;
        snprintf(tmp_dir, sizeof(tmp_dir), "%s", local_dir);
    }

    char sub1[512], sub2[512], sub3[512], fp_path[512];
    snprintf(sub1, sizeof(sub1), "%s/_rels", tmp_dir);
    snprintf(sub2, sizeof(sub2), "%s/ppt", tmp_dir);
    snprintf(sub3, sizeof(sub3), "%s/ppt/slides", tmp_dir);
    mkdir(sub1, 0755);
    mkdir(sub2, 0755);
    mkdir(sub3, 0755);

    snprintf(fp_path, sizeof(fp_path), "%s/[Content_Types].xml", tmp_dir);
    FILE *fp = fopen(fp_path, "w");
    if (!fp) return 0;
    fputs("<?xml version=\"1.0\" encoding=\"UTF-8\"?><Types xmlns=\"http://schemas.openxmlformats.org/package/2006/content-types\"><Default ContentType=\"application/vnd.openxmlformats-package.relationships+xml\" Extension=\"rels\"/><Default ContentType=\"application/xml\" Extension=\"xml\"/><Override ContentType=\"application/vnd.openxmlformats-officedocument.presentationml.slide+xml\" PartName=\"/ppt/slides/slide1.xml\"/></Types>", fp);
    fclose(fp);

    snprintf(fp_path, sizeof(fp_path), "%s/_rels/.rels", tmp_dir);
    fp = fopen(fp_path, "w");
    if (!fp) return 0;
    fputs("<?xml version=\"1.0\" encoding=\"UTF-8\"?><Relationships xmlns=\"http://schemas.openxmlformats.org/package/2006/relationships\"><Relationship Id=\"rId1\" Target=\"ppt/slides/slide1.xml\" Type=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships/slide\"/></Relationships>", fp);
    fclose(fp);

    snprintf(fp_path, sizeof(fp_path), "%s/ppt/slides/slide1.xml", tmp_dir);
    fp = fopen(fp_path, "w");
    if (!fp) return 0;
    fputs("<?xml version=\"1.0\" encoding=\"UTF-8\"?><p:sld xmlns:a=\"http://schemas.openxmlformats.org/drawingml/2006/main\" xmlns:p=\"http://schemas.openxmlformats.org/presentationml/2006/main\"><p:cSld><p:spTree><p:sp><p:txBody><a:bodyPr/><a:p><a:r><a:t>", fp);
    oficio_escribir_escapado_xml(fp, doc->titulo);
    for (int i = 0; i < doc->num_bloques; i++) {
        const OficioBloque *b = &doc->bloques[i];
        fputs(" - ", fp);
        oficio_escribir_escapado_xml(fp, b->texto);
        if (b->subtexto) {
            fputs(": ", fp);
            oficio_escribir_escapado_xml(fp, b->subtexto);
        }
    }
    fputs("</a:t></a:p></p:txBody></p:sp></p:spTree></p:cSld></p:sld>", fp);
    fclose(fp);

    return oficio_empaquetar_zip_o_carpeta(tmp_dir, ruta, "pptx");
}

/* --- Registro extensible de formatos --- */

static int oficio_registrar(const char *ext, OficioExportFn fn) {
    if (!ext || !ext[0] || !fn) return 0;
    char norm[24];
    oficio_tolower_str(ext[0] == '.' ? ext + 1 : ext, norm, sizeof(norm));
    for (int i = 0; i < g_oficio_num_formatos; i++) {
        if (strcmp(g_oficio_formatos[i].ext, norm) == 0) {
            g_oficio_formatos[i].fn = fn;
            g_oficio_formatos[i].activo = 1;
            return 1;
        }
    }
    if (g_oficio_num_formatos >= OFICIO_MAX_FORMATOS) return 0;
    snprintf(g_oficio_formatos[g_oficio_num_formatos].ext, sizeof(g_oficio_formatos[0].ext), "%s", norm);
    g_oficio_formatos[g_oficio_num_formatos].fn = fn;
    g_oficio_formatos[g_oficio_num_formatos].activo = 1;
    g_oficio_num_formatos++;
    return 1;
}

static void oficio_init_formatos(void) {
    if (g_oficio_init_done) return;
    g_oficio_init_done = 1;
    oficio_registrar("txt", oficio_exp_txt);
    oficio_registrar("csv", oficio_exp_csv);
    oficio_registrar("md", oficio_exp_md);
    oficio_registrar("markdown", oficio_exp_md);
    oficio_registrar("html", oficio_exp_html);
    oficio_registrar("htm", oficio_exp_html);
    oficio_registrar("pdf", oficio_exp_pdf);
    oficio_registrar("docx", oficio_exp_docx);
    oficio_registrar("pptx", oficio_exp_pptx);
}

static int oficio_exportar_formato(const OficioDoc *doc, const char *formato, const char *ruta) {
    if (!doc || !ruta || !ruta[0]) return 0;
    oficio_init_formatos();
    char ext[24];
    if (formato && formato[0]) {
        oficio_tolower_str(formato[0] == '.' ? formato + 1 : formato, ext, sizeof(ext));
    } else {
        oficio_extraer_ext(ruta, ext, sizeof(ext));
    }
    for (int i = 0; i < g_oficio_num_formatos; i++) {
        if (g_oficio_formatos[i].activo && strcmp(g_oficio_formatos[i].ext, ext) == 0) {
            return g_oficio_formatos[i].fn(doc, ruta);
        }
    }
    return 0;
}

static int oficio_exportar(const OficioDoc *doc, const char *ruta) {
    return oficio_exportar_formato(doc, NULL, ruta);
}

#endif
