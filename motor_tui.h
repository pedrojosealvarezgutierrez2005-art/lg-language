#ifndef MOTOR_TUI_H
#define MOTOR_TUI_H
int modo_tui = 0;
static Valor m_ret_num(double n){ Valor v; v.tipo=T_NUM; v.num=n; v.str=NULL; v.lista=NULL;
  v.tam_lista=0; v.dict_claves=NULL; v.dict_vals=NULL; v.tam_dict=0; v.arch_idx=-1;
  v.sql_idx=-1; v.mat=NULL; v.clase_nombre=NULL; v.escena_idx=-1; v.nodo_idx=-1; return v; }
static Valor m_ret_str(const char*s){ Valor v=m_ret_num(0); v.tipo=T_STR; v.str=strdup(s?s:""); return v; }
static int color_pair(const char*c){
  if(!c) return 0;
  if(!strcmp(c,"rojo")) return 1;
  if(!strcmp(c,"verde")) return 2;
  if(!strcmp(c,"amarillo")) return 3;
  if(!strcmp(c,"azul")) return 4;
  if(!strcmp(c,"magenta")) return 5;
  if(!strcmp(c,"cyan")) return 6;
  if(!strcmp(c,"blanco")) return 7;
  return 0;
}
static void init_colors(void){
  start_color(); use_default_colors();
  init_pair(1, COLOR_RED, -1);
  init_pair(2, COLOR_GREEN, -1);
  init_pair(3, COLOR_YELLOW, -1);
  init_pair(4, COLOR_BLUE, -1);
  init_pair(5, COLOR_MAGENTA, -1);
  init_pair(6, COLOR_CYAN, -1);
  init_pair(7, COLOR_WHITE, -1);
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
  strncpy(nodos_ui[idx].texto,t?t:"",255); nodos_ui[idx].texto[255]=0; strncpy(nodos_ui[idx].color,c?c:"blanco",31); nodos_ui[idx].color[31]=0; nodos_ui[idx].activo=1;
  Valor v=m_ret_num(0); v.tipo=T_NODO; v.nodo_idx=idx; return v; }
static Valor m_agregar_nodo(int e,int n){ if(e>=0&&e<MAX_ESCENAS&&n>=0&&n<MAX_NODOS&&escenas[e].n_nodos<MAX_NODOS) escenas[e].nodos[escenas[e].n_nodos++]=n; return m_ret_num(1); }
static void m_sleep(int ms){ struct timespec ts; ts.tv_sec=ms/1000; ts.tv_nsec=(long)(ms%1000)*1000000L; nanosleep(&ts,NULL); }
static Valor m_mover_nodo(int n,int x,int y){ if(n>=0&&n<MAX_NODOS){ nodos_ui[n].x=x; nodos_ui[n].y=y; } return m_ret_num(1); }
static Valor m_pausar(int ms){ m_sleep(ms); return m_ret_num(1); }
static Valor m_renderizar(int e);
static Valor m_animar_mover(int e,int n,int x1,int y1,int pasos,int ms){
  if(e<0||e>=MAX_ESCENAS||n<0||n>=MAX_NODOS||pasos<1) return m_ret_num(0);
  int x0=nodos_ui[n].x, y0=nodos_ui[n].y;
  for(int i=1;i<=pasos;i++){
    nodos_ui[n].x = x0 + (x1-x0)*i/pasos;
    nodos_ui[n].y = y0 + (y1-y0)*i/pasos;
    m_renderizar(e);
    m_sleep(ms);
  }
  return m_ret_num(1);
}
static Valor m_renderizar(int e){ if(e<0||e>=MAX_ESCENAS) return m_ret_num(0); clear();
  for(int i=0;i<escenas[e].n_nodos;i++){ int ni=escenas[e].nodos[i]; if(ni<0||ni>=n_nodos_ui) continue; NodoUI*nd=&nodos_ui[ni];
    int cp=color_pair(nd->color);
    if(cp>0) attron(COLOR_PAIR(cp));
    if(nd->tipo==NODO_RECT){
      for(int r=0;r<nd->h;r++){
        for(int c=0;c<nd->w;c++){
          if(r==0||r==nd->h-1||c==0||c==nd->w-1) mvprintw(nd->y+r,nd->x+c,"#");
          else mvprintw(nd->y+r,nd->x+c," ");
        }
      }
    } else if(nd->tipo==NODO_TEXT){ mvprintw(nd->y,nd->x,"%s",nd->texto); }
    if(cp>0) attroff(COLOR_PAIR(cp));
  } refresh(); return m_ret_num(1); }
static Valor m_renderizar(int e);
static Valor m_esperar_tecla(void){ int ch=getch(); char s[2]={0,0}; if(ch>0&&ch<256)s[0]=(char)ch; return m_ret_str(s); }
#endif
