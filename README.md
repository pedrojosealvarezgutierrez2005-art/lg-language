# 🧠 PJScript

**PJScript** es un lenguaje de programación interpretado, nativo y escrito 100% en C desde cero. Diseñado para ser ligero, portable y con capacidades integradas de Inteligencia Artificial, bases de datos y desarrollo web.

## ✨ Características
- ✅ **Nativo**: Compilado con `clang`, sin dependencias pesadas (solo `libcurl` y `sqlite3`).
- ✅ **Tipos de datos**: Números, strings, listas, diccionarios (JSON) y **Matrices**.
- ✅ **Estructuras de control**: `si/sino/fin`, `mientras/fin`, `para/fin`.
- ✅ **Funciones**: Parámetros, retorno y manejo de scopes.
- ✅ **Manejo de errores**: `intentar / capturar / fin`.
- ✅ **Módulos**: `importar "archivo.pj"`.
- ✅ **IA y Matemáticas**: Operaciones matriciales, ReLU, Sigmoide, Softmax, descenso de gradiente y MSE.
- ✅ **Conectividad**: Cliente HTTP GET/POST y Servidor Web nativo.
- ✅ **Persistencia**: SQLite integrado y manejo de archivos.

## 🛠️ Compilación
### En Linux / Android (Termux) / macOS
```bash
# Instalar dependencias
# Ubuntu/Debian: sudo apt install build-essential libcurl4-openssl-dev libsqlite3-dev
# Termux: pkg install clang libcurl libsqlite
# macOS: brew install curl sqlite

# Compilar
clang -O2 -o pj lg.c -lcurl -lsqlite3 -lm

# Ejecutar
./pj demo.pj
```

## 📚 Ejemplo rápido
```lg
# Crear y operar con matrices (Base de IA)
W = matriz_random(2, 2)
X = crear_matriz(2, 1)
matriz_set("X", 0, 0, 1.0)
matriz_set("X", 1, 0, 2.0)

# Multiplicación matricial
Y = matriz_mul(W, X)
imprimir "Resultado:", Y
```

## 🚀 Extensiones (`lg_extras.h`)

Repositorio: https://github.com/pedrojosealvarezgutierrez2005-art/lg-language

- ✅ **Simplicidad**: `recomendacion()`, `revisar("codigo.pj")` (revision automatica de estilo) y `ayuda()`.
- ✅ **Multiplataforma**: compila y ejecuta en Linux, macOS, Windows (`lg.exe`) y Android (APK).
  `sistema_operativo()` y `orden_compilacion("linux|macos|windows|android|servidor")`.
  Objetivos: `make compilar-linux`, `make compilar-macos`, `make compilar-windows`,
  `bash scripts/compilar_todo.sh apk` y `bash scripts/compilar_todo.sh servidor`.
  Tambien existe el workflow de GitHub Actions `multiplataforma.yml`.
- ✅ **Servidor**: `servidor_iniciar`, `servidor_aceptar`, `servidor_responder` (ver `servidor_web.pj`).
- ✅ **Seguridad / hacking etico**: `sha256`, `base64` / `base64_decodificar`, `hex_codificar` /
  `hex_decodificar`, `cifrar_xor` / `descifrar_xor`, `generar_clave`, `fuerza_clave`,
  `puerto_abierto`. Usalo solo en tus propios equipos o con autorizacion escrita.
- ✅ **Computacion cuantica**: simulador de vector de estado con hasta 10 qubits:
  `qubit_crear`, `qubit_h`, `qubit_x`, `qubit_z`, `qubit_cnot`, `qubit_medir`,
  `qubit_prob`, `qubit_estado`, `qubit_liberar`.
- ✅ **Autodestruccion / llave de destruccion**: `llave_destruccion("clave")` registra una
  llave y `autodestruir("clave")` borra las variables de memoria, cierra archivos, bases de
  datos y servidores, y termina el programa. Con la llave incorrecta no hace nada.
  Si defines la variable de entorno `LG_BORRAR_ORIGEN=1`, tambien borra el archivo `.pj`.
- ✅ **Musica**: `musica_crear`, `musica_nota`, `musica_tono("LA4", ms)`, `musica_acorde`,
  `musica_silencio`, `musica_guardar("cancion.wav")`, `musica_duracion`, `musica_liberar`.

Ejemplos: `demo_extras.pj`, `demo_autodestruccion.pj`, `test_extras.pj`.

## ⚡ Mejoras (`lg_mejoras.h` + `lg_crypto.h`)

- ✅ **Texto**: `a_cadena(valor)`, `reemplazar(texto, viejo, nuevo)`, `recortar(texto)`,
  `invertir(texto|lista)`, `repetir(texto, n)`, `empieza_con`, `termina_con`, `contiene`,
  `formato("Hola {}, tienes {}", [nombre, edad])`.
- ✅ **Listas y numeros**: `rango(ini, fin, paso)`, `ordenar(lista)`, `min`, `max`, `suma`,
  `redondear(x, decimales)`, `piso`, `techo`, `aleatorio(ini, fin)`.
- ✅ **Entrada y tiempo**: `leer_linea("pregunta")`, `hora()`, `fecha()`.
- ✅ **Cifrado moderno**: `cifrar_seguro(texto, clave)` y `descifrar_seguro(paquete, clave)`.
  Usa PBKDF2-HMAC-SHA256 (600000 iteraciones) + ChaCha20-Poly1305 con sal aleatoria.
  Si la clave es incorrecta o el paquete cambia, devuelve `""` y avisa; no termina el programa.

Ejemplos: `demo_mejoras.pj`, `test_mejoras.pj`.

## 🧩 Nivel 6 (`lg_nivel6.h` + `herramientas/` + `paquetes/`)

- ✅ **Biblioteca ampliada**: `tipo_de`, `es_*`, `contar`, `primero`, `ultimo`, `aplanar`,
  `rebanar`, `indice`, `insertar`, `quitar`, `concatenar`, `clonar`, `valores`,
  `tiene_clave`, `unica`, `capitalizar`, `separar`, `contar_ocurrencias`, `coincide`,
  `codigo_caracter`, `caracter_de`, `solo_espacios`, matematicas y estadistica,
  `leer_texto`, `guardar_texto`, `anexar_texto`, `existe_archivo`, `tamano_archivo`,
  `borrar_archivo`, `listar_archivos`, `crear_carpeta`, `ruta_unir`, `ruta_actual`,
  `dormir`, `fecha_formato`.
- ✅ **Marco de pruebas propio**: `prueba_iniciar`, `verificar`, `verificar_igual`,
  `verificar_distinto`, `prueba_resumen`.
- ✅ **Formateador**: `formatear_texto` y `formatear_archivo` (con respaldo `.bak`).
- ✅ **Gestor de paquetes propio** con formato `LGPAQUETE 1`: `paquete_instalar`,
  `paquete_listar`, `paquete_importar` y la herramienta `herramientas/gestor.pj`.
- ✅ **FFI** con bibliotecas nativas: `nativa_cargar`, `nativa_existe`,
  `nativa_llamar_real`, `nativa_llamar_entero`, `nativa_cerrar`.
- ✅ **Procesos hijos** (POSIX): `proceso_lanzar`, `proceso_esperar`, `proceso_terminar`.
- ✅ **Diagnostico**: pila de llamadas en errores, traza con `traza()` o `LG_TRAZA=1`,
  `argumentos()`, `argumento(n)` y `version()`.
- ✅ **Especificacion**: [docs/ESPECIFICACION.md](docs/ESPECIFICACION.md).
  **Auditoria**: [docs/AUDITORIA.md](docs/AUDITORIA.md).

Ejemplos: `tests/test_nivel6.pj`, `tests/test_ffi.pj`, `herramientas/gestor.pj`.

## ⚙️ Nivel 7 (`lg_nivel7.h`): motores propios nuevos

- ✅ **Expresiones regulares propias** (NFA Thompson, sin retroceso): `regex_coincide`,
  `regex_buscar`, `regex_todos`, `regex_reemplazar`. Soporta `.`, `*`, `+`, `?`, `|`,
  grupos `(...)`, clases `[abc]` / `[^abc]` / `[a-z]`, `\d \w \s` y anclas `^ $`.
- ✅ **Compresion LZ propia** (formato `LZL1`): `comprimir_texto`, `descomprimir_texto`,
  `comprimir_archivo`, `descomprimir_archivo`.
- ✅ **Base clave-valor propia en archivo** (formato `LGKV1`, guardado atomico):
  `kv_abrir`, `kv_poner`, `kv_obtener`, `kv_existe`, `kv_borrar`, `kv_listar`,
  `kv_contar`, `kv_limpiar`, `kv_volcar`, `kv_cerrar`.
- ✅ **Analizador estatico propio**: `analizar_texto(texto)` y `analizar_archivo(ruta)`.
  Revisa bloques sin `fin`, `fin` sobrante, parentesis y corchetes sin cerrar,
  funciones duplicadas, `si`/`mientras`/`para` sin condicion y estilo (tabuladores,
  espacios al final, lineas largas). Herramienta: `herramientas/analizador.pj`.

Ejemplos: `demo_nivel7.pj`, `tests/test_nivel7.pj`.

## 🧠 Nivel 8 (`lg_nivel8.h`): compilador a bytecode, VM propia y recolector

- ✅ **Compilador propio de `.pj` a bytecode**: expresiones, texto, listas,
  diccionarios (`{"clave": valor}`, indices y acceso con punto), asignaciones,
  `si`/`sino`/`sino si`, `mientras`, `para ... en` (listas y claves de
  diccionario), `intentar`/`capturar`, `imprimir`, `retornar`, `funcion` con
  parametros y locales, y `clase` con metodos (`nuevo`, `esto`, `crear`).
  Bytecode en memoria y formato portable `LGBYT1` (hex con `vm_bytecode_hex` /
  `vm_cargar_bytecode`).
- ✅ **VM propia**: pila, marcos de llamada, recursion, objetos y diccionarios,
  excepciones con `intentar`/`capturar`, funciones nativas (`abs`, `raiz`,
  `piso`, `techo`, `redondeo`, `seno`, `coseno`, `potencia`, `min`, `max`,
  `longitud`, `tipo_de`, `cadena`, `numero`, `agregar`, `rango`, `tiene_clave`,
  `claves`) y limite de pasos. Desde la terminal: `./lg --vm archivo.pj` ejecuta
  compilado y `./lg --bc archivo.pj` desensambla el bytecode.
- ✅ **Funciones `vm_*`**: `vm_evaluar`, `vm_compilar`, `vm_compilar_archivo`,
  `vm_ejecutar`, `vm_desensamblar`, `vm_liberar`, `vm_bytecode_hex`,
  `vm_cargar_bytecode`, `vm_info`, `vm_gc_recolectar`, `vm_gc_estado`.
- ✅ **Recolector de memoria mark-sweep propio**: raices en pila, globales,
  modulos y constantes; administra textos, listas, funciones, modulos,
  diccionarios, clases e instancias. Se activa por umbral de bytes y se puede
  forzar con `vm_gc_recolectar()`. `vm_gc_estado()` devuelve objetos, bytes,
  umbral, recolecciones y liberados.

Ejemplos: `demo_nivel8.pj`, `tests/test_nivel8.pj`, `tests/test_nivel8_extra.pj`,
`tests/vm_programa.pj`, `tests/vm_objetos.pj`.

## 🧬 Nivel 9 (`lg_nivel9.h`): pipelines y ADN nativo

- ✅ **Pipelines con `|>`**: `5 |> doble() |> sumar(3)` equivale a
  `sumar(doble(5), 3)`. La etapa puede ser cualquier funcion (propia o nativa)
  con o sin argumentos extra; el valor de la izquierda pasa como primer
  argumento. Funciona en el interprete base y en la VM (con funciones
  disponibles en la VM). `|>` tiene menor precedencia que `*` y `||`: para
  mezclarlo con `&&`/`||` se usan parentesis.
- ✅ **Tipo nativo ADN (`tipo_de` = `"adn"`)**, inmutable:
  - `secuencia_adn(texto)` valida y normaliza a mayusculas (solo A, C, G, T).
  - `es_adn(valor)` y `longitud_bases(adn)`.
  - `transcribir(adn)` devuelve el ARN (A→U, T→A, G→C, C→G).
  - `codones(adn)` devuelve la lista de tripletes completos.
  - `traducir(adn_o_arn)` (alias `proteina`) devuelve la proteina con la tabla
    de codones estandar y se detiene en el primer codon de parada.
  - `mutar(adn, posicion, base)` o `mutar(adn, posicion: 3, base: "C")`
    devuelve un ADN nuevo sin alterar el original (posicion 0-based).
  - Los errores de base, posicion o tipo son capturables con
    `intentar`/`capturar`.
- ✅ **Version**: `PJScript 10.0`.

Ejemplos: `demo_nivel9.pj`, `tests/test_nivel9.pj`.

## 🧠 Nivel 10 (`lg_nivel10.h`): motores propios (memoria viva, cuantica,
multi-realidad, reversible, fisica nativa y aprendizaje local)

- ✅ **Memoria viva**: `dato_vivo`, `vivo_leer`, `vivo_estado`,
  `vivo_optimizar`, `vivo_validar`, `vivo_cerrar`, `vivo_gc`,
  `vivo_activos`. Compresion LZ propia y cifrado ChaCha20-Poly1305 propio.
- ✅ **Cuantica simulada**: `qubit_backend`, `qubit_amplitud`,
  `qubit_teleportar` (hasta 10 qubits).
- ✅ **Multi-realidad**: `realidades`, `realidad_actual`,
  `realidad_disponible`, `planificar_realidad`, `ejecutar_politica`.
- ✅ **Reversible**: `reversible_iniciar`, `reversible_guardar`,
  `reversible_deshacer`, `reversible_historial`,
  `reversible_pendientes`, `reversible_limpiar`.
- ✅ **Fisica nativa**: `cuerpo`, `campo_gravitatorio`, `campo_termico`,
  `integrar`, `energia_total`, `factor_gamma`, `tiempo_propio`,
  `observador_relativo`, `velocidad_luz`, `entropia`.
- ✅ **Aprendizaje local**: `aprender`, `sugerencias`, `aprender_estilo`,
  `perfil_aprender`, `aprender_borrar`, `aprender_guardar`,
  `aprender_cargar`.
- ✅ **Version**: `PJScript 10.0`.

Ejemplos: `demo_nivel10.pj`, `tests/test_nivel10.pj`.
Tambien disponibles bajo `--vm` y `--bc` (ver `tests/test_vm_unificacion.pj`).

## 🧰 LSP (servidor de lenguaje)

- ✅ Servidor LSP minimo: `./lg --lsp` (JSON-RPC por stdin/stdout). Diagnostico
  con el analizador estatico, completions basicos, hover y shutdown/exit.
  Configura tu editor para usarlo como servidor de lenguaje para archivos `.pj`.

## 👨‍💻 Autor y Contacto
Desarrollado por **Pedro José Alvarez Gutiérrez**.  
📩 **Telegram**: [@Peterjosep](https://t.me/Peterjosep)
