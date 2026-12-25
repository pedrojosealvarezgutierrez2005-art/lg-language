#pragma GCC diagnostic ignored "-Wunused-function"
/* =====================================================================
 * LG / PJScript - Modulo de extensiones nativas ("lg_extras.h")
 * Incluye:
 *   - Recomendaciones y revision de codigo (simplicidad)
 *   - Informacion de plataforma y ordenes de compilacion multiplataforma
 *   - Seguridad / hacking etico: sha256, base64, hex, xor, claves, puertos
 *   - Simulador cuantico (qubits, H, X, Z, CNOT, medicion, amplitudes)
 *   - Llave de destruccion / autodestruccion controlada
 *   - Sintetizador y exportador de musica a WAV
 * Se incluye en lg.c justo antes de llamar_funcion().
 * ===================================================================== */
#ifndef LG_EXTRAS_H
#define LG_EXTRAS_H

#include <stdint.h>
#include <errno.h>
#include <sys/select.h>
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif
#ifndef _WIN32
#include <netdb.h>
#endif

static char *lg_archivo_actual = NULL;

/* ---------------------------------------------------------------------
 * Utilidades comunes
 * ------------------------------------------------------------------- */
/* Borrado seguro: el compilador no puede eliminar estas escrituras. */
static void lg_wipe(void *ptr, size_t len) {
    volatile unsigned char *q = (volatile unsigned char *)ptr;
    while (len--) *q++ = 0;
}

static int lg_ext_parse_args(Valor *args, int max) {
    int n = 0;
    sp();
    if (*p == '(') {
        p++;
        for (;;) {
            sp();
            if (*p == ')' || *p == '\0') break;
            Valor v = expr();
            if (n < max) args[n++] = v; else val_free(v);
            sp();
            if (*p == ',') { p++; continue; }
            break;
        }
        if (*p == ')') p++;
    }
    return n;
}

static int lg_ext_args_min(int n, int min, int linea) {
    if (n < min) {
        error_suave("faltan argumentos para la funcion", linea);
        return 0;
    }
    return 1;
}

static const char *lg_ext_req_str(Valor v, const char *msg, int linea) {
    if (v.tipo == T_STR) return v.str ? v.str : "";
    error_suave(msg, linea);
    return "";
}

static void lg_ext_liberar(Valor *a, int n) {
    for (int i = 0; i < n; i++) val_free(a[i]);
}

/* ---------------------------------------------------------------------
 * 1) RECOMENDACIONES Y REVISION DE CODIGO
 * ------------------------------------------------------------------- */
static const char *lg_ext_tips[] = {
    "Usa nombres claros para las variables. Un nombre corto es facil de escribir, pero dificil de entender.",
    "Divide un programa grande en funciones pequenas. Cada funcion debe hacer una sola cosa.",
    "Si repites un bloque de codigo, conviertelo en funcion o en modulo con importar.",
    "Comprueba siempre los datos que lees de un archivo o de internet antes de usarlos.",
    "Agrega comentarios con # para explicar el porque, no el que.",
    "Usa intentar / capturar alrededor de operaciones de red y archivos.",
    "Prueba un cambio pequeno cada vez. Si falla, sabras cual es la causa.",
    "Indenta con 4 espacios. Evita las lineas de mas de 100 caracteres.",
    "No guardes claves ni contrasenas en el codigo fuente. Usa variables de entorno.",
    "Una funcion debe retornar siempre el mismo tipo de dato."
};

static Valor lg_ext_recomendacion(void) {
    int total = (int)(sizeof(lg_ext_tips) / sizeof(lg_ext_tips[0]));
    return val_str(lg_ext_tips[rand() % total]);
}

static Valor lg_ext_revisar(const char *ruta, int linea) {
    FILE *f = fopen(ruta, "r");
    if (!f) { error_suave("revisar: no se pudo abrir el archivo", linea); return val_num(0); }
    Valor hallazgos[64];
    int nh = 0;
    char buf[4096];
    int nlinea = 0;
    int aperturas = 0, fines = 0;
    int long_linea = 0, tabs = 0, espacios_final = 0;
    while (fgets(buf, sizeof(buf), f)) {
        nlinea++;
        size_t len = strlen(buf);
        while (len > 0 && (buf[len-1] == '\n' || buf[len-1] == '\r')) buf[--len] = 0;
        if (len > 110 && long_linea < 3 && nh < 60) {
            long_linea++;
            char m[200];
            snprintf(m, sizeof(m), "Linea %d: es muy larga (%d caracteres). Divide la linea.", nlinea, (int)len);
            hallazgos[nh++] = val_str(m);
        }
        if (strchr(buf, '\t') && tabs < 3 && nh < 60) {
            tabs++;
            char m[200];
            snprintf(m, sizeof(m), "Linea %d: usa tabulador. Usa 4 espacios.", nlinea);
            hallazgos[nh++] = val_str(m);
        }
        if (len > 0 && (buf[len-1] == ' ' || buf[len-1] == '\t') && espacios_final < 3 && nh < 60) {
            espacios_final++;
            char m[200];
            snprintf(m, sizeof(m), "Linea %d: tiene espacios al final.", nlinea);
            hallazgos[nh++] = val_str(m);
        }
        /* contador aproximado de bloques */
        if (kw_linea(buf, "funcion") || kw_linea(buf, "mientras") || kw_linea(buf, "para") ||
            kw_linea(buf, "intentar") || kw_linea(buf, "si") || kw_linea(buf, "clase")) aperturas++;
        else if (kw_linea(buf, "fin")) fines++;
    }
    fclose(f);
    if (aperturas != fines && nh < 60) {
        char m[200];
        snprintf(m, sizeof(m), "Bloques abiertos (%d) y 'fin' (%d) no coinciden. Revisa los cierres.", aperturas, fines);
        hallazgos[nh++] = val_str(m);
    }
    if (nh == 0) {
        char m[300];
        snprintf(m, sizeof(m), "Sin problemas detectados en %s (%d lineas). El codigo sigue las recomendaciones.", ruta, nlinea);
        hallazgos[nh++] = val_str(m);
    }
    Valor r = val_lista(hallazgos, nh);
    for (int i = 0; i < nh; i++) val_free(hallazgos[i]);
    return r;
}

static Valor lg_ext_ayuda(void) {
    return val_str(
        "LG / PJScript - funciones de extension:\n"
        "  Simplicidad : recomendacion(), revisar(\"archivo.pj\"), ayuda()\n"
        "  Plataforma  : sistema_operativo(), orden_compilacion(\"linux|macos|windows|android|servidor\")\n"
        "  Seguridad   : sha256(t), base64(t), base64_decodificar(t), hex_codificar(t), hex_decodificar(t),\n"
        "                cifrar_xor(t,clave), descifrar_xor(hex,clave), generar_clave(n), fuerza_clave(c),\n"
        "                puerto_abierto(host,puerto)\n"
        "  Cuantica    : qubit_crear(n), qubit_h(id,q), qubit_x(id,q), qubit_z(id,q), qubit_cnot(id,c,t),\n"
        "                qubit_medir(id,q), qubit_prob(id,estado), qubit_estado(id), qubit_liberar(id)\n"
        "  Destruccion : llave_destruccion(clave), autodestruir(clave), hay_llave()\n"
        "  Musica      : musica_crear(), musica_nota(id,freq,ms), musica_tono(id,\"LA4\",ms),\n"
        "                musica_acorde(id,\"DO4,MI4,SOL4\",ms), musica_silencio(id,ms),\n"
        "                musica_guardar(id,\"cancion.wav\"), musica_duracion(id), musica_liberar(id)\n"
        "  Mejoras     : a_cadena(v), reemplazar(t,viejo,nuevo), recortar(t), invertir(t|lista),\n"
        "                repetir(t,n), empieza_con(t,s), termina_con(t,s), contiene(t,s), formato(plantilla,lista),\n"
        "                rango(ini,fin,paso), ordenar(lista), min(...), max(...), suma(...),\n"
        "                redondear(x,dec), piso(x), techo(x), aleatorio(ini,fin),\n"
        "                leer_linea(prompt), hora(), fecha(),\n"
        "                cifrar_seguro(texto,clave), descifrar_seguro(paquete,clave)\n"
        "  Nivel 6     : tipo_de, es_*, contar, rebanar, aplanar, separar, coincide, factorial, es_primo,\n"
        "                promedio, mediana, leer_texto, guardar_texto, listar_archivos, formatear_texto,\n"
        "                prueba_iniciar/verificar/prueba_resumen, paquete_instalar/listar/importar,\n"
        "                nativa_*, proceso_*, traza, argumentos, version\n"
        "Usa la seguridad, FFI y procesos solo en sistemas que te pertenecen o con autorizacion escrita."
    );
}

/* ---------------------------------------------------------------------
 * 2) PLATAFORMA Y COMPILACION MULTIPLATAFORMA
 * ------------------------------------------------------------------- */
static Valor lg_ext_sistema_operativo(void) {
#if defined(_WIN32) || defined(__CYGWIN__)
    return val_str("windows");
#elif defined(__ANDROID__)
    return val_str("android");
#elif defined(__APPLE__)
    return val_str("macos");
#elif defined(__linux__)
    return val_str("linux");
#else
    return val_str("desconocido");
#endif
}

static Valor lg_ext_orden_compilacion(const char *tipo, int linea) {
    if (!strcmp(tipo, "linux")) {
        return val_str("gcc -O2 -o lg lg.c -L/usr/local/lib -I/usr/local/include -lncurses -lcurl -lsqlite3 -lm");
    } else if (!strcmp(tipo, "macos")) {
        return val_str("clang -O2 -o lg lg.c -lncurses -lcurl -lsqlite3 -lm  # brew install curl sqlite");
    } else if (!strcmp(tipo, "windows") || !strcmp(tipo, "exe")) {
        return val_str("x86_64-w64-mingw32-gcc -O2 -o lg.exe lg.c -lcurl -lsqlite3 -lm  # o en MSYS2: gcc -O2 -o lg.exe lg.c -lcurl -lsqlite3 -lm");
    } else if (!strcmp(tipo, "android") || !strcmp(tipo, "apk")) {
        return val_str("bash apk-builder/build.sh MiApp demo16.pj  # o usa el workflow android-ide.yml para la LG-IDE.apk");
    } else if (!strcmp(tipo, "servidor")) {
        return val_str("./lg servidor_web.pj  # servidor HTTP nativo en el puerto elegido en el .pj");
    }
    error_suave("tipo desconocido: usa linux, macos, windows, android o servidor", linea);
    return val_str("");
}

/* ---------------------------------------------------------------------
 * 3) SEGURIDAD / HACKING ETICO
 * ------------------------------------------------------------------- */
static uint32_t lg_sha_k[64] = {
    0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,
    0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
    0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
    0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
    0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,
    0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
    0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,
    0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2
};

#define LG_ROR32(x,n) (((x) >> (n)) | ((x) << (32 - (n))))

static void lg_sha_transform(uint32_t st[8], const uint8_t blk[64]) {
    uint32_t w[64];
    for (int i = 0; i < 16; i++) {
        w[i] = ((uint32_t)blk[i*4] << 24) | ((uint32_t)blk[i*4+1] << 16) |
               ((uint32_t)blk[i*4+2] << 8) | (uint32_t)blk[i*4+3];
    }
    for (int i = 16; i < 64; i++) {
        uint32_t s0 = LG_ROR32(w[i-15], 7) ^ LG_ROR32(w[i-15], 18) ^ (w[i-15] >> 3);
        uint32_t s1 = LG_ROR32(w[i-2], 17) ^ LG_ROR32(w[i-2], 19) ^ (w[i-2] >> 10);
        w[i] = w[i-16] + s0 + w[i-7] + s1;
    }
    uint32_t a=st[0],b=st[1],c=st[2],d=st[3],e=st[4],f=st[5],g=st[6],h=st[7];
    for (int i = 0; i < 64; i++) {
        uint32_t S1 = LG_ROR32(e, 6) ^ LG_ROR32(e, 11) ^ LG_ROR32(e, 25);
        uint32_t ch = (e & f) ^ ((~e) & g);
        uint32_t t1 = h + S1 + ch + lg_sha_k[i] + w[i];
        uint32_t S0 = LG_ROR32(a, 2) ^ LG_ROR32(a, 13) ^ LG_ROR32(a, 22);
        uint32_t maj = (a & b) ^ (a & c) ^ (b & c);
        uint32_t t2 = S0 + maj;
        h=g; g=f; f=e; e=d+t1; d=c; c=b; b=a; a=t1+t2;
    }
    st[0]+=a; st[1]+=b; st[2]+=c; st[3]+=d; st[4]+=e; st[5]+=f; st[6]+=g; st[7]+=h;
}

static void lg_sha256_hex(const char *msg, char out[65]) {
    uint32_t st[8] = {0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19};
    size_t len = strlen(msg);
    uint8_t blk[64];
    size_t i = 0;
    while (i + 64 <= len) {
        lg_sha_transform(st, (const uint8_t *)(msg + i));
        i += 64;
    }
    size_t rem = len - i;
    memset(blk, 0, 64);
    memcpy(blk, msg + i, rem);
    blk[rem] = 0x80;
    if (rem >= 56) {
        lg_sha_transform(st, blk);
        memset(blk, 0, 64);
    }
    uint64_t bits = (uint64_t)len * 8;
    for (int j = 0; j < 8; j++) blk[63 - j] = (uint8_t)(bits >> (j * 8));
    lg_sha_transform(st, blk);
    for (int j = 0; j < 8; j++) sprintf(out + j*8, "%08x", st[j]);
    out[64] = 0;
}

static char *lg_b64_enc(const unsigned char *in, size_t len, size_t *outlen) {
    static const char *tab = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    char *out = malloc(((len + 2) / 3) * 4 + 1);
    size_t i = 0, o = 0;
    while (i + 3 <= len) {
        uint32_t v = ((uint32_t)in[i] << 16) | ((uint32_t)in[i+1] << 8) | in[i+2];
        out[o++] = tab[(v >> 18) & 63]; out[o++] = tab[(v >> 12) & 63];
        out[o++] = tab[(v >> 6) & 63];  out[o++] = tab[v & 63];
        i += 3;
    }
    if (i + 1 == len) {
        uint32_t v = (uint32_t)in[i] << 16;
        out[o++] = tab[(v >> 18) & 63]; out[o++] = tab[(v >> 12) & 63];
        out[o++] = '='; out[o++] = '=';
    } else if (i + 2 == len) {
        uint32_t v = ((uint32_t)in[i] << 16) | ((uint32_t)in[i+1] << 8);
        out[o++] = tab[(v >> 18) & 63]; out[o++] = tab[(v >> 12) & 63];
        out[o++] = tab[(v >> 6) & 63]; out[o++] = '=';
    }
    out[o] = 0;
    if (outlen) *outlen = o;
    return out;
}

static int lg_b64_val(int c) {
    if (c >= 'A' && c <= 'Z') return c - 'A';
    if (c >= 'a' && c <= 'z') return c - 'a' + 26;
    if (c >= '0' && c <= '9') return c - '0' + 52;
    if (c == '+') return 62;
    if (c == '/') return 63;
    return -1;
}

static unsigned char *lg_b64_dec(const char *s, size_t *outlen) {
    size_t len = strlen(s);
    unsigned char *out = malloc(len + 1);
    size_t o = 0;
    int acc = 0, bits = 0;
    for (size_t i = 0; i < len; i++) {
        int v = lg_b64_val((unsigned char)s[i]);
        if (v < 0) continue;
        acc = ((acc << 6) | v) & 0xFFFFFF;
        bits += 6;
        if (bits >= 8) {
            bits -= 8;
            out[o++] = (unsigned char)((acc >> bits) & 0xFF);
        }
    }
    out[o] = 0;
    if (outlen) *outlen = o;
    return out;
}

static char *lg_hex_enc(const unsigned char *in, size_t len) {
    static const char *h = "0123456789abcdef";
    char *out = malloc(len * 2 + 1);
    for (size_t i = 0; i < len; i++) {
        out[i*2] = h[(in[i] >> 4) & 15];
        out[i*2+1] = h[in[i] & 15];
    }
    out[len*2] = 0;
    return out;
}

static unsigned char *lg_hex_dec(const char *s, size_t *outlen) {
    size_t len = strlen(s);
    unsigned char *out = malloc(len / 2 + 1);
    size_t o = 0;
    for (size_t i = 0; i + 1 < len; i += 2) {
        int hi = (s[i] >= '0' && s[i] <= '9') ? s[i]-'0' : (s[i] >= 'a' && s[i] <= 'f') ? s[i]-'a'+10 :
                 (s[i] >= 'A' && s[i] <= 'F') ? s[i]-'A'+10 : 0;
        int lo = (s[i+1] >= '0' && s[i+1] <= '9') ? s[i+1]-'0' : (s[i+1] >= 'a' && s[i+1] <= 'f') ? s[i+1]-'a'+10 :
                 (s[i+1] >= 'A' && s[i+1] <= 'F') ? s[i+1]-'A'+10 : 0;
        out[o++] = (unsigned char)((hi << 4) | lo);
    }
    out[o] = 0;
    if (outlen) *outlen = o;
    return out;
}

static Valor lg_ext_puerto_abierto(const char *host, int puerto) {
#ifdef _WIN32
    (void)host; (void)puerto;
    return val_num(0);
#else
    struct addrinfo hints, *res = NULL;
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    char portstr[16];
    snprintf(portstr, sizeof(portstr), "%d", puerto);
    if (getaddrinfo(host, portstr, &hints, &res) != 0) return val_num(0);
    int abierto = 0;
    for (struct addrinfo *rp = res; rp && !abierto; rp = rp->ai_next) {
        int fd = socket(rp->ai_family, rp->ai_socktype, rp->ai_protocol);
        if (fd < 0) continue;
        int fl = fcntl(fd, F_GETFL, 0);
        if (fl >= 0) fcntl(fd, F_SETFL, fl | O_NONBLOCK);
        int r = connect(fd, rp->ai_addr, (socklen_t)rp->ai_addrlen);
        if (r == 0) abierto = 1;
        else if (errno == EINPROGRESS) {
            fd_set wf;
            FD_ZERO(&wf);
            FD_SET(fd, &wf);
            struct timeval tv;
            tv.tv_sec = 2; tv.tv_usec = 0;
            if (select(fd + 1, NULL, &wf, NULL, &tv) > 0) {
                int err = 0;
                socklen_t el = sizeof(err);
                if (getsockopt(fd, SOL_SOCKET, SO_ERROR, (char *)&err, &el) == 0 && err == 0) abierto = 1;
            }
        }
        close(fd);
    }
    freeaddrinfo(res);
    return val_num(abierto ? 1 : 0);
#endif
}

/* ---------------------------------------------------------------------
 * 4) COMPUTACION CUANTICA (simulador de vector de estado)
 * ------------------------------------------------------------------- */
#define LG_MAX_QUBITS 10
#define LG_MAX_QREGS 8
typedef struct {
    int n;
    double *re;
    double *im;
    int usado;
} LGQReg;
static LGQReg lg_qregs[LG_MAX_QREGS];

static int lg_qreg_ok(int id) {
    return id >= 0 && id < LG_MAX_QREGS && lg_qregs[id].usado;
}

static void lg_q_aplicar1(LGQReg *r, int q, double u00, double u01, double u10, double u11) {
    int N = 1 << r->n;
    int bit = 1 << q;
    for (int i = 0; i < N; i++) {
        if (i & bit) continue;
        int j = i | bit;
        double ar = r->re[i], ai = r->im[i], br = r->re[j], bi = r->im[j];
        r->re[i] = u00 * ar + u01 * br;
        r->im[i] = u00 * ai + u01 * bi;
        r->re[j] = u10 * ar + u11 * br;
        r->im[j] = u10 * ai + u11 * bi;
    }
}

static Valor lg_ext_qubit_crear(int n, int linea) {
    if (n < 1 || n > LG_MAX_QUBITS) { error_suave("qubit_crear: n debe estar entre 1 y 10", linea); return val_num(-1); }
    int id = -1;
    for (int i = 0; i < LG_MAX_QREGS; i++) if (!lg_qregs[i].usado) { id = i; break; }
    if (id < 0) { error_suave("qubit_crear: no hay registros libres (max 8)", linea); return val_num(-1); }
    LGQReg *r = &lg_qregs[id];
    int N = 1 << n;
    r->n = n;
    r->re = calloc(N, sizeof(double));
    r->im = calloc(N, sizeof(double));
    r->re[0] = 1.0;
    r->usado = 1;
    return val_num(id);
}

static Valor lg_ext_qubit_estado(int id, int linea) {
    if (!lg_qreg_ok(id)) { error_suave("qubit: id invalido", linea); return val_str(""); }
    LGQReg *r = &lg_qregs[id];
    int N = 1 << r->n;
    WBuf wb = {0};
    char tmp[160];
    int primero = 1;
    for (int i = 0; i < N; i++) {
        double p = r->re[i]*r->re[i] + r->im[i]*r->im[i];
        if (p < 1e-12) continue;
        if (!primero) wb_add(&wb, " + ");
        primero = 0;
        snprintf(tmp, sizeof(tmp), "%.4f%+.4fi|", r->re[i], r->im[i]);
        wb_add(&wb, tmp);
        for (int q = r->n - 1; q >= 0; q--) {
            char b[2]; b[0] = (i >> q) & 1 ? '1' : '0'; b[1] = 0;
            wb_add(&wb, b);
        }
        wb_add(&wb, ">");
    }
    Valor res = val_str(wb.d ? wb.d : "");
    free(wb.d);
    return res;
}

static Valor lg_ext_qubit_medir(int id, int q, int linea) {
    if (!lg_qreg_ok(id) || q < 0 || q >= lg_qregs[id].n) { error_suave("qubit_medir: argumentos invalidos", linea); return val_num(0); }
    LGQReg *r = &lg_qregs[id];
    int N = 1 << r->n;
    int bit = 1 << q;
    double p1 = 0.0;
    for (int i = 0; i < N; i++) if (i & bit) p1 += r->re[i]*r->re[i] + r->im[i]*r->im[i];
    double rnd = (double)rand() / ((double)RAND_MAX + 1.0);
    int colapso = (rnd < p1) ? 1 : 0;
    double norm = 0.0;
    for (int i = 0; i < N; i++) {
        int b = (i & bit) ? 1 : 0;
        if (b != colapso) { r->re[i] = 0; r->im[i] = 0; }
        else norm += r->re[i]*r->re[i] + r->im[i]*r->im[i];
    }
    if (norm > 1e-12) {
        norm = sqrt(norm);
        for (int i = 0; i < N; i++) { r->re[i] /= norm; r->im[i] /= norm; }
    }
    return val_num(colapso);
}

static void lg_qubits_liberar_todo(void) {
    for (int i = 0; i < LG_MAX_QREGS; i++) {
        if (lg_qregs[i].usado) {
            int N = 1 << lg_qregs[i].n;
            if (lg_qregs[i].re) { lg_wipe(lg_qregs[i].re, (size_t)N * sizeof(double)); free(lg_qregs[i].re); }
            if (lg_qregs[i].im) { lg_wipe(lg_qregs[i].im, (size_t)N * sizeof(double)); free(lg_qregs[i].im); }
            lg_wipe(&lg_qregs[i], sizeof(LGQReg));
        }
    }
}

/* ---------------------------------------------------------------------
 * 5) LLAVE DE DESTRUCCION / AUTODESTRUCCION CONTROLADA
 * ------------------------------------------------------------------- */
#define LG_MUS_SR 44100
#define LG_MAX_MUS 4
typedef struct {
    int16_t *datos;
    size_t n, cap;
    int usado;
} LGCancion;
static LGCancion lg_canciones[LG_MAX_MUS];

static char lg_llave_hash[65] = "";
static int lg_llave_activa = 0;
static int lg_destruccion_activada = 0;

/* Borra y libera un valor recursivamente (texto, listas, diccionarios, matrices). */
static void lg_wipe_valor(Valor *v) {
    if (!v) return;
    if ((v->tipo == T_STR || v->tipo == T_ADN) && v->str) {
        lg_wipe(v->str, strlen(v->str));
        free(v->str);
        v->str = NULL;
    } else if (v->tipo == T_LISTA && v->lista) {
        for (int i = 0; i < v->tam_lista; i++) lg_wipe_valor(&v->lista[i]);
        lg_wipe(v->lista, (size_t)v->tam_lista * sizeof(Valor));
        free(v->lista);
        v->lista = NULL;
    } else if ((v->tipo == T_DICT || v->tipo == T_OBJ) && v->dict_claves) {
        for (int i = 0; i < v->tam_dict; i++) {
            if (v->dict_claves[i]) {
                lg_wipe(v->dict_claves[i], strlen(v->dict_claves[i]));
                free(v->dict_claves[i]);
            }
            if (v->dict_vals) lg_wipe_valor(&v->dict_vals[i]);
        }
        lg_wipe(v->dict_claves, (size_t)v->tam_dict * sizeof(char *));
        free(v->dict_claves);
        v->dict_claves = NULL;
        if (v->dict_vals) {
            lg_wipe(v->dict_vals, (size_t)v->tam_dict * sizeof(Valor));
            free(v->dict_vals);
            v->dict_vals = NULL;
        }
    }
    if (v->tipo == T_OBJ && v->clase_nombre) {
        lg_wipe(v->clase_nombre, strlen(v->clase_nombre));
        free(v->clase_nombre);
        v->clase_nombre = NULL;
    }
    if (v->tipo == T_MATRIZ && v->mat) {
        if (v->mat->data) {
            lg_wipe(v->mat->data, (size_t)v->mat->filas * v->mat->cols * sizeof(double));
            free(v->mat->data);
        }
        free(v->mat);
        v->mat = NULL;
    }
    lg_wipe(v, sizeof(Valor));
}

static void lg_autodestruirse(void) {
    lg_destruccion_activada = 1;
    fprintf(stderr, "\n[LG] LLAVE DE DESTRUCCION ACTIVADA. Borrando memoria y cerrando.\n");

    /* 1) Cerrar recursos externos */
    for (int i = 0; i < narch; i++) { if (g_archivos[i]) { fclose(g_archivos[i]); g_archivos[i] = NULL; } }
    narch = 0;
    for (int i = 0; i < ndbs; i++) { if (g_dbs[i]) { sqlite3_close(g_dbs[i]); g_dbs[i] = NULL; } }
    ndbs = 0;
    for (int i = 0; i < nserv; i++) { close(g_servidores[i]); g_servidores[i] = -1; }
    nserv = 0;

    /* 2) Borrar y liberar cada variable de todos los scopes (incluido el heap) */
    for (int s = 0; s < nscopes; s++) {
        if (scopes[s].vars) {
            LgHtIter it; lg_ht_iter_inicio(&it, scopes[s].vars);
            const char *k; void *v;
            while (lg_ht_iter_siguiente(&it, &k, &v)) {
                Variable *var = (Variable *)v;
                if (var) { lg_wipe_valor(&var->val); free(var); }
            }
            lg_ht_liberar(scopes[s].vars, NULL);
            scopes[s].vars = NULL;
        }
    }
    nscopes = 1;

    /* 3) Borrar variables de closures guardadas en las funciones */
    if (funcs_da) {
        for (size_t i = 0; i < funcs_da->count; i++) {
            Funcion *ff = (Funcion *)lg_da_obtener(funcs_da, i);
            if (!ff) continue;
            for (int j = 0; j < ff->closure_nvars && j < MAX_VARS_PER_SCOPE; j++) {
                lg_wipe_valor(&ff->closure_vars[j].val);
                lg_wipe(ff->closure_vars[j].nombre, sizeof(ff->closure_vars[j].nombre));
            }
            lg_wipe(ff->nombre, sizeof(ff->nombre));
        }
        lg_da_liberar(funcs_da);
        funcs_da = lg_da_crear(sizeof(Funcion), 16);
    }
    lg_wipe(&valor_retorno, sizeof(valor_retorno));

    /* 4) Borrar el codigo fuente cargado en memoria y los buffers */
    for (int i = 0; i < n; i++) {
        if (g_L[i]) { lg_wipe(g_L[i], strlen(g_L[i])); free(g_L[i]); g_L[i] = NULL; }
        g_es_modulo[i] = 0;
    }
    n = 0;
    if (http_buf) { lg_wipe(http_buf, http_buf_len); free(http_buf); http_buf = NULL; http_buf_len = 0; }
    lg_wipe(mensaje_error, sizeof(mensaje_error));
    lg_wipe(g_clases, g_clases_cap * sizeof(Clase));
    nclases = 0;

    /* 5) Borrar claves, simulador cuantico y pistas de musica */
    lg_wipe(lg_llave_hash, sizeof(lg_llave_hash));
    lg_qubits_liberar_todo();
    for (int i = 0; i < LG_MAX_MUS; i++) {
        if (lg_canciones[i].datos) {
            lg_wipe(lg_canciones[i].datos, lg_canciones[i].n * sizeof(int16_t));
            free(lg_canciones[i].datos);
        }
        lg_wipe(&lg_canciones[i], sizeof(LGCancion));
    }

    /* 6) Borrar el certificado de la llave y el estado de intentos */
    lg_wipe(lg_qregs, sizeof(lg_qregs));
    lg_wipe(g_archivos, g_archivos_cap*sizeof(FILE*));
    lg_wipe(g_dbs, g_dbs_cap*sizeof(sqlite3*));
    lg_wipe(g_servidores, g_servidores_cap*sizeof(int));

    const char *borrar = getenv("LG_BORRAR_ORIGEN");
    if (borrar && !strcmp(borrar, "1") && lg_archivo_actual) {
        remove(lg_archivo_actual);
        fprintf(stderr, "[LG] Archivo origen eliminado: %s\n", lg_archivo_actual);
    }
    curl_global_cleanup();
    fflush(stdout);
    fflush(stderr);
    exit(0);
}

static Valor lg_ext_autodestruir(const char *clave, int linea) {
    if (!lg_llave_activa) {
        error_suave("autodestruir: primero usa llave_destruccion(\"tu clave\")", linea);
        return val_num(0);
    }
    char h[65];
    lg_sha256_hex(clave, h);
    if (!strcmp(h, lg_llave_hash)) {
        lg_autodestruirse();
        return val_num(1);
    }
    fprintf(stderr, "[LG] autodestruir: llave incorrecta (linea %d)\n", linea);
    return val_num(0);
}

/* ---------------------------------------------------------------------
 * 6) MUSICA (sintesis senoidal + exportacion WAV)
 * ------------------------------------------------------------------- */
static int lg_mus_ok(int id) {
    return id >= 0 && id < LG_MAX_MUS && lg_canciones[id].usado;
}

static void lg_mus_push(int id, double muestra) {
    LGCancion *c = &lg_canciones[id];
    if (c->n >= c->cap) {
        c->cap = c->cap ? c->cap * 2 : 4096;
        c->datos = realloc(c->datos, c->cap * sizeof(int16_t));
    }
    if (muestra > 1.0) muestra = 1.0;
    if (muestra < -1.0) muestra = -1.0;
    c->datos[c->n++] = (int16_t)(muestra * 32767.0);
}

static double lg_nota_freq(const char *nota) {
    /* Acepta nombres tipo DO4, RE#5, LA4, C4, A4, silencio */
    static const struct { const char *n; int semitono; } base[] = {
        {"DO",0},{"RE",2},{"MI",4},{"FA",5},{"SOL",7},{"LA",9},{"SI",11},
        {"C",0},{"D",2},{"E",4},{"F",5},{"G",7},{"A",9},{"B",11}
    };
    char up[32];
    size_t len = strlen(nota);
    if (len >= sizeof(up)) len = sizeof(up) - 1;
    for (size_t i = 0; i < len; i++) up[i] = (char)toupper((unsigned char)nota[i]);
    up[len] = 0;
    if (!strcmp(up, "SILENCIO") || !strcmp(up, "REST")) return 0.0;
    int semitono = -1;
    size_t usado = 0;
    /* Probar las claves mas largas primero */
    for (int k = 0; k < 14; k++) {
        size_t bl = strlen(base[k].n);
        if (!strncmp(up, base[k].n, bl)) { semitono = base[k].semitono; usado = bl; break; }
    }
    if (semitono < 0) return 0.0;
    int alter = 0;
    if (up[usado] == '#') { alter = 1; usado++; }
    else if (up[usado] == 'b') { alter = -1; usado++; }
    int octava = 4;
    if (up[usado] >= '0' && up[usado] <= '8') octava = up[usado] - '0';
    double midi = (octava + 1) * 12 + semitono + alter;
    return 440.0 * pow(2.0, (midi - 69.0) / 12.0);
}

static void lg_mus_sint(int id, double freqs[], int nf, int ms) {
    int total = (int)((long long)ms * LG_MUS_SR / 1000);
    if (total < 0) total = 0;
    int fade = 441; /* 10 ms */
    if (fade > total / 2) fade = total / 2;
    for (int i = 0; i < total; i++) {
        double t = (double)i / LG_MUS_SR;
        double v = 0.0;
        for (int k = 0; k < nf; k++) {
            if (freqs[k] > 0.0) v += sin(2.0 * M_PI * freqs[k] * t);
        }
        v *= 0.35 / (nf > 0 ? nf : 1);
        double env = 1.0;
        if (i < fade) env = (double)i / fade;
        if (i > total - fade) env = (double)(total - i) / fade;
        lg_mus_push(id, v * env);
    }
}

static Valor lg_ext_musica_guardar(int id, const char *ruta, int linea) {
    if (!lg_mus_ok(id)) { error_suave("musica_guardar: id invalido", linea); return val_num(0); }
    LGCancion *c = &lg_canciones[id];
    FILE *f = fopen(ruta, "wb");
    if (!f) { error_suave("musica_guardar: no se pudo crear el archivo", linea); return val_num(0); }
    uint32_t datos_bytes = (uint32_t)(c->n * 2);
    uint32_t riff = 36 + datos_bytes;
    uint32_t sr = LG_MUS_SR;
    uint16_t canales = 1, bits = 16;
    uint32_t byte_rate = sr * canales * bits / 8;
    uint16_t align = canales * bits / 8;
    uint32_t sub1 = 16;
    uint16_t audio = 1;
    fwrite("RIFF", 1, 4, f); fwrite(&riff, 4, 1, f); fwrite("WAVE", 1, 4, f);
    fwrite("fmt ", 1, 4, f); fwrite(&sub1, 4, 1, f); fwrite(&audio, 2, 1, f);
    fwrite(&canales, 2, 1, f); fwrite(&sr, 4, 1, f); fwrite(&byte_rate, 4, 1, f);
    fwrite(&align, 2, 1, f); fwrite(&bits, 2, 1, f);
    fwrite("data", 1, 4, f); fwrite(&datos_bytes, 4, 1, f);
    if (datos_bytes > 0) fwrite(c->datos, 2, c->n, f);
    fclose(f);
    return val_num(1);
}

/* ---------------------------------------------------------------------
 * DESPACHADOR: llamar desde llamar_funcion() al inicio
 * ------------------------------------------------------------------- */
static Valor lg_extras_dispatch(const char *fn, int *manejado, int linea) {
    *manejado = 0;
    /* Solo intentar con funciones de este modulo */
    static const char *nombres[] = {
        "recomendacion","revisar","ayuda",
        "sistema_operativo","orden_compilacion",
        "sha256","base64","base64_decodificar","hex_codificar","hex_decodificar",
        "cifrar_xor","descifrar_xor","generar_clave","fuerza_clave","puerto_abierto",
        "qubit_crear","qubit_h","qubit_x","qubit_z","qubit_cnot","qubit_medir",
        "qubit_prob","qubit_estado","qubit_liberar",
        "llave_destruccion","autodestruir","hay_llave",
        "musica_crear","musica_nota","musica_tono","musica_acorde","musica_silencio",
        "musica_guardar","musica_duracion","musica_liberar"
    };
    int conocido = 0;
    for (size_t i = 0; i < sizeof(nombres)/sizeof(nombres[0]); i++) {
        if (!strcmp(fn, nombres[i])) { conocido = 1; break; }
    }
    if (!conocido) return val_num(0);
    *manejado = 1;

    Valor a[6];
    int n = lg_ext_parse_args(a, 6);

    /* --- Simplicidad --- */
    if (!strcmp(fn, "recomendacion")) {
        lg_ext_liberar(a, n);
        return lg_ext_recomendacion();
    }
    if (!strcmp(fn, "ayuda")) {
        lg_ext_liberar(a, n);
        return lg_ext_ayuda();
    }
    if (!strcmp(fn, "revisar")) {
        if (!lg_ext_args_min(n, 1, linea)) return val_num(0);
        const char *ruta = lg_ext_req_str(a[0], "revisar requiere ruta", linea);
        Valor r = lg_ext_revisar(ruta, linea);
        lg_ext_liberar(a, n);
        return r;
    }

    /* --- Plataforma --- */
    if (!strcmp(fn, "sistema_operativo")) {
        lg_ext_liberar(a, n);
        return lg_ext_sistema_operativo();
    }
    if (!strcmp(fn, "orden_compilacion")) {
        if (!lg_ext_args_min(n, 1, linea)) return val_num(0);
        const char *t = lg_ext_req_str(a[0], "orden_compilacion requiere tipo", linea);
        Valor r = lg_ext_orden_compilacion(t, linea);
        lg_ext_liberar(a, n);
        return r;
    }

    /* --- Seguridad --- */
    if (!strcmp(fn, "sha256")) {
        if (!lg_ext_args_min(n, 1, linea)) return val_num(0);
        const char *t = lg_ext_req_str(a[0], "sha256 requiere texto", linea);
        char h[65];
        lg_sha256_hex(t, h);
        lg_ext_liberar(a, n);
        return val_str(h);
    }
    if (!strcmp(fn, "base64")) {
        if (!lg_ext_args_min(n, 1, linea)) return val_num(0);
        const char *t = lg_ext_req_str(a[0], "base64 requiere texto", linea);
        char *b = lg_b64_enc((const unsigned char *)t, strlen(t), NULL);
        Valor r = val_str(b);
        free(b); lg_ext_liberar(a, n);
        return r;
    }
    if (!strcmp(fn, "base64_decodificar")) {
        if (!lg_ext_args_min(n, 1, linea)) return val_num(0);
        const char *t = lg_ext_req_str(a[0], "base64_decodificar requiere texto", linea);
        size_t l = 0;
        unsigned char *b = lg_b64_dec(t, &l);
        Valor r = val_str((const char *)b);
        free(b); lg_ext_liberar(a, n);
        return r;
    }
    if (!strcmp(fn, "hex_codificar")) {
        if (!lg_ext_args_min(n, 1, linea)) return val_num(0);
        const char *t = lg_ext_req_str(a[0], "hex_codificar requiere texto", linea);
        char *h = lg_hex_enc((const unsigned char *)t, strlen(t));
        Valor r = val_str(h);
        free(h); lg_ext_liberar(a, n);
        return r;
    }
    if (!strcmp(fn, "hex_decodificar")) {
        if (!lg_ext_args_min(n, 1, linea)) return val_num(0);
        const char *t = lg_ext_req_str(a[0], "hex_decodificar requiere texto", linea);
        size_t l = 0;
        unsigned char *b = lg_hex_dec(t, &l);
        Valor r = val_str((const char *)b);
        free(b); lg_ext_liberar(a, n);
        return r;
    }
    if (!strcmp(fn, "cifrar_xor")) {
        if (!lg_ext_args_min(n, 2, linea)) return val_num(0);
        const char *t = lg_ext_req_str(a[0], "cifrar_xor requiere texto", linea);
        const char *k = lg_ext_req_str(a[1], "cifrar_xor requiere clave", linea);
        size_t tl = strlen(t), kl = strlen(k);
        if (!kl) { lg_ext_liberar(a, n); error_suave("cifrar_xor: clave vacia", linea); return val_str(""); }
        unsigned char *out = malloc(tl + 1);
        for (size_t i = 0; i < tl; i++) out[i] = (unsigned char)t[i] ^ (unsigned char)k[i % kl];
        char *h = lg_hex_enc(out, tl);
        Valor r = val_str(h);
        free(out); free(h); lg_ext_liberar(a, n);
        return r;
    }
    if (!strcmp(fn, "descifrar_xor")) {
        if (!lg_ext_args_min(n, 2, linea)) return val_num(0);
        const char *t = lg_ext_req_str(a[0], "descifrar_xor requiere hex", linea);
        const char *k = lg_ext_req_str(a[1], "descifrar_xor requiere clave", linea);
        size_t l = 0, kl = strlen(k);
        unsigned char *b = lg_hex_dec(t, &l);
        if (!kl) { free(b); lg_ext_liberar(a, n); error_suave("descifrar_xor: clave vacia", linea); return val_str(""); }
        char *out = malloc(l + 1);
        for (size_t i = 0; i < l; i++) out[i] = (char)(b[i] ^ (unsigned char)k[i % kl]);
        out[l] = 0;
        Valor r = val_str(out);
        free(out); free(b); lg_ext_liberar(a, n);
        return r;
    }
    if (!strcmp(fn, "generar_clave")) {
        int largo = 16;
        if (n >= 1) largo = (int)a[0].num;
        if (largo < 4) largo = 4;
        if (largo > 256) largo = 256;
        const char *abc = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789!@#$%&*";
        int al = (int)strlen(abc);
        char out[257];
        for (int i = 0; i < largo; i++) out[i] = abc[rand() % al];
        out[largo] = 0;
        lg_ext_liberar(a, n);
        return val_str(out);
    }
    if (!strcmp(fn, "fuerza_clave")) {
        if (!lg_ext_args_min(n, 1, linea)) return val_num(0);
        const char *c = lg_ext_req_str(a[0], "fuerza_clave requiere texto", linea);
        int len = (int)strlen(c), may = 0, min = 0, dig = 0, sim = 0;
        for (int i = 0; i < len; i++) {
            unsigned char ch = (unsigned char)c[i];
            if (isupper(ch)) may = 1;
            else if (islower(ch)) min = 1;
            else if (isdigit(ch)) dig = 1;
            else sim = 1;
        }
        int score = 0;
        if (len >= 8) score += 15;
        if (len >= 12) score += 15;
        if (len >= 16) score += 10;
        score += may * 15 + min * 15 + dig * 15 + sim * 15;
        if (score > 100) score = 100;
        lg_ext_liberar(a, n);
        return val_num(score);
    }
    if (!strcmp(fn, "puerto_abierto")) {
        if (!lg_ext_args_min(n, 2, linea)) return val_num(0);
        const char *host = lg_ext_req_str(a[0], "puerto_abierto requiere host", linea);
        int puerto = (int)a[1].num;
        Valor r = lg_ext_puerto_abierto(host, puerto);
        lg_ext_liberar(a, n);
        return r;
    }

    /* --- Cuantica --- */
    if (!strcmp(fn, "qubit_crear")) {
        if (!lg_ext_args_min(n, 1, linea)) return val_num(0);
        int qn = (int)a[0].num;
        lg_ext_liberar(a, n);
        return lg_ext_qubit_crear(qn, linea);
    }
    if (!strcmp(fn, "qubit_h") || !strcmp(fn, "qubit_x") || !strcmp(fn, "qubit_z")) {
        if (!lg_ext_args_min(n, 2, linea)) return val_num(0);
        int id = (int)a[0].num, q = (int)a[1].num;
        lg_ext_liberar(a, n);
        if (!lg_qreg_ok(id) || q < 0 || q >= lg_qregs[id].n) { error_suave("qubit: id o qubit invalido", linea); return val_num(0); }
        const double s2 = 0.70710678118654752;
        if (!strcmp(fn, "qubit_h")) lg_q_aplicar1(&lg_qregs[id], q, s2, s2, s2, -s2);
        else if (!strcmp(fn, "qubit_x")) lg_q_aplicar1(&lg_qregs[id], q, 0, 1, 1, 0);
        else lg_q_aplicar1(&lg_qregs[id], q, 1, 0, 0, -1);
        return val_num(1);
    }
    if (!strcmp(fn, "qubit_cnot")) {
        if (!lg_ext_args_min(n, 3, linea)) return val_num(0);
        int id = (int)a[0].num, c = (int)a[1].num, t = (int)a[2].num;
        lg_ext_liberar(a, n);
        if (!lg_qreg_ok(id) || c == t || c < 0 || t < 0 || c >= lg_qregs[id].n || t >= lg_qregs[id].n) {
            error_suave("qubit_cnot: argumentos invalidos", linea); return val_num(0);
        }
        LGQReg *r = &lg_qregs[id];
        int N = 1 << r->n, bc = 1 << c, bt = 1 << t;
        for (int i = 0; i < N; i++) {
            if ((i & bc) && !(i & bt)) {
                int j = i | bt;
                double re = r->re[i], im = r->im[i];
                r->re[i] = r->re[j]; r->im[i] = r->im[j];
                r->re[j] = re; r->im[j] = im;
            }
        }
        return val_num(1);
    }
    if (!strcmp(fn, "qubit_medir")) {
        if (!lg_ext_args_min(n, 2, linea)) return val_num(0);
        int id = (int)a[0].num, q = (int)a[1].num;
        lg_ext_liberar(a, n);
        return lg_ext_qubit_medir(id, q, linea);
    }
    if (!strcmp(fn, "qubit_prob")) {
        if (!lg_ext_args_min(n, 2, linea)) return val_num(0);
        int id = (int)a[0].num, est = (int)a[1].num;
        lg_ext_liberar(a, n);
        if (!lg_qreg_ok(id) || est < 0 || est >= (1 << lg_qregs[id].n)) { error_suave("qubit_prob: argumentos invalidos", linea); return val_num(0); }
        LGQReg *r = &lg_qregs[id];
        return val_num(r->re[est]*r->re[est] + r->im[est]*r->im[est]);
    }
    if (!strcmp(fn, "qubit_estado")) {
        if (!lg_ext_args_min(n, 1, linea)) return val_num(0);
        int id = (int)a[0].num;
        lg_ext_liberar(a, n);
        return lg_ext_qubit_estado(id, linea);
    }
    if (!strcmp(fn, "qubit_liberar")) {
        if (!lg_ext_args_min(n, 1, linea)) return val_num(0);
        int id = (int)a[0].num;
        lg_ext_liberar(a, n);
        if (lg_qreg_ok(id)) {
            free(lg_qregs[id].re); free(lg_qregs[id].im);
            memset(&lg_qregs[id], 0, sizeof(LGQReg));
            return val_num(1);
        }
        return val_num(0);
    }

    /* --- Destruccion --- */
    if (!strcmp(fn, "llave_destruccion")) {
        if (!lg_ext_args_min(n, 1, linea)) return val_num(0);
        const char *c = lg_ext_req_str(a[0], "llave_destruccion requiere clave", linea);
        if (!strlen(c)) { lg_ext_liberar(a, n); error_suave("llave_destruccion: clave vacia", linea); return val_num(0); }
        lg_sha256_hex(c, lg_llave_hash);
        lg_llave_activa = 1;
        lg_ext_liberar(a, n);
        return val_num(1);
    }
    if (!strcmp(fn, "hay_llave")) {
        lg_ext_liberar(a, n);
        return val_num(lg_llave_activa ? 1 : 0);
    }
    if (!strcmp(fn, "autodestruir")) {
        const char *c = "";
        if (n >= 1) c = lg_ext_req_str(a[0], "autodestruir requiere clave", linea);
        Valor r = lg_ext_autodestruir(c, linea);
        lg_ext_liberar(a, n);
        return r;
    }

    /* --- Musica --- */
    if (!strcmp(fn, "musica_crear")) {
        lg_ext_liberar(a, n);
        int id = -1;
        for (int i = 0; i < LG_MAX_MUS; i++) if (!lg_canciones[i].usado) { id = i; break; }
        if (id < 0) { error_suave("musica_crear: no hay pistas libres (max 4)", linea); return val_num(-1); }
        lg_canciones[id].usado = 1;
        return val_num(id);
    }
    if (!strcmp(fn, "musica_nota")) {
        if (!lg_ext_args_min(n, 3, linea)) return val_num(0);
        int id = (int)a[0].num;
        double freq = a[1].num;
        int ms = (int)a[2].num;
        lg_ext_liberar(a, n);
        if (!lg_mus_ok(id)) { error_suave("musica_nota: id invalido", linea); return val_num(0); }
        if (ms < 0) ms = 0;
        if (ms > 60000) ms = 60000;
        double f[1] = { freq };
        lg_mus_sint(id, f, 1, ms);
        return val_num(1);
    }
    if (!strcmp(fn, "musica_tono")) {
        if (!lg_ext_args_min(n, 3, linea)) return val_num(0);
        int id = (int)a[0].num;
        const char *nota = lg_ext_req_str(a[1], "musica_tono requiere nota", linea);
        int ms = (int)a[2].num;
        double freq = lg_nota_freq(nota);
        lg_ext_liberar(a, n);
        if (!lg_mus_ok(id)) { error_suave("musica_tono: id invalido", linea); return val_num(0); }
        if (ms < 0) ms = 0;
        if (ms > 60000) ms = 60000;
        double f[1] = { freq };
        lg_mus_sint(id, f, 1, ms);
        return val_num(1);
    }
    if (!strcmp(fn, "musica_acorde")) {
        if (!lg_ext_args_min(n, 3, linea)) return val_num(0);
        int id = (int)a[0].num;
        const char *csv = lg_ext_req_str(a[1], "musica_acorde requiere notas separadas por coma", linea);
        int ms = (int)a[2].num;
        double freqs[8];
        int nf = 0;
        char *copy = strdup(csv);
        char *tok = strtok(copy, ",");
        while (tok && nf < 8) {
            while (*tok == ' ') tok++;
            freqs[nf++] = lg_nota_freq(tok);
            tok = strtok(NULL, ",");
        }
        free(copy);
        lg_ext_liberar(a, n);
        if (!lg_mus_ok(id)) { error_suave("musica_acorde: id invalido", linea); return val_num(0); }
        if (ms < 0) ms = 0;
        if (ms > 60000) ms = 60000;
        lg_mus_sint(id, freqs, nf, ms);
        return val_num(1);
    }
    if (!strcmp(fn, "musica_silencio")) {
        if (!lg_ext_args_min(n, 2, linea)) return val_num(0);
        int id = (int)a[0].num;
        int ms = (int)a[1].num;
        lg_ext_liberar(a, n);
        if (!lg_mus_ok(id)) { error_suave("musica_silencio: id invalido", linea); return val_num(0); }
        if (ms < 0) ms = 0;
        if (ms > 60000) ms = 60000;
        double f[1] = { 0.0 };
        lg_mus_sint(id, f, 1, ms);
        return val_num(1);
    }
    if (!strcmp(fn, "musica_guardar")) {
        if (!lg_ext_args_min(n, 2, linea)) return val_num(0);
        int id = (int)a[0].num;
        const char *ruta = lg_ext_req_str(a[1], "musica_guardar requiere ruta", linea);
        Valor r = lg_ext_musica_guardar(id, ruta, linea);
        lg_ext_liberar(a, n);
        return r;
    }
    if (!strcmp(fn, "musica_duracion")) {
        if (!lg_ext_args_min(n, 1, linea)) return val_num(0);
        int id = (int)a[0].num;
        lg_ext_liberar(a, n);
        if (!lg_mus_ok(id)) { error_suave("musica_duracion: id invalido", linea); return val_num(0); }
        return val_num((double)lg_canciones[id].n * 1000.0 / LG_MUS_SR);
    }
    if (!strcmp(fn, "musica_liberar")) {
        if (!lg_ext_args_min(n, 1, linea)) return val_num(0);
        int id = (int)a[0].num;
        lg_ext_liberar(a, n);
        if (lg_mus_ok(id)) {
            free(lg_canciones[id].datos);
            memset(&lg_canciones[id], 0, sizeof(LGCancion));
            return val_num(1);
        }
        return val_num(0);
    }

    return val_num(0);
}

#endif /* LG_EXTRAS_H */
