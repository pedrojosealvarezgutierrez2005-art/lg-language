src = open('lg.c').read()
old = 'Content-Type: %s\\r\\n'
new = 'Content-Type: %s; charset=utf-8\\r\\n'

if old in src:
    src = src.replace(old, new, 1)
    open('lg.c','w').write(src)
    print("✅ Cabecera UTF-8 añadida")
else:
    print("⚠️ No encontré la cabecera. Avísame.")
