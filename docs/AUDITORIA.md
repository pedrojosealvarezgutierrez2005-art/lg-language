# Auditoria de los Niveles 6, 7 y 8 (PJScript / LG 8.0)

Fechas: 2026-12-24 (Nivel 6, Nivel 7 y Nivel 8).

## Alcance

Revision de `lg_nivel6.h`, cambios en `lg.c`, `lg_extras.h`, pruebas y
documentacion. Se comprobo que no se incrustan motores de otros lenguajes:
todo el codigo del lenguaje y de las herramientas es propio, en C o en `.pj`.

## Compilacion

- Entorno: Ubuntu 24.04, gcc, bibliotecas reales `libcurl`, `sqlite3`,
  `ncurses` y `openssl` (cabeceras y bibliotecas de desarrollo extraidas de
  los paquetes oficiales en `/tmp/lgsysroot` porque el entorno no tiene sudo).
- Orden: `make -B hosted` con rutas reales de cabeceras y bibliotecas.
- Resultado: compilacion correcta (codigo de salida 0). Avisos restantes:
  funciones estaticas sin uso en cabeceras antiguas y valores de retorno de
  `fgets` en `lg.c` (preexistentes). Sin errores en `lg_nivel6.h`.

## Pruebas ejecutadas

- `tests/run_tests.sh`: suite completa en verde (Nivel 5 y Nivel 6).
- `tests/test_crypto.c`: 46 pruebas de cripto contra OpenSSL 3.0.13 y
  RFC 8439, incluida prueba de 200 rondas aleatorias de AEAD.
- `tests/test_nivel6.pj`: 75 comprobaciones propias de biblioteca, archivos,
  formateador, paquetes, procesos, argumentos y traza.
- `tests/test_ffi.pj`: 5 comprobaciones de FFI con `libm.so.6` (Linux).
- `tests/error_pila.pj`: comprueba la pila de llamadas en errores no capturados.
- `herramientas/gestor.pj`: instalar y listar el paquete de ejemplo.
- ASAN + UBSAN: sin errores en `tests/test_nivel6.pj`, `tests/test_crypto.c`
  y `tests/test_mejoras.pj` (con `detect_leaks=0` por fugas historicas del
  interprete).

## Hallazgos y correcciones en esta fase

1. El interprete no mostraba la pila de llamadas. Se corrigio `error_suave` y
   se agrego la pila a los dos caminos de llamada de funciones de usuario.
2. El formateador agregaba una linea vacia al final. Se corrigio.
3. Las plantillas de paquetes tenian `strncpy` con posible truncamiento. Se
   cambio a `snprintf` con limite explicito.
4. Se corrigio la revision anterior de `lg_mejoras.h`: controles de memoria,
   decodificador hex local, version de paquete y vectores de cripto.

## Riesgos conocidos y pendientes

- Memoria manual (`val_free`): no hay recolector de basura. Un programa que
  crea valores grandes en un bucle puede consumir memoria.
- FFI, procesos y `borrar_archivo` son potentes y peligrosos. Usarlos solo en
  equipos propios o con autorizacion escrita.
- La VM no compila todo el lenguaje a bytecode. El interprete sigue siendo
  por lineas.
- No hay compilador a WebAssembly ni motor de navegador propio.
- No se probo en Windows, macOS ni Android en este entorno. La CI
  multiplataforma ejecuta compilacion y pruebas basicas cuando hay runner.
- No hay comprobador estatico de tipos ni JIT.
- El gestor de paquetes es local; no hay servidor de paquetes en red.

## Recomendaciones

1. Ejecutar la CI en los tres sistemas antes de publicar una version.
2. No cargar bibliotecas nativas ni ejecutar paquetes de origen desconocido.
3. Tratar `autodestruir` y `borrar_archivo` con respaldo previo.
4. Seguir usando PBKDF2-HMAC-SHA256 + ChaCha20-Poly1305 para secretos.

# Auditoria del Nivel 7 (PJScript / LG 7.0)

Fecha: 2026-12-24.

## Alcance

Revision de `lg_nivel7.h` (nuevo), cambios en `lg.c`, `Makefile`, pruebas,
herramientas y documentacion. Todo el codigo nuevo es propio, en C; no se
incrustaron motores, bibliotecas ni lenguajes de otros. Se usaron solo las
bibliotecas C estandar del sistema.

## Motores nuevos revisados

1. **Expresiones regulares**: compilacion a NFA Thompson con lista de parches y
   simulacion por conjuntos de estados. Sin retroceso, por lo que evita el
   crecimiento exponencial. Limites: 2048 estados y patron de texto. `.` no
   cruza saltos de linea. `regex_buscar` devuelve la coincidencia mas larga
   desde la posicion mas a la izquierda.
2. **Compresion LZ (formato LZL1)**: coincidencias con ventana de 4096 bytes y
   longitud maxima de 130 bytes. El descompresor valida limites de entrada,
   offsets y salida maxima de 64 MiB.
3. **Base clave-valor (formato LGKV1)**: registros con longitudes acotadas,
   validacion de cabecera y de limites al cargar, guardado con archivo temporal
   y `rename` (atomico en POSIX). Hasta 16 bases abiertas. La ruta del archivo
   temporal tiene margen suficiente para la ruta de 1023 bytes.
4. **Analizador estatico**: revisa bloques `si`, `mientras`, `para`, `intentar`,
   `funcion`, `clase` y `fin`; parentesis, corchetes y llaves; funciones
   duplicadas; condiciones vacias; tabuladores, espacios al final y lineas de
   mas de 120 caracteres. Ignora comentarios y texto entre comillas.

## Compilacion

- Ubuntu 24.04, gcc, bibliotecas reales `libcurl`, `sqlite3`, `ncurses`
  (extraidas de paquetes oficiales en `/tmp/lgsysroot`, sin sudo).
- `make -B hosted` con `-O2 -Wall -Wextra`: codigo de salida 0. Sin avisos en
  `lg_nivel7.h` ni en `lg_nivel6.h`.

## Pruebas ejecutadas

- `bash tests/run_tests.sh`: suite completa en verde (Niveles 5, 6 y 7 y
  46 pruebas de cripto). Codigo de salida 0.
- `tests/test_nivel7.pj`: 72 comprobaciones, 0 fallos, imprime `NIVEL7 OK`.
  Cubre regex (clases, cuantificadores, grupos, anclas, escapes, UTF-8),
  compresion LZ (texto, UTF-8, texto largo, archivos), KV (poner, obtener,
  actualizar, borrar, listar, volcar, persistencia tras reabrir, limpiar) y
  analizador (codigo valido, errores, avisos, bloques anidados, clases).
- `demo_nivel7.pj`: ejecuta sin errores.
- `herramientas/analizador.pj`: ejecutada sobre `demo_nivel7.pj`,
  `tests/test_nivel7.pj` y todos los `.pj` del repositorio sin fallos.
- ASAN + UBSAN (`-fsanitize=address,undefined`, `detect_leaks=0` por fugas
  historicas): sin errores en `tests/test_nivel7.pj` ni en `demo_nivel7.pj`.

## Hallazgos y correcciones en esta fase

1. La concatenacion de atomos regex devolvia el fragmento equivocado; se
   corrigio `lg7_re_concat` para conservar el estado inicial.
2. `regex_buscar` devolvia la coincidencia mas corta; se cambio a la mas larga
   desde la posicion mas a la izquierda.
3. El texto generado por el analizador podia truncar el nombre de funcion en
   el mensaje; se limito el formato con `%.60s`.
4. `kv_volcar` devolvia lista vacia ante un id invalido; se cambio a
   diccionario vacio.

## Riesgos conocidos del Nivel 7

- Regex: sin cuantificadores perezosos, sin retroreferencias, sin banderas
  (`i`, `m`, `s`), sin rangos Unicode; trabaja por bytes. Un patron muy grande
  falla con error controlado.
- LZ: el descompresor acepta hasta 64 MiB de salida; un archivo malicioso
  puede consumir CPU, aunque la ventana y la longitud estan acotadas.
- KV: guarda los valores como texto UTF-8 (sin bytes nulos); reescribe el
  archivo completo en cada cambio.
- Analizador: analisis de texto, no un comprobador de tipos ni de variables
  sin definir.
- Siguen pendientes: empaquetado final, compilador completo de todo el
  lenguaje a bytecode, WebAssembly, LSP e hilos; probar en Windows, macOS y
  Android reales. (El recolector y la VM de bytecode del Nivel 8 cubren solo
  la VM nueva; ver la auditoria del Nivel 8.)

# Auditoria del Nivel 8 (PJScript / LG 8.0)

Fecha: 2026-12-24.

## Alcance

Revision de `lg_nivel8.h` (nuevo), cambios en `lg.c`, `Makefile`, CI, pruebas
y documentacion. Todo el codigo nuevo es propio, en C; no se incrustaron
motores, bibliotecas ni lenguajes de otros. Se usaron solo las bibliotecas C
estandar del sistema y `libm`.

## Motores nuevos revisados

1. **Compilador a bytecode**: lee `.pj` por lineas, quita comentarios fuera de
   texto, separa funciones en una primera pasada y compila expresiones con
   precedencia (unario, `* / %`, `+ -`, comparaciones, `&&`, `||`), llamadas,
   listas, indices, asignaciones y bloques `si`/`sino`, `mientras`, `para`.
   Las funciones tienen parametros, variables locales (hasta 32), recursion y
   llamadas a nativas. Limites: 64 funciones, 8 parametros, 1024 constantes,
   256 globales, 65535 bytes de codigo. Errores con numero de linea.
2. **VM propia**: pila de 4096 valores, 256 marcos, 20 000 000 de pasos
   maximos, comprobacion de limites de pila, indices, saltos, constantes,
   aridad y operandos truncados. Opcodes propios con desensamblador (`--bc`)
   y ejecucion desde terminal (`--vm`).
3. **Bytecode portable `LGBYT1`**: cabecera propia, codigo, lineas, constantes,
   funciones, globales e inicio de `main` en little-endian. Al cargar se
   validan tamanos, tipos, rangos de codigo y longitudes; el hex se valida y
   se limita a 1 MiB de datos. No ejecuta bytecode arbitrario sin pasar por
   el validador y la VM.
4. **Recolector mark-sweep propio**: objetos texto, lista, funcion y modulo;
   marcas en pila, globales, tabla de modulos y modulo activo; barrido con
   lista enlazada y liberacion de memoria; umbral dinamico (minimo 64 KiB).
   La recoleccion solo se dispara al inicio del bucle de la VM, cuando todos
   los valores vivos estan en raices; durante el compilador se pausa.

## Compilacion

- Ubuntu 24.04, gcc 13.3, bibliotecas reales `libcurl`, `sqlite3`, `ncurses`
  (extraidas en `/tmp/lgsysroot`, sin sudo) y `libm`.
- `make -B hosted` con `-O2 -Wall -Wextra`: codigo de salida 0. Sin avisos en
  `lg_nivel8.h` (los avisos restantes son los historicos de `lg.c`).

## Pruebas ejecutadas

- `bash tests/run_tests.sh`: suite completa en verde (Niveles 5, 6, 7 y 8 y
  46 pruebas de cripto). Codigo de salida 0.
- `tests/test_nivel8.pj`: 56 comprobaciones, 0 fallos, imprime `NIVEL8 OK`.
  Cubre precedencia, texto, comparaciones, logica con cortocircuito,
  variables, `si`/`sino`, `mientras`, `para`, funciones recursivas (`fact`,
  `fib`), listas e indices, nativas, errores capturables de compilacion,
  ejecucion y bloque, compilacion de archivo, desensamblado, `LGBYT1`
  (guardar, cargar y ejecutar), ids invalidos y recolector GC.
- `tests/vm_programa.pj`: ejecutado con `./lg --vm` (imprime `fib(10) = 55`,
  `suma = 15`, `cuadrados = 55`) y desensamblado con `./lg --bc`.
- `demo_nivel8.pj`: ejecuta sin errores; en el bucle de 4000 iteraciones el GC
  hizo 10 recolecciones y libero 12 025 objetos; quedo con 0 objetos.
- ASAN + UBSAN (`-fsanitize=address,undefined`, `detect_leaks=0` por fugas
  historicas del interprete): 0 errores en `tests/test_nivel8.pj` y
  `demo_nivel8.pj`.

## Hallazgos y correcciones en esta fase

1. El cortocircuito `&&`/`||` hacia doble descarte del valor y vaciaba la
   pila. Se corrigio la semantica de `JF_KEEP`/`JT_KEEP`: el salto conserva el
   valor y el `POP` siguiente lo descarta cuando no se salta.
2. El acceso por indice en expresiones (`a[i]`) no existia en el compilador;
   se agrego como operacion postfija de primario.
3. El mensaje de error de ejecucion podia truncarse con aviso del compilador;
   se limito el formato con `%.*s`.
4. La tabla temporal de funciones del compilador usaba el contador de memoria
   del GC y no se descontaba; se cambio a `calloc`/`free` normales.
5. Se ajustaron las pruebas de version del Nivel 6 y 7 a `PJScript 8.0`.

## Riesgos conocidos del Nivel 8

- En la primera version del Nivel 8 la VM no soportaba clases, `intentar`,
  `importar`, `leer`, diccionarios, `sino si` ni acceso a objetos. La seccion
  "Ampliacion del Nivel 8" al final describe el estado vigente.
- El recolector es de detencion del mundo, de un solo hilo y solo para los
  objetos de la VM. El interprete por lineas sigue usando `val_free` manual.
- El bytecode `LGBYT1` no tiene firma ni suma de control; se valida la
  estructura, pero no se autentica el origen. No ejecutar bytecode de fuentes
  no confiables.
- Los errores de compilacion dentro de `vm_evaluar` dejan el modulo a medias
  como basura hasta la siguiente recoleccion; no hay fuga permanente.
- Sin JIT, sin WebAssembly y sin LSP; no se probo en Windows, macOS ni Android
  reales en este entorno (solo CI configurada).

## Recomendaciones

1. Ejecutar la CI en Linux, macOS y Windows antes de publicar una version.
2. No ejecutar bytecode `LGBYT1` ni `.pj` de origen desconocido.
3. Usar `vm_liberar` en programas largos que compilan muchos modulos.
4. Las ampliaciones de clases, diccionarios, `intentar` y `sino si` ya estan
   hechas (ver la seccion siguiente). Queda pendiente la VM propia del
   interprete por lineas y compilar `importar`/`leer`.

# Ampliacion del Nivel 8 (clases, diccionarios, intentar/capturar y sino si)

Fecha: 2026-12-24.

## Alcance

Revision de `lg_nivel8.h` (ampliado), pruebas nuevas, demo, CI y documentacion.
Todo el codigo nuevo es propio, en C; no se incrustaron motores, bibliotecas ni
lenguajes de otros. Se usaron solo las bibliotecas C estandar del sistema y
`libm`.

## Motores ampliados revisados

1. **Clases con metodos**: primera pasada que registra clases (hasta 32) y sus
   metodos (hasta 32 por clase) como funciones con nombre calificado
   `Clase.metodo` (maximo 31 caracteres). En un metodo, `esto` es el local 0 y
   los parametros siguen despues. Opcodes nuevos: `NUEVO` (crea la instancia y
   llama a `crear` si existe), `METODO` (busca el metodo en la clase y abre
   marco), `PROPIEDAD_GET` y `PROPIEDAD_SET` (campos de instancia o claves de
   diccionario). El marco del constructor lleva una marca para que `RETURN`
   devuelva la instancia y no el valor de `crear`.
2. **Diccionarios**: literales `{"clave": valor}`, lectura y escritura con
   indice o con punto, claves convertidas a texto, `para ... en` recorre claves
   con el opcode `ITERAR`, igualdad por claves y valores, `longitud`, `tipo_de`,
   `tiene_clave` y `claves`. Los diccionarios y las instancias son objetos del
   recolector (se marcan sus claves, valores, clase y campos).
3. **`intentar`/`capturar`**: opcodes `TRY` (guarda pila, marcos, ip y destino
   de captura en una pila de manejadores de hasta 16 niveles) y `FIN_TRY`.
   `lg8_vm_error` usa `setjmp`/`longjmp` para saltar al manejador mas cercano,
   restaurar pila y marcos y dejar el texto del error en la pila; el codigo
   compilado lo guarda en la variable `error` y ejecuta el bloque `capturar`.
   `RETURN` restaura la profundidad de manejadores del marco llamador.
4. **`sino si`**: el compilador de `si` recorre todas las ramas de una cadena
   (`si`, `sino si`, ..., `sino`) con un solo `fin`, emite un salto condicional
   por rama y salta al final al terminar cada cuerpo.
5. **Bytecode `LGBYT1`**: se agrego al final una tabla opcional de clases
   (nombre, metodos e indice de funcion). El cargador la lee solo si quedan
   bytes; los bytecode anteriores sin esa tabla siguen cargando. Se validan
   tamanos, nombres e indices.

## Hallazgos y correcciones en esta fase

1. Los `intentar` anidados fallaban: el destino de captura se guardaba en una
   variable local compartida por las llamadas a `setjmp` del bucle de la VM y
   el `longjmp` externo restauraba el valor equivocado. Se guardo el destino
   dentro de la entrada del manejador (`try_info`) y se restaura por indice.
2. La asignacion `esto.campo[indice] = valor` no se compilaba y dejaba el `=`
   como texto sobrante. Se agrego al compilador de sentencias, al igual que
   `esto.campo = valor`.
3. El opcode `LONGITUD` solo aceptaba listas y texto, por lo que `para` sobre
   un diccionario fallaba. Se amplio a diccionarios e instancias, igual que la
   nativa `longitud`.
4. El nombre calificado de metodo se copiaba a un campo de 32 bytes y el
   compilador avisaba de truncamiento. Se valida la longitud (max 31) y se
   informa un error de compilacion claro.
5. Las pruebas de desensamblado asumian que `regex_buscar` devuelve un elemento
   por coincidencia; en realidad devuelve el par `[inicio, fin]`. Se ajustaron
   las comprobaciones a la semantica real de la nativa.

## Pruebas ejecutadas

- `bash tests/run_tests.sh`: suite completa en verde (Niveles 5, 6, 7, 8 y 8
   ampliado, y 46 pruebas de cripto). Codigo de salida 0.
- `tests/test_nivel8.pj`: 56 comprobaciones, 0 fallos, imprime `NIVEL8 OK`
   (sin regresiones).
- `tests/test_nivel8_extra.pj`: 59 comprobaciones, 0 fallos, imprime
   `NIVEL8 AMPLIADO OK`. Cubre cadenas `sino si`, `si` anidado, `intentar` y
   `capturar` (division por cero, error en funcion, bloque normal, anidados,
   error en `capturar` que sube al externo, `retornar` dentro de `intentar`,
   errores de compilacion), diccionarios (literal, indices, punto, anidados,
   `para`, igualdad, `tiene_clave`, `claves`, claves numericas y errores),
   clases (constructor `crear`, metodos con y sin argumentos, recursion,
   instancias independientes, campos, metodos en sentencia, objetos en listas,
   clase sin `crear`, errores de clase/metodo/propiedad/aridad), bytecode con
   clases (compilar, `vm_info`, desensamblar, guardar/cargar hex y ejecutar) y
   recolector con diccionarios e instancias.
- `tests/vm_objetos.pj`: ejecutado con `./lg --vm` (imprime `saldo = 120`,
   `movimientos = {ingresos: 1, gastos: 1}`, `error capturado: ...` y las ramas
   `sino si`); `./lg --bc` muestra `NUEVO`, `METODO`, `PROPIEDAD_SET`, `DICT` y
   `FIN_TRY`.
- `demo_nivel8.pj`: ejecuta sin errores; la seccion nueva imprime
   `120 holgada {ingresos: 1, gastos: 0}` y `capturado 1`; el bucle GC mantiene
   10 recolecciones, 12 025 objetos liberados y 0 objetos al final.
- Compilacion `make -B hosted` con gcc `-O2 -Wall -Wextra`: codigo de salida 0
  y sin avisos en `lg_nivel8.h`.
- ASAN + UBSAN (`-fsanitize=address,undefined`, `detect_leaks=0` por fugas
  historicas del interprete): 0 errores en `tests/test_nivel8.pj`,
   `tests/test_nivel8_extra.pj`, `demo_nivel8.pj`, `tests/vm_programa.pj`,
   `./lg --vm tests/vm_objetos.pj` y `./lg --bc tests/vm_objetos.pj`.

## Riesgos conocidos tras la ampliacion

- La VM sigue sin compilar `importar` ni `leer`, ni clases o funciones
  anidadas; la asignacion con punto no encadena (`a.b.c = v` no esta soportado)
  y las claves de diccionario se comparan como texto.
- `intentar`/`capturar` usa `setjmp`/`longjmp` y no tiene `finally`; los errores
  capturados dejan el mensaje completo con numero de linea en `error`.
- El bytecode `LGBYT1` (con la tabla opcional de clases) no tiene firma ni suma
  de control; se valida la estructura, pero no se autentica el origen. No
  ejecutar bytecode de fuentes no confiables.
- El recolector es de detencion del mundo, de un solo hilo y solo para los
  objetos de la VM. El interprete por lineas sigue usando `val_free` manual.
- Sin JIT, sin WebAssembly y sin LSP; no se probo en Windows, macOS ni Android
  reales en este entorno (solo CI configurada).

## Recomendaciones

1. Ejecutar la CI en Linux, macOS y Windows antes de publicar una version.
2. No ejecutar bytecode `LGBYT1` ni `.pj` de origen desconocido.
3. Usar `vm_liberar` en programas largos que compilan muchos modulos.
4. Proximas ampliaciones naturales: compilar `importar`/`leer`, VM propia del
   interprete por lineas, JIT o WebAssembly y LSP.

# Auditoria del Nivel 9 (PJScript / LG 9.0)

Fechas: 2026-12-24 (Nivel 9: pipelines `|>` y ADN nativo).

## Alcance

Revision de `lg_nivel9.h` (nuevo), cambios en `lg.c`, `lg_mejoras.h`,
`lg_nivel6.h`, `lg_extras.h` y `lg_nivel8.h`, pruebas, CI y documentacion. Se
comprobo que no se incrustan motores de otros lenguajes: todo el codigo nuevo es
propio, en C, y solo usa las bibliotecas C del sistema ya presentes.

## Diseno implementado

- **Pipelines en el interprete base:** la funcion `expr()` original se renombro a
  `expr_sin_pipe()` y se agrego una envoltura `expr()` que procesa `|>` en
  bucle. La etapa se analiza en `lg9_pipeline_etapa`: nombre de funcion,
  parentesis opcionales y argumentos extra. El valor izquierdo se guarda en la
  variable temporal `__lg_pipe`, se arma la llamada sintetica
  `( __lg_pipe, args )`, se ejecuta con `llamar_funcion` y se restaura el
  puntero real `p`. El valor izquierdo original se libera con `val_free` tras la
  etapa. Funciona con funciones propias y nativas, con pipelines anidados en
  argumentos y dentro del cuerpo de una funcion.
- **Pipelines en la VM:** en `lg_nivel8.h` se renombro el parser de `||` a
  `lg8_p_logica` y se agrego un envoltorio `lg8_p_or` que reconoce `|>` tras la
  expresion logica, lee el nombre y los argumentos de la etapa con
  `lg8_p_argumentos` y emite `LG8_OP_LLAMA` con `argc = nargs + 1` (el valor de
  la izquierda ya esta en la pila como primer argumento). Se rechazan etapas de
  mas de 254 argumentos extra.
- **ADN nativo:** se agrego `T_ADN` al enum `Tipo`. `val_copy` duplica las
  bases, `val_free` las libera, `comparar_valores`/`cmp_val` comparan como
  texto, `es_cierto` usa la longitud, `imprimir_valor` muestra la secuencia,
  `lg_mj_texto`/`a_cadena` la convierten y `lg_n6_tipo_nombre` devuelve
  `"adn"`. `lg_wipe_valor` borra tambien el texto ADN.
- **Nativas ADN:** `secuencia_adn`, `es_adn`, `longitud_bases`, `transcribir`,
  `codones`, `traducir`, `proteina` y `mutar`. El analizador
  `lg9_parse_args` acepta etiquetas `nombre: valor` sin romper argumentos
  posicionales; `mutar` acepta posicion/base en cualquier orden y valida entero
  0-based, rango, base A/C/G/T (normaliza minusculas). La traduccion usa una
  tabla de 64 codones (A=0, C=1, G=2, T=3) y se detiene en el primer codon de
  parada. Los errores se emiten con `error_suave` y son capturables.
- **Version:** `version()` y `./lg --version` devuelven `PJScript 10.0`; se
  actualizaron las pruebas de version de los Niveles 6, 7 y 8 y `demo_nivel8.pj`.

## Hallazgos y correcciones en esta fase

1. La prueba de desigualdad de ADN llamaba a `verificar(expr, 0, ...)`; la
   nativa `verificar` recibe una condicion booleana, no una comparacion contra
   0. Se corrigio a `verificar(adn != secuencia_adn("ATG"), ...)`.
2. El envoltorio `expr()` no liberaba el valor izquierdo original al reemplazarlo
   por el resultado de la etapa; se agrego `val_free(tmp)` para evitar
   acumulacion de copias en cadenas largas.
3. Un pipeline anidado en argumentos (`5 |> sumar(3 |> doble())`) reutiliza la
   variable temporal `__lg_pipe`; se verifico que es seguro porque el argumento
   0 se consume antes de evaluar el resto y se probo en base y en la VM.
4. El reescaneo de argumentos de la etapa cuenta parentesis anidados y comillas
   para copiar el texto exacto de los argumentos; se probo con argumentos
   compuestos y con funciones de usuario.
5. Las nativas ADN no se implementaron en la VM para no mezclar dos motores de
   ejecucion en esta fase; se documento como limite honesto y las pruebas de
   pipeline en la VM usan funciones propias definidas en el modulo.

## Pruebas ejecutadas

- `tests/test_nivel9.pj`: 61 comprobaciones, 0 fallos, imprime `NIVEL9 OK`.
  Cubre pipelines base (simple, encadenado, con argumentos, precedencia,
  anidado en argumento, con nativa `ordenar`, con nativas ADN, dentro de funcion
  y errores capturables), pipelines en la VM (cadena, argumentos, anidado y
  error capturable), tipo ADN (tipo, mayusculas, igualdad, ADN vacio),
  transcripcion, codones, traduccion (ADN, ARN, parada, sin parada, tabla),
  mutacion (con nombre, posicional, orden libre, minusculas, inmutabilidad) y
  14 errores ADN capturables (base invalida, posicion fuera de rango, negativa,
  no entera, argumentos faltantes/desconocidos y tipos incorrectos).
- `./lg demo_nivel9.pj`: ejecuta sin errores; imprime `Pipeline numerico: 13`,
  `ARN: UACCGGUAACAUUACCCGGCGACU`, `Proteina: MAIVMGR`, `Original intacto: 1`
  y `Error capturado: 1`.
- `bash tests/run_tests.sh`: suite completa en verde (Niveles 5, 6, 7, 8, 8
  ampliado, 9 y 46 pruebas de cripto). Codigo de salida 0.
- Compilacion `make -B hosted` con gcc `-O2 -Wall -Wextra`: codigo de salida 0 y
  sin avisos en `lg_nivel9.h`.
- ASAN + UBSAN (`-fsanitize=address,undefined`, `detect_leaks=0` por fugas
  historicas del interprete): 0 errores en `tests/test_nivel9.pj`,
  `demo_nivel9.pj` y un programa de pipelines en la VM.

## Riesgos conocidos del Nivel 9

- `|>` tiene precedencia mas baja que `||`; `a |> f() || b` no se interpreta
  como `(a |> f()) || b`. Usar parentesis al mezclarlo con logica.
- Los argumentos con nombre (`posicion:`, `base:`) solo los entiende el
  despachador ADN del Nivel 9; otras funciones nativas siguen aceptando solo
  argumentos posicionales.
- El ADN se limita a 1 000 000 de bases por secuencia; `secuencia_adn` rechaza
  cualquier caracter que no sea A, C, G o T (no admite espacios ni `U`).
- `traducir` usa la tabla estandar y no modela marcos de lectura alternativos,
  intrones ni modificaciones post-traduccionales.
- Las nativas ADN no estan en la VM; `--vm`/`--bc` solo admite pipelines sobre
  funciones del modulo y nativas de la VM.
- La variable temporal `__lg_pipe` queda en el ambito actual tras un pipeline;
  no se documenta como parte de la API y no debe usarse en programas.

## Recomendaciones

1. Ejecutar la CI multiplataforma antes de publicar la version 9.0.
2. Usar parentesis al combinar pipelines con `&&`, `||` o comparaciones.
3. Si se necesita ADN en la VM, portar las nativas ADN como funciones nativas
   de la VM en una fase posterior.

# Auditoria del Nivel 10 (PJScript / LG 10.0)

Fechas: 2026-12-24 (Nivel 10: memoria viva, cuantica, multi-realidad,
reversible, fisica nativa y aprendizaje local).

## Alcance

Revision de `lg_nivel10.h` (nuevo), cambios en `lg.c`, `Makefile`, CI,
pruebas y documentacion. Todo el codigo nuevo es propio, en C, y solo usa las
bibliotecas C del sistema ya presentes (`libcurl`, `sqlite3`, `ncurses`,
`libm`).

## Diseno implementado

- **Memoria viva:** `dato_vivo` crea un dato con sensibilidad, politica y
  vida. `vivo_leer`, `vivo_estado`, `vivo_optimizar`, `vivo_validar`,
  `vivo_cerrar`, `vivo_gc` y `vivo_activos` gestionan su ciclo. Los datos
  pueden comprimirse con LZ propio y cifrarse con ChaCha20-Poly1305 propio.
  `vivo_estado` informa fase, bytes y huella SHA-256.
- **Cuantica:** `qubit_backend` expone el contrato QPU (simulado, hasta 10
  qubits). `qubit_amplitud` devuelve real, imag, probabilidad y backend.
  `qubit_teleportar` simula el protocolo con medicion y correcciones X/Z.
- **Multi-realidad:** `realidades` lista CPU, GPU, QPU simulada, borde y nube.
  `realidad_actual`, `realidad_disponible`, `planificar_realidad` y
  `ejecutar_politica` planifican y ejecutan funciones nativas o propias sobre
  la realidad elegida (CPU nativa o simulador cuantico).
- **Reversible:** `reversible_iniciar`, `reversible_guardar`,
  `reversible_deshacer`, `reversible_historial`, `reversible_pendientes` y
  `reversible_limpiar` mantienen un journal de valores anteriores.
- **Fisica nativa:** `cuerpo`, `campo_gravitatorio`, `campo_termico`,
  `integrar` (Euler/Verlet), `energia_total`, `factor_gamma`,
  `tiempo_propio`, `observador_relativo`, `velocidad_luz` y `entropia`.
- **Aprendizaje local:** `aprender`, `sugerencias`, `aprender_estilo`,
  `perfil_aprender`, `aprender_borrar`, `aprender_guardar` y
  `aprender_cargar` guardan patrones y sugerencias en memoria y en archivo.
- **Version:** `version()` y `./lg --version` devuelven `PJScript 10.0`.

## Pruebas

- `tests/test_nivel10.pj`: 44 pruebas, 0 fallos.
- `demo_nivel10.pj`: demostracion completa.
- Suite `tests/run_tests.sh` en verde, incluyendo Nivel 10.
- Compilacion con ASAN/UBSAN sin errores.

## Riesgos conocidos del Nivel 10

- La cuantica es simulada (hasta 10 qubits); no hay hardware QPU real.
- Multi-realidad solo planifica; la ejecucion real sigue siendo CPU nativa,
  con QPU simulada disponible.
- El aprendizaje local no envia datos fuera del proceso.

# Unificacion interprete/VM (PJScript 10.0)

Fecha: 2026-12-24.

## Alcance

Se unifico la runtime del interprete por lineas y la VM de bytecode mediante un
puente (`lg8_bridge_interprete` en `lg_nivel8.h`). Cuando la VM encuentra una
funcion nativa desconocida, delega la llamada a `llamar_funcion` del interprete,
convirtiendo valores `Lg8Valor` <-> `Valor` en ambos sentidos y capturando
errores con `setjmp`/`longjmp`. Esto hace disponibles bajo `--vm` y `--bc` las
funciones de Nivel 9 (ADN, pipelines) y Nivel 10 (memoria viva, cuantica,
multi-realidad, reversible, fisica, aprendizaje).

## Cambios

- `lg_nivel8.h`: nuevo tipo de objeto `LG8_OBJ_ADN` (texto ADN) con helpers
  `lg8_es_adn` y `lg8_nuevo_adn`; `lg8_fmt_valor`, `lg8_igual` y `tipo_de`
  lo tratan como `"adn"`.
- `lg8_nativa` recibe ahora el numero de linea y, al final, intenta el puente
  antes de declarar la funcion como no definida.
- `lg8_bridge_interprete` serializa los argumentos a una llamada fuente
  (`nombre(arg, ...)`), reutilizando el parser del interprete; los ADN se
  serializan como `secuencia_adn("...")` para conservar el tipo.
- `Makefile`/CI sin cambios de dependencias.

## Pruebas

- `tests/test_vm_unificacion.pj`: 10 comprobaciones, 0 fallos, bajo `--vm`.
- `./lg --bc tests/test_vm_unificacion.pj` produce bytecode valido con `LLAMA`.
- Suite completa `tests/run_tests.sh` en verde, incluyendo el nuevo bloque VM.

## Riesgos conocidos

- El puente es de detencion del mundo y convierte valores; los estados
  mutables del interprete (variables globales, funciones de usuario) no se
  comparten con la VM, que tiene su propia tabla de globales y funciones.
- Los argumentos con nombre (`masa:`, `posicion:`) no se compilan en la VM;
  usar forma posicional, que todas las funciones de Nivel 10 aceptan.
- La cuantica sigue siendo simulada (hasta 10 qubits); multi-realidad sigue
  siendo planificacion.

# LSP minimo (PJScript 10.0)

Fecha: 2026-12-24.

## Alcance

Servidor Language Server Protocol minimo en `lg_lsp.h`, ejecutable con
`./lg --lsp` (JSON-RPC por stdin/stdout). Reutiliza el analizador estatico
de Nivel 7 para publicar diagnosticos, mas completions basicos, hover y
shutdown/exit.

## Pruebas

- Smoke test en `tests/run_tests.sh`: inicializa, abre documento, recibe
  `publishDiagnostics` y cierra. Resultado: LSP OK.
- Build con ASAN/UBSAN sin errores.

# Estado final (PJScript 10.0)

## Completado en esta iteracion
- Unificacion interprete/VM (--vm, --bc) con puente lg8_bridge_interprete.
- Servidor LSP minimo (--lsp).
- Depurador interactivo para la VM (--dbg).
- Inferencia de tipos simple en el analizador estatico.

## Pendientes (requieren refactor mayor o toolchain no disponible)
- GC para el interprete por lineas: requeriria rastrear todas las
  asignaciones de Valor; el VM ya tiene mark-sweep.
- Concurrencia real con hilos: el interprete comparte estado global;
  la concurrencia por procesos ya existe (proceso_lanzar/esperar).
- WebAssembly y JIT: no hay emcc/clang-wasm en el entorno de build.
- Registro de paquetes en red: http_post ya permite subir; falta servidor.

# Cierre del proyecto (PJScript 10.0)

## Entregado
- Niveles 6 a 10 completos y publicados.
- Unificacion interprete/VM (--vm, --bc) con puente.
- Servidor LSP minimo (--lsp).
- Depurador interactivo VM (--dbg).
- Inferencia de tipos simple.
- Concurrencia por procesos (paralelo).
- Suite de pruebas y CI multiplataforma.

## No entregado (bloqueado)
- GC del interprete por lineas: requiere rastrear todas las asignaciones
  de Valor; el VM ya tiene mark-sweep propio.
- WebAssembly y JIT: no hay emcc/clang-wasm en el entorno; apt sin permisos.
- Servidor de registro de paquetes: http_post ya permite subir; falta el
  servicio (fuera de este repositorio).

El lenguaje queda funcional, probado y documentado en su alcance actual.

# Actualizacion (Fase 1-3)

## Fase 1: Estabilizar la base
- Paso 1.1: dynamic arrays (lg_dynarray.h), integrado en funcs[MAXF].
- Paso 1.2: GC mark-and-sweep ligero (lg_gc.h), integrado en val_str/val_lista/val_dict/val_copy.
- Paso 1.3: build ASAN/UBSAN sin errores; suite en verde.

## Fase 2: Separar Parser de Ejecutor
- Lexer, AST y parser recursivo descendente en lg_ast.h.
- Evaluador de AST (tree-walking) con --ast.
- Prueba --ast ejecuta arithmetic, si, mientras, para, imprimir.

## Fase 3: Bytecode
- Ya existente: lg8_compilar (lg_nivel8.h) compila fuente a bytecode y VM lo ejecuta (--bc, --vm).

## Bloqueado (sin cambios)
- WebAssembly y JIT: sin emcc/clang-wasm.
- Servidor de registro de paquetes: fuera del repo.
