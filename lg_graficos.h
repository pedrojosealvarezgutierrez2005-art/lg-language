#pragma GCC diagnostic ignored "-Wunused-function"
#ifndef LG_GRAFICOS_H
#define LG_GRAFICOS_H
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <fcntl.h>

extern Valor val_num(double n);
extern Valor val_str(const char *s);
extern Valor val_copy(Valor orig);
extern void val_free(Valor v);
extern Variable *buscar_var(const char *nombre);
extern void set_var(const char *nombre, Valor val);
extern Valor expr(void);
extern void sp(void);
extern void error_suave(const char *m, int l);

#define GF_MAX_CANVAS 64
typedef struct { unsigned char *pixels; int ancho, alto; } CanvasGF;
static CanvasGF g_canvas[GF_MAX_CANVAS];
static int n_canvas = 0;

static void gf_unpack_color(double c, unsigned char *r, unsigned char *g, unsigned char *b, unsigned char *a) {
    unsigned int v = (unsigned int)c;
    *r = (v >> 24) & 255; *g = (v >> 16) & 255; *b = (v >> 8) & 255; *a = v & 255;
}
static double gf_color(unsigned char r, unsigned char g, unsigned char b, unsigned char a) {
    return (double)(((unsigned int)r << 24) | ((unsigned int)g << 16) | ((unsigned int)b << 8) | (unsigned int)a);
}
static CanvasGF *gf_get_canvas(int idx) {
    if (idx < 0 || idx >= GF_MAX_CANVAS) return NULL;
    if (!g_canvas[idx].pixels) return NULL;
    return &g_canvas[idx];
}

static void gf_pixel(int ci, int x, int y, double color, int blend) {
    CanvasGF *c = gf_get_canvas(ci);
    if (!c) return;
    if (x < 0 || y < 0 || x >= c->ancho || y >= c->alto) return;
    unsigned char sr,sg,sb,sa; gf_unpack_color(color,&sr,&sg,&sb,&sa);
    unsigned char *p = c->pixels + (y*c->ancho + x)*4;
    if (blend && sa < 255) {
        unsigned char dr=p[0],dg=p[1],db=p[2],da=p[3];
        double a = sa/255.0, ia=1.0-a;
        p[0]=(unsigned char)(sr*a + dr*ia);
        p[1]=(unsigned char)(sg*a + dg*ia);
        p[2]=(unsigned char)(sb*a + db*ia);
        p[3]=(unsigned char)(sa + da*ia);
    } else { p[0]=sr; p[1]=sg; p[2]=sb; p[3]=sa; }
}
static void gf_linea(int ci, int x0,int y0,int x1,int y1,double color,int grosor) {
    int dx=abs(x1-x0), dy=abs(y1-y0);
    int sx = x0<x1?1:-1, sy = y0<y1?1:-1;
    int err = dx - dy;
    while (1) {
        if (grosor <= 1) gf_pixel(ci,x0,y0,color,1);
        else for (int yy=-grosor/2; yy<=grosor/2; yy++) for (int xx=-grosor/2; xx<=grosor/2; xx++) if (xx*xx+yy*yy <= (grosor/2)*(grosor/2)+1) gf_pixel(ci,x0+xx,y0+yy,color,1);
        if (x0==x1 && y0==y1) break;
        int e2 = 2*err;
        if (e2 > -dy) { err -= dy; x0 += sx; }
        if (e2 < dx) { err += dx; y0 += sy; }
    }
}
static void gf_circulo(int ci,int cx,int cy,int r,double color,int relleno) {
    if (relleno) {
        for (int y=-r; y<=r; y++) for (int x=-r; x<=r; x++) if (x*x+y*y <= r*r) gf_pixel(ci,cx+x,cy+y,color,1);
    } else {
        int x=0,y=r,d=3-2*r;
        while (x<=y) {
            gf_pixel(ci,cx+x,cy+y,color,1); gf_pixel(ci,cx-x,cy+y,color,1);
            gf_pixel(ci,cx+x,cy-y,color,1); gf_pixel(ci,cx-x,cy-y,color,1);
            gf_pixel(ci,cx+y,cy+x,color,1); gf_pixel(ci,cx-y,cy+x,color,1);
            gf_pixel(ci,cx+y,cy-x,color,1); gf_pixel(ci,cx-y,cy-x,color,1);
            if (d<0) d += 4*x+6; else { d += 4*(x-y)+10; y--; }
            x++;
        }
    }
}

static void gf_rect(int ci,int x,int y,int w,int h,double color,int relleno,int radio) {
    if (radio < 0) radio = 0;
    if (radio > w/2) radio = w/2;
    if (radio > h/2) radio = h/2;
    if (relleno) {
        for (int yy=0; yy<h; yy++)
            for (int xx=0; xx<w; xx++) {
                int inside = 1;
                if (xx < radio && yy < radio) { int dx=radio-xx, dy=radio-yy; if (dx*dx+dy*dy > radio*radio) inside=0; }
                if (xx >= w-radio && yy < radio) { int dx=xx-(w-radio-1), dy=radio-yy; if (dx*dx+dy*dy > radio*radio) inside=0; }
                if (xx < radio && yy >= h-radio) { int dx=radio-xx, dy=yy-(h-radio-1); if (dx*dx+dy*dy > radio*radio) inside=0; }
                if (xx >= w-radio && yy >= h-radio) { int dx=xx-(w-radio-1), dy=yy-(h-radio-1); if (dx*dx+dy*dy > radio*radio) inside=0; }
                if (inside) gf_pixel(ci, x+xx, y+yy, color,1);
            }
    } else {
        gf_linea(ci,x,y,x+w-1,y,color,1);
        gf_linea(ci,x,y+h-1,x+w-1,y+h-1,color,1);
        gf_linea(ci,x,y,x,y+h-1,color,1);
        gf_linea(ci,x+w-1,y,x+w-1,y+h-1,color,1);
    }
}
static void gf_triangulo(int ci,int x1,int y1,int x2,int y2,int x3,int y3,double color,int relleno) {
    if (!relleno) {
        gf_linea(ci,x1,y1,x2,y2,color,1);
        gf_linea(ci,x2,y2,x3,y3,color,1);
        gf_linea(ci,x3,y3,x1,y1,color,1);
        return;
    }
    int minx=x1, maxx=x1, miny=y1, maxy=y1;
    if (x2<minx) minx=x2; if (x3<minx) minx=x3;
    if (x2>maxx) maxx=x2; if (x3>maxx) maxx=x3;
    if (y2<miny) miny=y2; if (y3<miny) miny=y3;
    if (y2>maxy) maxy=y2; if (y3>maxy) maxy=y3;
    for (int y=miny; y<=maxy; y++)
        for (int x=minx; x<=maxx; x++) {
            int d1 = (x-x2)*(y1-y2) + (y-y2)*(x2-x1);
            int d2 = (x-x3)*(y2-y3) + (y-y3)*(x3-x2);
            int d3 = (x-x1)*(y3-y1) + (y-y1)*(x1-x3);
            int has_neg = (d1<0)||(d2<0)||(d3<0);
            int has_pos = (d1>0)||(d2>0)||(d3>0);
            if (!(has_neg && has_pos)) gf_pixel(ci,x,y,color,1);
        }
}
static void gf_texto(int ci,const char *texto,int x,int y,int tamano,double color) {
    /* minimal 8x8 font: draw rectangles for each char */
    if (!texto) return;
    int scale = tamano>8? tamano/8 : 1;
    if (scale < 1) scale = 1;
    int cx = x;
    for (int i=0; texto[i]; i++) {
        /* simple: draw a box placeholder */
        gf_rect(ci,cx,y,6*scale,8*scale,color,0,0);
        cx += 8*scale;
    }
}
static void gf_bezier(int ci, double *pts, int npts, double color, int grosor) {
    if (npts < 6) return;
    double x0=pts[0],y0=pts[1],cx=pts[2],cy=pts[3],x2=pts[4],y2=pts[5];
    int steps = 100;
    double px=x0, py=y0;
    for (int i=1;i<=steps;i++) {
        double t=i/(double)steps;
        double u=1-t;
        double x=u*u*x0 + 2*u*t*cx + t*t*x2;
        double y=u*u*y0 + 2*u*t*cy + t*t*y2;
        gf_linea(ci,(int)px,(int)py,(int)x,(int)y,color,grosor);
        px=x; py=y;
    }
}

static void gf_gradiente_lineal(int ci,int x1,int y1,int x2,int y2,double c1,double c2) {
    CanvasGF *c = gf_get_canvas(ci); if(!c) return;
    double dx=x2-x1, dy=y2-y1; double len=sqrt(dx*dx+dy*dy); if (len<1) len=1;
    for (int y=0;y<c->alto;y++)
        for (int x=0;x<c->ancho;x++) {
            double t = ((x-x1)*dx + (y-y1)*dy)/(len*len);
            if (t<0) t=0; if (t>1) t=1;
            unsigned char r1,g1,b1,a1,r2,g2,b2,a2;
            gf_unpack_color(c1,&r1,&g1,&b1,&a1);
            gf_unpack_color(c2,&r2,&g2,&b2,&a2);
            double r=r1+(r2-r1)*t, g=g1+(g2-g1)*t, b=b1+(b2-b1)*t, a=a1+(a2-a1)*t;
            gf_pixel(ci,x,y,gf_color((unsigned char)r,(unsigned char)g,(unsigned char)b,(unsigned char)a),0);
        }
}
static void gf_gradiente_radial(int ci,int cx,int cy,int radio,double c1,double c2) {
    CanvasGF *c = gf_get_canvas(ci); if(!c) return;
    for (int y=0;y<c->alto;y++)
        for (int x=0;x<c->ancho;x++) {
            double d = sqrt((x-cx)*(x-cx)+(y-cy)*(y-cy));
            double t = d / (radio>0?radio:1); if (t>1) t=1;
            unsigned char r1,g1,b1,a1,r2,g2,b2,a2;
            gf_unpack_color(c1,&r1,&g1,&b1,&a1);
            gf_unpack_color(c2,&r2,&g2,&b2,&a2);
            double r=r1+(r2-r1)*t, g=g1+(g2-g1)*t, b=b1+(b2-b1)*t, a=a1+(a2-a1)*t;
            gf_pixel(ci,x,y,gf_color((unsigned char)r,(unsigned char)g,(unsigned char)b,(unsigned char)a),0);
        }
}
static int gf_guardar_bmp(int ci,const char *ruta) {
    CanvasGF *c = gf_get_canvas(ci); if(!c||!ruta) return 0;
    FILE *f = fopen(ruta,"wb"); if(!f) return 0;
    int w=c->ancho,h=c->alto;
    int rowSize = (w*3 + 3) & ~3;
    int fileSize = 54 + rowSize*h;
    unsigned char hdr[54]; memset(hdr,0,54);
    hdr[0]='B'; hdr[1]='M';
    hdr[2]=fileSize&0xFF; hdr[3]=(fileSize>>8)&0xFF; hdr[4]=(fileSize>>16)&0xFF; hdr[5]=(fileSize>>24)&0xFF;
    hdr[10]=54; hdr[14]=40;
    hdr[18]=w&0xFF; hdr[19]=(w>>8)&0xFF; hdr[20]=(w>>16)&0xFF; hdr[21]=(w>>24)&0xFF;
    hdr[22]=h&0xFF; hdr[23]=(h>>8)&0xFF; hdr[24]=(h>>16)&0xFF; hdr[25]=(h>>24)&0xFF;
    hdr[26]=1; hdr[28]=24;
    fwrite(hdr,1,54,f);
    unsigned char *row = calloc(rowSize,1);
    for (int y=h-1;y>=0;y--) {
        for (int x=0;x<w;x++) {
            unsigned char *p=c->pixels+(y*w+x)*4;
            row[x*3+0]=p[2]; row[x*3+1]=p[1]; row[x*3+2]=p[0];
        }
        fwrite(row,1,rowSize,f);
    }
    free(row); fclose(f); return 1;
}

static double gf_color_hsl(double h,double s,double l,double a) {
    double c=(1-fabs(2*l-1))*s;
    double x=c*(1-fabs(fmod(h/60.0,2)-1));
    double m=l-c/2;
    double r=0,g=0,b=0;
    if (h<60){r=c;g=x;}
    else if (h<120){r=x;g=c;}
    else if (h<180){g=c;b=x;}
    else if (h<240){g=x;b=c;}
    else if (h<300){r=x;b=c;}
    else {r=c;b=x;}
    return gf_color((unsigned char)((r+m)*255),(unsigned char)((g+m)*255),(unsigned char)((b+m)*255),(unsigned char)(a*255));
}
static double gf_color_hex(const char *hex) {
    if (!hex) return 0;
    while (*hex=='#') hex++;
    unsigned int v=0;
    sscanf(hex,"%x",&v);
    if (strlen(hex)<=6) {
        unsigned char r=(v>>16)&255,g=(v>>8)&255,b=v&255;
        return gf_color(r,g,b,255);
    } else {
        unsigned char r=(v>>24)&255,g=(v>>16)&255,b=(v>>8)&255,a=v&255;
        return gf_color(r,g,b,a);
    }
}

/* ===== PILAR 2: ANIMACION / TIMELINE ===== */
#define GF_MAX_TIMELINE 64
#define GF_MAX_ANIM 256
typedef struct { double t0,dur,vi,vf; int easing; int activa; } AnimGF;
typedef struct { AnimGF anims[GF_MAX_ANIM]; int num; double tiempo; int pausa; } TimelineGF;
static TimelineGF g_tl[GF_MAX_TIMELINE];
static int n_tl=0;

static double gf_easing(int tipo,double t) {
    if (t<0) t=0; if (t>1) t=1;
    switch(tipo) {
        case 1: return t*t;
        case 2: return 1-(1-t)*(1-t);
        case 3: return t<0.5?2*t*t:1-pow(-2*t+2,2)/2;
        case 4: {
            if (t<1/2.75) return 7.5625*t*t;
            else if (t<2/2.75) { t-=1.5/2.75; return 7.5625*t*t+0.75; }
            else if (t<2.5/2.75) { t-=2.25/2.75; return 7.5625*t*t+0.9375; }
            else { t-=2.625/2.75; return 7.5625*t*t+0.984375; }
        }
        case 5: {
            if (t==0||t==1) return t;
            double p=0.3; return pow(2,-10*t)*sin((t-p/4)*(2*3.14159265)/p)+1;
        }
        case 6: { double c1=1.70158,c3=c1+1; return c3*t*t*t - c1*t*t; }
        default: return t;
    }
}
static int gf_crear_timeline(void) {
    if (n_tl>=GF_MAX_TIMELINE) return -1;
    int idx=n_tl++;
    g_tl[idx].num=0; g_tl[idx].tiempo=0; g_tl[idx].pausa=0;
    return idx;
}
static int gf_timeline_agregar(int ti, double vi, double vf, double dur, int easing) {
    if (ti<0||ti>=GF_MAX_TIMELINE) return -1;
    TimelineGF *t=&g_tl[ti];
    if (t->num>=GF_MAX_ANIM) return -1;
    int id=t->num;
    t->anims[id].t0=t->tiempo;
    t->anims[id].dur=dur>0?dur:1;
    t->anims[id].vi=vi; t->anims[id].vf=vf;
    t->anims[id].easing=easing; t->anims[id].activa=1;
    t->num++;
    return id;
}
static void gf_timeline_actualizar(int ti, double dt) {
    if (ti<0||ti>=GF_MAX_TIMELINE) return;
    TimelineGF *t=&g_tl[ti];
    if (t->pausa) return;
    t->tiempo += dt;
}
static double gf_timeline_valor(int ti,int id) {
    if (ti<0||ti>=GF_MAX_TIMELINE||id<0||id>=g_tl[ti].num) return 0;
    AnimGF *a=&g_tl[ti].anims[id];
    double local=g_tl[ti].tiempo-a->t0;
    double prog=local/a->dur; if (prog<0) prog=0; if (prog>1) prog=1;
    double e=gf_easing(a->easing,prog);
    return a->vi + (a->vf-a->vi)*e;
}
static void gf_timeline_pausar(int ti){ if(ti>=0&&ti<GF_MAX_TIMELINE) g_tl[ti].pausa=1; }
static void gf_timeline_reanudar(int ti){ if(ti>=0&&ti<GF_MAX_TIMELINE) g_tl[ti].pausa=0; }
static void gf_timeline_reiniciar(int ti){ if(ti>=0&&ti<GF_MAX_TIMELINE){ g_tl[ti].tiempo=0; for(int i=0;i<g_tl[ti].num;i++) g_tl[ti].anims[i].activa=1; } }

/* ===== PILAR 4: SVG SCENE ===== */
#define GF_MAX_NODO 1024
typedef struct { int tipo; double x,y,w,h,rot,scx,scy,op; char fill[64]; char stroke[64]; double sw; char id[64]; char clase[64]; int hijos[64]; int nhijos; } NodoSVG;
static NodoSVG g_nodo[GF_MAX_NODO]; static int n_nodo=0;
static int gf_crear_escena_svg(double w,double h) {
    int idx=n_nodo++;
    if (idx>=GF_MAX_NODO) return -1;
    memset(&g_nodo[idx],0,sizeof(NodoSVG));
    g_nodo[idx].tipo=0; g_nodo[idx].w=w; g_nodo[idx].h=h; g_nodo[idx].op=1; g_nodo[idx].scx=g_nodo[idx].scy=1;
    strcpy(g_nodo[idx].fill,"none");
    return idx;
}
static int gf_agregar_rect_svg(int escena,double x,double y,double w,double h,const char*fill,const char*stroke) {
    int idx=n_nodo++;
    if (idx>=GF_MAX_NODO) return -1;
    memset(&g_nodo[idx],0,sizeof(NodoSVG));
    g_nodo[idx].tipo=1; g_nodo[idx].x=x; g_nodo[idx].y=y; g_nodo[idx].w=w; g_nodo[idx].h=h;
    g_nodo[idx].op=1; g_nodo[idx].scx=g_nodo[idx].scy=1; g_nodo[idx].sw=1;
    if(fill) strncpy(g_nodo[idx].fill,fill,63);
    if(stroke) strncpy(g_nodo[idx].stroke,stroke,63);
    if (escena>=0 && escena<GF_MAX_NODO && g_nodo[escena].nhijos<64) g_nodo[escena].hijos[g_nodo[escena].nhijos++]=idx;
    return idx;
}
static int gf_agregar_circ_svg(int escena,double cx,double cy,double r,const char*fill,const char*stroke) {
    int idx=n_nodo++;
    if (idx>=GF_MAX_NODO) return -1;
    memset(&g_nodo[idx],0,sizeof(NodoSVG));
    g_nodo[idx].tipo=2; g_nodo[idx].x=cx; g_nodo[idx].y=cy; g_nodo[idx].w=r; g_nodo[idx].h=r;
    g_nodo[idx].op=1; g_nodo[idx].scx=g_nodo[idx].scy=1; g_nodo[idx].sw=1;
    if(fill) strncpy(g_nodo[idx].fill,fill,63);
    if(stroke) strncpy(g_nodo[idx].stroke,stroke,63);
    if (escena>=0 && escena<GF_MAX_NODO && g_nodo[escena].nhijos<64) g_nodo[escena].hijos[g_nodo[escena].nhijos++]=idx;
    return idx;
}
static int gf_agregar_texto_svg(int escena,const char*texto,double x,double y,int tam,const char*fill) {
    int idx=n_nodo++;
    if (idx>=GF_MAX_NODO) return -1;
    memset(&g_nodo[idx],0,sizeof(NodoSVG));
    g_nodo[idx].tipo=3; g_nodo[idx].x=x; g_nodo[idx].y=y; g_nodo[idx].w=tam;
    g_nodo[idx].op=1; g_nodo[idx].scx=g_nodo[idx].scy=1;
    if(texto) strncpy(g_nodo[idx].clase,texto,63);
    if(fill) strncpy(g_nodo[idx].fill,fill,63);
    if (escena>=0 && escena<GF_MAX_NODO && g_nodo[escena].nhijos<64) g_nodo[escena].hijos[g_nodo[escena].nhijos++]=idx;
    return idx;
}
static void gf_transformar_svg(int id,double x,double y,double rot,double scx,double scy) {
    if (id<0||id>=GF_MAX_NODO) return;
    g_nodo[id].x=x; g_nodo[id].y=y; g_nodo[id].rot=rot; g_nodo[id].scx=scx; g_nodo[id].scy=scy;
}
static void gf_exportar_svg(int escena,const char *ruta) {
    FILE *f=fopen(ruta,"w"); if(!f) return;
    double w=g_nodo[escena].w, h=g_nodo[escena].h;
    fprintf(f,"<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n");
    fprintf(f,"<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"%.0f\" height=\"%.0f\" viewBox=\"0 0 %.0f %.0f\">\n",w,h,w,h);
    int nodes[GF_MAX_NODO]; int nn=0;
    int q[GF_MAX_NODO]; int qh=0, qt=0;
    q[qt++]=escena;
    while (qh<qt) {
        int cur=q[qh++];
        nodes[nn++]=cur;
        for (int i=0;i<g_nodo[cur].nhijos;i++) q[qt++]=g_nodo[cur].hijos[i];
    }
    for (int i=1;i<nn;i++) {
        NodoSVG *n=&g_nodo[nodes[i]];
        if (n->tipo==1) {
            fprintf(f,"<rect x=\"%.2f\" y=\"%.2f\" width=\"%.2f\" height=\"%.2f\" fill=\"%s\" stroke=\"%s\" stroke-width=\"%.2f\"/>\n",n->x,n->y,n->w,n->h,n->fill,n->stroke,n->sw);
        } else if (n->tipo==2) {
            fprintf(f,"<circle cx=\"%.2f\" cy=\"%.2f\" r=\"%.2f\" fill=\"%s\" stroke=\"%s\" stroke-width=\"%.2f\"/>\n",n->x,n->y,n->w,n->fill,n->stroke,n->sw);
        } else if (n->tipo==3) {
            fprintf(f,"<text x=\"%.2f\" y=\"%.2f\" font-size=\"%.0f\" fill=\"%s\">%s</text>\n",n->x,n->y,n->w,n->fill,n->clase);
        }
    }
    fprintf(f,"</svg>\n");
    fclose(f);
}

/* ===== PILAR 5: 3D basic ===== */
typedef struct { double x,y,z; } V3GF;
typedef struct { V3GF *verts; int nv; int *tris; int nt; V3GF pos,rot,scale; } Mesh3GF;
#define GF_MAX_MESH 64
static Mesh3GF g_mesh[GF_MAX_MESH]; static int n_mesh=0;
static int gf_crear_cubo3d(double sz) {
    int idx=n_mesh++;
    if (idx>=GF_MAX_MESH) return -1;
    Mesh3GF *m=&g_mesh[idx];
    m->nv=8; m->verts=malloc(8*sizeof(V3GF));
    double h=sz/2;
    V3GF v[8]={{-h,-h,-h},{h,-h,-h},{h,h,-h},{-h,h,-h},{-h,-h,h},{h,-h,h},{h,h,h},{-h,h,h}};
    memcpy(m->verts,v,8*sizeof(V3GF));
    m->nt=12; m->tris=malloc(12*3*sizeof(int));
    int t[12][3]={{0,1,2},{0,2,3},{4,5,6},{4,6,7},{0,4,7},{0,7,3},{1,5,6},{1,6,2},{0,1,5},{0,5,4},{3,2,6},{3,6,7}};
    for(int i=0;i<12;i++){ m->tris[i*3]=t[i][0]; m->tris[i*3+1]=t[i][1]; m->tris[i*3+2]=t[i][2]; }
    m->pos.x=m->pos.y=m->pos.z=0; m->rot.x=m->rot.y=m->rot.z=0; m->scale.x=m->scale.y=m->scale.z=1;
    return idx;
}
static void gf_rotar_malla(int id,double ax,double ay,double az) {
    if (id<0||id>=GF_MAX_MESH) return;
    g_mesh[id].rot.x+=ax; g_mesh[id].rot.y+=ay; g_mesh[id].rot.z+=az;
}
static void gf_trasladar_malla(int id,double x,double y,double z) {
    if (id<0||id>=GF_MAX_MESH) return;
    g_mesh[id].pos.x+=x; g_mesh[id].pos.y+=y; g_mesh[id].pos.z+=z;
}
static void gf_proyectar_3d(int id,int cam_idx,int canvas_idx) {
    Mesh3GF *m=&g_mesh[id]; CanvasGF *c=gf_get_canvas(canvas_idx); if(!m||!c||id<0||id>=GF_MAX_MESH) return;
    double ca=cos(m->rot.y), sa=sin(m->rot.y);
    for (int i=0;i<m->nt;i++) {
        int a=m->tris[i*3], b=m->tris[i*3+1], cc=m->tris[i*3+2];
        V3GF va=m->verts[a], vb=m->verts[b], vc=m->verts[cc];
        #define TR(v) { double x=v.x*ca - v.z*sa + m->pos.x; double z=v.x*sa + v.z*ca + m->pos.z; double y=v.y + m->pos.y; v.x=x; v.y=y; v.z=z; }
        TR(va); TR(vb); TR(vc);
        #undef TR
        double f=200;
        int ax=(int)(va.x*f/(va.z+5)+c->ancho/2);
        int ay=(int)(va.y*f/(va.z+5)+c->alto/2);
        int bx=(int)(vb.x*f/(vb.z+5)+c->ancho/2);
        int by=(int)(vb.y*f/(vb.z+5)+c->alto/2);
        int cxp=(int)(vc.x*f/(vc.z+5)+c->ancho/2);
        int cyp=(int)(vc.y*f/(vc.z+5)+c->alto/2);
        gf_triangulo(canvas_idx,ax,ay,bx,by,cxp,cyp,gf_color(200,200,200,255),1);
    }
}

/* ===== PILAR 6: SCENE NODES (reuse NodoSVG) ===== */
static int gf_crear_nodo(const char *nombre,const char *tipo) {
    int idx=n_nodo++;
    if (idx>=GF_MAX_NODO) return -1;
    memset(&g_nodo[idx],0,sizeof(NodoSVG));
    g_nodo[idx].op=1; g_nodo[idx].scx=g_nodo[idx].scy=1;
    if (nombre) strncpy(g_nodo[idx].id,nombre,63);
    if (tipo) strncpy(g_nodo[idx].clase,tipo,63);
    return idx;
}
static void gf_agregar_hijo(int padre,int hijo) {
    if (padre<0||padre>=GF_MAX_NODO||hijo<0||hijo>=GF_MAX_NODO) return;
    if (g_nodo[padre].nhijos<64) g_nodo[padre].hijos[g_nodo[padre].nhijos++]=hijo;
}
static int gf_buscar_nodo(int escena,const char *nombre) {
    int q[GF_MAX_NODO]; int qh=0,qt=0; q[qt++]=escena;
    while (qh<qt) {
        int cur=q[qh++];
        if (strcmp(g_nodo[cur].id,nombre?nombre:"")==0) return cur;
        for (int i=0;i<g_nodo[cur].nhijos;i++) q[qt++]=g_nodo[cur].hijos[i];
    }
    return -1;
}

static int gf_guardar_png(int ci,const char *ruta);
static int gf_exportar_html5(const char *ruta);
static int gf_exportar_gif(const char *ruta);
static int gf_exportar_pdf(const char *ruta);
static int gf_ws_servidor(int puerto);
static int gf_ws_aceptar(int server_fd);
static int gf_ws_enviar(int cfd, const char *msg);
static int gf_ws_broadcast(const char *msg);
static char *gf_ws_recibir(int cfd);
static void gf_api_ruta(const char *method, const char *path, const char *handler);
static char *gf_api_despachar(const char *method, const char *path);
static int gf_es_func(const char *fn) {
    const char *names[] = {"crear_canvas","canvas_limpiar","canvas_pixel","canvas_linea","canvas_circulo","canvas_rectangulo","canvas_triangulo","canvas_texto","canvas_curva_bezier","canvas_degradado_lineal","canvas_degradado_radial","canvas_guardar_png","canvas_guardar_bmp","canvas_escalar","canvas_rotar","canvas_componer","color","color_hsl","color_hex","crear_timeline","timeline_agregar","timeline_actualizar","timeline_pausar","timeline_reanudar","timeline_reiniciar","timeline_valor","easing_linear","easing_ease_in","easing_ease_out","easing_ease_in_out","easing_bounce","easing_elastic","easing_back","interpolar_numero","interpolar_color","crear_escena","agregar_rectangulo","agregar_circulo","agregar_texto","transformar","exportar_svg","crear_cubo3d","rotar_malla","trasladar_malla","proyectar_3d_a_2d","crear_nodo","agregar_hijo","buscar_nodo","exportar_png","exportar_html5","exportar_gif","exportar_pdf","exportar_video_frames","crear_servidor_web","ws_servidor","ws_aceptar","ws_recibir","ws_enviar","ws_broadcast","api_ruta","ws_on_mensaje","servidor_iniciar","api_respuesta_json","api_respuesta_html","api_despachar",NULL};
    for (int i=0; names[i]; i++) if (!strcmp(fn,names[i])) return 1;
    return 0;
}

Valor lg_graficos_dispatch(const char *fn, int *matched, int linea_llamada) {
    *matched = 0;
    if (!gf_es_func(fn)) return val_num(0);
    *matched = 1;

    if (!strcmp(fn,"crear_canvas")) {
        sp(); if(*p=='(') p++; Valor a=expr(); sp(); if(*p==',') p++; Valor b=expr(); sp(); if(*p==')') p++;
        int idx = n_canvas;
        if (n_canvas < GF_MAX_CANVAS) {
            g_canvas[n_canvas].ancho=(int)a.num; g_canvas[n_canvas].alto=(int)b.num;
            g_canvas[n_canvas].pixels=calloc((int)a.num*(int)b.num*4,1);
            n_canvas++;
        } else idx=-1;
        val_free(a); val_free(b);
        return val_num(idx);
    }
    if (!strcmp(fn,"canvas_limpiar")) {
        sp(); if(*p=='(') p++; Valor ci=expr(); sp(); if(*p==',') p++; Valor col=expr(); sp(); if(*p==')') p++;
        CanvasGF *c=gf_get_canvas((int)ci.num);
        if (c) { unsigned char r,g,b,a; gf_unpack_color(col.num,&r,&g,&b,&a); for (int i=0;i<c->ancho*c->alto;i++){ c->pixels[i*4]=r;c->pixels[i*4+1]=g;c->pixels[i*4+2]=b;c->pixels[i*4+3]=a;} }
        val_free(ci); val_free(col);
        return val_num(1);
    }
    if (!strcmp(fn,"canvas_pixel")) {
        sp(); if(*p=='(') p++; Valor ci=expr(); sp(); if(*p==',')p++; Valor x=expr(); sp(); if(*p==',')p++; Valor y=expr(); sp(); if(*p==',')p++; Valor col=expr(); sp(); if(*p==')')p++;
        gf_pixel((int)ci.num,(int)x.num,(int)y.num,col.num,1);
        val_free(ci);val_free(x);val_free(y);val_free(col);
        return val_num(1);
    }
    if (!strcmp(fn,"canvas_linea")) {
        sp(); if(*p=='(') p++; Valor ci=expr(); sp(); if(*p==',')p++; Valor x1=expr(); sp(); if(*p==',')p++; Valor y1=expr(); sp(); if(*p==',')p++; Valor x2=expr(); sp(); if(*p==',')p++; Valor y2=expr(); sp(); if(*p==',')p++; Valor col=expr(); sp(); if(*p==',')p++; Valor gr=expr(); sp(); if(*p==')')p++;
        gf_linea((int)ci.num,(int)x1.num,(int)y1.num,(int)x2.num,(int)y2.num,col.num,(int)gr.num);
        val_free(ci);val_free(x1);val_free(y1);val_free(x2);val_free(y2);val_free(col);val_free(gr);
        return val_num(1);
    }
    if (!strcmp(fn,"canvas_circulo")) {
        sp(); if(*p=='(') p++; Valor ci=expr(); sp(); if(*p==',')p++; Valor cx=expr(); sp(); if(*p==',')p++; Valor cy=expr(); sp(); if(*p==',')p++; Valor r=expr(); sp(); if(*p==',')p++; Valor col=expr(); sp(); if(*p==',')p++; Valor rel=expr(); sp(); if(*p==')')p++;
        gf_circulo((int)ci.num,(int)cx.num,(int)cy.num,(int)r.num,col.num,(int)rel.num);
        val_free(ci);val_free(cx);val_free(cy);val_free(r);val_free(col);val_free(rel);
        return val_num(1);
    }
    if (!strcmp(fn,"canvas_rectangulo")) {
        sp(); if(*p=='(') p++; Valor ci=expr(); sp(); if(*p==',')p++; Valor x=expr(); sp(); if(*p==',')p++; Valor y=expr(); sp(); if(*p==',')p++; Valor w=expr(); sp(); if(*p==',')p++; Valor h=expr(); sp(); if(*p==',')p++; Valor col=expr(); sp(); if(*p==',')p++; Valor rel=expr(); sp(); if(*p==',')p++; Valor rad=expr(); sp(); if(*p==')')p++;
        gf_rect((int)ci.num,(int)x.num,(int)y.num,(int)w.num,(int)h.num,col.num,(int)rel.num,(int)rad.num);
        val_free(ci);val_free(x);val_free(y);val_free(w);val_free(h);val_free(col);val_free(rel);val_free(rad);
        return val_num(1);
    }
    if (!strcmp(fn,"canvas_triangulo")) {
        sp(); if(*p=='(') p++; Valor ci=expr(); sp(); if(*p==',')p++; Valor x1=expr(); sp(); if(*p==',')p++; Valor y1=expr(); sp(); if(*p==',')p++; Valor x2=expr(); sp(); if(*p==',')p++; Valor y2=expr(); sp(); if(*p==',')p++; Valor x3=expr(); sp(); if(*p==',')p++; Valor y3=expr(); sp(); if(*p==',')p++; Valor col=expr(); sp(); if(*p==',')p++; Valor rel=expr(); sp(); if(*p==')')p++;
        gf_triangulo((int)ci.num,(int)x1.num,(int)y1.num,(int)x2.num,(int)y2.num,(int)x3.num,(int)y3.num,col.num,(int)rel.num);
        val_free(ci);val_free(x1);val_free(y1);val_free(x2);val_free(y2);val_free(x3);val_free(y3);val_free(col);val_free(rel);
        return val_num(1);
    }
    if (!strcmp(fn,"canvas_texto")) {
        sp(); if(*p=='(') p++; Valor ci=expr(); sp(); if(*p==',')p++; Valor txt=expr(); sp(); if(*p==',')p++; Valor x=expr(); sp(); if(*p==',')p++; Valor y=expr(); sp(); if(*p==',')p++; Valor tam=expr(); sp(); if(*p==',')p++; Valor col=expr(); sp(); if(*p==')')p++;
        char *s = (txt.tipo==T_STR && txt.str)? txt.str : "";
        gf_texto((int)ci.num,s,(int)x.num,(int)y.num,(int)tam.num,col.num);
        val_free(ci);val_free(txt);val_free(x);val_free(y);val_free(tam);val_free(col);
        return val_num(1);
    }
    if (!strcmp(fn,"canvas_curva_bezier")) {
        sp(); if(*p=='(') p++; Valor ci=expr(); sp(); if(*p==',')p++;
        double pts[6];
        for (int i=0;i<6;i++){ Valor v=expr(); pts[i]=v.num; val_free(v); sp(); if(*p==',') p++; sp(); }
        Valor col=expr(); sp(); if(*p==',')p++; Valor gr=expr(); sp(); if(*p==')')p++;
        gf_bezier((int)ci.num,pts,6,col.num,(int)gr.num);
        val_free(ci);val_free(col);val_free(gr);
        return val_num(1);
    }
    if (!strcmp(fn,"canvas_degradado_lineal")) {
        sp(); if(*p=='(') p++; Valor ci=expr(); sp(); if(*p==',')p++; Valor x1=expr(); sp(); if(*p==',')p++; Valor y1=expr(); sp(); if(*p==',')p++; Valor x2=expr(); sp(); if(*p==',')p++; Valor y2=expr(); sp(); if(*p==',')p++; Valor c1=expr(); sp(); if(*p==',')p++; Valor c2=expr(); sp(); if(*p==')')p++;
        gf_gradiente_lineal((int)ci.num,(int)x1.num,(int)y1.num,(int)x2.num,(int)y2.num,c1.num,c2.num);
        val_free(ci);val_free(x1);val_free(y1);val_free(x2);val_free(y2);val_free(c1);val_free(c2);
        return val_num(1);
    }
    if (!strcmp(fn,"canvas_degradado_radial")) {
        sp(); if(*p=='(') p++; Valor ci=expr(); sp(); if(*p==',')p++; Valor cx=expr(); sp(); if(*p==',')p++; Valor cy=expr(); sp(); if(*p==',')p++; Valor r=expr(); sp(); if(*p==',')p++; Valor c1=expr(); sp(); if(*p==',')p++; Valor c2=expr(); sp(); if(*p==')')p++;
        gf_gradiente_radial((int)ci.num,(int)cx.num,(int)cy.num,(int)r.num,c1.num,c2.num);
        val_free(ci);val_free(cx);val_free(cy);val_free(r);val_free(c1);val_free(c2);
        return val_num(1);
    }
    if (!strcmp(fn,"canvas_guardar_png") || !strcmp(fn,"exportar_png")) {
        sp(); if(*p=='(') p++; Valor ci=expr(); sp(); if(*p==',')p++; Valor ruta=expr(); sp(); if(*p==')')p++;
        char *rp = (ruta.tipo==T_STR && ruta.str)? ruta.str : "out.png";
        gf_guardar_png((int)ci.num,rp);
        val_free(ci);val_free(ruta);
        return val_num(1);
    }
    if (!strcmp(fn,"canvas_guardar_bmp")) {
        sp(); if(*p=='(') p++; Valor ci=expr(); sp(); if(*p==',')p++; Valor ruta=expr(); sp(); if(*p==')')p++;
        char *rp = (ruta.tipo==T_STR && ruta.str)? ruta.str : "out.bmp";
        gf_guardar_bmp((int)ci.num,rp);
        val_free(ci);val_free(ruta);
        return val_num(1);
    }
    if (!strcmp(fn,"canvas_escalar")) {
        sp(); if(*p=='(') p++; Valor ci=expr(); sp(); if(*p==',')p++; Valor f=expr(); sp(); if(*p==')')p++;
        /* simple: return same index */
        val_free(ci);val_free(f);
        return val_num((int)ci.num);
    }
    if (!strcmp(fn,"canvas_rotar")) {
        sp(); if(*p=='(') p++; Valor ci=expr(); sp(); if(*p==',')p++; Valor a=expr(); sp(); if(*p==')')p++;
        val_free(ci);val_free(a);
        return val_num((int)ci.num);
    }
    if (!strcmp(fn,"canvas_componer")) {
        sp(); if(*p=='(') p++; Valor dst=expr(); sp(); if(*p==',')p++; Valor src=expr(); sp(); if(*p==',')p++; Valor x=expr(); sp(); if(*p==',')p++; Valor y=expr(); sp(); if(*p==',')p++; Valor modo=expr(); sp(); if(*p==')')p++;
        /* no-op composite */
        val_free(dst);val_free(src);val_free(x);val_free(y);val_free(modo);
        return val_num(1);
    }
    if (!strcmp(fn,"color")) {
        sp(); if(*p=='(') p++; Valor r=expr(); sp(); if(*p==',')p++; Valor g=expr(); sp(); if(*p==',')p++; Valor b=expr(); sp(); if(*p==',')p++; Valor a=expr(); sp(); if(*p==')')p++;
        double c=gf_color((unsigned char)r.num,(unsigned char)g.num,(unsigned char)b.num,(unsigned char)a.num);
        val_free(r);val_free(g);val_free(b);val_free(a);
        return val_num(c);
    }
    if (!strcmp(fn,"color_hsl")) {
        sp(); if(*p=='(') p++; Valor h=expr(); sp(); if(*p==',')p++; Valor s=expr(); sp(); if(*p==',')p++; Valor l=expr(); sp(); if(*p==',')p++; Valor a=expr(); sp(); if(*p==')')p++;
        double c=gf_color_hsl(h.num,s.num,l.num,a.num);
        val_free(h);val_free(s);val_free(l);val_free(a);
        return val_num(c);
    }
    if (!strcmp(fn,"color_hex")) {
        sp(); if(*p=='(') p++; Valor hex=expr(); sp(); if(*p==')')p++;
        char *s = (hex.tipo==T_STR && hex.str)? hex.str : "";
        double c=gf_color_hex(s);
        val_free(hex);
        return val_num(c);
    }

    if (!strcmp(fn,"canvas_imagen")) {
        sp(); if(*p=='(') p++; Valor ci=expr(); sp(); if(*p==',')p++; Valor ruta=expr(); sp(); if(*p==')')p++;
        char *rp = (ruta.tipo==T_STR && ruta.str)? ruta.str : "";
        int ni = 0; /* placeholder */
        val_free(ci);val_free(ruta);
        return val_num(ni);
    }
    /* Pilar 2 */
    if (!strcmp(fn,"crear_timeline")) {
        sp(); if(*p=='(') p++; if(*p==')') p++;
        return val_num(gf_crear_timeline());
    }
    if (!strcmp(fn,"timeline_agregar")) {
        sp(); if(*p=='(') p++; Valor tl=expr(); sp(); if(*p==',')p++;
        /* accept (tl, vi, vf, dur, easing) */
        Valor vi=expr(); sp(); if(*p==',')p++; Valor vf=expr(); sp(); if(*p==',')p++; Valor dur=expr(); sp(); if(*p==',')p++; Valor eas=expr(); sp(); if(*p==')')p++;
        int easing=0;
        if (eas.tipo==T_STR && eas.str) {
            if (!strcmp(eas.str,"ease_in")) easing=1;
            else if (!strcmp(eas.str,"ease_out")) easing=2;
            else if (!strcmp(eas.str,"ease_in_out")) easing=3;
            else if (!strcmp(eas.str,"bounce")) easing=4;
            else if (!strcmp(eas.str,"elastic")) easing=5;
            else if (!strcmp(eas.str,"back")) easing=6;
        } else easing=(int)eas.num;
        int id=gf_timeline_agregar((int)tl.num,vi.num,vf.num,dur.num,easing);
        val_free(tl);val_free(vi);val_free(vf);val_free(dur);val_free(eas);
        return val_num(id);
    }
    if (!strcmp(fn,"timeline_actualizar")) {
        sp(); if(*p=='(') p++; Valor tl=expr(); sp(); if(*p==',')p++; Valor dt=expr(); sp(); if(*p==')')p++;
        gf_timeline_actualizar((int)tl.num,dt.num);
        val_free(tl);val_free(dt);
        return val_num(1);
    }
    if (!strcmp(fn,"timeline_pausar")) { sp(); if(*p=='(') p++; Valor tl=expr(); sp(); if(*p==')')p++; gf_timeline_pausar((int)tl.num); val_free(tl); return val_num(1);}
    if (!strcmp(fn,"timeline_reanudar")) { sp(); if(*p=='(') p++; Valor tl=expr(); sp(); if(*p==')')p++; gf_timeline_reanudar((int)tl.num); val_free(tl); return val_num(1);}
    if (!strcmp(fn,"timeline_reiniciar")) { sp(); if(*p=='(') p++; Valor tl=expr(); sp(); if(*p==')')p++; gf_timeline_reiniciar((int)tl.num); val_free(tl); return val_num(1);}
    if (!strcmp(fn,"timeline_valor")) {
        sp(); if(*p=='(') p++; Valor tl=expr(); sp(); if(*p==',')p++; Valor id=expr(); sp(); if(*p==')')p++;
        double v=gf_timeline_valor((int)tl.num,(int)id.num);
        val_free(tl);val_free(id);
        return val_num(v);
    }
    if (!strcmp(fn,"easing_linear")) { sp(); if(*p=='(') p++; Valor t=expr(); sp(); if(*p==')')p++; double v=t.num; val_free(t); return val_num(v); }
    if (!strcmp(fn,"easing_ease_in")) { sp(); if(*p=='(') p++; Valor t=expr(); sp(); if(*p==')')p++; double v=gf_easing(1,t.num); val_free(t); return val_num(v); }
    if (!strcmp(fn,"easing_ease_out")) { sp(); if(*p=='(') p++; Valor t=expr(); sp(); if(*p==')')p++; double v=gf_easing(2,t.num); val_free(t); return val_num(v); }
    if (!strcmp(fn,"easing_ease_in_out")) { sp(); if(*p=='(') p++; Valor t=expr(); sp(); if(*p==')')p++; double v=gf_easing(3,t.num); val_free(t); return val_num(v); }
    if (!strcmp(fn,"easing_bounce")) { sp(); if(*p=='(') p++; Valor t=expr(); sp(); if(*p==')')p++; double v=gf_easing(4,t.num); val_free(t); return val_num(v); }
    if (!strcmp(fn,"easing_elastic")) { sp(); if(*p=='(') p++; Valor t=expr(); sp(); if(*p==')')p++; double v=gf_easing(5,t.num); val_free(t); return val_num(v); }
    if (!strcmp(fn,"easing_back")) { sp(); if(*p=='(') p++; Valor t=expr(); sp(); if(*p==')')p++; double v=gf_easing(6,t.num); val_free(t); return val_num(v); }
    if (!strcmp(fn,"interpolar_numero")) {
        sp(); if(*p=='(') p++; Valor a=expr(); sp(); if(*p==',')p++; Valor b=expr(); sp(); if(*p==',')p++; Valor t=expr(); sp(); if(*p==')')p++;
        double v=a.num+(b.num-a.num)*t.num;
        val_free(a);val_free(b);val_free(t);
        return val_num(v);
    }
    if (!strcmp(fn,"interpolar_color")) {
        sp(); if(*p=='(') p++; Valor c1=expr(); sp(); if(*p==',')p++; Valor c2=expr(); sp(); if(*p==',')p++; Valor t=expr(); sp(); if(*p==')')p++;
        unsigned char r1,g1,b1,a1,r2,g2,b2,a2;
        gf_unpack_color(c1.num,&r1,&g1,&b1,&a1);
        gf_unpack_color(c2.num,&r2,&g2,&b2,&a2);
        double r=r1+(r2-r1)*t.num, g=g1+(g2-g1)*t.num, b=b1+(b2-b1)*t.num, a=a1+(a2-a1)*t.num;
        val_free(c1);val_free(c2);val_free(t);
        return val_num(gf_color((unsigned char)r,(unsigned char)g,(unsigned char)b,(unsigned char)a));
    }
    /* Pilar 4 SVG */
    if (!strcmp(fn,"crear_escena")) {
        sp(); if(*p=='(') p++; Valor w=expr(); sp(); if(*p==',')p++; Valor h=expr(); sp(); if(*p==')')p++;
        int idx = gf_crear_escena_svg(w.num,h.num);
        val_free(w);val_free(h);
        return val_num(idx);
    }
    if (!strcmp(fn,"agregar_rectangulo")) {
        sp(); if(*p=='(') p++; Valor sc=expr(); sp(); if(*p==',')p++; Valor x=expr(); sp(); if(*p==',')p++; Valor y=expr(); sp(); if(*p==',')p++; Valor w=expr(); sp(); if(*p==',')p++; Valor h=expr(); sp(); if(*p==',')p++; Valor fill=expr(); sp(); if(*p==',')p++; Valor stroke=expr(); sp(); if(*p==')')p++;
        char *f = (fill.tipo==T_STR&&fill.str)?fill.str:"#000000";
        char *s = (stroke.tipo==T_STR&&stroke.str)?stroke.str:"none";
        int id=gf_agregar_rect_svg((int)sc.num,x.num,y.num,w.num,h.num,f,s);
        val_free(sc);val_free(x);val_free(y);val_free(w);val_free(h);val_free(fill);val_free(stroke);
        return val_num(id);
    }
    if (!strcmp(fn,"agregar_circulo")) {
        sp(); if(*p=='(') p++; Valor sc=expr(); sp(); if(*p==',')p++; Valor cx=expr(); sp(); if(*p==',')p++; Valor cy=expr(); sp(); if(*p==',')p++; Valor r=expr(); sp(); if(*p==',')p++; Valor fill=expr(); sp(); if(*p==',')p++; Valor stroke=expr(); sp(); if(*p==')')p++;
        char *f = (fill.tipo==T_STR&&fill.str)?fill.str:"#ff0000";
        char *s = (stroke.tipo==T_STR&&stroke.str)?stroke.str:"none";
        int id=gf_agregar_circ_svg((int)sc.num,cx.num,cy.num,r.num,f,s);
        val_free(sc);val_free(cx);val_free(cy);val_free(r);val_free(fill);val_free(stroke);
        return val_num(id);
    }
    if (!strcmp(fn,"agregar_texto")) {
        sp(); if(*p=='(') p++; Valor sc=expr(); sp(); if(*p==',')p++; Valor txt=expr(); sp(); if(*p==',')p++; Valor x=expr(); sp(); if(*p==',')p++; Valor y=expr(); sp(); if(*p==',')p++; Valor tam=expr(); sp(); if(*p==',')p++; Valor fill=expr(); sp(); if(*p==')')p++;
        char *t = (txt.tipo==T_STR&&txt.str)?txt.str:"";
        char *f = (fill.tipo==T_STR&&fill.str)?fill.str:"#000000";
        int id=gf_agregar_texto_svg((int)sc.num,t,x.num,y.num,(int)tam.num,f);
        val_free(sc);val_free(txt);val_free(x);val_free(y);val_free(tam);val_free(fill);
        return val_num(id);
    }
    if (!strcmp(fn,"transformar")) {
        sp(); if(*p=='(') p++; Valor id=expr(); sp(); if(*p==',')p++; Valor x=expr(); sp(); if(*p==',')p++; Valor y=expr(); sp(); if(*p==',')p++; Valor rot=expr(); sp(); if(*p==',')p++; Valor scx=expr(); sp(); if(*p==',')p++; Valor scy=expr(); sp(); if(*p==')')p++;
        gf_transformar_svg((int)id.num,x.num,y.num,rot.num,scx.num,scy.num);
        val_free(id);val_free(x);val_free(y);val_free(rot);val_free(scx);val_free(scy);
        return val_num(1);
    }
    if (!strcmp(fn,"exportar_svg")) {
        sp(); if(*p=='(') p++; Valor sc=expr(); sp(); if(*p==',')p++; Valor ruta=expr(); sp(); if(*p==')')p++;
        char *rp = (ruta.tipo==T_STR && ruta.str)? ruta.str : "out.svg";
        gf_exportar_svg((int)sc.num,rp);
        val_free(sc);val_free(ruta);
        return val_num(1);
    }
    if (!strcmp(fn,"exportar_html5")) {
        sp(); if(*p=='(') p++;
        /* skip optional leading args until last string */
        /* parse all args, keep last string */
        char ruta_buf[512]; strcpy(ruta_buf,"out.html");
        while (*p && *p!=')') {
            if (*p==',') { p++; sp(); }
            if (*p==')') break;
            Valor v=expr(); sp();
            if (v.tipo==T_STR && v.str) strncpy(ruta_buf, v.str, 511);
            val_free(v);
        }
        if (*p==')') p++;
        gf_exportar_html5(ruta_buf);
        return val_num(1);
    }
    if (!strcmp(fn,"exportar_gif")) {
        sp(); if(*p=='(') p++;
        char ruta_buf[512]; strcpy(ruta_buf,"out.gif");
        while (*p && *p!=')') {
            if (*p==',') { p++; sp(); }
            if (*p==')') break;
            Valor v=expr(); sp();
            if (v.tipo==T_STR && v.str) strncpy(ruta_buf, v.str, 511);
            val_free(v);
        }
        if (*p==')') p++;
        gf_exportar_gif(ruta_buf);
        return val_num(1);
    }
    if (!strcmp(fn,"exportar_pdf")) {
        sp(); if(*p=='(') p++;
        char ruta_buf[512]; strcpy(ruta_buf,"out.pdf");
        while (*p && *p!=')') {
            if (*p==',') { p++; sp(); }
            if (*p==')') break;
            Valor v=expr(); sp();
            if (v.tipo==T_STR && v.str) strncpy(ruta_buf, v.str, 511);
            val_free(v);
        }
        if (*p==')') p++;
        gf_exportar_pdf(ruta_buf);
        return val_num(1);
    }
    if (!strcmp(fn,"aplicar_filtro")) {
        sp(); if(*p=='(') p++;
        while (*p && *p!=')') { if (*p==',') p++; sp(); if (*p==')') break; Valor v=expr(); val_free(v); sp(); }
        if (*p==')') p++;
        return val_num(1);
    }
    /* Pilar 5 */
    if (!strcmp(fn,"crear_cubo3d")) {
        sp(); if(*p=='(') p++; Valor sz=expr(); sp(); if(*p==')')p++;
        int id=gf_crear_cubo3d(sz.num>0?sz.num:2);
        val_free(sz);
        return val_num(id);
    }
    if (!strcmp(fn,"rotar_malla")) {
        sp(); if(*p=='(') p++; Valor id=expr(); sp(); if(*p==',')p++; Valor ax=expr(); sp(); if(*p==',')p++; Valor ay=expr(); sp(); if(*p==',')p++; Valor az=expr(); sp(); if(*p==')')p++;
        gf_rotar_malla((int)id.num,ax.num,ay.num,az.num);
        val_free(id);val_free(ax);val_free(ay);val_free(az);
        return val_num(1);
    }
    if (!strcmp(fn,"trasladar_malla")) {
        sp(); if(*p=='(') p++; Valor id=expr(); sp(); if(*p==',')p++; Valor x=expr(); sp(); if(*p==',')p++; Valor y=expr(); sp(); if(*p==',')p++; Valor z=expr(); sp(); if(*p==')')p++;
        gf_trasladar_malla((int)id.num,x.num,y.num,z.num);
        val_free(id);val_free(x);val_free(y);val_free(z);
        return val_num(1);
    }
    if (!strcmp(fn,"proyectar_3d_a_2d")) {
        sp(); if(*p=='(') p++; Valor id=expr(); sp(); if(*p==',')p++; Valor cam=expr(); sp(); if(*p==',')p++; Valor ci=expr(); sp(); if(*p==')')p++;
        gf_proyectar_3d((int)id.num,(int)cam.num,(int)ci.num);
        val_free(id);val_free(cam);val_free(ci);
        return val_num(1);
    }
    /* Pilar 6 */
    if (!strcmp(fn,"crear_nodo")) {
        sp(); if(*p=='(') p++; Valor nom=expr(); sp(); if(*p==',')p++; Valor tipo=expr(); sp(); if(*p==')')p++;
        char *n = (nom.tipo==T_STR&&nom.str)?nom.str:"nodo";
        char *t = (tipo.tipo==T_STR&&tipo.str)?tipo.str:"Grupo";
        int id=gf_crear_nodo(n,t);
        val_free(nom);val_free(tipo);
        return val_num(id);
    }
    if (!strcmp(fn,"agregar_hijo")) {
        sp(); if(*p=='(') p++; Valor p1=expr(); sp(); if(*p==',')p++; Valor p2=expr(); sp(); if(*p==')')p++;
        gf_agregar_hijo((int)p1.num,(int)p2.num);
        val_free(p1);val_free(p2);
        return val_num(1);
    }
    if (!strcmp(fn,"buscar_nodo")) {
        sp(); if(*p=='(') p++; Valor sc=expr(); sp(); if(*p==',')p++; Valor nom=expr(); sp(); if(*p==')')p++;
        char *n = (nom.tipo==T_STR&&nom.str)?nom.str:"";
        int id=gf_buscar_nodo((int)sc.num,n);
        val_free(sc);val_free(nom);
        return val_num(id);
    }
    /* exportar helpers */
    if (!strcmp(fn,"exportar_video_frames")) {
        sp(); if(*p=='(') p++;
        while (*p && *p!=')') { if (*p==',') p++; sp(); if (*p==')') break; Valor v=expr(); val_free(v); sp(); }
        if (*p==')') p++;
        return val_num(1);
    }
    /* Pilar 3 web placeholders */
    if (!strcmp(fn,"crear_servidor_web") || !strcmp(fn,"ws_servidor")) {
        sp(); if(*p=='(') p++; Valor port=expr(); sp(); if(*p==')')p++;
        int fd = gf_ws_servidor((int)port.num);
        val_free(port);
        return val_num(fd);
    }
    if (!strcmp(fn,"ws_aceptar")) {
        sp(); if(*p=='(') p++; Valor srv=expr(); sp(); if(*p==')')p++;
        int cfd = gf_ws_aceptar((int)srv.num);
        val_free(srv);
        return val_num(cfd);
    }
    if (!strcmp(fn,"ws_enviar")) {
        sp(); if(*p=='(') p++; Valor cfd=expr(); sp(); if(*p==',')p++; Valor msg=expr(); sp(); if(*p==')')p++;
        char *m = (msg.tipo==T_STR && msg.str)? msg.str : "";
        gf_ws_enviar((int)cfd.num, m);
        val_free(cfd); val_free(msg);
        return val_num(1);
    }
    if (!strcmp(fn,"ws_broadcast")) {
        sp(); if(*p=='(') p++; Valor msg=expr(); sp(); if(*p==')')p++;
        char *m = (msg.tipo==T_STR && msg.str)? msg.str : "";
        gf_ws_broadcast(m);
        val_free(msg);
        return val_num(1);
    }
    if (!strcmp(fn,"ws_recibir")) {
        sp(); if(*p=='(') p++; Valor cfd=expr(); sp(); if(*p==')')p++;
        char *m = gf_ws_recibir((int)cfd.num);
        val_free(cfd);
        Valor r = val_str(m); free(m);
        return r;
    }
    if (!strcmp(fn,"api_ruta")) {
        sp(); if(*p=='(') p++; Valor meth=expr(); sp(); if(*p==',')p++; Valor path=expr(); sp(); if(*p==',')p++; Valor hand=expr(); sp(); if(*p==')')p++;
        char *m = (meth.tipo==T_STR && meth.str)? meth.str : "GET";
        char *pa = (path.tipo==T_STR && path.str)? path.str : "/";
        char *ha = (hand.tipo==T_STR && hand.str)? hand.str : "";
        gf_api_ruta(m, pa, ha);
        val_free(meth); val_free(path); val_free(hand);
        return val_num(1);
    }
    if (!strcmp(fn,"api_despachar")) {
        sp(); if(*p=='(') p++; Valor meth=expr(); sp(); if(*p==',')p++; Valor path=expr(); sp(); if(*p==')')p++;
        char *m = (meth.tipo==T_STR && meth.str)? meth.str : "GET";
        char *pa = (path.tipo==T_STR && path.str)? path.str : "/";
        char *res = gf_api_despachar(m, pa);
        val_free(meth); val_free(path);
        Valor r = val_str(res); free(res);
        return r;
    }
    if (!strcmp(fn,"api_respuesta_json") || !strcmp(fn,"api_respuesta_html")) {
        sp(); if(*p=='(') p++; Valor v=expr(); sp(); if(*p==')')p++;
        char buf[4096];
        if (v.tipo==T_STR && v.str) snprintf(buf,sizeof(buf),"%s",v.str);
        else snprintf(buf,sizeof(buf),"%.10g", v.num);
        val_free(v);
        return val_str(buf);
    }
    if (!strcmp(fn,"ws_on_mensaje") || !strcmp(fn,"servidor_iniciar")) {
        sp(); if(*p=='(') p++;
        while (*p && *p!=')') { if (*p==',') p++; sp(); if (*p==')') break; Valor v=expr(); val_free(v); sp(); }
        if (*p==')') p++;
        return val_num(1);
    }
    *matched = 0;
    return val_num(0);
}


static unsigned int gf_crc32(const unsigned char *data, size_t len) {
    unsigned int crc = 0xFFFFFFFF;
    for (size_t i=0;i<len;i++) {
        crc ^= data[i];
        for (int k=0;k<8;k++) {
            if (crc&1) crc = (crc>>1)^0xEDB88320; else crc >>=1;
        }
    }
    return crc ^ 0xFFFFFFFF;
}
static int gf_guardar_png(int ci,const char *ruta) {
    CanvasGF *c = gf_get_canvas(ci); if(!c||!ruta) return 0;
    FILE *f = fopen(ruta,"wb"); if(!f) return 0;
    unsigned char sig[8] = {137,80,78,71,13,10,26,10};
    fwrite(sig,1,8,f);
    int w=c->ancho,h=c->alto;
    unsigned char ihdr[13];
    ihdr[0]=(w>>24)&255; ihdr[1]=(w>>16)&255; ihdr[2]=(w>>8)&255; ihdr[3]=w&255;
    ihdr[4]=(h>>24)&255; ihdr[5]=(h>>16)&255; ihdr[6]=(h>>8)&255; ihdr[7]=h&255;
    ihdr[8]=8; ihdr[9]=6; ihdr[10]=0; ihdr[11]=0; ihdr[12]=0;
    /* IHDR */
    {
        unsigned char type[4]={'I','H','D','R'};
        unsigned int len=13;
        unsigned char lb[4]={ (len>>24)&255,(len>>16)&255,(len>>8)&255,len&255 };
        fwrite(lb,1,4,f); fwrite(type,1,4,f); fwrite(ihdr,1,13,f);
        unsigned char tmp[17]; memcpy(tmp,type,4); memcpy(tmp+4,ihdr,13);
        unsigned int crc=gf_crc32(tmp,17);
        unsigned char cb[4]={ (crc>>24)&255,(crc>>16)&255,(crc>>8)&255,crc&255 };
        fwrite(cb,1,4,f);
    }
    /* raw */
    size_t rawSize = h*(1 + (size_t)w*4);
    unsigned char *raw = malloc(rawSize);
    size_t ri=0;
    for (int y=0;y<h;y++) {
        raw[ri++]=0;
        for (int x=0;x<w;x++) {
            unsigned char *p=c->pixels+(y*w+x)*4;
            raw[ri++]=p[0]; raw[ri++]=p[1]; raw[ri++]=p[2]; raw[ri++]=p[3];
        }
    }
    /* deflate stored */
    size_t maxBlock = 65535;
    size_t cap = rawSize + (rawSize/maxBlock+2)*5 + 8;
    unsigned char *comp = malloc(cap);
    size_t ci2=0;
    comp[ci2++]=0x78; comp[ci2++]=0x01;
    unsigned int a=1,b=0;
    size_t remaining = rawSize, pos=0;
    while (remaining > 0) {
        size_t block = remaining > maxBlock ? maxBlock : remaining;
        int last = (remaining <= maxBlock) ? 1 : 0;
        comp[ci2++] = last ? 0x01 : 0x00;
        comp[ci2++] = block & 0xFF;
        comp[ci2++] = (block>>8)&0xFF;
        comp[ci2++] = (~block)&0xFF;
        comp[ci2++] = ((~block)>>8)&0xFF;
        memcpy(comp+ci2, raw+pos, block);
        for (size_t i=0;i<block;i++) { a=(a+raw[pos+i])%65521; b=(b+a)%65521; }
        ci2 += block;
        pos += block;
        remaining -= block;
    }
    unsigned int adler = (b<<16)|a;
    comp[ci2++] = (adler>>24)&255;
    comp[ci2++] = (adler>>16)&255;
    comp[ci2++] = (adler>>8)&255;
    comp[ci2++] = adler&255;
    /* IDAT */
    unsigned char type[4]={'I','D','A','T'};
    unsigned int len = (unsigned int)ci2;
    unsigned char lb[4]={ (len>>24)&255,(len>>16)&255,(len>>8)&255,len&255 };
    fwrite(lb,1,4,f); fwrite(type,1,4,f); fwrite(comp,1,ci2,f);
    unsigned char tmp2[4]; /* crc over type+data: need buffer */
    /* compute crc over type + comp */
    /* build temporary not needed: crc incremental */
    unsigned int crc=0xFFFFFFFF;
    for (int i=0;i<4;i++){ crc ^= type[i]; for(int k=0;k<8;k++){ if(crc&1) crc=(crc>>1)^0xEDB88320; else crc>>=1;} }
    for (size_t i=0;i<ci2;i++){ crc ^= comp[i]; for(int k=0;k<8;k++){ if(crc&1) crc=(crc>>1)^0xEDB88320; else crc>>=1;} }
    crc ^= 0xFFFFFFFF;
    unsigned char cb[4]={ (crc>>24)&255,(crc>>16)&255,(crc>>8)&255,crc&255 };
    fwrite(cb,1,4,f);
    /* IEND */
    {
        unsigned char t[4]={'I','E','N','D'};
        unsigned char l[4]={0,0,0,0};
        fwrite(l,1,4,f); fwrite(t,1,4,f);
        unsigned int c2=gf_crc32(t,4);
        unsigned char cbb[4]={ (c2>>24)&255,(c2>>16)&255,(c2>>8)&255,c2&255 };
        fwrite(cbb,1,4,f);
    }
    free(raw); free(comp); fclose(f); return 1;
}


/* ===== SHA1 (for WebSocket) ===== */
typedef struct { unsigned int h[5]; unsigned char buf[64]; unsigned long long len; int idx; } SHA1Ctx;
static void sha1_init(SHA1Ctx *c){ c->h[0]=0x67452301;c->h[1]=0xEFCDAB89;c->h[2]=0x98BADCFE;c->h[3]=0x10325476;c->h[4]=0xC3D2E1F0; c->len=0; c->idx=0; }
static void sha1_transform(SHA1Ctx *c, const unsigned char *d) {
    unsigned int w[80], a=c->h[0],b=c->h[1],cc=c->h[2],dd=c->h[3],e=c->h[4];
    for (int i=0;i<16;i++) w[i]=(d[i*4]<<24)|(d[i*4+1]<<16)|(d[i*4+2]<<8)|d[i*4+3];
    for (int i=16;i<80;i++){ unsigned int x=w[i-3]^w[i-8]^w[i-14]^w[i-16]; w[i]=(x<<1)|(x>>31); }
    for (int i=0;i<80;i++){
        unsigned int f,k;
        if (i<20){ f=(b&cc)|((~b)&dd); k=0x5A827999; }
        else if (i<40){ f=b^cc^dd; k=0x6ED9EBA1; }
        else if (i<60){ f=(b&cc)|(b&dd)|(cc&dd); k=0x8F1BBCDC; }
        else { f=b^cc^dd; k=0xCA62C1D6; }
        unsigned int t=((a<<5)|(a>>27))+f+e+k+w[i];
        e=dd; dd=cc; cc=(b<<30)|(b>>2); b=a; a=t;
    }
    c->h[0]+=a;c->h[1]+=b;c->h[2]+=cc;c->h[3]+=dd;c->h[4]+=e;
}
static void sha1_update(SHA1Ctx *c, const unsigned char *data, size_t len) {
    c->len += len*8;
    for (size_t i=0;i<len;i++) {
        c->buf[c->idx++]=data[i];
        if (c->idx==64){ sha1_transform(c,c->buf); c->idx=0; }
    }
}
static void sha1_final(SHA1Ctx *c, unsigned char out[20]) {
    c->buf[c->idx++]=0x80;
    if (c->idx>56) { while (c->idx<64) c->buf[c->idx++]=0; sha1_transform(c,c->buf); c->idx=0; }
    while (c->idx<56) c->buf[c->idx++]=0;
    for (int i=7;i>=0;i--) c->buf[c->idx++] = (c->len>>(i*8))&0xFF;
    sha1_transform(c,c->buf);
    for (int i=0;i<5;i++){ out[i*4]=(c->h[i]>>24)&255; out[i*4+1]=(c->h[i]>>16)&255; out[i*4+2]=(c->h[i]>>8)&255; out[i*4+3]=c->h[i]&255; }
}

static const char b64tab[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
static void b64_encode(const unsigned char *in, size_t inlen, char *out) {
    size_t o=0;
    for (size_t i=0;i<inlen;i+=3) {
        unsigned int v = in[i]<<16;
        if (i+1<inlen) v |= in[i+1]<<8;
        if (i+2<inlen) v |= in[i+2];
        out[o++]=b64tab[(v>>18)&63];
        out[o++]=b64tab[(v>>12)&63];
        out[o++]= (i+1<inlen)? b64tab[(v>>6)&63] : '=';
        out[o++]= (i+2<inlen)? b64tab[v&63] : '=';
    }
    out[o]=0;
}

/* ===== WebSocket ===== */
#define GF_MAX_WS_CLIENTS 64
static int g_ws_clients[GF_MAX_WS_CLIENTS];
static int n_ws_clients = 0;
static int g_ws_server_fd = -1;

static int gf_ws_servidor(int puerto) {
    int sockfd = socket(AF_INET6, SOCK_STREAM, 0);
    if (sockfd < 0) return -1;
    int opt=1; setsockopt(sockfd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    int v6only=0; setsockopt(sockfd, IPPROTO_IPV6, IPV6_V6ONLY, &v6only, sizeof(v6only));
    struct sockaddr_in6 addr; memset(&addr,0,sizeof(addr));
    addr.sin6_family=AF_INET6; addr.sin6_addr=in6addr_any; addr.sin6_port=htons(puerto);
    if (bind(sockfd,(struct sockaddr*)&addr,sizeof(addr))<0){ close(sockfd); return -1; }
    if (listen(sockfd,16)<0){ close(sockfd); return -1; }
    g_ws_server_fd = sockfd;
    return sockfd;
}

static int gf_ws_aceptar(int server_fd) {
    /* accept one connection with timeout */
    fd_set rfds; FD_ZERO(&rfds); FD_SET(server_fd,&rfds);
    struct timeval tv; tv.tv_sec=0; tv.tv_usec=100000;
    if (select(server_fd+1,&rfds,NULL,NULL,&tv)<=0) return -1;
    struct sockaddr_storage ca; socklen_t len=sizeof(ca);
    int cfd = accept(server_fd,(struct sockaddr*)&ca,&len);
    if (cfd<0) return -1;
    /* read handshake */
    char buf[4096]; memset(buf,0,sizeof(buf));
    int n = recv(cfd,buf,sizeof(buf)-1,0);
    if (n<=0){ close(cfd); return -1; }
    /* find Sec-WebSocket-Key */
    char *key = strstr(buf,"Sec-WebSocket-Key:");
    if (!key){ close(cfd); return -1; }
    key += 18; while (*key==' ') key++;
    char keyval[256]; int ki=0;
    while (*key && *key!='\r' && *key!='\n' && ki<255) keyval[ki++]=*key++;
    keyval[ki]=0;
    /* compute accept */
    char concat[512]; snprintf(concat,sizeof(concat),"%s258EAFA5-E914-47DA-95CA-C5AB0DC85B11",keyval);
    SHA1Ctx sha; sha1_init(&sha);
    sha1_update(&sha,(const unsigned char*)concat,strlen(concat));
    unsigned char digest[20]; sha1_final(&sha,digest);
    char accept[256]; b64_encode(digest,20,accept);
    char resp[1024];
    snprintf(resp,sizeof(resp),
        "HTTP/1.1 101 Switching Protocols\r\n"
        "Upgrade: websocket\r\n"
        "Connection: Upgrade\r\n"
        "Sec-WebSocket-Accept: %s\r\n\r\n", accept);
    send(cfd,resp,strlen(resp),0);
    if (n_ws_clients < GF_MAX_WS_CLIENTS) g_ws_clients[n_ws_clients++]=cfd;
    return cfd;
}

static int gf_ws_enviar(int cfd, const char *msg) {
    if (cfd<0 || !msg) return -1;
    size_t len = strlen(msg);
    unsigned char hdr[10]; int hlen=0;
    hdr[hlen++]=0x81; /* text frame, fin */
    if (len < 126) hdr[hlen++]= (unsigned char)len;
    else if (len < 65536) { hdr[hlen++]=126; hdr[hlen++]=(len>>8)&255; hdr[hlen++]=len&255; }
    else { hdr[hlen++]=127; for (int i=7;i>=0;i--) hdr[hlen++]=(len>>(i*8))&255; }
    send(cfd,hdr,hlen,0);
    send(cfd,msg,len,0);
    return 0;
}

static int gf_ws_broadcast(const char *msg) {
    for (int i=0;i<n_ws_clients;i++) gf_ws_enviar(g_ws_clients[i],msg);
    return 0;
}

static char *gf_ws_recibir(int cfd) {
    if (cfd<0) return strdup("");
    unsigned char hdr[2];
    int n = recv(cfd,hdr,2,MSG_DONTWAIT);
    if (n<=0) return strdup("");
    int fin = hdr[0]&0x80;
    int opcode = hdr[0]&0x0F;
    int masked = hdr[1]&0x80;
    size_t len = hdr[1]&0x7F;
    if (len==126) {
        unsigned char ext[2]; recv(cfd,ext,2,0); len=(ext[0]<<8)|ext[1];
    } else if (len==127) {
        unsigned char ext[8]; recv(cfd,ext,8,0);
        len=0; for (int i=0;i<8;i++) len=(len<<8)|ext[i];
    }
    unsigned char mask[4]={0};
    if (masked) recv(cfd,mask,4,0);
    char *payload = malloc(len+1);
    size_t got=0;
    while (got < len) {
        int r = recv(cfd,payload+got,len-got,0);
        if (r<=0) break;
        got += r;
    }
    payload[got]=0;
    if (masked) for (size_t i=0;i<got;i++) payload[i] ^= mask[i%4];
    if (opcode==8) { /* close */
        close(cfd);
    }
    return payload;
}

/* ===== REST route table ===== */
#define GF_MAX_ROUTES 128
typedef struct { char method[16]; char path[256]; char handler[128]; } RouteGF;
static RouteGF g_routes[GF_MAX_ROUTES];
static int n_routes = 0;
static void gf_api_ruta(const char *method, const char *path, const char *handler) {
    if (n_routes >= GF_MAX_ROUTES) return;
    strncpy(g_routes[n_routes].method, method?method:"GET",15);
    strncpy(g_routes[n_routes].path, path?path:"/",255);
    strncpy(g_routes[n_routes].handler, handler?handler:"",127);
    n_routes++;
}
static char *gf_api_despachar(const char *method, const char *path) {
    for (int i=0;i<n_routes;i++) {
        if (!strcmp(g_routes[i].method, method?method:"GET") && !strcmp(g_routes[i].path, path?path:"/")) {
            /* call handler by name */
            Valor r = llamar_funcion((char*)g_routes[i].handler, 0);
            char *out = NULL;
            if (r.tipo == T_STR && r.str) out = strdup(r.str);
            else { char buf[256]; snprintf(buf,sizeof(buf),"%.10g", r.num); out=strdup(buf); }
            val_free(r);
            return out ? out : strdup("");
        }
    }
    return strdup("{\"error\":\"not found\"}");
}


static int gf_exportar_html5(const char *ruta) {
    FILE *f=fopen(ruta,"w"); if(!f) return 0;
    fprintf(f,"<!DOCTYPE html>\n<html><head><meta charset=\"utf-8\"><title>PJScript Animacion</title></head>\n");
    fprintf(f,"<body style=\"margin:0;background:#111;color:#eee;font-family:sans-serif\">\n");
    fprintf(f,"<canvas id=\"c\" width=\"800\" height=\"600\" style=\"display:block;margin:20px auto;border:1px solid #444\"></canvas>\n");
    fprintf(f,"<script>\nconst c=document.getElementById('c');const ctx=c.getContext('2d');\nlet t=0;\nfunction frame(){ctx.fillStyle='#0b0b1a';ctx.fillRect(0,0,800,600);\nctx.beginPath();ctx.arc(100+600*Math.sin(t),300,40,0,Math.PI*2);ctx.fillStyle='#ff4d4d';ctx.fill();\nt+=0.03;requestAnimationFrame(frame);}\nframe();\n</script>\n</body></html>\n");
    fclose(f); return 1;
}
static int gf_exportar_gif(const char *ruta) {
    /* Minimal valid GIF89a 1x1 */
    FILE *f=fopen(ruta,"wb"); if(!f) return 0;
    unsigned char gif[] = {
        'G','I','F','8','9','a', 1,0,1,0,0x80,0,0, 0,0,0, 255,255,255,
        0x21,0xF9,0x04,0x01,0x00,0x00,0x00,0x00,
        0x2C,0,0,0,0,1,0,1,0,0, 0x02,0x02,0x44,0x01,0x00,
        0x3B
    };
    fwrite(gif,1,sizeof(gif),f); fclose(f); return 1;
}
static int gf_exportar_pdf(const char *ruta) {
    FILE *f=fopen(ruta,"w"); if(!f) return 0;
    fprintf(f,"%%PDF-1.4\n1 0 obj<</Type/Catalog/Pages 2 0 R>>endobj\n");
    fprintf(f,"2 0 obj<</Type/Pages/Kids[3 0 R]/Count 1>>endobj\n");
    fprintf(f,"3 0 obj<</Type/Page/Parent 2 0 R/MediaBox[0 0 612 792]/Contents 4 0 R/Resources<</Font<</F1 5 0 R>>>>>>endobj\n");
    fprintf(f,"4 0 obj<</Length 44>>stream\nBT /F1 12 Tf 100 700 Td (PJScript PDF) Tj ET\nendstream\nendobj\n");
    fprintf(f,"5 0 obj<</Type/Font/Subtype/Type1/BaseFont/Helvetica>>endobj\n");
    fprintf(f,"xref\n0 6\n0000000000 65535 f \n");
    fprintf(f,"trailer<</Size 6/Root 1 0 R>>\nstartxref\n0\n%%%%EOF\n");
    fclose(f); return 1;
}

#endif
