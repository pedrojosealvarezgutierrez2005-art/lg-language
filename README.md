# 🧠 PJScript

[![Lenguaje C](https://img.shields.io/badge/Lenguaje-C-blue.svg)](https://en.wikipedia.org/wiki/C_(programming_language))
[![Licencia MIT](https://img.shields.io/badge/Licencia-MIT-green.svg)](LICENSE)
[![Estrellas](https://img.shields.io/github/stars/pedrojosealvarezgutierrez2005-art/pjscript?style=social)](https://github.com/pedrojosealvarezgutierrez2005-art/pjscript)

**PJScript** es un lenguaje de programación interpretado, escrito 100 % en C desde cero.
Está pensado para aprender y crear programas con una sintaxis clara en español.

## ¿Por qué PJScript?

- Sintaxis en español: `si`, `sino`, `fin`, `mientras`, `para`, `funcion`, `retornar`.
- Un solo archivo principal (`lg.c`) y pocas dependencias (libcurl, sqlite3, libm).
- Compilación simple con `clang` o `gcc`.
- Funciones, listas, diccionarios JSON y matrices integradas.

## Características

| Característica | Estado |
|---|---|
| Variables y tipos básicos | ✅ |
| Condicionales `si / sino / fin` | ✅ |
| Bucles `mientras / fin` y `para / fin` | ✅ |
| Funciones con parámetros y `retornar` | ✅ |
| Listas | ✅ |
| Diccionarios JSON | ✅ |
| Matrices | ✅ |
| Inteligencia Artificial | [COMPLETAR: añadir funciones y sintaxis exacta] |
| Bases de datos SQLite | [COMPLETAR: añadir funciones y sintaxis exacta] |
| Desarrollo web | [COMPLETAR: añadir funciones y sintaxis exacta] |

## Instalación y compilación (Linux)

```bash
git clone https://github.com/pedrojosealvarezgutierrez2005-art/pjscript.git
cd pjscript
clang -O2 -Wall -Wextra -o pj lg.c -lcurl -lsqlite3 -lm
```

Si no tienes `clang`, puedes usar `gcc`:

```bash
gcc -O2 -Wall -Wextra -o pj lg.c -lcurl -lsqlite3 -lm
```

## Ejemplos de código

### Condicional y bucle

```pj
x = 5
si x > 3
    imprimir "x es mayor que 3"
sino
    imprimir "x es 3 o menor"
fin

i = 0
mientras i < 5
    imprimir i
    i = i + 1
fin
```

### Función con retorno

```pj
funcion factorial(n)
    si n <= 1
        retornar 1
    fin
    retornar n * factorial(n - 1)
fin

imprimir "Factorial de 5:", factorial(5)
```

### Lista y diccionario

```pj
lista = [1, 2, 3]
imprimir lista

d = {"a": 1, "b": 2}
imprimir d["a"]
d["c"] = 3
imprimir d
```

### Matriz

```pj
m = crear_matriz(2, 2)
matriz_set("m", 0, 0, 1.0)
matriz_set("m", 1, 1, 4.0)
matriz_imprimir(m)
```

### IA, SQLite y Web

[COMPLETAR: añadir ejemplos reales con la sintaxis exacta de estas funciones]

## Hoja de ruta

- [ ] Más ejemplos y tutoriales
- [ ] Mejor manejo de errores
- [ ] Pruebas automatizadas
- [ ] [COMPLETAR: otros objetivos]

## Contribuir

Lee `CONTRIBUTING.md` para reportar bugs o enviar pull requests.

## Licencia

MIT. Ver `LICENSE`.
EOF