src = open('lg.c').read()
# Reemplazar el límite de 512 por 16384
old = 'char b[512]; while(n<MAXL&&fgets(b,512,f))'
new = 'char b[16384]; while(n<MAXL&&fgets(b,16384,f))'

if old in src:
    src = src.replace(old, new, 1)
    open('lg.c','w').write(src)
    print("✅ Límite de línea aumentado a 16384 caracteres")
else:
    print("⚠️ No se encontró el límite. Buscando alternativas...")
    # Por si acaso cambió un poco la sintaxis
    src = src.replace('char b[512];', 'char b[16384];')
    src = src.replace('fgets(b,512,', 'fgets(b,16384,')
    open('lg.c','w').write(src)
    print("✅ Límite forzado")
