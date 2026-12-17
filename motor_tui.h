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
