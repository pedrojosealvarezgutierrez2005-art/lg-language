#ifndef MOTOR_TUI_H
#define MOTOR_TUI_H
#include <stdio.h>
int modo_tui = 0;
static Valor m_ret_num(double n){ Valor v; v.tipo=T_NUM; v.num=n; v.str=NULL; v.lista=NULL;
  v.tam_lista=0; v.dict_claves=NULL; v.dict_vals=NULL; v.tam_dict=0; v.arch_idx=-1;
  v.sql_idx=-1; v.mat=NULL; v.clase_nombre=NULL; v.escena_idx=-1; v.nodo_idx=-1; return v; }
static Valor m_ret_str(const char*s){ Valor v=m_ret_num(0); v.tipo=T_STR; v.str=strdup(s?s:""); return v; }
static int color_pair(const char*c){
  if(!c) return 0;
  if(!strcmp(c,"rojo")) return 1; if(!strcmp(c,"verde")) return 2;
  if(!strcmp(c,"amarillo")) return 3; if(!strcmp(c,"azul")) return 4;
  if(!strcmp(c,"magenta")) return 5; if(!strcmp(c,"cyan")) return 6;
  if(!strcmp(c,"blanco")) return 7;
  return 0;
}
static void init_colors(void){
  start_color(); use_default_colors();
  init_pair(1,COLOR_RED,-1); init_pair(2,COLOR_GREEN,-1); init_pair(3,COLOR_YELLOW,-1);
  init_pair(4,COLOR_BLUE,-1); init_pair(5,COLOR_MAGENTA,-1); init_pair(6,COLOR_CYAN,-1); init_pair(7,COLOR_WHITE,-1);
}
static Valor m_iniciar_tui(void){ modo_tui=1; initscr(); cbreak(); noecho(); keypad(stdscr,TRUE); init_colors(); return m_ret_num(1); }
static Valor m_terminar_tui(void){ endwin(); modo_tui=0; return m_ret_num(1); }
static Valor m_crear_escena(int w,int h){ int idx=n_escenas++; if(idx>=MAX_ESCENAS)idx=MAX_ESCENAS-1;
  escenas[idx].ancho=w; escenas[idx].alto=h; escenas[idx].n_nodos=0; escenas[idx].activo=1;
  Valor v=m_ret_num(0); v.tipo=T_ESCENA; v.escena_idx=idx; return v; }
static Valor m_crear_rectangulo(int x,int y,int w,int h,const char*c){ int idx=n_nodos_ui++; if(idx>=MAX_NODOS)idx=MAX_NODOS-1;
  nodos_ui[idx].tipo=NODO_RECT; nodos_ui[idx].x=x; nodos_ui[idx].y=y; nodos_ui[idx].w=w; nodos_ui[idx].h=h;
  strncpy(nodos_ui[idx].color,c?c:"blanco",31); nodos_ui[idx].color[31]=0; nodos_ui[idx].texto[0]=0; nodos_ui[idx].activo=1;
  Valor v=m_ret_num(0); v.tipo=T_NODO; v.nodo_idx=idx; return v; }
static Valor m_crear_texto(int x,int y,const char*t,const char*c){ int idx=n_nodos_ui++; if(idx>=MAX_NODOS)idx=MAX_NODOS-1;
  nodos_ui[idx].tipo=NODO_TEXT; nodos_ui[idx].x=x; nodos_ui[idx].y=y; nodos_ui[idx].w=0; nodos_ui[idx].h=0;
  strncpy(nodos_ui[idx].texto,t?t:"",255); nodos_ui[idx].texto[255]=0;
  strncpy(nodos_ui[idx].color,c?c:"blanco",31); nodos_ui[idx].color[31]=0; nodos_ui[idx].activo=1;
  Valor v=m_ret_num(0); v.tipo=T_NODO; v.nodo_idx=idx; return v; }
static Valor m_agregar_nodo(int e,int n){
  if(e>=0&&e<MAX_ESCENAS&&n>=0&&n<n_nodos_ui&&escenas[e].n_nodos<MAX_NODOS){
    escenas[e].nodos[escenas[e].n_nodos]=n; escenas[e].n_nodos++; }
  return m_ret_num(1); }
static void m_sleep(int ms){ struct timespec ts; ts.tv_sec=ms/1000; ts.tv_nsec=(long)(ms%1000)*1000000L; nanosleep(&ts,NULL); }
static Valor m_mover_nodo(int n,int x,int y){ if(n>=0&&n<MAX_NODOS){ nodos_ui[n].x=x; nodos_ui[n].y=y; } return m_ret_num(1); }
static Valor m_pausar(int ms){ m_sleep(ms); return m_ret_num(1); }
static void draw_line(int x0,int y0,int x1,int y1){int dx=abs(x1-x0),dy=abs(y1-y0),sx=x0<x1?1:-1,sy=y0<y1?1:-1,err=dx-dy;while(1){mvprintw(y0,x0,"*");if(x0==x1&&y0==y1)break;int e2=2*err;if(e2>-dy){err-=dy;x0+=sx;}if(e2<dx){err+=dx;y0+=sy;}}}
static Valor m_demo_cubo3d(int e){double t=0;for(int f=0;f<120;f++){t=f*0.05;clear();double cs=cos(t),sn=sin(t);double v[8][3]={{-1,-1,-1},{1,-1,-1},{1,1,-1},{-1,1,-1},{-1,-1,1},{1,-1,1},{1,1,1},{-1,1,1}};int ed[12][2]={{0,1},{1,2},{2,3},{3,0},{4,5},{5,6},{6,7},{7,4},{0,4},{1,5},{2,6},{3,7}};for(int i=0;i<12;i++){int a=ed[i][0],b=ed[i][1];double ax=v[a][0]*cs-v[a][2]*sn,az=v[a][0]*sn+v[a][2]*cs,ay=v[a][1];double bx=v[b][0]*cs-v[b][2]*sn,bz=v[b][0]*sn+v[b][2]*cs,by=v[b][1];double fa=40/(az+4),fb=40/(bz+4);draw_line(40+(int)(ax*fa),12+(int)(ay*fa),40+(int)(bx*fb),12+(int)(by*fb));}refresh();m_sleep(40);}return m_ret_num(1);}
static void zbuf_put(int w, int h, float *zbuf, int x, int y, float z, char ch, int pair_id) {
    if (x < 0 || x >= w || y < 0 || y >= h) return;
    int idx = y * w + x;
    if (z < zbuf[idx]) {
        zbuf[idx] = z;
        attron(COLOR_PAIR(pair_id));
        mvaddch(y, x, ch);
        attroff(COLOR_PAIR(pair_id));
    }
}

static void fill_tri_z(int w, int h, float *zbuf,
                       float x0, float y0, float z0,
                       float x1, float y1, float z1,
                       float x2, float y2, float z2,
                       char ch, int pair_id) {
    float min_x = x0; if (x1 < min_x) min_x = x1; if (x2 < min_x) min_x = x2;
    float max_x = x0; if (x1 > max_x) max_x = x1; if (x2 > max_x) max_x = x2;
    float min_y = y0; if (y1 < min_y) min_y = y1; if (y2 < min_y) min_y = y2;
    float max_y = y0; if (y1 > max_y) max_y = y1; if (y2 > max_y) max_y = y2;

    int ix0 = (int)floor(min_x), ix1 = (int)ceil(max_x);
    int iy0 = (int)floor(min_y), iy1 = (int)ceil(max_y);
    if (ix0 < 0) ix0 = 0; if (ix1 >= w) ix1 = w - 1;
    if (iy0 < 0) iy0 = 0; if (iy1 >= h) iy1 = h - 1;

    float area = (x1 - x0) * (y2 - y0) - (y1 - y0) * (x2 - x0);
    if (fabs(area) < 1e-6f) return;

    for (int py = iy0; py <= iy1; py++) {
        for (int px = ix0; px <= ix1; px++) {
            float cx = px + 0.5f, cy = py + 0.5f;
            float w0 = (x1 - cx) * (y2 - cy) - (y1 - cy) * (x2 - cx);
            float w1 = (x2 - cx) * (y0 - cy) - (y2 - cy) * (x0 - cx);
            float w2 = (x0 - cx) * (y1 - cy) - (y0 - cy) * (x1 - cx);
            if ((w0 >= 0 && w1 >= 0 && w2 >= 0) || (w0 <= 0 && w1 <= 0 && w2 <= 0)) {
                float a0 = w0 / area, a1 = w1 / area, a2 = w2 / area;
                float z = a0 * z0 + a1 * z1 + a2 * z2;
                zbuf_put(w, h, zbuf, px, py, z, ch, pair_id);
            }
        }
    }
}

static void fill_quad_z(int w, int h, float *zbuf,
                        float x0, float y0, float z0,
                        float x1, float y1, float z1,
                        float x2, float y2, float z2,
                        float x3, float y3, float z3,
                        char ch, int pair_id) {
    fill_tri_z(w, h, zbuf, x0, y0, z0, x1, y1, z1, x2, y2, z2, ch, pair_id);
    fill_tri_z(w, h, zbuf, x0, y0, z0, x2, y2, z2, x3, y3, z3, ch, pair_id);
}

static Valor m_demo_cubo3d_solido(int e) {
    (void)e;
    int h = 24, w = 80;
    getmaxyx(stdscr, h, w);
    float *zbuf = (float*)malloc(sizeof(float) * (size_t)(w * h));

    float v[8][3] = {
        {-1.0f, -1.0f, -1.0f}, { 1.0f, -1.0f, -1.0f},
        { 1.0f,  1.0f, -1.0f}, {-1.0f,  1.0f, -1.0f},
        {-1.0f, -1.0f,  1.0f}, { 1.0f, -1.0f,  1.0f},
        { 1.0f,  1.0f,  1.0f}, {-1.0f,  1.0f,  1.0f}
    };
    int faces[6][4] = {
        {0, 3, 2, 1}, /* trasera (-Z) */
        {4, 5, 6, 7}, /* frontal (+Z) */
        {0, 1, 5, 4}, /* inferior (-Y) */
        {2, 3, 7, 6}, /* superior (+Y) */
        {0, 4, 7, 3}, /* izquierda (-X) */
        {1, 2, 6, 5}  /* derecha (+X) */
    };
    char shades[6] = { '#', '@', '=', '+', ':', '.' };
    int pairs[6] = { 1, 2, 3, 4, 5, 6 };

    for (int f = 0; f < 140; f++) {
        float t = f * 0.05f;
        float csY = cosf(t), snY = sinf(t);
        float csX = cosf(t * 0.6f), snX = sinf(t * 0.6f);

        clear();
        for (int i = 0; i < w * h; i++) zbuf[i] = 1e9f;

        float px[8], py[8], pz[8], rx[8], ry[8], rz[8];
        float aspect = 1.8f;
        float scale = (w < h * 2 ? w : h * 2) * 0.28f;

        for (int i = 0; i < 8; i++) {
            float x1 = v[i][0] * csY - v[i][2] * snY;
            float z1 = v[i][0] * snY + v[i][2] * csY;
            float y1 = v[i][1];

            float y2 = y1 * csX - z1 * snX;
            float z2 = y1 * snX + z1 * csX;
            float x2 = x1;

            rx[i] = x2; ry[i] = y2; rz[i] = z2;
            float dist = z2 + 3.6f;
            if (dist < 0.3f) dist = 0.3f;
            float proj = scale / dist;
            px[i] = (w * 0.5f) + x2 * proj * aspect;
            py[i] = (h * 0.5f) + y2 * proj;
            pz[i] = dist;
        }

        for (int c = 0; c < 6; c++) {
            int i0 = faces[c][0], i1 = faces[c][1], i2 = faces[c][2];
            float ux = rx[i1] - rx[i0], uy = ry[i1] - ry[i0], uz = rz[i1] - rz[i0];
            float vx = rx[i2] - rx[i0], vy = ry[i2] - ry[i0], vz = rz[i2] - rz[i0];
            float nx = uy * vz - uz * vy;
            float ny = uz * vx - ux * vz;
            float nz = ux * vy - uy * vx;
            /* normal hacia camara (-Z mira hacia +Z en vista ortogonal/aproximada) */
            float view_dot = nx * (rx[i0]) + ny * (ry[i0]) + nz * (rz[i0] + 3.6f);
            if (view_dot >= 0.0f) continue;

            int a = faces[c][0], b = faces[c][1], d = faces[c][2], g = faces[c][3];
            fill_quad_z(w, h, zbuf,
                        px[a], py[a], pz[a],
                        px[b], py[b], pz[b],
                        px[d], py[d], pz[d],
                        px[g], py[g], pz[g],
                        shades[c], pairs[c]);
        }

        mvprintw(1, 2, "Cubo 3D Solido (Z-buffer + Backface Culling) - frame %d/140", f + 1);
        refresh();
        m_sleep(40);
    }

    free(zbuf);
    return m_ret_num(1);
}

#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>

static Valor m_servir_grafica(Valor ruta_val, Valor puerto_val) {
    const char *ruta = (ruta_val.tipo == 2 && ruta_val.s) ? ruta_val.s : "cubo_pjscript.svg";
    int puerto = (puerto_val.tipo == 1) ? (int)puerto_val.n : 8080;
    if (puerto < 1024 || puerto > 65535) puerto = 8080;

    FILE *fp = fopen(ruta, "rb");
    long sz = 0;
    char *svg_buf = NULL;
    if (fp) {
        fseek(fp, 0, SEEK_END);
        sz = ftell(fp);
        fseek(fp, 0, SEEK_SET);
        if (sz > 0 && sz < 4 * 1024 * 1024) {
            svg_buf = (char*)malloc((size_t)sz + 1);
            if (svg_buf) {
                size_t rd = fread(svg_buf, 1, (size_t)sz, fp);
                svg_buf[rd] = '';
            }
        }
        fclose(fp);
    }

    int srv = socket(AF_INET, SOCK_STREAM, 0);
    if (srv < 0) { free(svg_buf); return m_ret_num(0); }

    int opt = 1;
    setsockopt(srv, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons((uint16_t)puerto);

    if (bind(srv, (struct sockaddr*)&addr, sizeof(addr)) < 0 || listen(srv, 4) < 0) {
        close(srv);
        free(svg_buf);
        return m_ret_num(0);
    }

    const char *body_svg = svg_buf ? svg_buf : "<svg xmlns="http://www.w3.org/2000/svg" width="400" height="120"><text x="20" y="60" fill="#58a6ff">PJScript Graficos</text></svg>";
    const char *tpl_pre =
        "<style>body{margin:0;background:#0b0f17;color:#e6edf3;font-family:monospace;display:flex;flex-direction:column;align-items:center;justify-content:center;min-height:100vh}svg{max-width:95vw;height:auto;border:1px solid #30363d;border-radius:8px}</style>"
        "</head><body><h3>PJScript — Salida Grafica</h3>";
    const char *tpl_post = "</body></html>";

    size_t html_len = strlen(tpl_pre) + strlen(body_svg) + strlen(tpl_post);
    char *html = (char*)malloc(html_len + 1);
    snprintf(html, html_len + 1, "%s%s%s", tpl_pre, body_svg, tpl_post);

    char header[512];
    int hlen = snprintf(header, sizeof(header),
        "HTTP/1.1 200 OK
Content-Type: text/html; charset=utf-8
Content-Length: %zu
Connection: close

",
        strlen(html));

    /* Atiende hasta 3 peticiones (navegador + favicon) y cierra limpio */
    for (int i = 0; i < 3; i++) {
        int cli = accept(srv, NULL, NULL);
        if (cli < 0) break;
        char req[1024];
        ssize_t n = recv(cli, req, sizeof(req) - 1, 0);
        if (n > 0) {
            req[n] = '';
            if (strstr(req, "GET /favicon.ico") != NULL) {
                const char *r404 = "HTTP/1.1 404 Not Found
Content-Length: 0
Connection: close

";
                send(cli, r404, strlen(r404), 0);
            } else {
                send(cli, header, (size_t)hlen, 0);
                send(cli, html, strlen(html), 0);
            }
        }
        close(cli);
    }

    free(html);
    free(svg_buf);
    close(srv);
    return m_ret_num(1);
}

static const char* svg_color_hex(int pair_id) {
    switch (pair_id % 8) {
        case 1: return "#ff5555";
        case 2: return "#50fa7b";
        case 3: return "#f1fa8c";
        case 4: return "#6272a4";
        case 5: return "#ff79c6";
        case 6: return "#8be9fd";
        case 7: return "#f8f8f2";
        default: return "#e6edf3";
    }
}

static Valor m_exportar_svg(Valor ruta_val) {
    const char *ruta = (ruta_val.tipo == 2 && ruta_val.str) ? ruta_val.str : "salida.svg";
    FILE *fp = fopen(ruta, "w");
    if (!fp) return m_ret_num(0);

    int h = 24, w = 80;
    if (stdscr) getmaxyx(stdscr, h, w);

    int cell_w = 10, cell_h = 18;
    fprintf(fp, "<svg xmlns=\"http://www.w3.org/2000/svg\" viewBox=\"0 0 %d %d\" width=\"%d\" height=\"%d\">\n",
            w * cell_w, h * cell_h, w * cell_w, h * cell_h);
    fprintf(fp, "<rect width=\"100%%\" height=\"100%%\" fill=\"#0d1117\"/>\n");
    fprintf(fp, "<g font-family=\"monospace\" font-size=\"15\">\n");

    if (stdscr) {
        for (int y = 0; y < h; y++) {
            for (int x = 0; x < w; x++) {
                chtype ch = mvwinch(stdscr, y, x);
                unsigned char c = (unsigned char)(ch & A_CHARTEXT);
                if (c > 32 && c < 127) {
                    short pair = PAIR_NUMBER(ch & A_COLOR);
                    const char *hex = svg_color_hex((int)pair);
                    int px = x * cell_w;
                    int py = y * cell_h + 14;
                    if (c == '<') {
                        fprintf(fp, "<text x=\"%d\" y=\"%d\" fill=\"%s\">&lt;</text>\n", px, py, hex);
                    } else if (c == '>') {
                        fprintf(fp, "<text x=\"%d\" y=\"%d\" fill=\"%s\">&gt;</text>\n", px, py, hex);
                    } else if (c == '&') {
                        fprintf(fp, "<text x=\"%d\" y=\"%d\" fill=\"%s\">&amp;</text>\n", px, py, hex);
                    } else if (c == '"') {
                        fprintf(fp, "<text x=\"%d\" y=\"%d\" fill=\"%s\">&quot;</text>\n", px, py, hex);
                    } else {
                        fprintf(fp, "<text x=\"%d\" y=\"%d\" fill=\"%s\">%c</text>\n", px, py, hex, c);
                    }
                }
            }
        }
    }

    fprintf(fp, "</g>\n</svg>\n");
    fclose(fp);
    return m_ret_num(1);
}

#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>

static Valor m_servir_grafica(Valor ruta_val, Valor puerto_val) {
    const char *ruta = (ruta_val.tipo == 2 && ruta_val.str) ? ruta_val.str : "cubo_pjscript.svg";
    int puerto = (puerto_val.tipo == 1) ? (int)puerto_val.num : 8765;
    if (puerto < 1024 || puerto > 65535) puerto = 8765;

    FILE *fp = fopen(ruta, "rb");
    long sz = 0;
    char *svg_buf = NULL;
    if (fp) {
        fseek(fp, 0, SEEK_END);
        sz = ftell(fp);
        fseek(fp, 0, SEEK_SET);
        if (sz > 0 && sz < 4 * 1024 * 1024) {
            svg_buf = (char*)malloc((size_t)sz + 1);
            if (svg_buf) {
                size_t rd = fread(svg_buf, 1, (size_t)sz, fp);
                svg_buf[rd] = 0;
            }
        }
        fclose(fp);
    }

    int srv = socket(AF_INET, SOCK_STREAM, 0);
    if (srv < 0) { free(svg_buf); return m_ret_num(0); }

    int opt = 1;
    setsockopt(srv, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons((uint16_t)puerto);

    if (bind(srv, (struct sockaddr*)&addr, sizeof(addr)) < 0 || listen(srv, 4) < 0) {
        close(srv);
        free(svg_buf);
        return m_ret_num(0);
    }

    const char *body_svg = svg_buf ? svg_buf : "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"400\" height=\"120\"><text x=\"20\" y=\"60\" fill=\"#58a6ff\">PJScript Graficos</text></svg>";
    const char *tpl_pre =
        "<!doctype html><html><head><meta charset=\"utf-8\"><title>PJScript Visor</title>"
        "<style>body{margin:0;background:#0b0f17;color:#e6edf3;font-family:monospace;display:flex;flex-direction:column;align-items:center;justify-content:center;min-height:100vh}svg{max-width:95vw;height:auto;border:1px solid #30363d;border-radius:8px}</style>"
        "</head><body><h3>PJScript — Salida Grafica</h3>";
    const char *tpl_post = "</body></html>";

    size_t html_len = strlen(tpl_pre) + strlen(body_svg) + strlen(tpl_post);
    char *html = (char*)malloc(html_len + 1);
    if (!html) { close(srv); free(svg_buf); return m_ret_num(0); }
    snprintf(html, html_len + 1, "%s%s%s", tpl_pre, body_svg, tpl_post);

    char header[512];
    int hlen = snprintf(header, sizeof(header),
        "HTTP/1.1 200 OK\r\nContent-Type: text/html; charset=utf-8\r\nContent-Length: %zu\r\nConnection: close\r\n\r\n",
        strlen(html));

    for (int i = 0; i < 3; i++) {
        int cli = accept(srv, NULL, NULL);
        if (cli < 0) break;
        char req[1024];
        ssize_t n = recv(cli, req, sizeof(req) - 1, 0);
        if (n > 0) {
            req[n] = 0;
            if (strstr(req, "GET /favicon.ico") != NULL) {
                const char *r404 = "HTTP/1.1 404 Not Found\r\nContent-Length: 0\r\nConnection: close\r\n\r\n";
                send(cli, r404, strlen(r404), 0);
            } else {
                send(cli, header, (size_t)hlen, 0);
                send(cli, html, strlen(html), 0);
            }
        }
        close(cli);
    }

    free(html);
    free(svg_buf);
    close(srv);
    return m_ret_num(1);
}

static Valor m_renderizar(int e);
static double ease_fn(const char* name, double t){
  if(t<0)t=0; if(t>1)t=1;
  if(!name||!strcmp(name,"linear")) return t;
  if(!strcmp(name,"in_quad")) return t*t;
  if(!strcmp(name,"out_quad")) return t*(2-t);
  if(!strcmp(name,"in_out_quad")) return t<0.5?2*t*t:-1+(4-2*t)*t;
  if(!strcmp(name,"in_cubic")) return t*t*t;
  if(!strcmp(name,"out_cubic")) return 1+(t-1)*(t-1)*(t-1);
  if(!strcmp(name,"in_out_cubic")) return t<0.5?4*t*t*t:(t-1)*(2*t-2)*(2*t-2)+1;
  if(!strcmp(name,"out_bounce")){
    double n1=7.5625,d1=2.75;
    if(t<1/d1) return n1*t*t;
    else if(t<2/d1){ t-=1.5/d1; return n1*t*t+0.75;}
    else if(t<2.5/d1){ t-=2.25/d1; return n1*t*t+0.9375;}
    else { t-=2.625/d1; return n1*t*t+0.984375;}
  }
  if(!strcmp(name,"in_bounce")){
    double b=1-t,n1=7.5625,d1=2.75,ob;
    if(b<1/d1) ob=n1*b*b; else if(b<2/d1){b-=1.5/d1; ob=n1*b*b+0.75;}
    else if(b<2.5/d1){b-=2.25/d1; ob=n1*b*b+0.9375;} else {b-=2.625/d1; ob=n1*b*b+0.984375;}
    return 1-ob;
  }
  return t;
}
static void animar_paso(int e,int n,int x1,int y1,int pasos,int ms,const char* easing){
  int x0=nodos_ui[n].x, y0=nodos_ui[n].y;
  for(int i=1;i<=pasos;i++){
    double t=(double)i/(double)pasos;
    double et=ease_fn(easing,t);
    nodos_ui[n].x = x0 + (int)((x1-x0)*et);
    nodos_ui[n].y = y0 + (int)((y1-y0)*et);
    m_renderizar(e); m_sleep(ms);
  }
}
static Valor m_animar_mover(int e,int n,int x1,int y1,int pasos,int ms){
  if(e<0||e>=MAX_ESCENAS||n<0||n>=MAX_NODOS||pasos<1) return m_ret_num(0);
  animar_paso(e,n,x1,y1,pasos,ms,"linear");
  return m_ret_num(1);
}
static Valor m_animar_suave(int e,int n,int x1,int y1,int pasos,int ms,const char* easing){
  if(e<0||e>=MAX_ESCENAS||n<0||n>=MAX_NODOS||pasos<1) return m_ret_num(0);
  animar_paso(e,n,x1,y1,pasos,ms,easing);
  return m_ret_num(1);
}
static Valor m_animar_secuencia(int e,int n,int nkf,Valor* kfs){
  if(e<0||e>=MAX_ESCENAS||n<0||n>=MAX_NODOS||nkf<1||!kfs) return m_ret_num(0);
  for(int k=0;k<nkf;k++){
    int b=k*5;
    int x1=(int)kfs[b].num; int y1=(int)kfs[b+1].num;
    int pasos=(int)kfs[b+2].num; int ms=(int)kfs[b+3].num;
    const char* easing=kfs[b+4].str;
    if(pasos<1) pasos=1; if(ms<0) ms=0;
    animar_paso(e,n,x1,y1,pasos,ms,easing);
  }
  return m_ret_num(1);
}
static Valor m_leer_tecla_especial(int ms){
  timeout(ms); int ch=getch();
  if(ch==-1) return m_ret_str("");
  if(ch==KEY_UP) return m_ret_str("arriba");
  if(ch==KEY_DOWN) return m_ret_str("abajo");
  if(ch==KEY_LEFT) return m_ret_str("izquierda");
  if(ch==KEY_RIGHT) return m_ret_str("derecha");
  if(ch==27) return m_ret_str("escape");
  if(ch==10||ch==13) return m_ret_str("enter");
  if(ch==' ') return m_ret_str("espacio");
  if(ch>0&&ch<256){ char s[2]={(char)ch,0}; return m_ret_str(s); }
  return m_ret_str("");
}
static Valor m_cambiar_texto(int n,const char*t){
  if(n>=0&&n<n_nodos_ui&&nodos_ui[n].tipo==NODO_TEXT){
    strncpy(nodos_ui[n].texto,t?t:"",255); nodos_ui[n].texto[255]=0;
  }
  return m_ret_num(1);
}
static Valor m_a_cadena(Valor v){
  char buf[64];
  if(v.tipo==T_NUM) snprintf(buf,sizeof(buf),"%.10g",v.num);
  else if(v.tipo==T_STR) strncpy(buf,v.str?v.str:"",63);
  else strcpy(buf,"?");
  return m_ret_str(buf);
}
static Valor m_renderizar(int e){
  if(e<0||e>=MAX_ESCENAS) return m_ret_num(0);
  clear();
  for(int i=0;i<escenas[e].n_nodos;i++){ int ni=escenas[e].nodos[i]; if(ni<0||ni>=n_nodos_ui) continue;
    NodoUI*nd=&nodos_ui[ni]; if(nd->tipo!=NODO_RECT) continue;
    int cp=color_pair(nd->color); if(cp>0) attron(COLOR_PAIR(cp));
    for(int r=0;r<nd->h;r++) for(int c=0;c<nd->w;c++) mvprintw(nd->y+r,nd->x+c,(r==0||r==nd->h-1||c==0||c==nd->w-1)?"#":" ");
    if(cp>0) attroff(COLOR_PAIR(cp));
  }
  for(int i=0;i<escenas[e].n_nodos;i++){ int ni=escenas[e].nodos[i]; if(ni<0||ni>=n_nodos_ui) continue;
    NodoUI*nd=&nodos_ui[ni]; if(nd->tipo!=NODO_TEXT) continue;
    int cp=color_pair(nd->color); if(cp>0) attron(COLOR_PAIR(cp));
    mvprintw(nd->y,nd->x,"%s",nd->texto);
    if(cp>0) attroff(COLOR_PAIR(cp));
  }
  refresh(); return m_ret_num(1);
}
static Valor m_esperar_tecla(void){ int ch=getch(); char s[2]={0,0}; if(ch>0&&ch<256)s[0]=(char)ch; return m_ret_str(s); }
static Valor m_tecla(int ms){ timeout(ms); int ch=getch(); return m_ret_num((double)ch); }
#endif
