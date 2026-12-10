#!/usr/bin/env python3
"""Agregar todas las funciones nuevas de una sola vez"""

with open('lg.c', 'r') as f:
    code = f.read()

print("🔧 Agregando funciones de archivos, tiempo y listas...")

# Código de todas las funciones nuevas
nuevas_funcs = '''
    // === FUNCIONES DE ARCHIVOS ===
    if(!strcmp(nombre_func,"leer_archivo")){ sp(); if(*p=='(') p++; Valor ruta=expr(); sp(); if(*p==')') p++; if(ruta.tipo!=T_STR){val_free(ruta); error_suave("leer_archivo requiere string",linea_llamada);} FILE *f=fopen(ruta.str,"r"); if(!f){val_free(ruta); error_suave("archivo no encontrado",linea_llamada);} fseek(f, 0, SEEK_END); long fsize = ftell(f); fseek(f, 0, SEEK_SET); char *content = malloc(fsize + 1); fread(content, 1, fsize, f); fclose(f); content[fsize] = 0; val_free(ruta); Valor r = val_str(content); free(content); return r; }
    if(!strcmp(nombre_func,"escribir_archivo")){ sp(); if(*p=='(') p++; Valor ruta=expr(); sp(); if(*p==',') p++; Valor cont=expr(); sp(); if(*p==')') p++; if(ruta.tipo!=T_STR || cont.tipo!=T_STR){val_free(ruta); val_free(cont); error_suave("escribir_archivo requiere strings",linea_llamada);} FILE *f=fopen(ruta.str,"w"); if(!f){val_free(ruta); val_free(cont); error_suave("no se pudo crear archivo",linea_llamada);} fputs(cont.str, f); fclose(f); val_free(ruta); val_free(cont); return val_num(1); }
    
    // === FUNCIONES DE TIEMPO ===
    if(!strcmp(nombre_func,"fecha")){ sp(); if(*p=='(') p++; if(*p==')') p++; time_t t=time(NULL); struct tm tm=*localtime(&t); char buf[20]; strftime(buf, sizeof(buf), "%Y-%m-%d", &tm); return val_str(buf); }
    if(!strcmp(nombre_func,"hora")){ sp(); if(*p=='(') p++; if(*p==')') p++; time_t t=time(NULL); struct tm tm=*localtime(&t); char buf[20]; strftime(buf, sizeof(buf), "%H:%M:%S", &tm); return val_str(buf); }
    if(!strcmp(nombre_func,"tiempo_actual")){ sp(); if(*p=='(') p++; if(*p==')') p++; return val_num((double)clock() / (CLOCKS_PER_SEC / 1000.0)); }
    
    // === FUNCIONES DE LISTA AVANZADAS ===
    if(!strcmp(nombre_func,"ordenar")){ sp(); if(*p=='(') p++; Valor lista=expr(); sp(); if(*p==')') p++; if(lista.tipo!=T_LISTA){val_free(lista); error_suave("ordenar requiere lista",linea_llamada);} for(int i=0; i<lista.tam_lista; i++){ for(int j=0; j<lista.tam_lista-1; j++){ if(lista.lista[j].tipo==T_NUM && lista.lista[j+1].tipo==T_NUM){ if(lista.lista[j].num > lista.lista[j+1].num){ Valor tmp = lista.lista[j]; lista.lista[j] = lista.lista[j+1]; lista.lista[j+1] = tmp; } } } } return lista; }
    if(!strcmp(nombre_func,"maximo")){ sp(); if(*p=='(') p++; Valor lista=expr(); sp(); if(*p==')') p++; if(lista.tipo!=T_LISTA){val_free(lista); error_suave("maximo requiere lista",linea_llamada);} double max = -1e99; for(int i=0; i<lista.tam_lista; i++){ if(lista.lista[i].tipo==T_NUM && lista.lista[i].num > max) max = lista.lista[i].num; } val_free(lista); return val_num(max); }
    if(!strcmp(nombre_func,"minimo")){ sp(); if(*p=='(') p++; Valor lista=expr(); sp(); if(*p==')') p++; if(lista.tipo!=T_LISTA){val_free(lista); error_suave("minimo requiere lista",linea_llamada);} double min = 1e99; for(int i=0; i<lista.tam_lista; i++){ if(lista.lista[i].tipo==T_NUM && lista.lista[i].num < min) min = lista.lista[i].num; } val_free(lista); return val_num(min); }
'''

# Insertar antes del cierre de la función llamar_funcion
# Buscar el último return antes del cierre
if 'error_suave("funcion no definida"' in code:
    idx = code.find('error_suave("funcion no definida"')
    code = code[:idx] + nuevas_funcs + '\n    ' + code[idx:]
    print("✅ Todas las funciones agregadas correctamente")
else:
    print("❌ No se encontró el punto de inserción")

with open('lg.c', 'w') as f:
    f.write(code)

print("🚀 Compilando...")
