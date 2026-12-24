src = open('lg.c').read()

# ============================================================
# HELPERS (se insertan antes de llamar_funcion)
# ============================================================
helpers = '''Valor val_str(const char *s);
static void _html_esc(const char *s, char *out, int max){
    int j=strlen(out);
    for(int i=0;s[i]&&j<max-8;i++){
        switch(s[i]){
            case '<':strcpy(out+j,"&lt;");j+=4;break;
            case '>':strcpy(out+j,"&gt;");j+=4;break;
            case '&':strcpy(out+j,"&amp;");j+=5;break;
            case '"':strcpy(out+j,"&quot;");j+=6;break;
            default:out[j++]=s[i];
        }
    }
    out[j]=0;
}
static void _html_render(Valor *v, char *buf, int max){
    int len=strlen(buf); if(len>=max-2) return;
    if(v->tipo==T_STR){ _html_esc(v->str?v->str:"",buf,max); }
    else if(v->tipo==T_NUM){ snprintf(buf+len,max-len,"%g",v->num); }
    else if(v->tipo==T_LISTA){ for(int i=0;i<v->tam_lista;i++) _html_render(&v->lista[i],buf,max); }
    else if(v->tipo==T_DICT){
        for(int i=0;i<v->tam_dict;i++){
            char tag[128]={0},attrs[512]={0};
            const char*key=v->dict_claves[i]; const char*at=strchr(key,'@');
            if(at){int tl=at-key; if(tl>=128)tl=127; strncpy(tag,key,tl); strncpy(attrs,at+1,511);
                   for(int k=0;attrs[k];k++) if(attrs[k]=='\\'') attrs[k]='"';}
            else strncpy(tag,key,127);
            int blen=strlen(buf);
            if(attrs[0]) snprintf(buf+blen,max-blen,"<%s %s>",tag,attrs);
            else         snprintf(buf+blen,max-blen,"<%s>",tag);
            _html_render(&v->dict_vals[i],buf,max);
            blen=strlen(buf); snprintf(buf+blen,max-blen,"</%s>",tag);
        }
    }
}
static void _html_tag(char *buf,int max,const char*tag,const char*attrs,Valor*children){
    int len=strlen(buf);
    if(attrs&&*attrs) snprintf(buf+len,max-len,"<%s %s>",tag,attrs);
    else              snprintf(buf+len,max-len,"<%s>",tag);
    if(children) _html_render(children,buf,max);
    len=strlen(buf); snprintf(buf+len,max-len,"</%s>",tag);
}
static Valor _html_simple(const char*tag,Valor*c){
    char buf[65536]={0}; _html_tag(buf,sizeof(buf),tag,NULL,c); return val_str(buf);
}
static Valor _html_attr(const char*tag,const char*an,const char*av,Valor*c){
    char buf[65536]={0},attrs[2048]={0},esc[1024]={0};
    _html_esc(av?av:"",esc,sizeof(esc));
    snprintf(attrs,sizeof(attrs),"%s=\\"%s\\"",an,esc);
    _html_tag(buf,sizeof(buf),tag,attrs,c);
    return val_str(buf);
}
'''
anchor1 = 'Valor llamar_funcion(char *nombre_func, int linea_llamada);'
if anchor1 in src and '_html_render' not in src:
    src = src.replace(anchor1, helpers + '\n' + anchor1, 1)
    print("✅ helpers insertados")
else:
    print("⚠️  helpers: anchor no encontrado o ya parcheado")

# ============================================================
# DISPATCH (se inserta dentro de llamar_funcion,
#           antes del fallback a funciones de usuario)
# ============================================================
dispatch = '''
    /* ====== HTML NATIVO LG ====== */
    if(!strcmp(nombre_func,"render_html")){sp();if(*p=='(')p++;Valor arg=expr();sp();if(*p==')')p++;char buf[65536]={0};_html_render(&arg,buf,sizeof(buf));val_free(arg);return val_str(buf);}
    if(!strcmp(nombre_func,"h1")||!strcmp(nombre_func,"h2")||!strcmp(nombre_func,"h3")||!strcmp(nombre_func,"h4")||!strcmp(nombre_func,"h5")||!strcmp(nombre_func,"h6")||!strcmp(nombre_func,"parrafo")||!strcmp(nombre_func,"span")||!strcmp(nombre_func,"negrita")||!strcmp(nombre_func,"cursiva")||!strcmp(nombre_func,"codigo")||!strcmp(nombre_func,"titulo")||!strcmp(nombre_func,"estilo")){sp();if(*p=='(')p++;Valor arg=expr();sp();if(*p==')')p++;const char*tag=nombre_func;if(!strcmp(nombre_func,"parrafo"))tag="p";else if(!strcmp(nombre_func,"negrita"))tag="b";else if(!strcmp(nombre_func,"cursiva"))tag="i";else if(!strcmp(nombre_func,"codigo"))tag="code";else if(!strcmp(nombre_func,"titulo"))tag="title";else if(!strcmp(nombre_func,"estilo"))tag="style";Valor r=_html_simple(tag,&arg);val_free(arg);return r;}
    if(!strcmp(nombre_func,"pagina")||!strcmp(nombre_func,"cabeza")||!strcmp(nombre_func,"cuerpo")||!strcmp(nombre_func,"div")||!strcmp(nombre_func,"seccion")){sp();if(*p=='(')p++;Valor arg=expr();sp();if(*p==')')p++;char buf[65536]={0};if(!strcmp(nombre_func,"pagina")){strcpy(buf,"<!DOCTYPE html>");_html_tag(buf,sizeof(buf),"html",NULL,&arg);}else if(!strcmp(nombre_func,"cabeza"))_html_tag(buf,sizeof(buf),"head",NULL,&arg);else if(!strcmp(nombre_func,"cuerpo"))_html_tag(buf,sizeof(buf),"body",NULL,&arg);else if(!strcmp(nombre_func,"seccion"))_html_tag(buf,sizeof(buf),"section",NULL,&arg);else _html_tag(buf,sizeof(buf),"div",NULL,&arg);val_free(arg);return val_str(buf);}
    if(!strcmp(nombre_func,"lista")||!strcmp(nombre_func,"lista_ord")){sp();if(*p=='(')p++;Valor arg=expr();sp();if(*p==')')p++;char buf[65536]={0};strcpy(buf,!strcmp(nombre_func,"lista")?"<ul>":"<ol>");if(arg.tipo==T_LISTA){for(int i=0;i<arg.tam_lista;i++)_html_tag(buf,sizeof(buf),"li",NULL,&arg.lista[i]);}else _html_tag(buf,sizeof(buf),"li",NULL,&arg);strcat(buf,!strcmp(nombre_func,"lista")?"</ul>":"</ol>");val_free(arg);return val_str(buf);}
    if(!strcmp(nombre_func,"enlace")){sp();if(*p=='(')p++;Valor h=expr();sp();if(*p==',')p++;Valor t=expr();sp();if(*p==')')p++;Valor r=_html_attr("a","href",h.str?h.str:"",&t);val_free(h);val_free(t);return r;}
    if(!strcmp(nombre_func,"imagen")){sp();if(*p=='(')p++;Valor s=expr();sp();if(*p==',')p++;Valor a=expr();sp();if(*p==')')p++;char buf[65536]={0},es[1024]={0},ea[1024]={0};_html_esc(s.str?s.str:"",es,sizeof(es));_html_esc(a.str?a.str:"",ea,sizeof(ea));snprintf(buf,sizeof(buf),"<img src=\\"%s\\" alt=\\"%s\\">",es,ea);val_free(s);val_free(a);return val_str(buf);}
    if(!strcmp(nombre_func,"boton")){sp();if(*p=='(')p++;Valor t=expr();sp();if(*p==')')p++;Valor r=_html_simple("button",&t);val_free(t);return r;}
    if(!strcmp(nombre_func,"entrada")){sp();if(*p=='(')p++;Valor t=expr();sp();if(*p==',')p++;Valor n=expr();sp();if(*p==')')p++;char buf[65536]={0},et[512]={0},en[512]={0};_html_esc(t.str?t.str:"text",et,sizeof(et));_html_esc(n.str?n.str:"",en,sizeof(en));snprintf(buf,sizeof(buf),"<input type=\\"%s\\" name=\\"%s\\">",et,en);val_free(t);val_free(n);return val_str(buf);}
    if(!strcmp(nombre_func,"tabla")){sp();if(*p=='(')p++;Valor arg=expr();sp();if(*p==')')p++;char buf[65536]={0};strcpy(buf,"<table>");if(arg.tipo==T_LISTA){for(int i=0;i<arg.tam_lista;i++){strcat(buf,"<tr>");if(arg.lista[i].tipo==T_LISTA){for(int j=0;j<arg.lista[i].tam_lista;j++)_html_tag(buf,sizeof(buf),"td",NULL,&arg.lista[i].lista[j]);}else _html_tag(buf,sizeof(buf),"td",NULL,&arg.lista[i]);strcat(buf,"</tr>");}}strcat(buf,"</table>");val_free(arg);return val_str(buf);}
'''
anchor2 = 'Funcion *f=buscar_func(nombre_func);'
if anchor2 in src and 'strcmp(nombre_func,"parrafo")' not in src:
    src = src.replace(anchor2, dispatch + '\n    ' + anchor2, 1)
    print("✅ dispatch insertado")
else:
    print("⚠️  dispatch: anchor no encontrado o ya parcheado")

open('lg.c','w').write(src)
print("Patch aplicado. Ahora compila.")
