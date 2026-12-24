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

## 👨‍💻 Autor y Contacto
Desarrollado por **Pedro José Alvarez Gutiérrez**.  
📩 **Telegram**: [@Peterjosep](https://t.me/Peterjosep)
