src = open('lg.c').read()

# 1. Añadir div_id y boton_ajax al despachador de funciones
ajax_code = '''
    if(!strcmp(nombre_func,"div_id")){sp();if(*p=='(')p++;Valor id=expr();sp();if(*p==',')p++;Valor children=expr();sp();if(*p==')')p++;char buf[65536]={0};char attrs[1024];snprintf(attrs,sizeof(attrs),"id=\\"%s\\"",id.str?id.str:"");_html_tag(buf,sizeof(buf),"div",attrs,&children);val_free(id);val_free(children);return val_str(buf);}
    if(!strcmp(nombre_func,"boton_ajax")){sp();if(*p=='(')p++;Valor txt=expr();sp();if(*p==',')p++;Valor url=expr();sp();if(*p==',')p++;Valor tid=expr();sp();if(*p==')')p++;char buf[65536]={0};snprintf(buf,sizeof(buf),"<button onclick=\\"fetch('%s').then(r=>r.text()).then(t=>document.getElementById('%s').innerHTML=t)\\">%s</button>",url.str?url.str:"",tid.str?tid.str:"",txt.str?txt.str:"");val_free(txt);val_free(url);val_free(tid);return val_str(buf);}
'''
anchor = 'Funcion *f=buscar_func(nombre_func);'
if anchor in src and 'boton_ajax' not in src:
    src = src.replace(anchor, ajax_code + '\n    ' + anchor, 1)
    print("✅ Funciones AJAX y DOM añadidas")
else:
    print("⚠️ Ya parcheado o ancla no encontrada")

open('lg.c','w').write(src)
