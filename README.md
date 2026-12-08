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

## 👨‍💻 Autor y Contacto
Desarrollado por **Pedro José Alvarez Gutiérrez**.  
📩 **Telegram**: [@Peterjosep](https://t.me/Peterjosep)
