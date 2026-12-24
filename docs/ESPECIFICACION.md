# Especificacion del lenguaje PJScript / LG (version 8.0)

Este documento describe el lenguaje que implementa `lg.c` y sus cabeceras.
Todos los motores son propios, escritos en C. El interprete no carga ni
ejecuta Python, JavaScript, Lua ni otro lenguaje dentro de si mismo.
El codigo fuente se guarda en archivos de texto `.pj`.

## 1. Estructura de un programa

Un programa es una lista de lineas. Cada linea es una instruccion o un
comentario. Los comentarios empiezan con `#`. Las lineas vacias se ignoran.
Los bloques usan palabras clave y terminan con `fin`.

```
programa   := linea*
linea      := comentario | asignacion | instruccion | bloque | funcion | clase
bloque     := "si" expr NL linea* ("sino" NL linea*)? "fin"
            | "mientras" expr NL linea* "fin"
            | "para" nombre "en" expr NL linea* "fin"
            | "intentar" NL linea* ("capturar" NL linea*)? "fin"
funcion    := "funcion" nombre "(" parametros? ")" NL linea* "fin"
clase      := "clase" nombre NL (funcion)* "fin"
```

## 2. Tipos de datos

- Numero: valor de coma flotante de doble precision (`double`).
- Texto: cadena UTF-8. Usa comillas dobles o simples. Escapes: `\n`, `\t`, `\r`, `\\`, `\"`, `\'`.
- Lista: arreglo ordenado de valores. Literal: `[1, 2, 3]`.
- Diccionario: pares clave (texto) y valor. Se crea con JSON o con funciones.
- Matriz: estructura de filas y columnas con numeros (`crear_matriz`, etc.).
- Archivo, SQL, objeto, escena y nodo: tipos internos de las funciones nativas.

`tipo_de(valor)` devuelve el nombre del tipo: `numero`, `texto`, `lista`,
`diccionario`, `matriz`, `archivo`, `sql`, `objeto`, `escena` o `nodo`.

## 3. Operadores y expresiones

- Aritmeticos: `+`, `-`, `*`, `/`, `%`, potencia segun el parser.
- Comparacion: `==`, `!=`, `<`, `>`, `<=`, `>=`.
- Logicos: `y`, `&&`, `o`, `||`, `no`, `!`.
- `+` concatena textos y suma numeros.
- Acceso a listas y diccionarios: `variable[indice]` o `variable["clave"]`.
- Acceso a modulos, objetos y metodos: `objeto.campo`, `objeto.metodo(args)`.
- Crear objeto: `nuevo Clase(args)`.

## 4. Instrucciones

- Asignacion: `nombre = expresion`.
- Imprimir: `imprimir expr...` o `imprimir(expr...)`.
- Leer: `leer nombre` lee una linea de la entrada estandar.
- Retorno: `retornar expr`.
- Importar: `importar "archivo.pj"` ejecuta un modulo.
- Funciones: `funcion nombre(a, b)` ... `retornar` ... `fin`.
- Clases: `clase Nombre` con metodos `funcion` y acceso con `esto`.
- Errores: `intentar` ... `capturar` ... `fin`. En `capturar`, la variable
  `error` contiene el texto del error.

## 5. Errores y diagnostico

- `error_suave(mensaje, linea)` lanza un error capturable dentro de `intentar`.
- Fuera de `intentar`, el interprete imprime `error (linea N): mensaje` y
  muestra la pila de llamadas: `en funcion (llamada en linea N)`.
- Traza de ejecucion: `traza(1)` la activa y `traza(0)` la apaga. La variable
  de entorno `LG_TRAZA=1` la activa al inicio. Cada linea ejecutada se muestra
  en la salida de errores con el formato `[traza] archivo:linea | codigo`.
- `argumentos()` devuelve la lista de argumentos del proceso.
  `argumento(n)` devuelve el argumento `n`.

## 6. Modulos y paquetes propios

`importar "ruta.pj"` carga un archivo del sistema.

El gestor de paquetes usa el formato propio `LGPAQUETE 1`:

```
LGPAQUETE 1
nombre: ejemplo_saludo
version: 1.0.0
--- archivo: principal.pj ---
funcion saludar(nombre)
    retornar "Hola, " + nombre
fin
```

Funciones:

- `paquete_instalar("archivo.lgpkg")` instala en `$HOME/.lg/paquetes/<nombre>/`.
- `paquete_listar()` devuelve la lista de paquetes instalados.
- `paquete_importar("nombre")` carga `principal.pj` del paquete.

Herramienta de linea de ordenes escrita en PJScript:
`herramientas/gestor.pj` con las ordenes `instalar`, `listar` e `importar`.

## 7. Biblioteca estandar

Las funciones nativas viven en tres modulos propios:

- `lg_extras.h`: revision, plataforma, seguridad, cuantica, musica,
  autodestruccion y llaves.
- `lg_mejoras.h` + `lg_crypto.h`: texto, listas, numeros, entrada, tiempo y
  cifrado autenticado PBKDF2-HMAC-SHA256 + ChaCha20-Poly1305.
- `lg_nivel6.h`: biblioteca ampliada, archivos, rutas, pruebas, formateador,
  paquetes, FFI, procesos y trazas.

Funciones del Nivel 6 por grupo:

- Tipos y listas: `tipo_de`, `es_numero`, `es_texto`, `es_lista`, `es_dict`,
  `es_matriz`, `contar`, `primero`, `ultimo`, `aplanar`, `rebanar`, `indice`,
  `insertar`, `quitar`, `concatenar`, `clonar`, `valores`, `tiene_clave`, `unica`.
- Texto: `capitalizar`, `separar`, `contar_ocurrencias`, `coincide` (comodines
  propios `*` y `?`), `codigo_caracter`, `caracter_de`, `solo_espacios`.
- Matematicas: `aseno`, `acoseno`, `atano`, `atan2`, `log10`, `log2`,
  `raiz_cubica`, `signo`, `limitar`, `truncar`, `mcd`, `mcm`, `factorial`,
  `es_primo`, `promedio`, `mediana`, `desviacion`, `pi`, `e`, `grado_a_radian`,
  `radian_a_grado`, `aleatorio_seguro`.
- Archivos y rutas: `leer_texto`, `guardar_texto`, `anexar_texto`,
  `existe_archivo`, `tamano_archivo`, `borrar_archivo`, `listar_archivos`,
  `crear_carpeta`, `ruta_unir`, `ruta_actual`.
- Tiempo: `dormir`, `fecha_formato`.
- Pruebas propias: `prueba_iniciar`, `verificar`, `verificar_igual`,
  `verificar_distinto`, `prueba_resumen`.
- Formateador: `formatear_texto`, `formatear_archivo` (guarda respaldo `.bak`).
- Paquetes: `paquete_instalar`, `paquete_listar`, `paquete_importar`.
- FFI nativa: `nativa_cargar`, `nativa_cerrar`, `nativa_existe`,
  `nativa_llamar_real`, `nativa_llamar_entero`. Usa `dlopen` en POSIX y
  `LoadLibrary` en Windows. Solo para bibliotecas propias o autorizadas.
- Procesos: `proceso_lanzar`, `proceso_esperar`, `proceso_terminar`. Ejecutan
  otra copia de este interprete con `fork`/`exec` (POSIX).
- Diagnostico: `traza`, `argumentos`, `argumento`, `version`.

## 7.5 Nivel 7: motores propios nuevos

- Expresiones regulares (NFA Thompson, sin retroceso): `regex_coincide`,
  `regex_buscar`, `regex_todos`, `regex_reemplazar`. Sintaxis: literal, `.`,
  `* + ?`, `|`, grupos `(...)`, clases `[abc] [^abc] [a-z]`, `\d \D \w \W \s \S`,
  `\n \t \r`, escapes y anclas `^ $`. `.` no cruza saltos de linea.
  `regex_buscar` devuelve la coincidencia mas larga desde la posicion mas a la izquierda.
- Compresion LZ propia, formato `LZL1`: control 0 = fin; 1..127 = literales;
  128..255 = coincidencia (longitud = control - 128 + 3, offset de 2 bytes
  big-endian). `comprimir_texto` y `descomprimir_texto` usan hex;
  `comprimir_archivo` y `descomprimir_archivo` usan bytes.
- Base clave-valor propia, formato `LGKV1`: cabecera `LGKV1` y registros
  `[u32 largo_clave][u32 largo_valor][clave][valor]` little-endian. Se guarda
  con archivo temporal y `rename`. Funciones: `kv_abrir`, `kv_cerrar`, `kv_poner`,
  `kv_obtener`, `kv_existe`, `kv_borrar`, `kv_listar`, `kv_contar`, `kv_limpiar`,
  `kv_volcar`. Hasta 16 bases abiertas a la vez.
- Analizador estatico propio: `analizar_texto`, `analizar_archivo`. Devuelve
  diccionario con `ok`, `lineas`, `funciones`, `errores`, `avisos`.
  Revisa bloques (`si`, `mientras`, `para`, `funcion`, `clase`, `intentar`, `fin`),
  parentesis y corchetes, funciones duplicadas, condiciones vacias y estilo.

## 7.6 Nivel 8: compilador a bytecode, VM y recolector

- Compilador propio de `.pj` a bytecode (`lg_nivel8.h`): lineas, expresiones,
  asignaciones, listas, diccionarios (`{"clave": valor}`, indices, acceso con
  punto), bloques `si`/`sino`/`sino si`, `mientras`, `para ... en` (listas y
  claves de diccionario), `intentar`/`capturar`, `imprimir`, `retornar`,
  `funcion` con parametros, locales y recursion, y `clase` con metodos
  (`nuevo Clase(args)`, `esto.campo`, `objeto.metodo(args)`, constructor
  `crear`). `intentar` deja el mensaje en la variable `error` y admite hasta 16
  niveles anidados. Asignacion con punto: `a.b = v`, `a.b[i] = v` y `a[i] = v`.
  No compila `importar` ni `leer`; las clases solo van en el nivel superior.
- Bytecode portable con formato `LGBYT1`: magic `LGBYT1`, codigo en bytes,
  numeros de linea, constantes (numero o texto), funciones (nombre, aridad,
  locales, inicio, fin), nombres globales, inicio de `main` y tabla opcional de
  clases (nombre, metodos e indice de funcion); enteros en little-endian.
- VM propia: pila de 4096 valores, hasta 256 marcos, hasta 64 funciones,
  32 locales por funcion, 8 parametros, 256 globales, 1024 constantes,
  32 clases, 32 metodos por clase y 20 000 000 de pasos maximos. Opcodes
  propios (desde `CONST` hasta `FIN_TRY`, incluidos `DICT`, `PROPIEDAD_GET`,
  `PROPIEDAD_SET`, `METODO`, `NUEVO`, `ITERAR`, `TRY` y `FIN_TRY`) con
  desensamblador incluido (`--bc`).
- Nativas de la VM: `abs`, `raiz`, `piso`, `techo`, `redondeo`, `seno`,
  `coseno`, `potencia`, `min`, `max`, `longitud`, `tipo_de`, `cadena`, `numero`,
  `agregar`, `rango`, `tiene_clave`, `claves`. `longitud`, `tiene_clave` y
  `claves` aceptan diccionarios y objetos.
- Recolector mark-sweep propio: objetos texto, lista, funcion, modulo,
  diccionario, clase e instancia; raices en pila, globales, tabla de modulos y
  modulo activo; umbral inicial 64 KiB y disparo al inicio del bucle de la VM.
  `vm_gc_recolectar()` y `vm_gc_estado()`.
- Funciones `vm_*`: `vm_evaluar`, `vm_compilar`, `vm_compilar_archivo`,
  `vm_ejecutar`, `vm_desensamblar`, `vm_liberar`, `vm_bytecode_hex`,
  `vm_cargar_bytecode`, `vm_info`, `vm_gc_recolectar`, `vm_gc_estado`.
  Hasta 16 modulos abiertos a la vez.
- Terminal: `./lg --vm archivo.pj` y `./lg --bc archivo.pj`.

## 7.7 Nivel 9: pipelines y ADN nativo

- **Pipelines (`|>`)** en el interprete base (`lg.c` + `lg_nivel9.h`):
  `a |> f(b)` evalua `f(a, b)`. El analizador de expresiones lee primero la
  parte sin pipelines (incluidos `||`, `&&`, comparaciones y aritmetica) y luego
  procesa `|>` en bucle, de izquierda a derecha, con la precedencia mas baja.
  La etapa es un nombre de funcion con argumentos opcionales entre parentesis.
  El argumento izquierdo se copia a la variable temporal `__lg_pipe` y se
  construye una llamada sintetica `( __lg_pipe, args )` que se evalua con
  `llamar_funcion`; despues se restaura el puntero real de lectura. Los
  pipelines pueden anidarse dentro de argumentos y dentro de funciones.
- **Pipelines en la VM (`lg_nivel8.h`)**: `a |> f(b)` compila el valor `a`,
  compila los argumentos de la etapa y emite `LLAMA nombre, nargs + 1`; el
  valor de la izquierda queda como primer argumento en la pila. Se aplica la
  misma precedencia baja. Solo funciona con funciones definidas en el modulo o
  nativas de la VM; las nativas ADN no existen en la VM.
- **Tipo ADN (`T_ADN`)**: valor inmutable; las bases se guardan en mayusculas
  (A, C, G, T). `val_copy` y `val_free` lo tratan como texto; `tipo_de`
  devuelve `"adn"`; `a_cadena` y `imprimir` muestran la secuencia; `==` compara
  secuencias; los argumentos ADN se pasan por copia.
- **Nativas ADN** (interprete base):
  - `secuencia_adn(texto)` valida A/C/G/T (minusculas permitidas), normaliza y
    limita a 1 000 000 de bases.
  - `es_adn(v)` devuelve 1 o 0; `longitud_bases(adn)` devuelve el numero de
    bases.
  - `transcribir(adn)` devuelve texto ARN (A→U, T→A, G→C, C→G).
  - `codones(adn)` devuelve la lista de tripletes completos (descarta 1 o 2
    bases sobrantes).
  - `traducir(adn)` y su alias `proteina(adn)` devuelven la proteina usando la
    tabla de codones estandar (64 codones, parada `*` en TAA/TAG/TGA), y se
    detienen en el primer codon de parada. `traducir(texto)` acepta ARN con `U`
    o ADN con `T` y valida las bases.
  - `mutar(adn, ...)` acepta argumentos posicionales `(adn, posicion, base)` o
    con nombre (`posicion:`, `base:`) en cualquier orden; `posicion` es entero
    0-based y `base` una letra A/C/G/T. Devuelve un ADN nuevo.
  - Errores con `error_suave` (capturables con `intentar`/`capturar`).

## 8. Limites actuales

- `MAXL = 4000` lineas; `MAX_SCOPES = 5000`; `MAX_VARS_PER_SCOPE = 200`.
- El interprete por lineas libera valores de forma manual (`val_free`). La VM
  del Nivel 8 tiene su propio recolector mark-sweep para sus objetos.
- La VM del Nivel 8 compila un subconjunto de `.pj`; aun no compila
  `importar` ni `leer`, no admite clases anidadas ni funciones anidadas, y la
  asignacion con punto no encadena (`a.b.c = v` no esta soportado). Un
  compilador a WebAssembly esta pendiente.
- Las nativas ADN del Nivel 9 solo existen en el interprete base; la VM no las
  implementa (un pipeline en la VM con `secuencia_adn`, `transcribir`, etc.
  falla con "funcion no definida en la VM"). `|>` tampoco se admite como
  operador de precedencia alta: para combinarlo con `&&`/`||` hacen falta
  parentesis.
- Los tipos se comprueban en ejecucion. No hay comprobador estatico.
- Los procesos hijos solo funcionan en POSIX. El FFI se probo en Linux.
