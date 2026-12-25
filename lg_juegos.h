/* lg_juegos.h: modulo opcional de juegos para PJScript (Raylib).
 * Incluir solo en builds que enlacen libpjraylib/libraylib. */
#ifndef LG_JUEGOS_H
#define LG_JUEGOS_H

#include "pj_raylib_wrapper.h"

static Valor lg_juego_ventana(int n, Valor *a) {
    int ancho = (n > 0 && a[0].tipo == T_NUM) ? (int)a[0].num : 800;
    int alto = (n > 1 && a[1].tipo == T_NUM) ? (int)a[1].num : 600;
    const char *titulo = (n > 2 && a[2].tipo == T_STR && a[2].str) ? a[2].str : "PJScript";
    pj_ventana_iniciar(ancho, alto, titulo);
    return val_num(1);
}

static Valor lg_juego_cerrar(int n, Valor *a) { (void)n; (void)a; pj_ventana_cerrar(); return val_num(1); }

static Valor lg_juego_abierta(int n, Valor *a) { (void)n; (void)a; return val_num(pj_ventana_abierta()); }

static Valor lg_juego_limpiar(int n, Valor *a) {
    int r = (n > 0 && a[0].tipo == T_NUM) ? (int)a[0].num : 0;
    int g = (n > 1 && a[1].tipo == T_NUM) ? (int)a[1].num : 0;
    int b = (n > 2 && a[2].tipo == T_NUM) ? (int)a[2].num : 0;
    pj_limpiar(r, g, b);
    return val_num(1);
}

static Valor lg_juego_circulo(int n, Valor *a) {
    int x = (n > 0 && a[0].tipo == T_NUM) ? (int)a[0].num : 0;
    int y = (n > 1 && a[1].tipo == T_NUM) ? (int)a[1].num : 0;
    int rad = (n > 2 && a[2].tipo == T_NUM) ? (int)a[2].num : 5;
    int r = (n > 3 && a[3].tipo == T_NUM) ? (int)a[3].num : 255;
    int g = (n > 4 && a[4].tipo == T_NUM) ? (int)a[4].num : 255;
    int b = (n > 5 && a[5].tipo == T_NUM) ? (int)a[5].num : 255;
    pj_dibujar_circulo(x, y, rad, r, g, b);
    return val_num(1);
}

static Valor lg_juego_texto(int n, Valor *a) {
    const char *t = (n > 0 && a[0].tipo == T_STR && a[0].str) ? a[0].str : "";
    int x = (n > 1 && a[1].tipo == T_NUM) ? (int)a[1].num : 0;
    int y = (n > 2 && a[2].tipo == T_NUM) ? (int)a[2].num : 0;
    int tam = (n > 3 && a[3].tipo == T_NUM) ? (int)a[3].num : 16;
    int r = (n > 4 && a[4].tipo == T_NUM) ? (int)a[4].num : 255;
    int g = (n > 5 && a[5].tipo == T_NUM) ? (int)a[5].num : 255;
    int b = (n > 6 && a[6].tipo == T_NUM) ? (int)a[6].num : 255;
    pj_dibujar_texto(t, x, y, tam, r, g, b);
    return val_num(1);
}

static Valor lg_juego_tecla(int n, Valor *a) {
    int k = (n > 0 && a[0].tipo == T_NUM) ? (int)a[0].num : 0;
    return val_num(pj_tecla(k));
}

static Valor lg_juego_fps(int n, Valor *a) {
    int fps = (n > 0 && a[0].tipo == T_NUM) ? (int)a[0].num : 60;
    pj_fps(fps);
    return val_num(1);
}

static Valor lg_juego_inicio_dibujo(int n, Valor *a) { (void)n; (void)a; pj_iniciar_dibujo(); return val_num(1); }

static Valor lg_juego_fin_dibujo(int n, Valor *a) { (void)n; (void)a; pj_terminar_dibujo(); return val_num(1); }

#endif
