#ifndef PJSCRIPT_TERMINAL_PJ_H
#define PJSCRIPT_TERMINAL_PJ_H

#include <stdio.h>
#include <string.h>
#include <dirent.h>
#include <unistd.h>

typedef int (*pj_eval_linea_fn)(const char *linea);

static void pj_terminal_ayuda(void) {
    puts("Comandos PJScript (ES):");
    puts("  ayuda              Muestra esta ayuda");
    puts("  limpiar            Limpia la pantalla");
    puts("  donde              Muestra la carpeta actual");
    puts("  ir <carpeta>       Cambia de carpeta");
    puts("  listar             Lista archivos del directorio");
    puts("  ver <archivo>      Muestra un archivo con lineas");
    puts("  correr <archivo>   Ejecuta un script .pj");
    puts("  salir              Cierra la terminal");
    puts("Cualquier otra linea se evalua como codigo PJScript.");
}

static void pj_terminal_limpiar(void) {
    printf("\033[H\033[2J");
    fflush(stdout);
}

static int pj_terminal_correr_archivo(const char *ruta, pj_eval_linea_fn eval_pj) {
    while (*ruta == ' ' || *ruta == '\t') ruta++;
    if (*ruta == '\0') {
        puts("Uso: correr <archivo.pj>");
        return 1;
    }
    if (access(ruta, R_OK) != 0) {
        perror("correr");
        return 1;
    }
    if (!eval_pj) {
        puts("Error: evaluador PJScript no disponible.");
        return 1;
    }

    char llamada[2048];
    size_t pos = 0;
    const char *prefijo = "cargar(\"";
    size_t plen = strlen(prefijo);
    memcpy(llamada + pos, prefijo, plen);
    pos += plen;

    for (const char *p = ruta; *p && pos + 4 < sizeof(llamada); p++) {
        if (*p == '\\' || *p == '"') llamada[pos++] = '\\';
        llamada[pos++] = *p;
    }
    llamada[pos++] = '"';
    llamada[pos++] = ')';
    llamada[pos] = '\0';

    return eval_pj(llamada);
}

static void pj_terminal_listar_dir(const char *ruta) {
    const char *dir_path = (ruta && *ruta) ? ruta : ".";
    DIR *d = opendir(dir_path);
    if (!d) {
        perror("listar");
        return;
    }
    struct dirent *ent;
    while ((ent = readdir(d)) != NULL) {
        if (strcmp(ent->d_name, ".") == 0 || strcmp(ent->d_name, "..") == 0) continue;
        const char *tipo = (ent->d_type == DT_DIR) ? "[D]" : "[A]";
        printf("%s %s\n", tipo, ent->d_name);
    }
    closedir(d);
}

static int pj_terminal_ejecutar_comando(const char *linea, pj_eval_linea_fn eval_pj) {
    while (*linea == ' ' || *linea == '\t') linea++;
    if (*linea == '\0') return 1;

    if (strcmp(linea, "salir") == 0) return 0;
    if (strcmp(linea, "ayuda") == 0) { pj_terminal_ayuda(); return 1; }
    if (strcmp(linea, "limpiar") == 0) { pj_terminal_limpiar(); return 1; }
    if (strcmp(linea, "donde") == 0) {
        char cwd[512];
        if (getcwd(cwd, sizeof(cwd))) printf("%s\n", cwd);
        return 1;
    }
    if (strncmp(linea, "ir ", 3) == 0) {
        const char *destino = linea + 3;
        while (*destino == ' ') destino++;
        if (chdir(destino) != 0) perror("ir");
        return 1;
    }
    if (strcmp(linea, "listar") == 0) {
        pj_terminal_listar_dir(".");
        return 1;
    }
    if (strncmp(linea, "listar ", 7) == 0) {
        const char *ruta = linea + 7;
        while (*ruta == ' ') ruta++;
        pj_terminal_listar_dir(ruta);
        return 1;
    }
    if (strncmp(linea, "ver ", 4) == 0) {
        const char *archivo = linea + 4;
        while (*archivo == ' ') archivo++;
        FILE *f = fopen(archivo, "r");
        if (!f) { perror("ver"); return 1; }
        char buf[1024];
        int n = 1;
        while (fgets(buf, sizeof(buf), f)) {
            printf("%4d | %s", n++, buf);
        }
        fclose(f);
        return 1;
    }
    if (strcmp(linea, "correr") == 0) {
        puts("Uso: correr <archivo.pj>");
        return 1;
    }
    if (strncmp(linea, "correr ", 7) == 0) {
        return pj_terminal_correr_archivo(linea + 7, eval_pj);
    }

    return eval_pj ? eval_pj(linea) : 1;
}

static void pj_terminal_bucle(pj_eval_linea_fn eval_pj) {
    char linea[2048];
    for (;;) {
        printf("pj> ");
        fflush(stdout);
        if (!fgets(linea, sizeof(linea), stdin)) {
            putchar('\n');
            break;
        }
        linea[strcspn(linea, "\r\n")] = '\0';
        if (!pj_terminal_ejecutar_comando(linea, eval_pj)) break;
    }
}

#endif
