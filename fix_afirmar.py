import subprocess

SRC = 'lg.c'
code = open(SRC, encoding='utf-8', errors='replace').read()

# 1) Agregar función afirmar() al dispatch de funciones nativas
# Buscar el lugar justo antes de "Funcion *f_user = buscar_func(nombre_func);"
afirmar_code = '''
    if(!strcmp(nombre_func,"afirmar")){
        sp(); if(*p=='(') p++;
        Valor cond = expr();
        sp();
        const char *msg = "afirmacion fallida";
        if(*p==','){
            p++; sp();
            if(*p=='"' || *p=='\\''){
                char q = *p; p++;
                char buf[512]; int i=0;
                while(*p && *p!=q && i<511) buf[i++] = *p++;
                buf[i]=0;
                if(*p==q) p++;
                msg = strdup(buf);
            }
        }
        sp(); if(*p==')') p++;
        if(!cond.num){
            fprintf(stderr, "error: %s (linea %d)\\n", msg, linea_llamada);
            exit(1);
        }
        val_free(cond);
        return val_num(1);
    }
'''

# Insertar antes de "Funcion *f_user = buscar_func"
ancla = 'Funcion *f_user = buscar_func(nombre_func);'
if afirmar_code.strip() not in code and ancla in code:
    code = code.replace(ancla, afirmar_code + '\n    ' + ancla, 1)
    print('[ok] funcion afirmar() agregada')
else:
    print('[!] no se pudo insertar afirmar()')

open(SRC, 'w', encoding='utf-8').write(code)

r = subprocess.run(['gcc','lg.c','-o','lg','-lm','-lncurses','-lcurl','-lsqlite3','-w'],
                   capture_output=True, text=True)
if r.returncode != 0:
    print('FALLO:', r.stderr[-500:])
else:
    print('[ok] compilado')
    
    # Test: afirmar() debe funcionar
    open('test_afirmar.pj', 'w').write('''
x = 5
afirmar(x == 5, "x debe ser 5")
afirmar(1 + 1 == 2, "matematica basica")
afirmar("a" < "b", "strings comparables")
afirmar(0 && 0 || 1, "precedencia correcta")
imprimir("todos los tests pasaron")
''')
    out = subprocess.run(['./lg', 'test_afirmar.pj'], capture_output=True, text=True)
    print('Test afirmar():')
    print('  stdout:', out.stdout.strip())
    print('  exit:', out.returncode)
    
    # Test: afirmar() debe fallar con mensaje claro
    open('test_afirmar_falla.pj', 'w').write('afirmar(1 == 2, "uno no es dos")\n')
    out2 = subprocess.run(['./lg', 'test_afirmar_falla.pj'], capture_output=True, text=True)
    print('Test afirmar() que falla:')
    print('  stderr:', out2.stderr.strip()[:200])
    print('  exit:', out2.returncode)
