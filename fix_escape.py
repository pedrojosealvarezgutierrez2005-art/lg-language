src = open('lg.c').read()
start = src.find('static void _html_esc')
end   = src.find('Valor llamar_funcion(char *nombre_func, int linea_llamada);')

if start < 0:
    print("⚠️  No encuentro _html_esc. ¿Aplicaste patch_html_nativo.py?")
    exit(1)
if end < 0:
    print("⚠️  No encuentro el ancla llamar_funcion.")
    exit(1)

new_helpers = '''static void _html_esc(const char *s, char *out, int max){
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
static void _html_render_raw(Valor *v, char *buf, int max){
    int len=strlen(buf); if(len>=max-2) return;
    if(v->tipo==T_STR){
        const char *s = v->str?v->str:"";
        int slen=strlen(s);
        if(len+slen < max-2) strcpy(buf+len, s);
    }
    else if(v->tipo==T_NUM){ snprintf(buf+len,max-len,"%g",v->num); }
    else if(v->tipo==T_LISTA){ for(int i=0;i<v->tam_lista;i++) _html_render_raw(&v->lista[i],buf,max); }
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
            _html_render_raw(&v->dict_vals[i],buf,max);
            blen=strlen(buf); snprintf(buf+blen,max-blen,"</%s>",tag);
        }
    }
}
static void _html_render_text(Valor *v, char *buf, int max){
    int len=strlen(buf); if(len>=max-2) return;
    if(v->tipo==T_STR){ _html_esc(v->str?v->str:"",buf,max); }
    else if(v->tipo==T_NUM){ snprintf(buf+len,max-len,"%g",v->num); }
    else if(v->tipo==T_LISTA){ for(int i=0;i<v->tam_lista;i++) _html_render_text(&v->lista[i],buf,max); }
    else if(v->tipo==T_DICT){ _html_render_raw(v,buf,max); }
}
static void _html_tag(char *buf,int max,const char*tag,const char*attrs,Valor*children){
    int len=strlen(buf);
    if(attrs&&*attrs) snprintf(buf+len,max-len,"<%s %s>",tag,attrs);
    else              snprintf(buf+len,max-len,"<%s>",tag);
    if(children) _html_render_raw(children,buf,max);
    len=strlen(buf); snprintf(buf+len,max-len,"</%s>",tag);
}
static Valor _html_simple(const char*tag,Valor*c){
    char buf[65536]={0};
    int len=strlen(buf); snprintf(buf+len,sizeof(buf)-len,"<%s>",tag);
    _html_render_text(c,buf,sizeof(buf));
    len=strlen(buf); snprintf(buf+len,sizeof(buf)-len,"</%s>",tag);
    return val_str(buf);
}
static Valor _html_attr(const char*tag,const char*an,const char*av,Valor*c){
    char buf[65536]={0},attrs[2048]={0},esc[1024]={0};
    _html_esc(av?av:"",esc,sizeof(esc));
    snprintf(attrs,sizeof(attrs),"%s=\\"%s\\"",an,esc);
    int len=strlen(buf);
    snprintf(buf+len,sizeof(buf)-len,"<%s %s>",tag,attrs);
    _html_render_text(c,buf,sizeof(buf));
    len=strlen(buf); snprintf(buf+len,sizeof(buf)-len,"</%s>",tag);
    return val_str(buf);
}
'''

src = src[:start] + new_helpers + src[end:]

# render_html top-level -> raw
src = src.replace('_html_render(&arg,buf,sizeof(buf))',
                  '_html_render_raw(&arg,buf,sizeof(buf))')

open('lg.c','w').write(src)
print("✅ fix aplicado")
