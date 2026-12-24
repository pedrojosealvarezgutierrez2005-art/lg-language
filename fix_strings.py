src = open('lg.c').read()
# Aumentar el buffer de lectura de strings de 1024 a 16384
old1 = 'char buf[1024]; leer_string(buf,1024,q);'
new1 = 'char buf[16384]; leer_string(buf,16384,q);'

# También el buffer de claves de diccionarios (por si acaso)
old2 = 'char clave[256]; leer_string(clave,256,q);'
new2 = 'char clave[1024]; leer_string(clave,1024,q);'

if old1 in src:
    src = src.replace(old1, new1)
    print("✅ Strings aumentados a 16K")
else:
    print("⚠️ No se encontró el string exacto, forzando...")
    src = src.replace('char buf[1024]; leer_string(buf,1024,q);', 'char buf[16384]; leer_string(buf,16384,q);')

if old2 in src:
    src = src.replace(old2, new2)
    print("✅ Claves de diccionario aumentadas a 1K")

open('lg.c','w').write(src)
