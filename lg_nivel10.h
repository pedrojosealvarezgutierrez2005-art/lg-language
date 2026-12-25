#define LG_COPY_STR(dst,src) do { size_t _lgcl=strlen(src); if (_lgcl >= sizeof(dst)) _lgcl = sizeof(dst)-1; memcpy(dst, src, _lgcl); (dst)[_lgcl]=0; } while(0)
#pragma GCC diagnostic ignored "-Wunused-function"
/* =====================================================================
 * LG / PJScript - Modulo "nivel 10" (lg_nivel10.h)
 * Se incluye en lg.c despues de lg_nivel9.h, antes de llamar_funcion().
 * Motores propios, en C, sin lenguajes ni bibliotecas externas:
 *   - Memoria viva (metadatos de ciclo de vida, compresion LZ, cifrado
 *     autenticado ChaCha20-Poly1305, expiracion por tiempo).
 *   - Backend cuantico con contrato QPU y teleportacion simulada.
 *   - Planificador multi-realidad (CPU, GPU, QPU simulada, borde, nube).
 *   - Programacion reversible con journal de valores.
 *   - Fisica nativa (cuerpos, gravedad, relatividad, termodinamica).
 *   - Aprendizaje local y privado de patrones.
 * ===================================================================== */
#ifndef LG_NIVEL10_H
#define LG_NIVEL10_H

#include <time.h>

#define LG10_MAX_VIVOS 32
#define LG10_MAX_PASOS 256
#define LG10_MAX_PATRONES 32

typedef struct {
    int usado;
    char *datos;
    size_t tam;
    int cifrado;
    int comprimido;
    int sensible;
    char politica[32];
    double vida;
    time_t creado;
    unsigned long accesos;
    size_t bytes_original;
    size_t bytes_guardado;
    uint8_t clave[32];
    int tiene_clave;
    char huella[65];
} Lg10Vivo;

typedef struct {
    char variable[32];
    Valor anterior;
    char hash[65];
    unsigned long paso;
} Lg10Paso;

typedef struct {
    char nombre[64];
    char sugerencia[128];
    unsigned long usos;
} Lg10Patron;

static Lg10Vivo lg10_vivos[LG10_MAX_VIVOS];
static Lg10Paso lg10_journal[LG10_MAX_PASOS];
static int lg10_jn = 0;
static unsigned long lg10_paso = 0;
static Lg10Patron lg10_patrones[LG10_MAX_PATRONES];
static int lg10_npatrones = 0;
static char lg10_estilo[64] = "local";
static int lg10_init_done = 0;

/* --------------------------------------------------------------------- */
/* Utilidades comunes                                                     */
/* --------------------------------------------------------------------- */

static void lg10_init(void) {
    if (lg10_init_done) return;
    memset(lg10_vivos, 0, sizeof(lg10_vivos));
    memset(lg10_journal, 0, sizeof(lg10_journal));
    memset(lg10_patrones, 0, sizeof(lg10_patrones));
    snprintf(lg10_estilo, sizeof(lg10_estilo), "%s", "local");
    lg10_init_done = 1;
}

static int lg10_dict_get(Valor dict, const char *clave, Valor *out) {
    if (dict.tipo != T_DICT || !out) return 0;
    int idx = buscar_clave_dict(&dict, clave);
    if (idx < 0) return 0;
    *out = dict.dict_vals[idx];
    return 1;
}

static Valor lg10_dict(char **claves, Valor *vals, int n) {
    Valor d = val_dict(claves, vals, n);
    for (int i = 0; i < n; i++) val_free(vals[i]);
    return d;
}

static Valor lg10_lista(Valor *vals, int n) {
    Valor v = lg9_lista_vacia();
    v.tam_lista = n;
    v.lista = n > 0 ? (Valor *)lg_gc_malloc((size_t)n * sizeof(Valor)) : NULL;
    if (n > 0 && !v.lista) { v.tam_lista = 0; return v; }
    for (int i = 0; i < n; i++) v.lista[i] = val_copy(vals[i]);
    for (int i = 0; i < n; i++) val_free(vals[i]);
    return v;
}

static int lg10_entero(Valor v, int *out) {
    return lg9_entero_valor(v, out);
}

static double lg10_a_double(Valor v, int *ok) {
    if (ok) *ok = 0;
    if (v.tipo != T_NUM) return 0.0;
    if (ok) *ok = 1;
    return v.num;
}

static int lg10_vec3(Valor v, double out[3]) {
    if (v.tipo != T_LISTA || v.tam_lista != 3) return 0;
    for (int i = 0; i < 3; i++) {
        if (v.lista[i].tipo != T_NUM) return 0;
        out[i] = v.lista[i].num;
    }
    return 1;
}

static Valor lg10_vec3_val(double v[3]) {
    Valor items[3];
    for (int i = 0; i < 3; i++) items[i] = val_num(v[i]);
    return lg10_lista(items, 3);
}

/* --------------------------------------------------------------------- */
/* Memoria viva                                                           */
/* --------------------------------------------------------------------- */

static int lg10_vivo_reconstruir(Lg10Vivo *v, char **out, size_t *nout) {
    if (!v || !v->usado || !out) return 0;
    size_t n = v->tam;
    unsigned char *buf = (unsigned char *)malloc(n ? n : 1);
    if (!buf) return 0;
    if (v->cifrado) {
        if (n < 28) { free(buf); return 0; }
        size_t ctlen = n - 28;
        unsigned char *pt = (unsigned char *)malloc(ctlen ? ctlen : 1);
        if (!pt) { free(buf); return 0; }
        int ok = lgc_aead_open(v->clave, (const unsigned char *)v->datos, NULL, 0,
                               (const unsigned char *)v->datos + 12, ctlen, pt,
                               (const unsigned char *)v->datos + 12 + ctlen);
        if (!ok) { free(pt); free(buf); return 0; }
        free(buf);
        buf = pt;
        n = ctlen;
    } else {
        memcpy(buf, v->datos, n);
    }
    if (v->comprimido) {
        int nout2 = 0;
        unsigned char *dec = lg7_lz_descomprimir(buf, (int)n, &nout2);
        free(buf);
        if (!dec) return 0;
        buf = dec;
        n = (size_t)nout2;
    }
    char *z = (char *)malloc(n + 1);
    if (!z) { free(buf); return 0; }
    memcpy(z, buf, n);
    z[n] = 0;
    free(buf);
    *out = z;
    if (nout) *nout = n;
    return 1;
}

static int lg10_vivo_comprimir(Lg10Vivo *v) {
    if (!v || !v->usado || v->comprimido) return 1;
    int n = (int)v->tam;
    int ncomp = 0;
    unsigned char *comp = lg7_lz_comprimir((const unsigned char *)(v->datos ? v->datos : ""), n, &ncomp);
    if (!comp) return 0;
    if (ncomp >= n) { free(comp); return 1; }
    if (v->datos) { lg_wipe(v->datos, v->tam); free(v->datos); }
    v->datos = (char *)comp;
    v->tam = (size_t)ncomp;
    v->comprimido = 1;
    v->bytes_guardado = v->tam;
    return 1;
}

static int lg10_vivo_cifrar(Lg10Vivo *v) {
    if (!v || !v->usado || v->cifrado) return 1;
    size_t n = v->tam;
    size_t total = 12 + n + 16;
    unsigned char *pkt = (unsigned char *)malloc(total ? total : 28);
    if (!pkt) return 0;
    if (!lgc_aleatorio(pkt, 12)) { free(pkt); return 0; }
    if (!v->tiene_clave) {
        if (!lgc_aleatorio(v->clave, 32)) { free(pkt); return 0; }
        v->tiene_clave = 1;
    }
    unsigned char *ct = pkt + 12;
    unsigned char *tag = ct + n;
    lgc_aead_seal(v->clave, pkt, NULL, 0, (const unsigned char *)(v->datos ? v->datos : ""), n, ct, tag);
    if (v->datos) { lg_wipe(v->datos, v->tam); free(v->datos); }
    v->datos = (char *)pkt;
    v->tam = total;
    v->cifrado = 1;
    v->bytes_guardado = v->tam;
    return 1;
}

static int lg10_vivo_optimizar(Lg10Vivo *v) {
    if (!v || !v->usado) return 0;
    char *plain = NULL;
    size_t pn = 0;
    if (!lg10_vivo_reconstruir(v, &plain, &pn)) return 0;
    if (v->datos) { lg_wipe(v->datos, v->tam); free(v->datos); }
    v->datos = plain;
    v->tam = pn;
    v->cifrado = 0;
    v->comprimido = 0;
    v->bytes_guardado = pn;
    int do_comp = 0, do_cif = 0;
    if (v->sensible) { do_comp = 1; do_cif = 1; }
    if (strstr(v->politica, "cifrar")) do_cif = 1;
    if (strstr(v->politica, "comprimir")) do_comp = 1;
    if (!strcmp(v->politica, "auto")) do_comp = 1;
    if (do_comp) lg10_vivo_comprimir(v);
    if (do_cif) { if (!lg10_vivo_cifrar(v)) return 0; }
    v->bytes_guardado = v->tam;
    return 1;
}

static int lg10_vivo_validar(Lg10Vivo *v) {
    if (!v || !v->usado) return 0;
    char *plain = NULL;
    size_t pn = 0;
    if (!lg10_vivo_reconstruir(v, &plain, &pn)) return 0;
    char hash[65];
    lg_sha256_hex(plain ? plain : "", hash);
    int ok = !strcmp(hash, v->huella);
    free(plain);
    return ok;
}

static Valor lg10_dato_vivo(int n, Valor *a, char nombres_arg[][32], int linea) {
    lg10_init();
    if (n < 1 || a[0].tipo != T_STR) {
        lg_ext_liberar(a, n);
        error_suave("dato_vivo requiere texto", linea);
        return val_num(-1);
    }
    const char *texto = a[0].str ? a[0].str : "";
    char sensibilidad[32];
    char politica[32];
    snprintf(sensibilidad, sizeof(sensibilidad), "%s", "publica");
    snprintf(politica, sizeof(politica), "%s", "auto");
    double vida = 0.0;
    int sens_set = 0, pol_set = 0, vida_set = 0;
    const char *err = NULL;
    for (int i = 1; i < n && !err; i++) {
        if (!strcmp(nombres_arg[i], "sensibilidad")) {
            if (a[i].tipo != T_STR) err = "dato_vivo: sensibilidad debe ser texto";
            else { snprintf(sensibilidad, sizeof(sensibilidad), "%s", a[i].str ? a[i].str : ""); sens_set = 1; }
        } else if (!strcmp(nombres_arg[i], "politica")) {
            if (a[i].tipo != T_STR) err = "dato_vivo: politica debe ser texto";
            else { snprintf(politica, sizeof(politica), "%s", a[i].str ? a[i].str : ""); pol_set = 1; }
        } else if (!strcmp(nombres_arg[i], "vida")) {
            int iv = 0;
            if (!lg10_entero(a[i], &iv) || iv < 0) err = "dato_vivo: vida debe ser un entero no negativo";
            else { vida = (double)iv; vida_set = 1; }
        } else if (nombres_arg[i][0] == 0) {
            if (!sens_set && a[i].tipo == T_STR) { snprintf(sensibilidad, sizeof(sensibilidad), "%s", a[i].str ? a[i].str : ""); sens_set = 1; }
            else if (!pol_set && a[i].tipo == T_STR) { snprintf(politica, sizeof(politica), "%s", a[i].str ? a[i].str : ""); pol_set = 1; }
            else if (!vida_set && a[i].tipo == T_NUM) {
                int iv = (int)a[i].num;
                if ((double)iv != a[i].num || iv < 0) err = "dato_vivo: vida debe ser un entero no negativo";
                else { vida = (double)iv; vida_set = 1; }
            } else err = "dato_vivo: argumento posicional no valido";
        } else err = "dato_vivo: argumento con nombre desconocido";
    }
    if (err) {
        lg_ext_liberar(a, n);
        error_suave(err, linea);
        return val_num(-1);
    }
    int id = -1;
    for (int i = 0; i < LG10_MAX_VIVOS; i++) if (!lg10_vivos[i].usado) { id = i; break; }
    if (id < 0) {
        lg_ext_liberar(a, n);
        error_suave("dato_vivo: no hay espacio para mas datos vivos (max 32)", linea);
        return val_num(-1);
    }
    Lg10Vivo *v = &lg10_vivos[id];
    memset(v, 0, sizeof(*v));
    v->usado = 1;
    v->datos = strdup(texto ? texto : "");
    v->tam = strlen(texto ? texto : "");
    v->sensible = !strcmp(sensibilidad, "privada") || !strcmp(sensibilidad, "sensible");
    snprintf(v->politica, sizeof(v->politica), "%s", politica);
    v->vida = vida;
    v->creado = time(NULL);
    v->accesos = 0;
    v->bytes_original = v->tam;
    v->bytes_guardado = v->tam;
    v->tiene_clave = 0;
    lg_sha256_hex(texto ? texto : "", v->huella);
    lg_ext_liberar(a, n);
    return val_num(id);
}

static Valor lg10_vivo_leer(int id, int linea) {
    lg10_init();
    if (id < 0 || id >= LG10_MAX_VIVOS || !lg10_vivos[id].usado) {
        error_suave("vivo_leer: id invalido", linea);
        return val_str("");
    }
    Lg10Vivo *v = &lg10_vivos[id];
    char *plain = NULL;
    size_t pn = 0;
    if (!lg10_vivo_reconstruir(v, &plain, &pn)) {
        error_suave("vivo_leer: datos danados o clave incorrecta", linea);
        return val_str("");
    }
    if (v->datos) { lg_wipe(v->datos, v->tam); free(v->datos); }
    v->datos = plain;
    v->tam = pn;
    v->cifrado = 0;
    v->comprimido = 0;
    v->bytes_guardado = pn;
    v->accesos++;
    return val_str(plain ? plain : "");
}

static Valor lg10_vivo_estado(int id, int linea) {
    lg10_init();
    if (id < 0 || id >= LG10_MAX_VIVOS || !lg10_vivos[id].usado) {
        error_suave("vivo_estado: id invalido", linea);
        return val_num(-1);
    }
    Lg10Vivo *v = &lg10_vivos[id];
    lg10_vivo_optimizar(v);
    const char *fase = v->accesos >= 2 ? "caliente" : (v->accesos == 1 ? "tibia" : "fria");
    char *claves[13] = { "id", "accesos", "sensible", "politica", "cifrado", "comprimido",
                         "fase", "bytes_original", "bytes_guardado", "bytes_ahorrados",
                         "vida", "huella", "integridad" };
    Valor vals[13];
    vals[0] = val_num(id);
    vals[1] = val_num((double)v->accesos);
    vals[2] = val_num(v->sensible ? 1 : 0);
    vals[3] = val_str(v->politica);
    vals[4] = val_num(v->cifrado ? 1 : 0);
    vals[5] = val_num(v->comprimido ? 1 : 0);
    vals[6] = val_str(fase);
    vals[7] = val_num((double)v->bytes_original);
    vals[8] = val_num((double)v->bytes_guardado);
    vals[9] = val_num(v->bytes_original > v->bytes_guardado ? (double)(v->bytes_original - v->bytes_guardado) : 0.0);
    vals[10] = val_num(v->vida);
    vals[11] = val_str(v->huella);
    vals[12] = val_num(lg10_vivo_validar(v) ? 1 : 0);
    return lg10_dict(claves, vals, 13);
}

static Valor lg10_vivo_optimizar_cmd(int id, int linea) {
    lg10_init();
    if (id < 0 || id >= LG10_MAX_VIVOS || !lg10_vivos[id].usado) {
        error_suave("vivo_optimizar: id invalido", linea);
        return val_num(0);
    }
    return val_num(lg10_vivo_optimizar(&lg10_vivos[id]) ? 1 : 0);
}

static Valor lg10_vivo_validar_cmd(int id, int linea) {
    lg10_init();
    if (id < 0 || id >= LG10_MAX_VIVOS || !lg10_vivos[id].usado) {
        error_suave("vivo_validar: id invalido", linea);
        return val_num(0);
    }
    return val_num(lg10_vivo_validar(&lg10_vivos[id]) ? 1 : 0);
}

static Valor lg10_vivo_cerrar(int id, int linea) {
    lg10_init();
    if (id < 0 || id >= LG10_MAX_VIVOS || !lg10_vivos[id].usado) {
        error_suave("vivo_cerrar: id invalido", linea);
        return val_num(0);
    }
    Lg10Vivo *v = &lg10_vivos[id];
    if (v->datos) { lg_wipe(v->datos, v->tam); free(v->datos); }
    memset(v, 0, sizeof(*v));
    return val_num(1);
}

static Valor lg10_vivo_gc(int linea) {
    lg10_init();
    (void)linea;
    int count = 0;
    time_t now = time(NULL);
    for (int i = 0; i < LG10_MAX_VIVOS; i++) {
        if (!lg10_vivos[i].usado) continue;
        if (lg10_vivos[i].vida > 0 && difftime(now, lg10_vivos[i].creado) >= lg10_vivos[i].vida) {
            lg10_vivo_cerrar(i, linea);
            count++;
        }
    }
    return val_num(count);
}

static Valor lg10_vivo_activos(void) {
    lg10_init();
    int count = 0;
    for (int i = 0; i < LG10_MAX_VIVOS; i++) if (lg10_vivos[i].usado) count++;
    return val_num(count);
}

/* --------------------------------------------------------------------- */
/* Cuantica: contrato QPU y teleportacion simulada                       */
/* --------------------------------------------------------------------- */

static Valor lg10_qubit_backend(int linea) {
    (void)linea;
    char *claves[4] = { "tipo", "qpu", "max_qubits", "backend" };
    Valor vals[4];
    vals[0] = val_str("simulado");
    vals[1] = val_num(0);
    vals[2] = val_num(LG_MAX_QUBITS);
    vals[3] = val_str("simulado");
    return lg10_dict(claves, vals, 4);
}

static Valor lg10_qubit_amplitud(int id, int estado, int linea) {
    if (!lg_qreg_ok(id) || estado < 0 || estado >= (1 << lg_qregs[id].n)) {
        error_suave("qubit_amplitud: argumentos invalidos", linea);
        return val_num(0);
    }
    LGQReg *r = &lg_qregs[id];
    double re = r->re[estado], im = r->im[estado];
    double prob = re * re + im * im;
    char *claves[4] = { "real", "imag", "probabilidad", "backend" };
    Valor vals[4];
    vals[0] = val_num(re);
    vals[1] = val_num(im);
    vals[2] = val_num(prob);
    vals[3] = val_str("simulado");
    return lg10_dict(claves, vals, 4);
}

static void lg10_cnot(LGQReg *r, int c, int t) {
    int N = 1 << r->n;
    int bc = 1 << c, bt = 1 << t;
    for (int i = 0; i < N; i++) {
        if ((i & bc) && !(i & bt)) {
            int j = i | bt;
            double re = r->re[i], im = r->im[i];
            r->re[i] = r->re[j]; r->im[i] = r->im[j];
            r->re[j] = re; r->im[j] = im;
        }
    }
}

static Valor lg10_qubit_teleportar(int id, int origen, int aux1, int aux2, int linea) {
    if (!lg_qreg_ok(id) || origen < 0 || aux1 < 0 || aux2 < 0 ||
        origen >= lg_qregs[id].n || aux1 >= lg_qregs[id].n || aux2 >= lg_qregs[id].n ||
        origen == aux1 || origen == aux2 || aux1 == aux2) {
        error_suave("qubit_teleportar: qubits invalidos o repetidos", linea);
        return val_num(0);
    }
    LGQReg *r = &lg_qregs[id];
    const double s2 = 0.70710678118654752;
    /* Bell pair entre aux1 y aux2 */
    lg_q_aplicar1(r, aux1, s2, s2, s2, -s2);
    lg10_cnot(r, aux1, aux2);
    /* Medicion de Bell */
    lg10_cnot(r, origen, aux1);
    lg_q_aplicar1(r, origen, s2, s2, s2, -s2);
    int m1 = (int)lg_ext_qubit_medir(id, origen, linea).num;
    int m2 = (int)lg_ext_qubit_medir(id, aux1, linea).num;
    /* Correcciones en aux2 */
    if (m2 == 1) lg_q_aplicar1(r, aux2, 0, 1, 1, 0); /* X */
    if (m1 == 1) lg_q_aplicar1(r, aux2, 1, 0, 0, -1); /* Z */
    char *claves[6] = { "origen", "aux1", "aux2", "m1", "m2", "backend" };
    Valor vals[6];
    vals[0] = val_num(origen);
    vals[1] = val_num(aux1);
    vals[2] = val_num(aux2);
    vals[3] = val_num(m1);
    vals[4] = val_num(m2);
    vals[5] = val_str("simulado");
    return lg10_dict(claves, vals, 6);
}

/* --------------------------------------------------------------------- */
/* Multi-realidad                                                         */
/* --------------------------------------------------------------------- */

static int lg10_realidad_disponible(const char *nombre) {
    if (!nombre) return 0;
    if (!strcmp(nombre, "cpu")) return 1;
    if (!strcmp(nombre, "qpu_simulado")) return 1;
    return 0;
}

static int lg10_realidad_local(const char *nombre) {
    if (!nombre) return 1;
    if (!strcmp(nombre, "nube")) return 0;
    return 1;
}

static Valor lg10_realidades(void) {
    const char *nombres[5] = { "cpu", "gpu", "qpu_simulado", "borde", "nube" };
    int disponibles[5] = { 1, 0, 1, 0, 0 };
    int locales[5] = { 1, 1, 1, 1, 0 };
    double rend[5] = { 1e9, 0.0, 1e4, 0.0, 0.0 };
    double lat[5] = { 0.0, 0.0, 1.0, 0.0, 50.0 };
    const char *notas[5] = { "ejecucion nativa siempre disponible",
                             "sin driver GPU en este entorno",
                             "simulador cuantico local hasta 10 qubits",
                             "sin nodo de borde configurado",
                             "sin conexion de nube configurada" };
    Valor items[5];
    for (int i = 0; i < 5; i++) {
        char *claves[6] = { "nombre", "disponible", "privacidad_local", "rendimiento", "latencia_ms", "nota" };
        Valor vals[6];
        vals[0] = val_str(nombres[i]);
        vals[1] = val_num(disponibles[i]);
        vals[2] = val_num(locales[i]);
        vals[3] = val_num(rend[i]);
        vals[4] = val_num(lat[i]);
        vals[5] = val_str(notas[i]);
        items[i] = lg10_dict(claves, vals, 6);
    }
    return lg10_lista(items, 5);
}

static Valor lg10_realidad_actual(void) {
    return val_str("cpu_nativa");
}

static Valor lg10_planificar(const char *politica, const char *privacidad, const char *requiere, int linea) {
    (void)linea;
    int local_only = (!strcmp(privacidad, "local") || !strcmp(privacidad, "privada") ||
                      !strcmp(privacidad, "privacidad_maxima") || !strcmp(privacidad, "maxima"));
    char elegido[32];
    char motivo[128];
    int disponible = 1;
    snprintf(elegido, sizeof(elegido), "%s", "cpu");
    snprintf(motivo, sizeof(motivo), "%s", "mayor rendimiento disponible");
    if (requiere && requiere[0]) {
        char req[32];
        snprintf(req, sizeof(req), "%s", requiere ? requiere : "");
        if (!strcmp(req, "cuantica") || !strcmp(req, "qpu")) snprintf(req, sizeof(req), "%s", "qpu_simulado");
        if (lg10_realidad_disponible(req) && (!local_only || lg10_realidad_local(req))) {
            snprintf(elegido, sizeof(elegido), "%s", req);
            snprintf(motivo, sizeof(motivo), "%s", "backend solicitado disponible");
            disponible = 1;
        } else {
            snprintf(elegido, sizeof(elegido), "%s", "cpu");
            snprintf(motivo, sizeof(motivo), "%s", "backend solicitado no disponible; se usa cpu nativa");
            disponible = 0;
        }
    } else if (!strcmp(politica, "privacidad_maxima") || !strcmp(politica, "privacidad")) {
        snprintf(elegido, sizeof(elegido), "%s", "cpu");
        snprintf(motivo, sizeof(motivo), "%s", "privacidad maxima exige ejecucion local");
    } else if (!strcmp(politica, "cuantica") || strstr(politica, "cuant")) {
        snprintf(elegido, sizeof(elegido), "%s", "qpu_simulado");
        snprintf(motivo, sizeof(motivo), "%s", "politica cuantica usa el simulador local");
    } else if (!strcmp(politica, "baja_latencia")) {
        snprintf(elegido, sizeof(elegido), "%s", "cpu");
        snprintf(motivo, sizeof(motivo), "%s", "menor latencia disponible");
    } else if (!strcmp(politica, "nube") && !local_only) {
        if (lg10_realidad_disponible("nube")) { snprintf(elegido, sizeof(elegido), "%s", "nube"); snprintf(motivo, sizeof(motivo), "%s", "politica nube"); }
        else { snprintf(elegido, sizeof(elegido), "%s", "cpu"); snprintf(motivo, sizeof(motivo), "%s", "nube no disponible; se usa cpu nativa"); disponible = 0; }
    } else {
        snprintf(elegido, sizeof(elegido), "%s", "cpu");
        snprintf(motivo, sizeof(motivo), "%s", "mayor rendimiento disponible");
    }
    if (!lg10_realidad_disponible(elegido)) disponible = 0;
    if (local_only && !lg10_realidad_local(elegido)) { snprintf(elegido, sizeof(elegido), "%s", "cpu"); snprintf(motivo, sizeof(motivo), "%s", "privacidad local impide usar nube"); disponible = 1; }
    const char *ejecucion = !strcmp(elegido, "qpu_simulado") ? "simulador_cuantico" : "cpu_nativa";
    char *claves[5] = { "realidad", "disponible", "ejecucion", "motivo", "backend_contrato" };
    Valor vals[5];
    vals[0] = val_str(elegido);
    vals[1] = val_num(disponible ? 1 : 0);
    vals[2] = val_str(ejecucion);
    vals[3] = val_str(motivo);
    vals[4] = val_str(!strcmp(elegido, "qpu_simulado") ? "simulado" : "nativo");
    return lg10_dict(claves, vals, 5);
}

static Valor lg10_ejecutar_politica(const char *politica, const char *privacidad, const char *funcion, Valor valor, int linea) {
    Valor plan = lg10_planificar(politica, privacidad, "", linea);
    Valor vreal, vejec, vmotivo;
    if (!lg10_dict_get(plan, "realidad", &vreal)) vreal = val_str("cpu");
    if (!lg10_dict_get(plan, "ejecucion", &vejec)) vejec = val_str("cpu_nativa");
    if (!lg10_dict_get(plan, "motivo", &vmotivo)) vmotivo = val_str("");
    char *realidad = strdup(vreal.str ? vreal.str : "cpu");
    char *ejecucion = strdup(vejec.str ? vejec.str : "cpu_nativa");
    char *motivo = strdup(vmotivo.str ? vmotivo.str : "");
    int disponible = 0;
    Valor vdisp;
    if (lg10_dict_get(plan, "disponible", &vdisp)) disponible = vdisp.num != 0;
    val_free(plan);
    char *p_real = p;
    set_var("__lg_pipe", val_copy(valor));
    char llamada[32];
    snprintf(llamada, sizeof(llamada), "%s", "(__lg_pipe)");
    p = llamada;
    Valor resultado = llamar_funcion((char *)funcion, linea);
    p = p_real;
    char *claves[6] = { "realidad", "disponible", "ejecucion", "motivo", "resultado", "backend_contrato" };
    Valor vals[6];
    vals[0] = val_str(realidad);
    vals[1] = val_num(disponible ? 1 : 0);
    vals[2] = val_str(ejecucion);
    vals[3] = val_str(motivo);
    vals[4] = val_copy(resultado);
    vals[5] = val_str(!strcmp(realidad, "qpu_simulado") ? "simulado" : "nativo");
    val_free(resultado);
    Valor r = lg10_dict(claves, vals, 6);
    free(realidad);
    free(ejecucion);
    free(motivo);
    return r;
}

/* --------------------------------------------------------------------- */
/* Programacion reversible                                                */
/* --------------------------------------------------------------------- */

static void lg10_reversible_limpiar_todo(void) {
    for (int i = 0; i < lg10_jn; i++) val_free(lg10_journal[i].anterior);
    memset(lg10_journal, 0, sizeof(lg10_journal));
    lg10_jn = 0;
}

static Valor lg10_reversible_iniciar(void) {
    lg10_init();
    lg10_reversible_limpiar_todo();
    lg10_paso = 0;
    return val_num(1);
}

static Valor lg10_reversible_guardar(const char *nombre, int linea) {
    lg10_init();
    if (!nombre || !nombre[0]) { error_suave("reversible_guardar: nombre de variable requerido", linea); return val_num(0); }
    Variable *v = buscar_var(nombre);
    if (!v) { error_suave("reversible_guardar: variable no definida", linea); return val_num(0); }
    if (lg10_jn >= LG10_MAX_PASOS) { error_suave("reversible_guardar: journal lleno (max 256)", linea); return val_num(0); }
    Lg10Paso *paso = &lg10_journal[lg10_jn++];
    snprintf(paso->variable, sizeof(paso->variable), "%s", nombre ? nombre : "");
    paso->anterior = val_copy(v->val);
    char *txt = lg_mj_texto(v->val);
    lg_sha256_hex(txt ? txt : "", paso->hash);
    free(txt);
    paso->paso = ++lg10_paso;
    return val_num((double)paso->paso);
}

static Valor lg10_reversible_deshacer(int linea) {
    lg10_init();
    if (lg10_jn <= 0) return val_num(0);
    Lg10Paso *paso = &lg10_journal[--lg10_jn];
    Variable *v = buscar_var(paso->variable);
    if (v) {
        val_free(v->val);
        v->val = paso->anterior;
        paso->anterior.tipo = T_NUM;
        paso->anterior.str = NULL;
        paso->anterior.lista = NULL;
    } else {
        val_free(paso->anterior);
    }
    (void)linea;
    return val_num(1);
}

static Valor lg10_reversible_historial(void) {
    lg10_init();
    Valor items[LG10_MAX_PASOS];
    int n = 0;
    for (int i = 0; i < lg10_jn; i++) {
        char *claves[4] = { "paso", "variable", "hash", "inverso" };
        Valor vals[4];
        vals[0] = val_num((double)lg10_journal[i].paso);
        vals[1] = val_str(lg10_journal[i].variable);
        vals[2] = val_str(lg10_journal[i].hash);
        vals[3] = val_str("restaurar_valor_anterior");
        items[n++] = lg10_dict(claves, vals, 4);
    }
    return lg10_lista(items, n);
}

static Valor lg10_reversible_pendientes(void) {
    lg10_init();
    return val_num(lg10_jn);
}

static Valor lg10_reversible_limpiar(void) {
    lg10_init();
    int n = lg10_jn;
    lg10_reversible_limpiar_todo();
    return val_num(n);
}

/* --------------------------------------------------------------------- */
/* Fisica nativa                                                          */
/* --------------------------------------------------------------------- */

static int lg10_campo_masa(Valor campo, double *masa, double *G) {
    if (masa) *masa = 1.0;
    if (G) *G = 6.67430e-11;
    if (campo.tipo == T_NUM) {
        if (masa) *masa = campo.num;
        return 1;
    }
    if (campo.tipo != T_DICT) return 0;
    Valor v;
    if (lg10_dict_get(campo, "masa", &v) && v.tipo == T_NUM) { if (masa) *masa = v.num; }
    if (lg10_dict_get(campo, "G", &v) && v.tipo == T_NUM) { if (G) *G = v.num; }
    return 1;
}

static void lg10_aceleracion(double pos[3], double masa_campo, double G, double a[3]) {
    double r2 = pos[0]*pos[0] + pos[1]*pos[1] + pos[2]*pos[2];
    double r = sqrt(r2);
    if (r2 <= 1e-24) { a[0]=a[1]=a[2]=0; return; }
    double factor = -G * masa_campo / (r2 * r);
    a[0] = factor * pos[0];
    a[1] = factor * pos[1];
    a[2] = factor * pos[2];
}

static Valor lg10_cuerpo(int n, Valor *a, char nombres_arg[][32], int linea) {
    (void)linea;
    double masa = 1.0;
    double pos[3] = { 0, 0, 0 };
    double vel[3] = { 0, 0, 0 };
    int masa_set = 0, pos_set = 0, vel_set = 0;
    const char *err = NULL;
    for (int i = 0; i < n && !err; i++) {
        if (!strcmp(nombres_arg[i], "masa")) {
            int ok = 0; double d = lg10_a_double(a[i], &ok);
            if (!ok) err = "cuerpo: masa debe ser numero";
            else { masa = d; masa_set = 1; }
        } else if (!strcmp(nombres_arg[i], "posicion")) {
            if (!lg10_vec3(a[i], pos)) err = "cuerpo: posicion debe ser lista de 3 numeros";
            else pos_set = 1;
        } else if (!strcmp(nombres_arg[i], "velocidad")) {
            if (!lg10_vec3(a[i], vel)) err = "cuerpo: velocidad debe ser lista de 3 numeros";
            else vel_set = 1;
        } else if (nombres_arg[i][0] == 0) {
            if (!masa_set && a[i].tipo == T_NUM) { masa = a[i].num; masa_set = 1; }
            else if (!pos_set && a[i].tipo == T_LISTA) {
                if (!lg10_vec3(a[i], pos)) err = "cuerpo: posicion debe ser lista de 3 numeros";
                else pos_set = 1;
            } else if (!vel_set && a[i].tipo == T_LISTA) {
                if (!lg10_vec3(a[i], vel)) err = "cuerpo: velocidad debe ser lista de 3 numeros";
                else vel_set = 1;
            } else err = "cuerpo: argumento posicional no valido";
        } else err = "cuerpo: argumento con nombre desconocido";
    }
    if (err) {
        lg_ext_liberar(a, n);
        error_suave(err, linea);
        return val_num(0);
    }
    char *claves[3] = { "masa", "posicion", "velocidad" };
    Valor vals[3];
    vals[0] = val_num(masa);
    vals[1] = lg10_vec3_val(pos);
    vals[2] = lg10_vec3_val(vel);
    lg_ext_liberar(a, n);
    return lg10_dict(claves, vals, 3);
}

static Valor lg10_campo_gravitatorio(int n, Valor *a, char nombres_arg[][32], int linea) {
    double masa = 1.0;
    const char *err = NULL;
    if (n < 1) err = "campo_gravitatorio requiere masa";
    else {
        int set = 0;
        for (int i = 0; i < n && !err; i++) {
            if (!strcmp(nombres_arg[i], "masa")) {
                int ok = 0; double d = lg10_a_double(a[i], &ok);
                if (!ok) err = "campo_gravitatorio: masa debe ser numero";
                else { masa = d; set = 1; }
            } else if (nombres_arg[i][0] == 0) {
                if (!set && a[i].tipo == T_NUM) { masa = a[i].num; set = 1; }
                else err = "campo_gravitatorio: argumento no valido";
            } else err = "campo_gravitatorio: argumento con nombre desconocido";
        }
        if (!set && n > 0 && a[0].tipo == T_NUM) masa = a[0].num;
    }
    if (err) {
        lg_ext_liberar(a, n);
        error_suave(err, linea);
        return val_num(0);
    }
    char *claves[3] = { "masa", "G", "tipo" };
    Valor vals[3];
    vals[0] = val_num(masa);
    vals[1] = val_num(6.67430e-11);
    vals[2] = val_str("newtoniano_puntual");
    lg_ext_liberar(a, n);
    return lg10_dict(claves, vals, 3);
}

static Valor lg10_campo_termico(int n, Valor *a, char nombres_arg[][32], int linea) {
    double nn = 1.0, volumen = 1.0, temperatura = 300.0, masa = 1.0;
    int nset=0,vset=0,tset=0,mset=0;
    const char *err = NULL;
    for (int i = 0; i < n && !err; i++) {
        if (!strcmp(nombres_arg[i], "n")) {
            int ok=0; double d=lg10_a_double(a[i],&ok); if(!ok) err="campo_termico: n debe ser numero"; else { nn=d; nset=1; }
        } else if (!strcmp(nombres_arg[i], "volumen")) {
            int ok=0; double d=lg10_a_double(a[i],&ok); if(!ok) err="campo_termico: volumen debe ser numero"; else { volumen=d; vset=1; }
        } else if (!strcmp(nombres_arg[i], "temperatura")) {
            int ok=0; double d=lg10_a_double(a[i],&ok); if(!ok) err="campo_termico: temperatura debe ser numero"; else { temperatura=d; tset=1; }
        } else if (!strcmp(nombres_arg[i], "masa")) {
            int ok=0; double d=lg10_a_double(a[i],&ok); if(!ok) err="campo_termico: masa debe ser numero"; else { masa=d; mset=1; }
        } else if (nombres_arg[i][0] == 0) {
            if (!nset && a[i].tipo == T_NUM) { nn = a[i].num; nset = 1; }
            else if (!vset && a[i].tipo == T_NUM) { volumen = a[i].num; vset = 1; }
            else if (!tset && a[i].tipo == T_NUM) { temperatura = a[i].num; tset = 1; }
            else if (!mset && a[i].tipo == T_NUM) { masa = a[i].num; mset = 1; }
            else err = "campo_termico: argumento no valido";
        } else err = "campo_termico: argumento con nombre desconocido";
    }
    if (err) {
        lg_ext_liberar(a, n);
        error_suave(err, linea);
        return val_num(0);
    }
    char *claves[5] = { "n", "volumen", "temperatura", "masa", "tipo" };
    Valor vals[5];
    vals[0] = val_num(nn);
    vals[1] = val_num(volumen);
    vals[2] = val_num(temperatura);
    vals[3] = val_num(masa);
    vals[4] = val_str("gas_ideal");
    lg_ext_liberar(a, n);
    return lg10_dict(claves, vals, 5);
}

static Valor lg10_integrar(int n, Valor *a, char nombres_arg[][32], int linea) {
    if (n < 3 || a[0].tipo != T_DICT || (a[1].tipo != T_DICT && a[1].tipo != T_NUM) || a[2].tipo != T_NUM) {
        lg_ext_liberar(a, n);
        error_suave("integrar requiere cuerpo, campo y dt", linea);
        return val_num(0);
    }
    char esquema[32];
    snprintf(esquema, sizeof(esquema), "%s", "verlet");
    int esq_set = 0;
    for (int i = 3; i < n; i++) {
        if (!strcmp(nombres_arg[i], "esquema")) {
            if (a[i].tipo != T_STR) { lg_ext_liberar(a, n); error_suave("integrar: esquema debe ser texto", linea); return val_num(0); }
            snprintf(esquema, sizeof(esquema), "%s", a[i].str ? a[i].str : "");
            esq_set = 1;
        } else if (nombres_arg[i][0] == 0) {
            if (!esq_set && a[i].tipo == T_STR) { snprintf(esquema, sizeof(esquema), "%s", a[i].str ? a[i].str : ""); esq_set = 1; }
            else { lg_ext_liberar(a, n); error_suave("integrar: argumento no valido", linea); return val_num(0); }
        } else { lg_ext_liberar(a, n); error_suave("integrar: argumento con nombre desconocido", linea); return val_num(0); }
    }
    if (strcmp(esquema, "verlet") && strcmp(esquema, "euler")) {
        lg_ext_liberar(a, n);
        error_suave("integrar: esquema debe ser verlet o euler", linea);
        return val_num(0);
    }
    Valor cuerpo = a[0];
    Valor campo = a[1];
    double dt = a[2].num;
    double masa = 1.0;
    double pos[3], vel[3];
    Valor v;
    if (!lg10_dict_get(cuerpo, "masa", &v) || v.tipo != T_NUM) { lg_ext_liberar(a, n); error_suave("integrar: cuerpo sin masa", linea); return val_num(0); }
    masa = v.num;
    if (!lg10_dict_get(cuerpo, "posicion", &v) || !lg10_vec3(v, pos)) { lg_ext_liberar(a, n); error_suave("integrar: cuerpo sin posicion", linea); return val_num(0); }
    if (!lg10_dict_get(cuerpo, "velocidad", &v) || !lg10_vec3(v, vel)) { lg_ext_liberar(a, n); error_suave("integrar: cuerpo sin velocidad", linea); return val_num(0); }
    double Mcampo = 1.0, G = 6.67430e-11;
    if (!lg10_campo_masa(campo, &Mcampo, &G)) { lg_ext_liberar(a, n); error_suave("integrar: campo invalido", linea); return val_num(0); }
    double a0[3];
    lg10_aceleracion(pos, Mcampo, G, a0);
    double npos[3], nvel[3];
    if (!strcmp(esquema, "euler")) {
        for (int i = 0; i < 3; i++) { nvel[i] = vel[i] + a0[i] * dt; npos[i] = pos[i] + nvel[i] * dt; }
    } else {
        for (int i = 0; i < 3; i++) npos[i] = pos[i] + vel[i] * dt + 0.5 * a0[i] * dt * dt;
        double a1[3];
        lg10_aceleracion(npos, Mcampo, G, a1);
        for (int i = 0; i < 3; i++) nvel[i] = vel[i] + 0.5 * (a0[i] + a1[i]) * dt;
    }
    char *claves[3] = { "masa", "posicion", "velocidad" };
    Valor vals[3];
    vals[0] = val_num(masa);
    vals[1] = lg10_vec3_val(npos);
    vals[2] = lg10_vec3_val(nvel);
    lg_ext_liberar(a, n);
    return lg10_dict(claves, vals, 3);
}

static Valor lg10_energia_total(int n, Valor *a, int linea) {
    if (n < 2 || a[0].tipo != T_DICT || (a[1].tipo != T_DICT && a[1].tipo != T_NUM)) {
        lg_ext_liberar(a, n);
        error_suave("energia_total requiere cuerpo y campo", linea);
        return val_num(0);
    }
    Valor cuerpo = a[0];
    Valor campo = a[1];
    Valor v;
    if (!lg10_dict_get(cuerpo, "masa", &v) || v.tipo != T_NUM) { lg_ext_liberar(a, n); error_suave("energia_total: cuerpo sin masa", linea); return val_num(0); }
    double mb = v.num;
    double pos[3], vel[3];
    if (!lg10_dict_get(cuerpo, "posicion", &v) || !lg10_vec3(v, pos)) { lg_ext_liberar(a, n); error_suave("energia_total: cuerpo sin posicion", linea); return val_num(0); }
    if (!lg10_dict_get(cuerpo, "velocidad", &v) || !lg10_vec3(v, vel)) { lg_ext_liberar(a, n); error_suave("energia_total: cuerpo sin velocidad", linea); return val_num(0); }
    double Mcampo = 1.0, G = 6.67430e-11;
    if (!lg10_campo_masa(campo, &Mcampo, &G)) { lg_ext_liberar(a, n); error_suave("energia_total: campo invalido", linea); return val_num(0); }
    double r = sqrt(pos[0]*pos[0] + pos[1]*pos[1] + pos[2]*pos[2]);
    if (r < 1e-12) { lg_ext_liberar(a, n); error_suave("energia_total: distancia cero", linea); return val_num(0); }
    double v2 = vel[0]*vel[0] + vel[1]*vel[1] + vel[2]*vel[2];
    double E = 0.5 * mb * v2 - G * Mcampo * mb / r;
    lg_ext_liberar(a, n);
    return val_num(E);
}

static double lg10_beta(Valor v) {
    if (v.tipo != T_NUM) return 0.0;
    if (fabs(v.num) < 1.0) return v.num;
    return v.num / 299792458.0;
}

static Valor lg10_factor_gamma(int n, Valor *a, int linea) {
    if (n < 1 || a[0].tipo != T_NUM) { lg_ext_liberar(a, n); error_suave("factor_gamma requiere numero", linea); return val_num(0); }
    double beta = lg10_beta(a[0]);
    if (fabs(beta) >= 1.0) { lg_ext_liberar(a, n); error_suave("factor_gamma: velocidad mayor o igual a c", linea); return val_num(0); }
    lg_ext_liberar(a, n);
    return val_num(1.0 / sqrt(1.0 - beta * beta));
}

static Valor lg10_tiempo_propio(int n, Valor *a, char nombres_arg[][32], int linea) {
    double t = 0.0, v = 0.0;
    int tset = 0, vset = 0;
    const char *err = NULL;
    for (int i = 0; i < n && !err; i++) {
        if (!strcmp(nombres_arg[i], "t") || !strcmp(nombres_arg[i], "tiempo")) {
            int ok=0; double d=lg10_a_double(a[i],&ok); if(!ok) err="tiempo_propio: t debe ser numero"; else { t=d; tset=1; }
        } else if (!strcmp(nombres_arg[i], "v") || !strcmp(nombres_arg[i], "velocidad")) {
            int ok=0; double d=lg10_a_double(a[i],&ok); if(!ok) err="tiempo_propio: velocidad debe ser numero"; else { v=d; vset=1; }
        } else if (nombres_arg[i][0] == 0) {
            if (!tset && a[i].tipo == T_NUM) { t = a[i].num; tset = 1; }
            else if (!vset && a[i].tipo == T_NUM) { v = a[i].num; vset = 1; }
            else err = "tiempo_propio: argumento no valido";
        } else err = "tiempo_propio: argumento con nombre desconocido";
    }
    if (err) { lg_ext_liberar(a, n); error_suave(err, linea); return val_num(0); }
    if (!tset || !vset) { lg_ext_liberar(a, n); error_suave("tiempo_propio requiere t y velocidad", linea); return val_num(0); }
    double beta = lg10_beta(val_num(v));
    if (fabs(beta) >= 1.0) { lg_ext_liberar(a, n); error_suave("tiempo_propio: velocidad mayor o igual a c", linea); return val_num(0); }
    lg_ext_liberar(a, n);
    return val_num(t * sqrt(1.0 - beta * beta));
}

static Valor lg10_observador_relativo(int n, Valor *a, char nombres_arg[][32], int linea) {
    double v = 0.0;
    int vset = 0;
    const char *err = NULL;
    for (int i = 0; i < n && !err; i++) {
        if (!strcmp(nombres_arg[i], "velocidad")) {
            int ok=0; double d=lg10_a_double(a[i],&ok); if(!ok) err="observador_relativo: velocidad debe ser numero"; else { v=d; vset=1; }
        } else if (nombres_arg[i][0] == 0) {
            if (a[i].tipo == T_DICT) {
                Valor vv;
                if (lg10_dict_get(a[i], "velocidad", &vv) && vv.tipo == T_NUM) { v = vv.num; vset = 1; }
                else err = "observador_relativo: el cuerpo debe tener velocidad";
            } else if (a[i].tipo == T_NUM && !vset) { v = a[i].num; vset = 1; }
            else err = "observador_relativo: argumento no valido";
        } else err = "observador_relativo: argumento con nombre desconocido";
    }
    if (err) { lg_ext_liberar(a, n); error_suave(err, linea); return val_num(0); }
    if (!vset) { lg_ext_liberar(a, n); error_suave("observador_relativo requiere velocidad", linea); return val_num(0); }
    double beta = lg10_beta(val_num(v));
    if (fabs(beta) >= 1.0) { lg_ext_liberar(a, n); error_suave("observador_relativo: velocidad mayor o igual a c", linea); return val_num(0); }
    double gamma = 1.0 / sqrt(1.0 - beta * beta);
    char *claves[4] = { "velocidad", "gamma", "tiempo_por_segundo", "backend" };
    Valor vals[4];
    vals[0] = val_num(v);
    vals[1] = val_num(gamma);
    vals[2] = val_num(1.0 / gamma);
    vals[3] = val_str("relatividad_especial");
    lg_ext_liberar(a, n);
    return lg10_dict(claves, vals, 4);
}

static Valor lg10_entropia(int n, Valor *a, char nombres_arg[][32], int linea) {
    double nn = 0, volumen = 0, temperatura = 0, masa = 1.0;
    int nset=0,vset=0,tset=0,mset=0;
    const char *err = NULL;
    /* Diccionario */
    if (n >= 1 && a[0].tipo == T_DICT) {
        Valor v;
        if (lg10_dict_get(a[0], "n", &v) && v.tipo == T_NUM) { nn = v.num; nset = 1; }
        if (lg10_dict_get(a[0], "volumen", &v) && v.tipo == T_NUM) { volumen = v.num; vset = 1; }
        if (lg10_dict_get(a[0], "temperatura", &v) && v.tipo == T_NUM) { temperatura = v.num; tset = 1; }
        if (lg10_dict_get(a[0], "masa", &v) && v.tipo == T_NUM) { masa = v.num; mset = 1; }
    }
    for (int i = 0; i < n && !err; i++) {
        if (!strcmp(nombres_arg[i], "n")) {
            int ok=0; double d=lg10_a_double(a[i],&ok); if(!ok) err="entropia: n debe ser numero"; else { nn=d; nset=1; }
        } else if (!strcmp(nombres_arg[i], "volumen")) {
            int ok=0; double d=lg10_a_double(a[i],&ok); if(!ok) err="entropia: volumen debe ser numero"; else { volumen=d; vset=1; }
        } else if (!strcmp(nombres_arg[i], "temperatura")) {
            int ok=0; double d=lg10_a_double(a[i],&ok); if(!ok) err="entropia: temperatura debe ser numero"; else { temperatura=d; tset=1; }
        } else if (!strcmp(nombres_arg[i], "masa")) {
            int ok=0; double d=lg10_a_double(a[i],&ok); if(!ok) err="entropia: masa debe ser numero"; else { masa=d; mset=1; }
        } else if (nombres_arg[i][0] == 0 && a[i].tipo == T_NUM) {
            if (!nset) { nn = a[i].num; nset = 1; }
            else if (!vset) { volumen = a[i].num; vset = 1; }
            else if (!tset) { temperatura = a[i].num; tset = 1; }
            else if (!mset) { masa = a[i].num; mset = 1; }
            else err = "entropia: demasiados argumentos";
        } else if (nombres_arg[i][0] != 0) {
            /* ignore unknown? */ 
        }
    }
    if (!nset || !vset || !tset) {
        lg_ext_liberar(a, n);
        error_suave("entropia requiere n, volumen y temperatura (o un campo termico)", linea);
        return val_num(0);
    }
    if (nn <= 0 || volumen <= 0 || temperatura <= 0 || masa <= 0) {
        lg_ext_liberar(a, n);
        error_suave("entropia: n, volumen, temperatura y masa deben ser positivos", linea);
        return val_num(0);
    }
    const double k = 1.380649e-23;
    const double h = 6.62607015e-34;
    double term = (2.0 * 3.14159265358979323846 * masa * k * temperatura) / (h * h);
    term = pow(term, 1.5);
    double S = nn * k * (log((volumen / nn) * term) + 2.5);
    lg_ext_liberar(a, n);
    return val_num(S);
}

/* --------------------------------------------------------------------- */
/* Aprendizaje local y privado                                            */
/* --------------------------------------------------------------------- */

static int lg10_patron_indice(const char *nombre) {
    for (int i = 0; i < lg10_npatrones; i++) if (!strcmp(lg10_patrones[i].nombre, nombre)) return i;
    return -1;
}

static Valor lg10_aprender(const char *uso, const char *sugerencia, int linea) {
    lg10_init();
    if (!uso || !uso[0] || !sugerencia || !sugerencia[0]) {
        error_suave("aprender requiere uso y sugerencia (texto)", linea);
        return val_num(0);
    }
    int idx = lg10_patron_indice(uso);
    if (idx < 0) {
        if (lg10_npatrones >= LG10_MAX_PATRONES) {
            error_suave("aprender: tabla de patrones llena (max 32)", linea);
            return val_num(0);
        }
        idx = lg10_npatrones++;
        snprintf(lg10_patrones[idx].nombre, sizeof(lg10_patrones[idx].nombre), "%s", uso ? uso : "");
        lg10_patrones[idx].usos = 0;
    }
    snprintf(lg10_patrones[idx].sugerencia, sizeof(lg10_patrones[idx].sugerencia), "%s", sugerencia ? sugerencia : "");
    lg10_patrones[idx].usos++;
    return val_num((double)lg10_patrones[idx].usos);
}

static Valor lg10_sugerencias(void) {
    lg10_init();
    Valor items[LG10_MAX_PATRONES];
    int n = 0;
    for (int i = 0; i < lg10_npatrones; i++) {
        if (lg10_patrones[i].usos >= 3) {
            char buf[512];
            snprintf(buf, sizeof(buf), "%.63s -> %.63s", lg10_patrones[i].nombre, lg10_patrones[i].sugerencia);
            items[n++] = val_str(buf);
        }
    }
    return lg10_lista(items, n);
}

static Valor lg10_aprender_estilo(const char *estilo, int tiene, int linea) {
    lg10_init();
    if (tiene) {
        if (!estilo || !estilo[0]) { error_suave("aprender_estilo requiere estilo (texto)", linea); return val_num(0); }
        snprintf(lg10_estilo, sizeof(lg10_estilo), "%s", estilo ? estilo : "");
    }
    char *claves[3] = { "estilo", "privacidad", "patrones" };
    Valor vals[3];
    vals[0] = val_str(lg10_estilo);
    vals[1] = val_str("local");
    vals[2] = val_num(lg10_npatrones);
    return lg10_dict(claves, vals, 3);
}

static Valor lg10_perfil_aprender(void) {
    lg10_init();
    unsigned long total = 0;
    for (int i = 0; i < lg10_npatrones; i++) total += lg10_patrones[i].usos;
    char *claves[4] = { "estilo", "privacidad", "patrones", "usos_totales" };
    Valor vals[4];
    vals[0] = val_str(lg10_estilo);
    vals[1] = val_str("local");
    vals[2] = val_num(lg10_npatrones);
    vals[3] = val_num((double)total);
    return lg10_dict(claves, vals, 4);
}

static Valor lg10_aprender_borrar(void) {
    lg10_init();
    int n = lg10_npatrones;
    memset(lg10_patrones, 0, sizeof(lg10_patrones));
    lg10_npatrones = 0;
    return val_num(n);
}

static Valor lg10_aprender_guardar(const char *ruta, int linea) {
    lg10_init();
    if (!ruta || !ruta[0]) { error_suave("aprender_guardar requiere ruta", linea); return val_num(0); }
    FILE *f = fopen(ruta, "w");
    if (!f) { error_suave("aprender_guardar: no se pudo abrir el archivo", linea); return val_num(0); }
    for (int i = 0; i < lg10_npatrones; i++) {
        char nombre[64], sug[128];
        LG_COPY_STR(nombre, lg10_patrones[i].nombre);
        snprintf(sug, sizeof(sug), "%s", lg10_patrones[i].sugerencia);
        for (char *q = nombre; *q; q++) if (*q == '|' || *q == '\n' || *q == '\r') *q = '/';
        for (char *q = sug; *q; q++) if (*q == '|' || *q == '\n' || *q == '\r') *q = '/';
        fprintf(f, "%lu|%s|%s\n", lg10_patrones[i].usos, nombre, sug);
    }
    fclose(f);
    return val_num(lg10_npatrones);
}

static Valor lg10_aprender_cargar(const char *ruta, int linea) {
    lg10_init();
    if (!ruta || !ruta[0]) { error_suave("aprender_cargar requiere ruta", linea); return val_num(0); }
    FILE *f = fopen(ruta, "r");
    if (!f) { error_suave("aprender_cargar: no se pudo abrir el archivo", linea); return val_num(0); }
    memset(lg10_patrones, 0, sizeof(lg10_patrones));
    lg10_npatrones = 0;
    char linea_buf[512];
    int cargados = 0;
    while (fgets(linea_buf, sizeof(linea_buf), f)) {
        unsigned long usos = 0;
        char nombre[64] = {0}, sug[128] = {0};
        if (sscanf(linea_buf, "%lu|%63[^|]|%127[^\n]", &usos, nombre, sug) == 3) {
            if (lg10_npatrones < LG10_MAX_PATRONES) {
                snprintf(lg10_patrones[lg10_npatrones].nombre, sizeof(lg10_patrones[lg10_npatrones].nombre), "%s", nombre);
                snprintf(lg10_patrones[lg10_npatrones].sugerencia, sizeof(lg10_patrones[lg10_npatrones].sugerencia), "%s", sug);
                lg10_patrones[lg10_npatrones].usos = usos;
                lg10_npatrones++;
                cargados++;
            }
        }
    }
    fclose(f);
    return val_num(cargados);
}

/* --------------------------------------------------------------------- */
/* Despachador                                                            */
/* --------------------------------------------------------------------- */

static Valor lg_nivel10_dispatch(const char *fn, int *manejado, int linea) {
    static const char *nombres_fn[] = {
        "qubit_backend", "qubit_amplitud", "qubit_teleportar",
        "dato_vivo", "vivo_leer", "vivo_estado", "vivo_optimizar", "vivo_validar",
        "vivo_cerrar", "vivo_gc", "vivo_activos",
        "realidades", "realidad_actual", "planificar_realidad", "ejecutar_politica",
        "realidad_disponible",
        "reversible_iniciar", "reversible_guardar", "reversible_deshacer",
        "reversible_historial", "reversible_pendientes", "reversible_limpiar",
        "cuerpo", "campo_gravitatorio", "campo_termico", "integrar", "energia_total",
        "factor_gamma", "tiempo_propio", "observador_relativo", "velocidad_luz",
        "entropia",
        "aprender", "aprender_registrar", "sugerencias", "aprender_estilo",
        "perfil_aprender", "aprender_borrar", "aprender_guardar", "aprender_cargar"
    };
    Valor a[8];
    char nombres_arg[8][32];
    int n = 0;
    Valor r = val_num(0);
    int conocido = 0;
    size_t k;
    const char *err = NULL;

    *manejado = 0;
    lg10_init();
    for (k = 0; k < sizeof(nombres_fn) / sizeof(nombres_fn[0]); k++)
        if (!strcmp(fn, nombres_fn[k])) { conocido = 1; break; }
    if (!conocido) return val_num(0);
    *manejado = 1;
    for (k = 0; k < 8; k++) nombres_arg[k][0] = 0;
    lg9_parse_args(a, nombres_arg, 8, &n);

    if (!strcmp(fn, "qubit_backend")) {
        r = lg10_qubit_backend(linea);
    } else if (!strcmp(fn, "qubit_amplitud")) {
        int id = 0, est = 0, ok1 = 0, ok2 = 0;
        if (n < 2) err = "qubit_amplitud requiere id y estado";
        else {
            if (!lg10_entero(a[0], &id)) err = "qubit_amplitud: id debe ser entero";
            else if (!lg10_entero(a[1], &est)) err = "qubit_amplitud: estado debe ser entero";
            else { ok1 = 1; ok2 = 1; r = lg10_qubit_amplitud(id, est, linea); }
        }
        (void)ok1; (void)ok2;
    } else if (!strcmp(fn, "qubit_teleportar")) {
        int id = 0, o = 0, a1 = 0, a2 = 0;
        if (n < 4) err = "qubit_teleportar requiere id, origen, aux1 y aux2";
        else if (!lg10_entero(a[0], &id) || !lg10_entero(a[1], &o) || !lg10_entero(a[2], &a1) || !lg10_entero(a[3], &a2))
            err = "qubit_teleportar: todos los argumentos deben ser enteros";
        else r = lg10_qubit_teleportar(id, o, a1, a2, linea);
    } else if (!strcmp(fn, "dato_vivo")) {
        r = lg10_dato_vivo(n, a, nombres_arg, linea);
        /* dato_vivo ya libero args y devolvio; saltar liberacion final */
        return r;
    } else if (!strcmp(fn, "vivo_leer")) {
        int id = 0;
        if (n < 1 || !lg10_entero(a[0], &id)) err = "vivo_leer requiere id entero";
        else r = lg10_vivo_leer(id, linea);
    } else if (!strcmp(fn, "vivo_estado")) {
        int id = 0;
        if (n < 1 || !lg10_entero(a[0], &id)) err = "vivo_estado requiere id entero";
        else r = lg10_vivo_estado(id, linea);
    } else if (!strcmp(fn, "vivo_optimizar")) {
        int id = 0;
        if (n < 1 || !lg10_entero(a[0], &id)) err = "vivo_optimizar requiere id entero";
        else r = lg10_vivo_optimizar_cmd(id, linea);
    } else if (!strcmp(fn, "vivo_validar")) {
        int id = 0;
        if (n < 1 || !lg10_entero(a[0], &id)) err = "vivo_validar requiere id entero";
        else r = lg10_vivo_validar_cmd(id, linea);
    } else if (!strcmp(fn, "vivo_cerrar")) {
        int id = 0;
        if (n < 1 || !lg10_entero(a[0], &id)) err = "vivo_cerrar requiere id entero";
        else r = lg10_vivo_cerrar(id, linea);
    } else if (!strcmp(fn, "vivo_gc")) {
        r = lg10_vivo_gc(linea);
    } else if (!strcmp(fn, "vivo_activos")) {
        r = lg10_vivo_activos();
    } else if (!strcmp(fn, "realidades")) {
        r = lg10_realidades();
    } else if (!strcmp(fn, "realidad_actual")) {
        r = lg10_realidad_actual();
    } else if (!strcmp(fn, "realidad_disponible")) {
        if (n < 1 || a[0].tipo != T_STR) err = "realidad_disponible requiere texto";
        else {
            int d = lg10_realidad_disponible(a[0].str);
            lg_ext_liberar(a, n);
            return val_num(d);
        }
    } else if (!strcmp(fn, "planificar_realidad")) {
        char politica[64], privacidad[64], requiere[64];
        snprintf(politica, sizeof(politica), "%s", "eficiencia_maxima");
        snprintf(privacidad, sizeof(privacidad), "%s", "local");
        requiere[0] = 0;
        int pset=0, rset=0, reqset=0;
        const char *e2 = NULL;
        for (int i = 0; i < n && !e2; i++) {
            if (!strcmp(nombres_arg[i], "politica")) {
                if (a[i].tipo != T_STR) e2 = "planificar_realidad: politica debe ser texto";
                else { snprintf(politica, sizeof(politica), "%s", a[i].str ? a[i].str : ""); pset = 1; }
            } else if (!strcmp(nombres_arg[i], "privacidad")) {
                if (a[i].tipo != T_STR) e2 = "planificar_realidad: privacidad debe ser texto";
                else { snprintf(privacidad, sizeof(privacidad), "%s", a[i].str ? a[i].str : ""); rset = 1; }
            } else if (!strcmp(nombres_arg[i], "requiere")) {
                if (a[i].tipo != T_STR) e2 = "planificar_realidad: requiere debe ser texto";
                else { snprintf(requiere, sizeof(requiere), "%s", a[i].str ? a[i].str : ""); reqset = 1; }
            } else if (nombres_arg[i][0] == 0) {
                if (!pset && a[i].tipo == T_STR) { snprintf(politica, sizeof(politica), "%s", a[i].str ? a[i].str : ""); pset = 1; }
                else if (!rset && a[i].tipo == T_STR) { snprintf(privacidad, sizeof(privacidad), "%s", a[i].str ? a[i].str : ""); rset = 1; }
                else if (!reqset && a[i].tipo == T_STR) { snprintf(requiere, sizeof(requiere), "%s", a[i].str ? a[i].str : ""); reqset = 1; }
                else e2 = "planificar_realidad: argumento no valido";
            } else e2 = "planificar_realidad: argumento con nombre desconocido";
        }
        if (e2) err = e2;
        else r = lg10_planificar(politica, privacidad, requiere, linea);
    } else if (!strcmp(fn, "ejecutar_politica")) {
        char politica[64], privacidad[64], funcion[64];
        snprintf(politica, sizeof(politica), "%s", "eficiencia_maxima");
        snprintf(privacidad, sizeof(privacidad), "%s", "local");
        snprintf(funcion, sizeof(funcion), "%s", "");
        Valor valor = val_num(0);
        int pset=0, rset=0, fset=0, vset=0;
        const char *e2 = NULL;
        for (int i = 0; i < n && !e2; i++) {
            if (!strcmp(nombres_arg[i], "politica")) {
                if (a[i].tipo != T_STR) e2 = "ejecutar_politica: politica debe ser texto";
                else { snprintf(politica, sizeof(politica), "%s", a[i].str ? a[i].str : ""); pset = 1; }
            } else if (!strcmp(nombres_arg[i], "privacidad")) {
                if (a[i].tipo != T_STR) e2 = "ejecutar_politica: privacidad debe ser texto";
                else { snprintf(privacidad, sizeof(privacidad), "%s", a[i].str ? a[i].str : ""); rset = 1; }
            } else if (!strcmp(nombres_arg[i], "funcion")) {
                if (a[i].tipo != T_STR) e2 = "ejecutar_politica: funcion debe ser texto";
                else { snprintf(funcion, sizeof(funcion), "%s", a[i].str ? a[i].str : ""); fset = 1; }
            } else if (nombres_arg[i][0] == 0) {
                if (!pset && a[i].tipo == T_STR) { snprintf(politica, sizeof(politica), "%s", a[i].str ? a[i].str : ""); pset = 1; }
                else if (!rset && a[i].tipo == T_STR) { snprintf(privacidad, sizeof(privacidad), "%s", a[i].str ? a[i].str : ""); rset = 1; }
                else if (!fset && a[i].tipo == T_STR) { snprintf(funcion, sizeof(funcion), "%s", a[i].str ? a[i].str : ""); fset = 1; }
                else if (!vset) { valor = val_copy(a[i]); vset = 1; }
                else e2 = "ejecutar_politica: argumento no valido";
            } else e2 = "ejecutar_politica: argumento con nombre desconocido";
        }
        if (e2) err = e2;
        else if (!fset || !funcion[0]) err = "ejecutar_politica requiere funcion";
        else {
            if (!vset) valor = val_num(0);
            r = lg10_ejecutar_politica(politica, privacidad, funcion, valor, linea);
            val_free(valor);
        }
    } else if (!strcmp(fn, "reversible_iniciar")) {
        r = lg10_reversible_iniciar();
    } else if (!strcmp(fn, "reversible_guardar")) {
        if (n < 1 || a[0].tipo != T_STR) err = "reversible_guardar requiere nombre de variable (texto)";
        else r = lg10_reversible_guardar(a[0].str, linea);
    } else if (!strcmp(fn, "reversible_deshacer")) {
        r = lg10_reversible_deshacer(linea);
    } else if (!strcmp(fn, "reversible_historial")) {
        r = lg10_reversible_historial();
    } else if (!strcmp(fn, "reversible_pendientes")) {
        r = lg10_reversible_pendientes();
    } else if (!strcmp(fn, "reversible_limpiar")) {
        r = lg10_reversible_limpiar();
    } else if (!strcmp(fn, "cuerpo")) {
        r = lg10_cuerpo(n, a, nombres_arg, linea);
        return r;
    } else if (!strcmp(fn, "campo_gravitatorio")) {
        r = lg10_campo_gravitatorio(n, a, nombres_arg, linea);
        return r;
    } else if (!strcmp(fn, "campo_termico")) {
        r = lg10_campo_termico(n, a, nombres_arg, linea);
        return r;
    } else if (!strcmp(fn, "integrar")) {
        r = lg10_integrar(n, a, nombres_arg, linea);
        return r;
    } else if (!strcmp(fn, "energia_total")) {
        r = lg10_energia_total(n, a, linea);
        /* energia_total ya libero args */
        return r;
    } else if (!strcmp(fn, "factor_gamma")) {
        r = lg10_factor_gamma(n, a, linea);
        return r;
    } else if (!strcmp(fn, "tiempo_propio")) {
        r = lg10_tiempo_propio(n, a, nombres_arg, linea);
        return r;
    } else if (!strcmp(fn, "observador_relativo")) {
        r = lg10_observador_relativo(n, a, nombres_arg, linea);
        return r;
    } else if (!strcmp(fn, "velocidad_luz")) {
        r = val_num(299792458.0);
    } else if (!strcmp(fn, "entropia")) {
        r = lg10_entropia(n, a, nombres_arg, linea);
        return r;
    } else if (!strcmp(fn, "aprender") || !strcmp(fn, "aprender_registrar")) {
        if (n < 2 || a[0].tipo != T_STR || a[1].tipo != T_STR) err = "aprender requiere uso y sugerencia (texto)";
        else r = lg10_aprender(a[0].str, a[1].str, linea);
    } else if (!strcmp(fn, "sugerencias")) {
        r = lg10_sugerencias();
    } else if (!strcmp(fn, "aprender_estilo")) {
        if (n == 0) r = lg10_aprender_estilo(NULL, 0, linea);
        else if (n >= 1 && a[0].tipo == T_STR) r = lg10_aprender_estilo(a[0].str, 1, linea);
        else err = "aprender_estilo requiere estilo (texto) o sin argumentos";
    } else if (!strcmp(fn, "perfil_aprender")) {
        r = lg10_perfil_aprender();
    } else if (!strcmp(fn, "aprender_borrar")) {
        r = lg10_aprender_borrar();
    } else if (!strcmp(fn, "aprender_guardar")) {
        if (n < 1 || a[0].tipo != T_STR) err = "aprender_guardar requiere ruta (texto)";
        else r = lg10_aprender_guardar(a[0].str, linea);
    } else if (!strcmp(fn, "aprender_cargar")) {
        if (n < 1 || a[0].tipo != T_STR) err = "aprender_cargar requiere ruta (texto)";
        else r = lg10_aprender_cargar(a[0].str, linea);
    }

    /* Funciones que ya liberaron args internamente no deben liberarse otra vez.
       Las marcadas con return anticipado ya salieron. */
    int ya_libero = 0;
    if (!strcmp(fn, "dato_vivo") || !strcmp(fn, "energia_total") || !strcmp(fn, "factor_gamma") ||
        !strcmp(fn, "velocidad_luz") || !strcmp(fn, "realidad_disponible")) ya_libero = 1;
    /* Las ramas con return anticipado ya salieron; aqui solo las normales. */
    if (!ya_libero && !err) {
        /* evitar doble liberacion en ramas que retornaron antes */
    }
    if (err) {
        lg_ext_liberar(a, n);
        error_suave(err, linea);
        /* defaults seguros */
        if (!strcmp(fn, "dato_vivo")) return val_num(-1);
        return val_num(0);
    }
    /* Liberar args para las ramas normales que no lo hicieron.
       Las funciones que gestionan sus propios args se marcan arriba. */
    if (!ya_libero) {
        /* integrar/cuerpo/etc ya liberaron internamente; evitar doble free.
           Para evitar complejidad, solo liberar si la funcion no es de las que
           liberan internamente. */
        int interno = 0;
        if (!strcmp(fn, "cuerpo") || !strcmp(fn, "campo_gravitatorio") || !strcmp(fn, "campo_termico") ||
            !strcmp(fn, "integrar") || !strcmp(fn, "tiempo_propio") || !strcmp(fn, "observador_relativo") ||
            !strcmp(fn, "entropia"))
            interno = 1;
        if (!interno) lg_ext_liberar(a, n);
    }
    return r;
}

#endif /* LG_NIVEL10_H */
