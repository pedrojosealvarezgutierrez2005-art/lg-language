/* =====================================================================
 * LG / PJScript - Modulo "nivel 9" (lg_nivel9.h)
 * Se incluye en lg.c despues de lg_nivel8.h, antes de llamar_funcion().
 * Motores propios, en C, sin lenguajes ni bibliotecas externas:
 *   - Pipelines con el operador |> (pasa el valor izquierdo como primer
 *     argumento de la llamada de la derecha).
 *   - Tipo nativo ADN: secuencia, transcripcion a ARN, traduccion a
 *     proteina con tabla de codones, codones y mutacion.
 * ===================================================================== */
#ifndef LG_NIVEL9_H
#define LG_NIVEL9_H

/* ---------------------------------------------------------------------
 * 1) Pipelines: valor |> funcion(args) equivale a funcion(valor, args)
 * ------------------------------------------------------------------- */

/* Se ejecuta cuando el analizador ya consumio el operador |>.
 * Toma el valor de la izquierda, lo guarda en la variable temporal
 * "__lg_pipe", construye una llamada sintetica "funcion(__lg_pipe, args)"
 * y deja que llamar_funcion() la evalue con las reglas normales.
 * Despues restaura el puntero real de lectura. */
static Valor lg9_pipeline_etapa(Valor izquierda, int linea) {
    char nombre[32];
    const char *q;
    const char *ini_args = NULL;
    const char *fin_args = NULL;
    const char *despues;
    char *args = NULL;
    char *llamada = NULL;
    size_t largo_args = 0;
    Valor r;

    sp();
    if (!(isalpha((unsigned char)*p) || *p == '_')) {
        error_suave("pipeline: se esperaba una funcion despues de |>", linea);
        return val_num(0);
    }
    leer_nombre(nombre);
    sp();
    q = p;
    if (*q == '(') {
        int d = 0;
        char quote = 0;
        q++;
        ini_args = q;
        while (*q) {
            char ch = *q;
            if (quote) {
                if (ch == '\\' && q[1]) q++;
                else if (ch == quote) quote = 0;
            } else if (ch == '"' || ch == '\'') {
                quote = ch;
            } else if (ch == '(') {
                d++;
            } else if (ch == ')') {
                if (d == 0) {
                    fin_args = q;
                    q++;
                    break;
                }
                d--;
            }
            q++;
        }
        if (!fin_args) {
            error_suave("pipeline: falta ')' en la llamada", linea);
            return val_num(0);
        }
        despues = q;
    } else {
        despues = p;
    }

    if (ini_args && fin_args) {
        while (ini_args < fin_args && (*ini_args == ' ' || *ini_args == '\t')) ini_args++;
        while (fin_args > ini_args && (fin_args[-1] == ' ' || fin_args[-1] == '\t')) fin_args--;
        largo_args = (size_t)(fin_args - ini_args);
        if (largo_args > 0) {
            args = (char *)malloc(largo_args + 1);
            if (!args) {
                error_suave("pipeline: sin memoria", linea);
                return val_num(0);
            }
            memcpy(args, ini_args, largo_args);
            args[largo_args] = 0;
        }
    }

    set_var("__lg_pipe", val_copy(izquierda));

    {
        size_t n = strlen(nombre) + strlen("__lg_pipe") + largo_args + 8;
        llamada = (char *)malloc(n);
        if (!llamada) {
            free(args);
            error_suave("pipeline: sin memoria", linea);
            return val_num(0);
        }
        if (largo_args > 0) snprintf(llamada, n, "(__lg_pipe, %s)", args);
        else snprintf(llamada, n, "(__lg_pipe)");
    }

    {
        char *p_real = (char *)despues;
        p = llamada;
        r = llamar_funcion(nombre, linea);
        p = p_real;
    }

    free(args);
    free(llamada);
    return r;
}

/* ---------------------------------------------------------------------
 * 2) Tipo ADN nativo y utilidades de biologia molecular
 * ------------------------------------------------------------------- */

static Valor lg9_val_adn(const char *bases) {
    Valor v = val_str(bases ? bases : "");
    v.tipo = T_ADN;
    return v;
}

static int lg9_base_es_valida(char c) {
    return c == 'A' || c == 'C' || c == 'G' || c == 'T';
}

/* Convierte un argumento texto de una sola base a mayuscula valida. */
static int lg9_base_valor(Valor v, char *out) {
    char c;
    if (v.tipo != T_STR || !v.str || strlen(v.str) != 1) return 0;
    c = (char)toupper((unsigned char)v.str[0]);
    if (!lg9_base_es_valida(c)) return 0;
    *out = c;
    return 1;
}

static int lg9_entero_valor(Valor v, int *out) {
    if (v.tipo != T_NUM || (double)(int)v.num != v.num) return 0;
    *out = (int)v.num;
    return 1;
}

/* Comprueba una secuencia ADN (sin U) o ARN (con U). */
static int lg9_secuencia_valida(const char *s, int permitir_u) {
    for (; *s; s++) {
        char c = (char)toupper((unsigned char)*s);
        if (c == 'A' || c == 'C' || c == 'G' || c == 'T') continue;
        if (permitir_u && c == 'U') continue;
        return 0;
    }
    return 1;
}

/* Transcripcion ADN -> ARN: A->U, T->A, G->C, C->G. */
static char *lg9_arn_desde_adn(const char *bases) {
    size_t n = strlen(bases), i;
    char *out = (char *)malloc(n + 1);
    if (!out) return NULL;
    for (i = 0; i < n; i++) {
        switch (bases[i]) {
            case 'A': out[i] = 'U'; break;
            case 'T': out[i] = 'A'; break;
            case 'G': out[i] = 'C'; break;
            case 'C': out[i] = 'G'; break;
            default: out[i] = 'N'; break;
        }
    }
    out[n] = 0;
    return out;
}

/* Indice 0..63 de un codon: A=0, C=1, G=2, T=3 (base mayor a menor). */
static int lg9_codon_indice(char a, char b, char c) {
    char s[3];
    int i, v = 0;
    s[0] = a;
    s[1] = b;
    s[2] = c;
    for (i = 0; i < 3; i++) {
        int d;
        switch (s[i]) {
            case 'A': d = 0; break;
            case 'C': d = 1; break;
            case 'G': d = 2; break;
            case 'T': d = 3; break;
            default: return -1;
        }
        v = v * 4 + d;
    }
    return v;
}

/* Tabla de codones (64): AAA..TTT en orden A,C,G,T.
 * Cadena: KNKN TTTT RSRS IIMI QHQH PPPP RRRR LLLL
 *         EDED AAAA GGGG VVVV *Y*Y SSSS *CWC LFLF */
static const char *lg9_tabla_codones =
    "KNKNTTTTRSRSIIMIQHQHPPPPRRRRLLLL"
    "EDEDAAAAGGGGVVVV*Y*YSSSS*CWCLFLF";

/* Traduccion de ARN/ADN a proteina (letras de aminoacidos).
 * Se detiene en el primer codon de parada (*). Si es_arn=1 convierte U->T. */
static char *lg9_proteina(const char *secuencia, int es_arn) {
    size_t n = strlen(secuencia), i, o = 0;
    char *norm = (char *)malloc(n + 1);
    char *prot = (char *)malloc(n / 3 + 1);
    if (!norm || !prot) {
        free(norm);
        free(prot);
        return NULL;
    }
    for (i = 0; i < n; i++) {
        char c = (char)toupper((unsigned char)secuencia[i]);
        if (es_arn && c == 'U') c = 'T';
        norm[i] = c;
    }
    norm[n] = 0;
    for (i = 0; i + 2 < n; i += 3) {
        int idx = lg9_codon_indice(norm[i], norm[i + 1], norm[i + 2]);
        if (idx < 0) {
            free(norm);
            free(prot);
            return NULL;
        }
        if (lg9_tabla_codones[idx] == '*') break;
        prot[o++] = lg9_tabla_codones[idx];
    }
    prot[o] = 0;
    free(norm);
    return prot;
}

static Valor lg9_lista_vacia(void) {
    Valor v = val_num(0);
    v.tipo = T_LISTA;
    v.tam_lista = 0;
    v.lista = NULL;
    return v;
}

/* ---------------------------------------------------------------------
 * 3) Analizador de argumentos con nombres opcionales
 *    Ejemplo: mutar(adn, posicion: 3, base: "C")
 * ------------------------------------------------------------------- */
static int lg9_parse_args(Valor *args, char nombres[][32], int max, int *n_out) {
    int n = 0;
    sp();
    if (*p != '(') {
        *n_out = 0;
        return 1;
    }
    p++;
    for (;;) {
        sp();
        if (*p == ')' || *p == '\0') break;
        if (n < max) nombres[n][0] = 0;
        {
            char *q = p;
            if (isalpha((unsigned char)*q) || *q == '_') {
                char ident[32];
                int i = 0;
                while ((isalnum((unsigned char)*q) || *q == '_') && i < 31) ident[i++] = *q++;
                ident[i] = 0;
                while (*q == ' ' || *q == '\t') q++;
                if (*q == ':' && q[1] != '=') {
                    p = q + 1;
                    sp();
                    if (n < max) snprintf(nombres[n], 32, "%s", ident);
                }
            }
        }
        {
            Valor v = expr();
            if (n < max) args[n++] = v;
            else val_free(v);
        }
        sp();
        if (*p == ',') {
            p++;
            continue;
        }
        break;
    }
    if (*p == ')') p++;
    *n_out = n;
    return 1;
}

/* ---------------------------------------------------------------------
 * 4) Despachador de funciones ADN para PJScript
 * ------------------------------------------------------------------- */
static Valor lg_nivel9_dispatch(const char *fn, int *manejado, int linea) {
    static const char *nombres_fn[] = {
        "secuencia_adn", "es_adn", "longitud_bases", "transcribir",
        "traducir", "proteina", "mutar", "codones"
    };
    Valor a[8];
    char nombres_arg[8][32];
    int n = 0;
    Valor r = val_num(0);
    int conocido = 0;
    size_t k;

    *manejado = 0;
    for (k = 0; k < sizeof(nombres_fn) / sizeof(nombres_fn[0]); k++)
        if (!strcmp(fn, nombres_fn[k])) { conocido = 1; break; }
    if (!conocido) return val_num(0);
    *manejado = 1;
    for (k = 0; k < 8; k++) nombres_arg[k][0] = 0;
    lg9_parse_args(a, nombres_arg, 8, &n);

    if (!strcmp(fn, "secuencia_adn")) {
        const char *err = NULL;
        char *norm = NULL;
        if (n < 1 || a[0].tipo != T_STR) err = "secuencia_adn requiere texto";
        else {
            const char *src = a[0].str ? a[0].str : "";
            size_t len = strlen(src), i;
            if (len > 1000000) err = "secuencia_adn: secuencia demasiado larga (max 1000000)";
            else {
                norm = (char *)malloc(len + 1);
                if (!norm) err = "secuencia_adn: sin memoria";
                else {
                    for (i = 0; i < len; i++) {
                        char c = (char)toupper((unsigned char)src[i]);
                        if (!lg9_base_es_valida(c)) { err = "secuencia_adn: solo se permiten A, C, G y T"; break; }
                        norm[i] = c;
                    }
                    if (!err) {
                        norm[len] = 0;
                        r = lg9_val_adn(norm);
                    }
                }
            }
        }
        free(norm);
        if (err) {
            lg_ext_liberar(a, n);
            error_suave(err, linea);
            return lg9_val_adn("");
        }
    } else if (!strcmp(fn, "es_adn")) {
        r = val_num(n >= 1 && a[0].tipo == T_ADN ? 1 : 0);
    } else if (!strcmp(fn, "longitud_bases")) {
        const char *err = NULL;
        if (n < 1 || a[0].tipo != T_ADN) err = "longitud_bases requiere una secuencia de ADN";
        else r = val_num((double)strlen(a[0].str ? a[0].str : ""));
        if (err) {
            lg_ext_liberar(a, n);
            error_suave(err, linea);
            return val_num(0);
        }
    } else if (!strcmp(fn, "transcribir")) {
        const char *err = NULL;
        char *arn = NULL;
        if (n < 1 || a[0].tipo != T_ADN) err = "transcribir requiere una secuencia de ADN";
        else {
            arn = lg9_arn_desde_adn(a[0].str ? a[0].str : "");
            if (!arn) err = "transcribir: sin memoria";
            else { r = val_str(arn); free(arn); }
        }
        if (err) {
            lg_ext_liberar(a, n);
            error_suave(err, linea);
            return val_str("");
        }
    } else if (!strcmp(fn, "traducir") || !strcmp(fn, "proteina")) {
        const char *err = NULL;
        if (n < 1 || (a[0].tipo != T_ADN && a[0].tipo != T_STR)) {
            err = "traducir requiere ADN o texto de ARN";
        } else {
            const char *sec = a[0].str ? a[0].str : "";
            int es_arn = (a[0].tipo == T_STR);
            if (es_arn && !lg9_secuencia_valida(sec, 1)) {
                err = "traducir: la secuencia ARN solo admite A, C, G y U";
            } else if (!es_arn && !lg9_secuencia_valida(sec, 0)) {
                err = "traducir: la secuencia ADN solo admite A, C, G y T";
            } else {
                char *prot = lg9_proteina(sec, es_arn);
                if (!prot) err = "traducir: sin memoria";
                else { r = val_str(prot); free(prot); }
            }
        }
        if (err) {
            lg_ext_liberar(a, n);
            error_suave(err, linea);
            return val_str("");
        }
    } else if (!strcmp(fn, "mutar")) {
        const char *err = NULL;
        int pos = 0, pos_set = 0, base_set = 0, i;
        char nueva = 0;
        if (n < 1 || a[0].tipo != T_ADN) {
            err = "mutar requiere una secuencia de ADN";
        } else {
            for (i = 1; i < n && !err; i++) {
                if (!strcmp(nombres_arg[i], "posicion")) {
                    if (!lg9_entero_valor(a[i], &pos)) err = "mutar: posicion debe ser un entero";
                    else pos_set = 1;
                } else if (!strcmp(nombres_arg[i], "base")) {
                    if (!lg9_base_valor(a[i], &nueva)) err = "mutar: base debe ser A, C, G o T";
                    else base_set = 1;
                } else if (nombres_arg[i][0] == 0) {
                    if (!pos_set && lg9_entero_valor(a[i], &pos)) pos_set = 1;
                    else if (!base_set && lg9_base_valor(a[i], &nueva)) base_set = 1;
                    else err = "mutar: argumento posicional no valido";
                } else {
                    err = "mutar: argumento con nombre desconocido";
                }
            }
            if (!err && (!pos_set || !base_set)) err = "mutar requiere posicion y base";
            if (!err) {
                const char *bases = a[0].str ? a[0].str : "";
                if (pos < 0 || (size_t)pos >= strlen(bases)) {
                    err = "mutar: posicion fuera de rango";
                } else {
                    char *out = strdup(bases);
                    if (!out) err = "mutar: sin memoria";
                    else {
                        out[pos] = nueva;
                        r = lg9_val_adn(out);
                        free(out);
                    }
                }
            }
        }
        if (err) {
            lg_ext_liberar(a, n);
            error_suave(err, linea);
            return lg9_val_adn("");
        }
    } else if (!strcmp(fn, "codones")) {
        const char *err = NULL;
        if (n < 1 || a[0].tipo != T_ADN) {
            err = "codones requiere una secuencia de ADN";
            r = lg9_lista_vacia();
        } else {
            const char *bases = a[0].str ? a[0].str : "";
            size_t len = strlen(bases), nc = len / 3, j;
            Valor lista = lg9_lista_vacia();
            lista.tam_lista = (int)nc;
            lista.lista = nc > 0 ? (Valor *)lg_gc_malloc(nc * sizeof(Valor)) : NULL;
            if (nc > 0 && !lista.lista) {
                err = "codones: sin memoria";
                r = lg9_lista_vacia();
            } else {
                for (j = 0; j < nc; j++) {
                    char tri[4];
                    tri[0] = bases[j * 3];
                    tri[1] = bases[j * 3 + 1];
                    tri[2] = bases[j * 3 + 2];
                    tri[3] = 0;
                    lista.lista[j] = val_str(tri);
                }
                r = lista;
            }
        }
        if (err) {
            lg_ext_liberar(a, n);
            error_suave(err, linea);
            return lg9_lista_vacia();
        }
    }

    lg_ext_liberar(a, n);
    return r;
}

#endif /* LG_NIVEL9_H */
