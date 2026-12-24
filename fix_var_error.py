import subprocess

SRC = 'lg.c'
code = open(SRC, encoding='utf-8', errors='replace').read()

# Patrón exacto en atomo(): cuando no encuentra la variable, la crea con valor 0
# Queremos que en vez de crearla, dé error
old = 'Variable *v=buscar_var(s); if(!v) v=crear_var(s); Valor base = val_copy(v->val);'
new = 'Variable *v=buscar_var(s); if(!v){ error_suave("variable no definida", linea_actual); return val_num(0); } Valor base = val_copy(v->val);'

if old in code:
    code = code.replace(old, new, 1)
    print('[ok] variable inexistente ahora da error')
else:
    print('[!] patron no encontrado, buscando variantes...')
    # Buscar fragmentos cercanos para diagnosticar
    if 'buscar_var(s)' in code:
        print('  -> buscar_var(s) SÍ está')
    if 'crear_var(s)' in code:
        print('  -> crear_var(s) SÍ está')
    # Mostrar contexto
    idx = code.find('buscar_var(s)')
    if idx > 0:
        print('  Contexto:', repr(code[idx:idx+80]))

open(SRC, 'w', encoding='utf-8').write(code)

r = subprocess.run(['gcc','lg.c','-o','lg','-lm','-lncurses','-lcurl','-lsqlite3','-w'], capture_output=True, text=True)
if r.returncode != 0:
    print('FALLO:', r.stderr[-500:])
else:
    print('[ok] compilado')
    
    # Test 1: variable inexistente debe dar error
    open('test_error.pj', 'w').write('imprimir(xyz)\n')
    out = subprocess.run(['./lg', 'test_error.pj'], capture_output=True, text=True)
    print('Test var inexistente:')
    print('  stdout:', repr(out.stdout.strip()))
    print('  stderr:', repr(out.stderr.strip()[:200]))
    print('  exit:', out.returncode)
    
    # Test 2: el test original debe seguir funcionando
    open('test.pj', 'w').write('''x = 5
funcion f(x)
  retornar x + 1
fin
imprimir(f(100))
imprimir(x)
''')
    out2 = subprocess.run(['./lg', 'test.pj'], capture_output=True, text=True)
    lineas = [l.strip() for l in out2.stdout.splitlines() if l.strip()]
    print('Test original:', lineas)
    print('OK' if lineas == ['101', '5'] else 'FALLO')
