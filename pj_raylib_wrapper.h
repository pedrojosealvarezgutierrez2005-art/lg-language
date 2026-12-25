#ifndef PJ_RAYLIB_WRAPPER_H
#define PJ_RAYLIB_WRAPPER_H

#ifdef __cplusplus
extern "C" {
#endif

void pj_ventana_iniciar(int ancho, int alto, const char *titulo);
void pj_ventana_cerrar(void);
int pj_ventana_abierta(void);

void pj_limpiar(int r, int g, int b);
void pj_dibujar_circulo(int x, int y, int radio, int r, int g, int b);
void pj_dibujar_rect(int x, int y, int w, int h, int r, int g, int b);
void pj_dibujar_texto(const char *texto, int x, int y, int tam, int r, int g, int b);

float pj_delta(void);
int pj_tecla(int tecla);
int pj_raton_x(void);
int pj_raton_y(void);
int pj_raton_presionado(int boton);

void pj_fps(int fps);
void pj_iniciar_dibujo(void);
void pj_terminar_dibujo(void);

#ifdef __cplusplus
}
#endif

#endif
