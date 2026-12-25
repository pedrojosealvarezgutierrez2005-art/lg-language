#include "pj_raylib_wrapper.h"
#include "raylib.h"

void pj_ventana_iniciar(int ancho, int alto, const char *titulo) {
    InitWindow(ancho, alto, titulo ? titulo : "PJScript");
}

void pj_ventana_cerrar(void) { CloseWindow(); }

int pj_ventana_abierta(void) { return WindowShouldClose() ? 0 : 1; }

void pj_limpiar(int r, int g, int b) {
    ClearBackground((Color){ (unsigned char)r, (unsigned char)g, (unsigned char)b, 255 });
}

void pj_dibujar_circulo(int x, int y, int radio, int r, int g, int b) {
    DrawCircle(x, y, (float)radio, (Color){ (unsigned char)r, (unsigned char)g, (unsigned char)b, 255 });
}

void pj_dibujar_rect(int x, int y, int w, int h, int r, int g, int b) {
    DrawRectangle(x, y, w, h, (Color){ (unsigned char)r, (unsigned char)g, (unsigned char)b, 255 });
}

void pj_dibujar_texto(const char *texto, int x, int y, int tam, int r, int g, int b) {
    DrawText(texto ? texto : "", x, y, tam, (Color){ (unsigned char)r, (unsigned char)g, (unsigned char)b, 255 });
}

float pj_delta(void) { return GetFrameTime(); }

int pj_tecla(int tecla) { return IsKeyDown(tecla) ? 1 : 0; }

int pj_raton_x(void) { return GetMouseX(); }

int pj_raton_y(void) { return GetMouseY(); }

int pj_raton_presionado(int boton) { return IsMouseButtonDown(boton) ? 1 : 0; }

void pj_fps(int fps) { SetTargetFPS(fps); }

void pj_iniciar_dibujo(void) { BeginDrawing(); }

void pj_terminar_dibujo(void) { EndDrawing(); }
