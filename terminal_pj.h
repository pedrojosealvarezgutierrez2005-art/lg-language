#ifndef PJSCRIPT_TERMINAL_PJ_H
#define PJSCRIPT_TERMINAL_PJ_H

#include <stdio.h>
#include <string.h>
#include <unistd.h>

typedef int (*pj_eval_linea_fn)(const char *linea);

static void pj_terminal_ayuda(void) {
    puts("Comandos PJScript (ES):");
    puts("  ayuda              Muestra esta ayuda");
    puts("  donde              Muestra la carpeta actual");
    puts("  ir <carpeta>       Cambia de carpeta");
    puts("  listar             Lista archivos del directorio");
    puts("  ver <archivo>      Muestra un archivo con lineas");
    puts("  salir              Cierra la terminal");
    puts("Cualquier otra linea se evalua como codigo PJScript.");
}

static int pj_terminal_ejecutar_comando(const char *linea, pj_eval_linea_fn eval_pj) {
    while (*linea == ' ' || *linea == '\t') linea++;
    if (*linea == '\0') return 1;

    if (strcmp(linea, "salir") == 0) return 0;
    if (strcmp(linea, "ayuda") == 0) { pj_terminal_ayuda(); return 1; }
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
        return eval_pj ? eval_pj("sistema(\"ls -la\")") : 1;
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
