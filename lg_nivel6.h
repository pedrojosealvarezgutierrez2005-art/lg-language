/* =====================================================================
 * LG / PJScript - Modulo "nivel 6" (lg_nivel6.h)
 * Se incluye en lg.c despues de lg_mejoras.h, antes de llamar_funcion().
 * Motores propios, sin lenguajes externos:
 *   - Biblioteca estandar ampliada (texto, listas, numeros, archivos)
 *   - Marco de pruebas nativo
 *   - Formateador de codigo
 *   - Gestor de paquetes con formato LGPAQUETE propio
 *   - Interfaz nativa (FFI) con dlopen / LoadLibrary
 *   - Procesos hijos con fork/exec (POSIX)
 *   - Trazas de ejecucion y pila de llamadas
 * ===================================================================== */
#ifndef LG_NIVEL6_H
#define LG_NIVEL6_H

#include <errno.h>
#include <sys/stat.h>
#ifndef _WIN32
#include <dirent.h>
#include <dlfcn.h>
#include <sys/wait.h>
#include <sys/types.h>
#else
#include <windows.h>
#include <direct.h>
#endif

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

/* Datos globales de ejecucion (se llenan en main). */
static int lg_argc_global = 0;
static char **lg_argv_global = NULL;
static char lg_ejecutable_ruta[1024] = "";

static Valor lg_n6_lista_vacia(void) {
    Valor v = val_num(0);
    v.tipo = T_LISTA;
    v.tam_lista = 0;
    v.lista = NULL;
    return v;
}

static char *lg_n6_leer_archivo_completo(const char *ruta, size_t *n_out) {
    FILE *f = fopen(ruta, "rb");
    if (!f) return NULL;
    if (fseek(f, 0, SEEK_END) != 0) { fclose(f); return NULL; }
    long t = ftell(f);
    if (t < 0) { fclose(f); return NULL; }
    rewind(f);
    char *buf = malloc((size_t)t + 1);
    if (!buf) { fclose(f); return NULL; }
    size_t leido = fread(buf, 1, (size_t)t, f);
    buf[leido] = 0;
    fclose(f);
    if (n_out) *n_out = leido;
    return buf;
}

/* ---------------------------------------------------------------------
 * Utilidades de texto, tipo y listas
 * ------------------------------------------------------------------- */
static const char *lg_n6_tipo_nombre(Valor v) {
    switch (v.tipo) {
    case T_NUM: return "numero";
    case T_STR: return "texto";
    case T_ADN: return "adn";
    case T_LISTA: return "lista";
    case T_DICT: return "diccionario";
    case T_ARCH: return "archivo";
    case T_SQL: return "sql";
    case T_MATRIZ: return "matriz";
    case T_OBJ: return "objeto";
    case T_ESCENA: return "escena";
    case T_NODO: return "nodo";
    default: return "desconocido";
    }
}

static void lg_n6_aplanar_rec(Valor v, Valor **elems, int *tam, int *cap) {
    if (v.tipo == T_LISTA) {
        for (int i = 0; i < v.tam_lista; i++) lg_n6_aplanar_rec(v.lista[i], elems, tam, cap);
        return;
    }
    if (*tam >= *cap) {
        int nc = *cap ? *cap * 2 : 8;
        Valor *ne = realloc(*elems, (size_t)nc * sizeof(Valor));
        if (!ne) return;
        *elems = ne;
        *cap = nc;
    }
    (*elems)[(*tam)++] = val_copy(v);
}

static int lg_n6_glob(const char *pat, const char *txt) {
    const char *star = NULL, *marca = txt;
    while (*txt) {
        if (*pat == '?' || *pat == *txt) { pat++; txt++; }
        else if (*pat == '*') { star = pat++; marca = txt; }
        else if (star) { pat = star + 1; txt = ++marca; }
        else return 0;
    }
    while (*pat == '*') pat++;
    return *pat == 0;
}

static char *lg_n6_capitalizar(const char *t) {
    if (!t) t = "";
    char *r = strdup(t);
    if (!r) return NULL;
    if (r[0] >= 'a' && r[0] <= 'z') r[0] = (char)(r[0] - 'a' + 'A');
    return r;
}

static int lg_n6_empieza_palabra(const char *s, const char *pal) {
    size_t l = strlen(pal);
    if (strncmp(s, pal, l) != 0) return 0;
    char c = s[l];
    return c == 0 || c == ' ' || c == '\t' || c == '(';
}

static char *lg_n6_formatear(const char *texto) {
    if (!texto) texto = "";
    LGMJStr out = {0};
    int depth = 0;
    const char *p = texto;
    for (;;) {
        if (*p == 0) break;
        const char *nl = strchr(p, '\n');
        size_t len = nl ? (size_t)(nl - p) : strlen(p);
        while (len > 0 && (p[len - 1] == ' ' || p[len - 1] == '\t' || p[len - 1] == '\r')) len--;
        size_t ini = 0;
        while (ini < len && (p[ini] == ' ' || p[ini] == '\t')) ini++;
        if (ini >= len) {
            lgstr_addn(&out, "\n", 1);
        } else {
            char *linea = malloc(len - ini + 1);
            if (!linea) { free(out.d); return NULL; }
            memcpy(linea, p + ini, len - ini);
            linea[len - ini] = 0;
            int es_fin = lg_n6_empieza_palabra(linea, "fin");
            int es_medio = lg_n6_empieza_palabra(linea, "sino") || lg_n6_empieza_palabra(linea, "capturar");
            int abre = lg_n6_empieza_palabra(linea, "si") || lg_n6_empieza_palabra(linea, "mientras") ||
                       lg_n6_empieza_palabra(linea, "para") || lg_n6_empieza_palabra(linea, "funcion") ||
                       lg_n6_empieza_palabra(linea, "clase") || lg_n6_empieza_palabra(linea, "intentar");
            if ((es_fin || es_medio) && depth > 0) depth--;
            char sangria[128];
            int nsp = depth * 4;
            if (nsp > (int)sizeof(sangria) - 1) nsp = (int)sizeof(sangria) - 1;
            memset(sangria, ' ', (size_t)nsp);
            lgstr_addn(&out, sangria, (size_t)nsp);
            lgstr_add(&out, linea);
            lgstr_addn(&out, "\n", 1);
            if (es_fin) {
                /* no abre bloque */
            } else if (es_medio) {
                depth++;
            } else if (abre) {
                depth++;
            }
            free(linea);
        }
        if (!nl) break;
        p = nl + 1;
    }
    return lgstr_tomar(&out);
}

static int lg_n6_nombre_paquete_ok(const char *s) {
    if (!s || !*s || strlen(s) > 48) return 0;
    if (strstr(s, "..") || strstr(s, "/") || strstr(s, "\\")) return 0;
    for (const char *q = s; *q; q++) {
        if (!(isalnum((unsigned char)*q) || *q == '_' || *q == '-' || *q == '.')) return 0;
    }
    return 1;
}

static const char *lg_n6_home(void) {
    const char *h = getenv("HOME");
    if (!h || !*h) h = getenv("USERPROFILE");
    return (h && *h) ? h : ".";
}

static void lg_n6_dir_paquetes(char *buf, size_t cap) {
    snprintf(buf, cap, "%s/.lg/paquetes", lg_n6_home());
}

static int lg_n6_crear_carpeta_simple(const char *ruta) {
#ifdef _WIN32
    if (_mkdir(ruta) == 0 || errno == EEXIST) return 1;
#else
    if (mkdir(ruta, 0755) == 0 || errno == EEXIST) return 1;
#endif
    return 0;
}

static int lg_n6_crear_carpetas_paquete(char *dir, size_t cap) {
    char base[768];
    snprintf(base, sizeof(base), "%s/.lg", lg_n6_home());
    lg_n6_crear_carpeta_simple(base);
    lg_n6_dir_paquetes(dir, cap);
    return lg_n6_crear_carpeta_simple(dir);
}

/* ---------------------------------------------------------------------
 * Paquetes LGPAQUETE (formato propio):
 *   LGPAQUETE 1
 *   nombre: ejemplo
 *   version: 1.0.0
 *   --- archivo: principal.pj ---
 *   ...contenido...
 * ------------------------------------------------------------------- */
static Valor lg_n6_paquete_instalar(const char *origen) {
    size_t len = 0;
    char *data = lg_n6_leer_archivo_completo(origen, &len);
    if (!data) {
        fprintf(stderr, "aviso: paquete: no se pudo leer %s\n", origen);
        return val_num(0);
    }
    if (strncmp(data, "LGPAQUETE 1", 11) != 0) {
        fprintf(stderr, "aviso: paquete: formato invalido (se esperaba LGPAQUETE 1)\n");
        free(data);
        return val_num(0);
    }
    char nombre[64] = "";
    char version[64] = "0";
    const char *q = strchr(data, '\n');
    q = q ? q + 1 : data + len;
    /* Leer cabeceras hasta el primer archivo */
    while (*q) {
        const char *nl = strchr(q, '\n');
        size_t ll = nl ? (size_t)(nl - q) : strlen(q);
        if (ll > 200) ll = 200;
        char linea[256];
        memcpy(linea, q, ll);
        linea[ll] = 0;
        if (ll > 0 && linea[ll - 1] == '\r') linea[ll - 1] = 0;
        if (strncmp(linea, "--- archivo:", 12) == 0) break;
        if (strncmp(linea, "nombre:", 7) == 0) {
            char *v = linea + 7;
            while (*v == ' ' || *v == '\t') v++;
            snprintf(nombre, sizeof(nombre), "%.63s", v);
        } else if (strncmp(linea, "version:", 8) == 0) {
            char *v = linea + 8;
            while (*v == ' ' || *v == '\t') v++;
            snprintf(version, sizeof(version), "%.63s", v);
        }
        if (!nl) { q = NULL; break; }
        q = nl + 1;
    }
    if (!lg_n6_nombre_paquete_ok(nombre)) {
        fprintf(stderr, "aviso: paquete: falta un campo 'nombre' valido\n");
        free(data);
        return val_num(0);
    }
    char dir[800], pkgdir[900];
    if (!lg_n6_crear_carpetas_paquete(dir, sizeof(dir))) {
        fprintf(stderr, "aviso: paquete: no se pudo crear %s\n", dir);
        free(data);
        return val_num(0);
    }
    snprintf(pkgdir, sizeof(pkgdir), "%s/%s", dir, nombre);
    if (!lg_n6_crear_carpeta_simple(pkgdir)) {
        fprintf(stderr, "aviso: paquete: no se pudo crear %s\n", pkgdir);
        free(data);
        return val_num(0);
    }
    int archivos = 0;
    while (q && *q) {
        const char *nl = strchr(q, '\n');
        size_t ll = nl ? (size_t)(nl - q) : strlen(q);
        if (ll > 200) ll = 200;
        char linea[256];
        memcpy(linea, q, ll);
        linea[ll] = 0;
        if (ll > 0 && linea[ll - 1] == '\r') linea[ll - 1] = 0;
        if (strncmp(linea, "--- archivo:", 12) != 0) {
            if (!nl) break;
            q = nl + 1;
            continue;
        }
        char *ini = linea + 12;
        while (*ini == ' ' || *ini == '\t') ini++;
        char *fin = strstr(ini, " ---");
        if (fin) *fin = 0;
        if (!lg_n6_nombre_paquete_ok(ini)) {
            fprintf(stderr, "aviso: paquete: nombre de archivo no valido\n");
            free(data);
            return val_num(0);
        }
        char destino[1024];
        snprintf(destino, sizeof(destino), "%.900s/%.100s", pkgdir, ini);
        FILE *out = fopen(destino, "wb");
        if (!out) {
            fprintf(stderr, "aviso: paquete: no se pudo escribir %s\n", destino);
            free(data);
            return val_num(0);
        }
        archivos++;
        q = nl ? nl + 1 : q + ll;
        /* Copiar hasta el siguiente archivo o el final */
        while (q && *q) {
            const char *n2 = strchr(q, '\n');
            size_t l2 = n2 ? (size_t)(n2 - q) : strlen(q);
            if (l2 >= 12 && strncmp(q, "--- archivo:", 12) == 0) break;
            fwrite(q, 1, l2, out);
            if (n2) fputc('\n', out);
            if (!n2) { q = NULL; break; }
            q = n2 + 1;
        }
        fclose(out);
    }
    free(data);
    if (archivos == 0) {
        fprintf(stderr, "aviso: paquete: no contiene archivos\n");
        return val_num(0);
    }
    /* Registrar en indice.txt (sin duplicar) */
    char indice[900];
    snprintf(indice, sizeof(indice), "%s/indice.txt", dir);
    int existe = 0;
    FILE *fi = fopen(indice, "r");
    if (fi) {
        char linea[256];
        while (fgets(linea, sizeof(linea), fi)) {
            if (strncmp(linea, nombre, strlen(nombre)) == 0 && linea[strlen(nombre)] == ' ') {
                existe = 1;
                break;
            }
        }
        fclose(fi);
    }
    if (!existe) {
        FILE *fa = fopen(indice, "a");
        if (fa) { fprintf(fa, "%s %s\n", nombre, version); fclose(fa); }
    } else {
        /* Actualizar version: reescribir indice */
        char tmp[1000];
        snprintf(tmp, sizeof(tmp), "%s.tmp", indice);
        FILE *ri = fopen(indice, "r");
        FILE *ro = fopen(tmp, "w");
        if (ri && ro) {
            char linea[256];
            while (fgets(linea, sizeof(linea), ri)) {
                if (strncmp(linea, nombre, strlen(nombre)) == 0 && linea[strlen(nombre)] == ' ')
                    fprintf(ro, "%s %s\n", nombre, version);
                else
                    fputs(linea, ro);
            }
        }
        if (ri) fclose(ri);
        if (ro) fclose(ro);
        remove(indice);
        rename(tmp, indice);
    }
    return val_num(1);
}

static Valor lg_n6_paquete_listar(void) {
    char dir[800], indice[900];
    lg_n6_dir_paquetes(dir, sizeof(dir));
    snprintf(indice, sizeof(indice), "%s/indice.txt", dir);
    FILE *f = fopen(indice, "r");
    Valor v = lg_n6_lista_vacia();
    if (!f) return v;
    int cap = 0, tam = 0;
    Valor *elems = NULL;
    char linea[256];
    while (fgets(linea, sizeof(linea), f)) {
        size_t l = strlen(linea);
        while (l > 0 && (linea[l - 1] == '\n' || linea[l - 1] == '\r')) linea[--l] = 0;
        if (l == 0) continue;
        if (tam >= cap) {
            int nc = cap ? cap * 2 : 8;
            Valor *ne = realloc(elems, (size_t)nc * sizeof(Valor));
            if (!ne) break;
            elems = ne; cap = nc;
        }
        elems[tam++] = val_str(linea);
    }
    fclose(f);
    if (tam > 0) {
        Valor res = val_lista(elems, tam);
        for (int i = 0; i < tam; i++) val_free(elems[i]);
        free(elems);
        return res;
    }
    free(elems);
    return v;
}

static Valor lg_n6_paquete_importar(const char *nombre) {
    if (!lg_n6_nombre_paquete_ok(nombre)) return val_num(0);
    char dir[800], ruta[1000];
    lg_n6_dir_paquetes(dir, sizeof(dir));
    snprintf(ruta, sizeof(ruta), "%s/%s/principal.pj", dir, nombre);
    FILE *f = fopen(ruta, "rb");
    if (!f) {
        fprintf(stderr, "aviso: paquete: %s no esta instalado o no tiene principal.pj\n", nombre);
        return val_num(0);
    }
    fclose(f);
    procesar_modulo(ruta);
    return val_num(1);
}

/* ---------------------------------------------------------------------
 * FFI: cargar bibliotecas nativas propias o del sistema
 * ------------------------------------------------------------------- */
#define LG_N6_MAXLIB 16
static void *lg_n6_libs[LG_N6_MAXLIB];

static int lg_n6_ffi_cargar(const char *ruta) {
    int idx = -1;
    for (int i = 0; i < LG_N6_MAXLIB; i++) if (!lg_n6_libs[i]) { idx = i; break; }
    if (idx < 0) return -1;
#ifdef _WIN32
    HMODULE h = LoadLibraryA(ruta);
    if (!h) { fprintf(stderr, "aviso: ffi: no se pudo cargar %s\n", ruta); return -1; }
    lg_n6_libs[idx] = (void *)h;
#else
    void *h = dlopen(ruta, RTLD_NOW | RTLD_LOCAL);
    if (!h) { fprintf(stderr, "aviso: ffi: %s\n", dlerror()); return -1; }
    lg_n6_libs[idx] = h;
#endif
    return idx;
}

static Valor lg_n6_ffi_cerrar(int idx) {
    if (idx < 0 || idx >= LG_N6_MAXLIB || !lg_n6_libs[idx]) return val_num(0);
#ifdef _WIN32
    FreeLibrary((HMODULE)lg_n6_libs[idx]);
#else
    dlclose(lg_n6_libs[idx]);
#endif
    lg_n6_libs[idx] = NULL;
    return val_num(1);
}

static Valor lg_n6_ffi_existe(int idx, const char *nombre) {
    if (idx < 0 || idx >= LG_N6_MAXLIB || !lg_n6_libs[idx]) return val_num(0);
#ifdef _WIN32
    return val_num(GetProcAddress((HMODULE)lg_n6_libs[idx], nombre) != NULL);
#else
    return val_num(dlsym(lg_n6_libs[idx], nombre) != NULL);
#endif
}

static Valor lg_n6_ffi_llamar(int idx, const char *nombre, Valor *args, int es_real) {
    if (idx < 0 || idx >= LG_N6_MAXLIB || !lg_n6_libs[idx])
        error_suave("ffi: biblioteca no cargada", linea_actual);
#ifdef _WIN32
    void *sym = (void *)GetProcAddress((HMODULE)lg_n6_libs[idx], nombre);
#else
    void *sym = dlsym(lg_n6_libs[idx], nombre);
#endif
    if (!sym) { error_suave("ffi: simbolo no encontrado", linea_actual); return val_num(0); }
    double d[6] = {0, 0, 0, 0, 0, 0};
    long long l[6] = {0, 0, 0, 0, 0, 0};
    int n = 0;
    if (args && args->tipo == T_LISTA) {
        n = args->tam_lista;
        if (n > 6) n = 6;
        for (int i = 0; i < n; i++) {
            d[i] = args->lista[i].num;
            l[i] = (long long)args->lista[i].num;
        }
    }
    if (es_real) {
        double r = 0;
        if (n == 0) { double (*f)(void); memcpy(&f, &sym, sizeof(f)); r = f(); }
        else if (n == 1) { double (*f)(double); memcpy(&f, &sym, sizeof(f)); r = f(d[0]); }
        else if (n == 2) { double (*f)(double,double); memcpy(&f, &sym, sizeof(f)); r = f(d[0], d[1]); }
        else if (n == 3) { double (*f)(double,double,double); memcpy(&f, &sym, sizeof(f)); r = f(d[0], d[1], d[2]); }
        else if (n == 4) { double (*f)(double,double,double,double); memcpy(&f, &sym, sizeof(f)); r = f(d[0], d[1], d[2], d[3]); }
        else if (n == 5) { double (*f)(double,double,double,double,double); memcpy(&f, &sym, sizeof(f)); r = f(d[0], d[1], d[2], d[3], d[4]); }
        else { double (*f)(double,double,double,double,double,double); memcpy(&f, &sym, sizeof(f)); r = f(d[0], d[1], d[2], d[3], d[4], d[5]); }
        return val_num(r);
    } else {
        long long r = 0;
        if (n == 0) { long long (*f)(void); memcpy(&f, &sym, sizeof(f)); r = f(); }
        else if (n == 1) { long long (*f)(long long); memcpy(&f, &sym, sizeof(f)); r = f(l[0]); }
        else if (n == 2) { long long (*f)(long long,long long); memcpy(&f, &sym, sizeof(f)); r = f(l[0], l[1]); }
        else if (n == 3) { long long (*f)(long long,long long,long long); memcpy(&f, &sym, sizeof(f)); r = f(l[0], l[1], l[2]); }
        else if (n == 4) { long long (*f)(long long,long long,long long,long long); memcpy(&f, &sym, sizeof(f)); r = f(l[0], l[1], l[2], l[3]); }
        else if (n == 5) { long long (*f)(long long,long long,long long,long long,long long); memcpy(&f, &sym, sizeof(f)); r = f(l[0], l[1], l[2], l[3], l[4]); }
        else { long long (*f)(long long,long long,long long,long long,long long,long long); memcpy(&f, &sym, sizeof(f)); r = f(l[0], l[1], l[2], l[3], l[4], l[5]); }
        return val_num((double)r);
    }
}

/* ---------------------------------------------------------------------
 * Procesos hijos (POSIX): ejecutan otra copia de este interprete
 * ------------------------------------------------------------------- */
static Valor lg_n6_proceso_lanzar(const char *archivo) {
#ifdef _WIN32
    (void)archivo;
    return val_num(-1);
#else
    fflush(NULL);
    pid_t pid = fork();
    if (pid < 0) return val_num(-1);
    if (pid == 0) {
        const char *exe = lg_ejecutable_ruta[0] ? lg_ejecutable_ruta : "lg";
        if (strchr(exe, '/')) execl(exe, exe, archivo, (char *)NULL);
        else execlp(exe, exe, archivo, (char *)NULL);
        _exit(127);
    }
    return val_num((double)pid);
#endif
}

static Valor lg_n6_proceso_esperar(int pid) {
#ifdef _WIN32
    (void)pid;
    return val_num(-1);
#else
    int estado = 0;
    if (pid <= 0) return val_num(-1);
    if (waitpid((pid_t)pid, &estado, 0) < 0) return val_num(-1);
    if (WIFEXITED(estado)) return val_num(WEXITSTATUS(estado));
    return val_num(-1);
#endif
}

static Valor lg_n6_paralelo(Valor archivos) {
#ifdef _WIN32
    (void)archivos;
    return val_lista(NULL, 0);
#else
    if (archivos.tipo != T_LISTA) return val_lista(NULL, 0);
    int n = archivos.tam_lista;
    pid_t *pids = calloc((size_t)n, sizeof(pid_t));
    Valor *res = calloc((size_t)(n > 0 ? n : 1), sizeof(Valor));
    int i;
    fflush(NULL);
    for (i = 0; i < n; i++) {
        if (archivos.lista[i].tipo != T_STR) { pids[i] = -1; continue; }
        pid_t pid = fork();
        if (pid < 0) { pids[i] = -1; continue; }
        if (pid == 0) {
            const char *exe = lg_ejecutable_ruta[0] ? lg_ejecutable_ruta : "lg";
            if (strchr(exe, '/')) execl(exe, exe, archivos.lista[i].str, (char *)NULL);
            else execlp(exe, exe, archivos.lista[i].str, (char *)NULL);
            _exit(127);
        }
        pids[i] = pid;
    }
    for (i = 0; i < n; i++) {
        if (pids[i] <= 0) { res[i] = val_num(-1); continue; }
        int estado = 0;
        if (waitpid(pids[i], &estado, 0) < 0) res[i] = val_num(-1);
        else if (WIFEXITED(estado)) res[i] = val_num(WEXITSTATUS(estado));
        else res[i] = val_num(-1);
    }
    Valor r = val_lista(res, n);
    free(pids); free(res);
    return r;
#endif
}

static Valor lg_n6_proceso_terminar(int pid) {
#ifdef _WIN32
    (void)pid;
    return val_num(-1);
#else
    if (pid <= 0) return val_num(-1);
    return val_num(kill((pid_t)pid, SIGTERM) == 0 ? 0 : -1);
#endif
}

/* ---------------------------------------------------------------------
 * Despachador
 * ------------------------------------------------------------------- */
static int lg_n6_pruebas_total = 0;
static int lg_n6_pruebas_fallos = 0;

static Valor lg_nivel6_dispatch(const char *fn, int *manejado, int linea) {
    *manejado = 0;
    static const char *nombres[] = {
        "tipo_de", "es_numero", "es_texto", "es_lista", "es_dict", "es_matriz",
        "contar", "primero", "ultimo", "aplanar", "rebanar", "indice",
        "insertar", "quitar", "concatenar", "clonar", "valores", "tiene_clave", "unica",
        "capitalizar", "separar", "contar_ocurrencias", "coincide",
        "codigo_caracter", "caracter_de", "solo_espacios",
        "aseno", "acoseno", "atano", "atan2", "log10", "log2", "raiz_cubica",
        "signo", "limitar", "truncar", "mcd", "mcm", "factorial", "es_primo",
        "promedio", "mediana", "desviacion", "pi", "e", "grado_a_radian", "radian_a_grado",
        "aleatorio_seguro",
        "leer_texto", "guardar_texto", "anexar_texto", "existe_archivo",
        "tamano_archivo", "borrar_archivo", "listar_archivos", "crear_carpeta",
        "ruta_unir", "ruta_actual",
        "dormir", "fecha_formato",
        "prueba_iniciar", "verificar", "verificar_igual", "verificar_distinto", "prueba_resumen",
        "formatear_texto", "formatear_archivo",
        "paquete_instalar", "paquete_listar", "paquete_importar",
        "nativa_cargar", "nativa_cerrar", "nativa_existe", "nativa_llamar_real", "nativa_llamar_entero",
        "proceso_lanzar", "proceso_esperar", "proceso_terminar", "paralelo",
        "traza", "argumentos", "argumento", "version"
    };
    int conocido = 0;
    for (size_t i = 0; i < sizeof(nombres) / sizeof(nombres[0]); i++) {
        if (!strcmp(fn, nombres[i])) { conocido = 1; break; }
    }
    if (!conocido) return val_num(0);
    *manejado = 1;

    Valor a[6];
    int n = lg_ext_parse_args(a, 6);
    Valor r = val_num(0);

    if (!strcmp(fn, "tipo_de")) {
        r = val_str(n >= 1 ? lg_n6_tipo_nombre(a[0]) : "desconocido");
    } else if (!strcmp(fn, "es_numero") || !strcmp(fn, "es_texto") || !strcmp(fn, "es_lista") ||
               !strcmp(fn, "es_dict") || !strcmp(fn, "es_matriz")) {
        Tipo t = !strcmp(fn, "es_numero") ? T_NUM : !strcmp(fn, "es_texto") ? T_STR :
                 !strcmp(fn, "es_lista") ? T_LISTA : !strcmp(fn, "es_dict") ? T_DICT : T_MATRIZ;
        r = val_num(n >= 1 && a[0].tipo == t);
    } else if (!strcmp(fn, "contar")) {
        if (n < 1) r = val_num(0);
        else if (a[0].tipo == T_LISTA) r = val_num(a[0].tam_lista);
        else if (a[0].tipo == T_DICT) r = val_num(a[0].tam_dict);
        else if (a[0].tipo == T_STR) r = val_num((double)strlen(a[0].str ? a[0].str : ""));
        else r = val_num(0);
    } else if (!strcmp(fn, "primero") || !strcmp(fn, "ultimo")) {
        if (n >= 1 && a[0].tipo == T_LISTA && a[0].tam_lista > 0) {
            int idx = !strcmp(fn, "primero") ? 0 : a[0].tam_lista - 1;
            r = val_copy(a[0].lista[idx]);
        } else {
            error_suave("primero/ultimo requieren lista no vacia", linea);
            r = val_num(0);
        }
    } else if (!strcmp(fn, "aplanar")) {
        if (n < 1 || a[0].tipo != T_LISTA) {
            error_suave("aplanar requiere una lista", linea);
            r = lg_n6_lista_vacia();
        } else {
            Valor *elems = NULL; int tam = 0, cap = 0;
            lg_n6_aplanar_rec(a[0], &elems, &tam, &cap);
            if (tam > 0) {
                Valor res = val_lista(elems, tam);
                for (int i = 0; i < tam; i++) val_free(elems[i]);
                free(elems);
                r = res;
            } else { free(elems); r = lg_n6_lista_vacia(); }
        }
    } else if (!strcmp(fn, "rebanar")) {
        if (n >= 2 && a[0].tipo == T_LISTA) {
            int ini = (int)a[1].num;
            int fin = (n >= 3) ? (int)a[2].num : a[0].tam_lista;
            if (ini < 0) ini = 0;
            if (fin > a[0].tam_lista) fin = a[0].tam_lista;
            if (fin < ini) fin = ini;
            r = lg_n6_lista_vacia();
            r.tam_lista = fin - ini;
            if (r.tam_lista > 0) {
                r.lista = malloc((size_t)r.tam_lista * sizeof(Valor));
                for (int i = 0; i < r.tam_lista; i++) r.lista[i] = val_copy(a[0].lista[ini + i]);
            }
        } else if (n >= 2 && a[0].tipo == T_STR) {
            const char *s = a[0].str ? a[0].str : "";
            int largo = (int)strlen(s);
            int ini = (int)a[1].num;
            int fin = (n >= 3) ? (int)a[2].num : largo;
            if (ini < 0) ini = 0;
            if (fin > largo) fin = largo;
            if (fin < ini) fin = ini;
            char *buf = malloc((size_t)(fin - ini) + 1);
            if (buf) {
                memcpy(buf, s + ini, (size_t)(fin - ini));
                buf[fin - ini] = 0;
                r = val_str(buf);
                free(buf);
            } else r = val_str("");
        } else {
            error_suave("rebanar requiere lista o texto e indices", linea);
            r = n >= 1 && a[0].tipo == T_STR ? val_str("") : lg_n6_lista_vacia();
        }
    } else if (!strcmp(fn, "indice")) {
        if (n >= 2 && a[0].tipo == T_LISTA) {
            int idx = -1;
            for (int i = 0; i < a[0].tam_lista; i++) {
                if (comparar_valores(a[0].lista[i], a[1])) { idx = i; break; }
            }
            r = val_num(idx);
        } else r = val_num(-1);
    } else if (!strcmp(fn, "insertar")) {
        if (n >= 3 && a[0].tipo == T_LISTA) {
            int pos = (int)a[1].num;
            if (pos < 0) pos = 0;
            if (pos > a[0].tam_lista) pos = a[0].tam_lista;
            r = lg_n6_lista_vacia();
            r.tam_lista = a[0].tam_lista + 1;
            r.lista = malloc((size_t)r.tam_lista * sizeof(Valor));
            for (int i = 0, j = 0; i < r.tam_lista; i++) {
                if (i == pos) r.lista[i] = val_copy(a[2]);
                else r.lista[i] = val_copy(a[0].lista[j++]);
            }
        } else {
            error_suave("insertar requiere lista, indice y valor", linea);
            r = lg_n6_lista_vacia();
        }
    } else if (!strcmp(fn, "quitar")) {
        if (n >= 2 && a[0].tipo == T_LISTA) {
            int pos = (int)a[1].num;
            if (pos < 0 || pos >= a[0].tam_lista) r = val_copy(a[0]);
            else {
                r = lg_n6_lista_vacia();
                r.tam_lista = a[0].tam_lista - 1;
                if (r.tam_lista > 0) r.lista = malloc((size_t)r.tam_lista * sizeof(Valor));
                for (int i = 0, j = 0; i < a[0].tam_lista; i++) {
                    if (i == pos) continue;
                    r.lista[j++] = val_copy(a[0].lista[i]);
                }
            }
        } else {
            error_suave("quitar requiere lista e indice", linea);
            r = lg_n6_lista_vacia();
        }
    } else if (!strcmp(fn, "concatenar")) {
        if (n >= 2 && a[0].tipo == T_LISTA && a[1].tipo == T_LISTA) {
            r = lg_n6_lista_vacia();
            r.tam_lista = a[0].tam_lista + a[1].tam_lista;
            if (r.tam_lista > 0) r.lista = malloc((size_t)r.tam_lista * sizeof(Valor));
            for (int i = 0; i < a[0].tam_lista; i++) r.lista[i] = val_copy(a[0].lista[i]);
            for (int i = 0; i < a[1].tam_lista; i++) r.lista[a[0].tam_lista + i] = val_copy(a[1].lista[i]);
        } else if (n >= 2 && a[0].tipo == T_STR && a[1].tipo == T_STR) {
            LGMJStr s = {0};
            lgstr_add(&s, a[0].str ? a[0].str : "");
            lgstr_add(&s, a[1].str ? a[1].str : "");
            char *t = lgstr_tomar(&s);
            r = val_str(t ? t : "");
            free(t);
        } else {
            error_suave("concatenar requiere dos listas o dos textos", linea);
            r = a[0].tipo == T_LISTA ? lg_n6_lista_vacia() : val_str("");
        }
    } else if (!strcmp(fn, "clonar")) {
        r = n >= 1 ? val_copy(a[0]) : val_num(0);
    } else if (!strcmp(fn, "valores")) {
        if (n >= 1 && (a[0].tipo == T_DICT || a[0].tipo == T_OBJ)) {
            r = lg_n6_lista_vacia();
            r.tam_lista = a[0].tam_dict;
            if (r.tam_lista > 0) r.lista = malloc((size_t)r.tam_lista * sizeof(Valor));
            for (int i = 0; i < a[0].tam_dict; i++) r.lista[i] = val_copy(a[0].dict_vals[i]);
        } else {
            error_suave("valores requiere diccionario", linea);
            r = lg_n6_lista_vacia();
        }
    } else if (!strcmp(fn, "tiene_clave")) {
        if (n >= 2 && (a[0].tipo == T_DICT || a[0].tipo == T_OBJ) && a[1].tipo == T_STR)
            r = val_num(buscar_clave_dict(&a[0], a[1].str ? a[1].str : "") >= 0 ? 1 : 0);
        else r = val_num(0);
    } else if (!strcmp(fn, "unica")) {
        if (n >= 1 && a[0].tipo == T_LISTA) {
            r = lg_n6_lista_vacia();
            Valor *elems = NULL; int tam = 0, cap = 0;
            for (int i = 0; i < a[0].tam_lista; i++) {
                int dup = 0;
                for (int j = 0; j < tam; j++)
                    if (comparar_valores(elems[j], a[0].lista[i])) { dup = 1; break; }
                if (dup) continue;
                if (tam >= cap) {
                    int nc = cap ? cap * 2 : 8;
                    Valor *ne = realloc(elems, (size_t)nc * sizeof(Valor));
                    if (!ne) break;
                    elems = ne; cap = nc;
                }
                elems[tam++] = val_copy(a[0].lista[i]);
            }
            if (tam > 0) {
                Valor res = val_lista(elems, tam);
                for (int i = 0; i < tam; i++) val_free(elems[i]);
                free(elems);
                r = res;
            } else free(elems);
        } else {
            error_suave("unica requiere lista", linea);
            r = lg_n6_lista_vacia();
        }
    }
    /* --- Texto --- */
    else if (!strcmp(fn, "capitalizar")) {
        if (n >= 1 && a[0].tipo == T_STR) {
            char *t = lg_n6_capitalizar(a[0].str);
            if (!t) { error_suave("capitalizar: sin memoria", linea); r = val_str(""); }
            else { r = val_str(t); free(t); }
        } else { error_suave("capitalizar requiere texto", linea); r = val_str(""); }
    } else if (!strcmp(fn, "separar")) {
        if (n >= 2 && a[0].tipo == T_STR && a[1].tipo == T_STR) {
            const char *s = a[0].str ? a[0].str : "", *sep = a[1].str ? a[1].str : "";
            Valor *elems = NULL; int tam = 0, cap = 0;
            if (!*sep) {
                if (s[0]) { elems = lg_gc_malloc(sizeof(Valor)); elems[0] = val_str(s); tam = 1; }
            } else {
                size_t ls = strlen(sep);
                const char *q = s;
                for (;;) {
                    const char *hit = strstr(q, sep);
                    size_t l = hit ? (size_t)(hit - q) : strlen(q);
                    char *part = malloc(l + 1);
                    if (!part) break;
                    memcpy(part, q, l); part[l] = 0;
                    if (tam >= cap) {
                        int nc = cap ? cap * 2 : 8;
                        Valor *ne = realloc(elems, (size_t)nc * sizeof(Valor));
                        if (!ne) { free(part); break; }
                        elems = ne; cap = nc;
                    }
                    elems[tam++] = val_str(part);
                    free(part);
                    if (!hit) break;
                    q = hit + ls;
                }
            }
            if (tam > 0) {
                r = val_lista(elems, tam);
                for (int i = 0; i < tam; i++) val_free(elems[i]);
                free(elems);
            } else { free(elems); r = lg_n6_lista_vacia(); }
        } else {
            error_suave("separar requiere texto y separador", linea);
            r = lg_n6_lista_vacia();
        }
    } else if (!strcmp(fn, "contar_ocurrencias")) {
        if (n >= 2 && a[0].tipo == T_STR && a[1].tipo == T_STR) {
            const char *s = a[0].str ? a[0].str : "", *sub = a[1].str ? a[1].str : "";
            size_t lsub = strlen(sub);
            int cnt = 0;
            if (lsub > 0) {
                const char *q = s;
                while ((q = strstr(q, sub)) != NULL) { cnt++; q += lsub; }
            }
            r = val_num(cnt);
        } else { error_suave("contar_ocurrencias requiere dos textos", linea); r = val_num(0); }
    } else if (!strcmp(fn, "coincide")) {
        if (n >= 2 && a[0].tipo == T_STR && a[1].tipo == T_STR)
            r = val_num(lg_n6_glob(a[1].str ? a[1].str : "", a[0].str ? a[0].str : ""));
        else { error_suave("coincide requiere texto y patron", linea); r = val_num(0); }
    } else if (!strcmp(fn, "codigo_caracter")) {
        if (n >= 1 && a[0].tipo == T_STR) {
            const char *s = a[0].str ? a[0].str : "";
            r = val_num(s[0] ? (unsigned char)s[0] : 0);
        } else r = val_num(0);
    } else if (!strcmp(fn, "caracter_de")) {
        if (n >= 1) {
            int c = (int)a[0].num;
            if (c < 0 || c > 255) { error_suave("caracter_de: codigo fuera de rango (0..255)", linea); r = val_str(""); }
            else { char b[2]; b[0] = (char)c; b[1] = 0; r = val_str(b); }
        } else r = val_str("");
    } else if (!strcmp(fn, "solo_espacios")) {
        int solo = 1;
        if (n >= 1 && a[0].tipo == T_STR) {
            for (const char *q = a[0].str ? a[0].str : ""; *q; q++)
                if (!isspace((unsigned char)*q)) { solo = 0; break; }
        }
        r = val_num(solo);
    }
    /* --- Matematicas --- */
    else if (!strcmp(fn, "aseno") || !strcmp(fn, "acoseno") || !strcmp(fn, "atano") ||
             !strcmp(fn, "log10") || !strcmp(fn, "log2") || !strcmp(fn, "raiz_cubica") ||
             !strcmp(fn, "signo") || !strcmp(fn, "truncar")) {
        if (n < 1) { error_suave("se requiere un numero", linea); r = val_num(0); }
        else {
            double x = a[0].num;
            if (!strcmp(fn, "aseno")) r = val_num(asin(x));
            else if (!strcmp(fn, "acoseno")) r = val_num(acos(x));
            else if (!strcmp(fn, "atano")) r = val_num(atan(x));
            else if (!strcmp(fn, "log10")) r = val_num(log10(x));
            else if (!strcmp(fn, "log2")) r = val_num(log2(x));
            else if (!strcmp(fn, "raiz_cubica")) r = val_num(cbrt(x));
            else if (!strcmp(fn, "signo")) r = val_num((x > 0) - (x < 0));
            else r = val_num(trunc(x));
        }
    } else if (!strcmp(fn, "atan2")) {
        if (n >= 2) r = val_num(atan2(a[0].num, a[1].num));
        else { error_suave("atan2 requiere dos numeros", linea); r = val_num(0); }
    } else if (!strcmp(fn, "limitar")) {
        if (n >= 3) {
            double x = a[0].num, lo = a[1].num, hi = a[2].num;
            if (lo > hi) { double t = lo; lo = hi; hi = t; }
            if (x < lo) x = lo;
            if (x > hi) x = hi;
            r = val_num(x);
        } else { error_suave("limitar requiere valor, minimo y maximo", linea); r = val_num(0); }
    } else if (!strcmp(fn, "mcd") || !strcmp(fn, "mcm")) {
        if (n >= 2) {
            long long x = llabs((long long)a[0].num), y = llabs((long long)a[1].num);
            long long x0 = x, y0 = y;
            while (y) { long long t = x % y; x = y; y = t; }
            if (!strcmp(fn, "mcd")) r = val_num((double)x);
            else r = val_num(x ? (double)(x0 / x * y0) : 0);
        } else { error_suave("mcd/mcm requieren dos enteros", linea); r = val_num(0); }
    } else if (!strcmp(fn, "factorial")) {
        if (n >= 1) {
            int k = (int)a[0].num;
            if (k < 0 || k > 170) { error_suave("factorial: entero entre 0 y 170", linea); r = val_num(0); }
            else { double f = 1; for (int i = 2; i <= k; i++) f *= i; r = val_num(f); }
        } else { error_suave("factorial requiere un entero", linea); r = val_num(0); }
    } else if (!strcmp(fn, "es_primo")) {
        long long x = n >= 1 ? (long long)a[0].num : 0;
        int primo = x >= 2;
        if (x >= 2 && x % 2 == 0) primo = (x == 2);
        for (long long d = 3; primo && d * d <= x; d += 2)
            if (x % d == 0) primo = 0;
        r = val_num(primo);
    } else if (!strcmp(fn, "promedio") || !strcmp(fn, "mediana") || !strcmp(fn, "desviacion")) {
        if (n < 1 || a[0].tipo != T_LISTA || a[0].tam_lista == 0) {
            error_suave("promedio/mediana/desviacion requieren lista no vacia", linea);
            r = val_num(0);
        } else {
            int m = a[0].tam_lista;
            if (!strcmp(fn, "promedio")) {
                double s = 0;
                for (int i = 0; i < m; i++) s += a[0].lista[i].num;
                r = val_num(s / m);
            } else if (!strcmp(fn, "mediana")) {
                double *v = malloc((size_t)m * sizeof(double));
                if (!v) { error_suave("mediana: sin memoria", linea); r = val_num(0); }
                else {
                    for (int i = 0; i < m; i++) v[i] = a[0].lista[i].num;
                    for (int i = 1; i < m; i++) {
                        double k = v[i]; int j = i - 1;
                        while (j >= 0 && v[j] > k) { v[j + 1] = v[j]; j--; }
                        v[j + 1] = k;
                    }
                    r = val_num((m % 2) ? v[m / 2] : (v[m / 2 - 1] + v[m / 2]) / 2.0);
                    free(v);
                }
            } else {
                double s = 0;
                for (int i = 0; i < m; i++) s += a[0].lista[i].num;
                double media = s / m, var = 0;
                for (int i = 0; i < m; i++) {
                    double d = a[0].lista[i].num - media;
                    var += d * d;
                }
                r = val_num(sqrt(var / m));
            }
        }
    } else if (!strcmp(fn, "pi")) {
        r = val_num(M_PI);
    } else if (!strcmp(fn, "e")) {
        r = val_num(2.71828182845904523536);
    } else if (!strcmp(fn, "grado_a_radian")) {
        r = val_num(n >= 1 ? a[0].num * M_PI / 180.0 : 0);
    } else if (!strcmp(fn, "radian_a_grado")) {
        r = val_num(n >= 1 ? a[0].num * 180.0 / M_PI : 0);
    } else if (!strcmp(fn, "aleatorio_seguro")) {
        if (n < 2) { error_suave("aleatorio_seguro requiere minimo y maximo", linea); r = val_num(0); }
        else {
            long long lo = (long long)a[0].num, hi = (long long)a[1].num;
            if (lo > hi) { long long t = lo; lo = hi; hi = t; }
            unsigned long long rango = (unsigned long long)(hi - lo) + 1ULL;
            unsigned long long rnd = 0;
            if (rango == 0) {
                if (!lgc_aleatorio((uint8_t *)&rnd, sizeof(rnd))) rnd = 0;
                r = val_num((double)lo + (double)(long long)rnd);
            } else {
                unsigned long long lim = ~0ULL - (~0ULL % rango);
                do {
                    if (!lgc_aleatorio((uint8_t *)&rnd, sizeof(rnd))) { rnd = (unsigned long long)rand(); break; }
                } while (rnd >= lim);
                r = val_num((double)(lo + (long long)(rnd % rango)));
            }
        }
    }
    /* --- Archivos y rutas --- */
    else if (!strcmp(fn, "leer_texto")) {
        if (n >= 1 && a[0].tipo == T_STR) {
            char *t = lg_n6_leer_archivo_completo(a[0].str ? a[0].str : "", NULL);
            r = val_str(t ? t : "");
            free(t);
        } else { error_suave("leer_texto requiere ruta", linea); r = val_str(""); }
    } else if (!strcmp(fn, "guardar_texto") || !strcmp(fn, "anexar_texto")) {
        if (n >= 2 && a[0].tipo == T_STR && a[1].tipo == T_STR) {
            const char *ruta = a[0].str ? a[0].str : "";
            FILE *f = fopen(ruta, !strcmp(fn, "guardar_texto") ? "wb" : "ab");
            if (!f) { fprintf(stderr, "aviso: no se pudo escribir %s\n", ruta); r = val_num(0); }
            else {
                const char *t = a[1].str ? a[1].str : "";
                size_t l = a[1].str ? strlen(a[1].str) : 0;
                size_t w = fwrite(t, 1, l, f);
                fclose(f);
                r = val_num(w == l ? 1 : 0);
            }
        } else { error_suave("guardar_texto/anexar_texto requieren ruta y texto", linea); r = val_num(0); }
    } else if (!strcmp(fn, "existe_archivo")) {
        int ok = 0;
        if (n >= 1 && a[0].tipo == T_STR) {
            FILE *f = fopen(a[0].str ? a[0].str : "", "rb");
            if (f) { ok = 1; fclose(f); }
        }
        r = val_num(ok);
    } else if (!strcmp(fn, "tamano_archivo")) {
        long tam = -1;
        if (n >= 1 && a[0].tipo == T_STR) {
            FILE *f = fopen(a[0].str ? a[0].str : "", "rb");
            if (f) {
                if (fseek(f, 0, SEEK_END) == 0) tam = ftell(f);
                fclose(f);
            }
        }
        r = val_num(tam);
    } else if (!strcmp(fn, "borrar_archivo")) {
        int ok = 0;
        if (n >= 1 && a[0].tipo == T_STR) ok = (remove(a[0].str ? a[0].str : "") == 0);
        r = val_num(ok);
    } else if (!strcmp(fn, "listar_archivos")) {
        if (n < 1 || a[0].tipo != T_STR) { error_suave("listar_archivos requiere carpeta", linea); r = lg_n6_lista_vacia(); }
        else {
            const char *dir = a[0].str ? a[0].str : ".";
            Valor *elems = NULL; int tam = 0, cap = 0;
#ifdef _WIN32
            char patron[1024];
            snprintf(patron, sizeof(patron), "%s\\*", dir);
            WIN32_FIND_DATAA datos;
            HANDLE h = FindFirstFileA(patron, &datos);
            if (h != INVALID_HANDLE_VALUE) {
                do {
                    if (!strcmp(datos.cFileName, ".") || !strcmp(datos.cFileName, "..")) continue;
                    if (tam >= cap) {
                        int nc = cap ? cap * 2 : 8;
                        Valor *ne = realloc(elems, (size_t)nc * sizeof(Valor));
                        if (!ne) break;
                        elems = ne; cap = nc;
                    }
                    elems[tam++] = val_str(datos.cFileName);
                } while (FindNextFileA(h, &datos));
                FindClose(h);
            }
#else
            DIR *d = opendir(dir);
            if (d) {
                struct dirent *ent;
                while ((ent = readdir(d)) != NULL) {
                    if (!strcmp(ent->d_name, ".") || !strcmp(ent->d_name, "..")) continue;
                    if (tam >= cap) {
                        int nc = cap ? cap * 2 : 8;
                        Valor *ne = realloc(elems, (size_t)nc * sizeof(Valor));
                        if (!ne) break;
                        elems = ne; cap = nc;
                    }
                    elems[tam++] = val_str(ent->d_name);
                }
                closedir(d);
            }
#endif
            if (tam > 0) {
                r = val_lista(elems, tam);
                for (int i = 0; i < tam; i++) val_free(elems[i]);
                free(elems);
            } else { free(elems); r = lg_n6_lista_vacia(); }
        }
    } else if (!strcmp(fn, "crear_carpeta")) {
        int ok = 0;
        if (n >= 1 && a[0].tipo == T_STR) ok = lg_n6_crear_carpeta_simple(a[0].str ? a[0].str : "");
        r = val_num(ok);
    } else if (!strcmp(fn, "ruta_unir")) {
        if (n >= 2 && a[0].tipo == T_STR && a[1].tipo == T_STR) {
            const char *x = a[0].str ? a[0].str : "", *y = a[1].str ? a[1].str : "";
            LGMJStr s = {0};
            lgstr_add(&s, x);
            size_t lx = strlen(x);
            if (lx > 0 && x[lx - 1] != '/' && x[lx - 1] != '\\') lgstr_addn(&s, "/", 1);
            while (*y == '/' || *y == '\\') y++;
            lgstr_add(&s, y);
            char *t = lgstr_tomar(&s);
            r = val_str(t ? t : "");
            free(t);
        } else { error_suave("ruta_unir requiere dos rutas", linea); r = val_str(""); }
    } else if (!strcmp(fn, "ruta_actual")) {
        char buf[1024];
#ifdef _WIN32
        if (_getcwd(buf, sizeof(buf))) r = val_str(buf); else r = val_str("");
#else
        if (getcwd(buf, sizeof(buf))) r = val_str(buf); else r = val_str("");
#endif
    }
    /* --- Tiempo --- */
    else if (!strcmp(fn, "dormir")) {
        int ms = n >= 1 ? (int)a[0].num : 0;
        if (ms < 0) ms = 0;
        if (ms > 60000) ms = 60000;
#ifdef _WIN32
        Sleep((DWORD)ms);
#else
        struct timespec ts;
        ts.tv_sec = ms / 1000;
        ts.tv_nsec = (long)(ms % 1000) * 1000000L;
        nanosleep(&ts, NULL);
#endif
        r = val_num(1);
    } else if (!strcmp(fn, "fecha_formato")) {
        time_t t = (n >= 1) ? (time_t)a[0].num : time(NULL);
        const char *fmt = (n >= 2 && a[1].tipo == T_STR && a[1].str) ? a[1].str : "%Y-%m-%d %H:%M:%S";
        struct tm *tmv = localtime(&t);
        char buf[256] = "";
        if (tmv) strftime(buf, sizeof(buf), fmt, tmv);
        r = val_str(buf);
    }
    /* --- Marco de pruebas --- */
    else if (!strcmp(fn, "prueba_iniciar")) {
        lg_n6_pruebas_total = 0;
        lg_n6_pruebas_fallos = 0;
        if (n >= 1 && a[0].tipo == T_STR) printf("== %s ==\n", a[0].str ? a[0].str : "");
        r = val_num(1);
    } else if (!strcmp(fn, "verificar")) {
        lg_n6_pruebas_total++;
        int ok = (n >= 1) ? (es_cierto(a[0]) != 0) : 0;
        if (!ok) {
            lg_n6_pruebas_fallos++;
            printf("FALLO: %s (linea %d)\n", (n >= 2 && a[1].tipo == T_STR && a[1].str) ? a[1].str : "condicion falsa", linea);
        }
        r = val_num(ok);
    } else if (!strcmp(fn, "verificar_igual") || !strcmp(fn, "verificar_distinto")) {
        lg_n6_pruebas_total++;
        int igual = (n >= 2 && a[0].tipo == a[1].tipo) ? (comparar_valores(a[0], a[1]) != 0) : 0;
        int ok = !strcmp(fn, "verificar_igual") ? igual : !igual;
        if (!ok) {
            lg_n6_pruebas_fallos++;
            printf("FALLO: %s (linea %d)\n", (n >= 3 && a[2].tipo == T_STR && a[2].str) ? a[2].str : "comparacion fallida", linea);
        }
        r = val_num(ok);
    } else if (!strcmp(fn, "prueba_resumen")) {
        printf("PRUEBAS: %d, FALLOS: %d\n", lg_n6_pruebas_total, lg_n6_pruebas_fallos);
        r = val_num(lg_n6_pruebas_fallos);
    }
    /* --- Formateador --- */
    else if (!strcmp(fn, "formatear_texto")) {
        if (n >= 1 && a[0].tipo == T_STR) {
            char *t = lg_n6_formatear(a[0].str ? a[0].str : "");
            if (!t) { error_suave("formatear_texto: sin memoria", linea); r = val_str(""); }
            else { r = val_str(t); free(t); }
        } else { error_suave("formatear_texto requiere texto", linea); r = val_str(""); }
    } else if (!strcmp(fn, "formatear_archivo")) {
        if (n >= 1 && a[0].tipo == T_STR) {
            const char *ruta = a[0].str ? a[0].str : "";
            char *orig = lg_n6_leer_archivo_completo(ruta, NULL);
            if (!orig) { fprintf(stderr, "aviso: formatear: no se pudo leer %s\n", ruta); r = val_num(0); }
            else {
                char *fmt = lg_n6_formatear(orig);
                if (!fmt) { free(orig); error_suave("formatear_archivo: sin memoria", linea); r = val_num(0); }
                else {
                    char bak[1200];
                    snprintf(bak, sizeof(bak), "%s.bak", ruta);
                    FILE *fb = fopen(bak, "wb");
                    if (fb) { fputs(orig, fb); fclose(fb); }
                    FILE *fo = fopen(ruta, "wb");
                    int ok = 0;
                    if (fo) { fputs(fmt, fo); fclose(fo); ok = 1; }
                    free(fmt); free(orig);
                    r = val_num(ok);
                }
            }
        } else { error_suave("formatear_archivo requiere ruta", linea); r = val_num(0); }
    }
    /* --- Paquetes --- */
    else if (!strcmp(fn, "paquete_instalar")) {
        if (n >= 1 && a[0].tipo == T_STR) r = lg_n6_paquete_instalar(a[0].str ? a[0].str : "");
        else { error_suave("paquete_instalar requiere ruta", linea); r = val_num(0); }
    } else if (!strcmp(fn, "paquete_listar")) {
        r = lg_n6_paquete_listar();
    } else if (!strcmp(fn, "paquete_importar")) {
        if (n >= 1 && a[0].tipo == T_STR) r = lg_n6_paquete_importar(a[0].str ? a[0].str : "");
        else { error_suave("paquete_importar requiere nombre", linea); r = val_num(0); }
    }
    /* --- FFI --- */
    else if (!strcmp(fn, "nativa_cargar")) {
        if (n >= 1 && a[0].tipo == T_STR) r = val_num(lg_n6_ffi_cargar(a[0].str ? a[0].str : ""));
        else { error_suave("nativa_cargar requiere ruta", linea); r = val_num(-1); }
    } else if (!strcmp(fn, "nativa_cerrar")) {
        r = n >= 1 ? lg_n6_ffi_cerrar((int)a[0].num) : val_num(0);
    } else if (!strcmp(fn, "nativa_existe")) {
        if (n >= 2 && a[1].tipo == T_STR) r = lg_n6_ffi_existe((int)a[0].num, a[1].str ? a[1].str : "");
        else r = val_num(0);
    } else if (!strcmp(fn, "nativa_llamar_real") || !strcmp(fn, "nativa_llamar_entero")) {
        if (n >= 2 && a[1].tipo == T_STR)
            r = lg_n6_ffi_llamar((int)a[0].num, a[1].str ? a[1].str : "", n >= 3 ? &a[2] : NULL,
                                 !strcmp(fn, "nativa_llamar_real"));
        else { error_suave("nativa_llamar_* requiere id y nombre", linea); r = val_num(0); }
    }
    /* --- Procesos --- */
    else if (!strcmp(fn, "proceso_lanzar")) {
        if (n >= 1 && a[0].tipo == T_STR) r = lg_n6_proceso_lanzar(a[0].str ? a[0].str : "");
        else { error_suave("proceso_lanzar requiere archivo .pj", linea); r = val_num(-1); }
    } else if (!strcmp(fn, "proceso_esperar")) {
        r = n >= 1 ? lg_n6_proceso_esperar((int)a[0].num) : val_num(-1);
    } else if (!strcmp(fn, "proceso_terminar")) {
        r = n >= 1 ? lg_n6_proceso_terminar((int)a[0].num) : val_num(-1);
    } else if (!strcmp(fn, "paralelo")) {
        r = n >= 1 ? lg_n6_paralelo(a[0]) : val_lista(NULL, 0);
    }
    /* --- Diagnostico --- */
    else if (!strcmp(fn, "traza")) {
        lg_traza_activa = (n >= 1) ? (int)(a[0].num != 0) : 1;
        r = val_num(lg_traza_activa);
    } else if (!strcmp(fn, "argumentos")) {
        r = lg_n6_lista_vacia();
        if (lg_argc_global > 0 && lg_argv_global) {
            r.tam_lista = lg_argc_global;
            r.lista = malloc((size_t)lg_argc_global * sizeof(Valor));
            for (int i = 0; i < lg_argc_global; i++)
                r.lista[i] = val_str(lg_argv_global[i] ? lg_argv_global[i] : "");
        }
    } else if (!strcmp(fn, "argumento")) {
        int idx = n >= 1 ? (int)a[0].num : 0;
        if (idx >= 0 && idx < lg_argc_global && lg_argv_global[idx])
            r = val_str(lg_argv_global[idx]);
        else r = val_str("");
    } else if (!strcmp(fn, "version")) {
        r = val_str("PJScript 10.0");
    }

    lg_ext_liberar(a, n);
    return r;
}

#endif /* LG_NIVEL6_H */
