#!/usr/bin/env python3
"""Agregar funciones de archivos correctamente"""

with open('lg.c', 'r') as f:
    code = f.read()

print("🔧 Agregando funciones de archivos...")

archivos_funcs = '''
    // === FUNCIONES DE ARCHIVOS ===
    if(!strcmp(nombre_func,"leer_archivo")){ sp(); if(*p=='(') p++; Valor ruta=expr(); sp(); if(*p==')') p++; if(ruta.tipo!=T_STR){val_free(ruta); error_suave("leer_archivo requiere string",linea_llamada);} FILE *f=fopen(ruta.str,"r"); if(!f){val_free(ruta); error_suave("archivo no encontrado",linea_llamada);} fseek(f, 0, SEEK_END); long fsize = ftell(f); fseek(f, 0, SEEK_SET); char *content = malloc(fsize + 1); fread(content, 1, fsize, f); fclose(f); content[fsize] = 0; val_free(ruta); Valor r = val_str(content); free(content); return r; }
    if(!strcmp(nombre_func,"escribir_archivo")){ sp(); if(*p=='(') p++; Valor ruta=expr(); sp(); if(*p==',') p++; Valor cont=expr(); sp(); if(*p==')') p++; if(ruta.tipo!=T_STR || cont.tipo!=T_STR){val_free(ruta); val_free(cont); error_suave("escribir_archivo requiere strings",linea_llamada);} FILE *f=fopen(ruta.str,"w"); if(!f){val_free(ruta); val_free(cont); error_suave("no se pudo crear archivo",linea_llamada);} fputs(cont.str, f); fclose(f); val_free(ruta); val_free(cont); return val_num(1); }
'''

# Insertar después de las funciones de lista
if 'if(!strcmp(nombre_func,"longitud_lista"))' in code:
    idx = code.find('if(!strcmp(nombre_func,"longitud_lista"))')
    end_idx = code.find('return val_num(len); }', idx) + len('return val_num(len); }')
    code = code[:end_idx] + '\n' + archivos_funcs + code[end_idx:]
    print("✅ Funciones de archivos agregadas")
else:
    print("❌ No se encontró longitud_lista")

with open('lg.c', 'w') as f:
    f.write(code)

print("🚀 Compilando...")
