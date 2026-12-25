# De Cero a Genio: Guía de Aventura para Dominar el Lenguaje `lg` en Android

## ¡Bienvenido a la Aventura! Cómo Empezar en tu Teléfono con Termux y GitHub

¡Hola amigo explorador de código! Bienvenido a un viaje increíble. En este manual, aprenderás a hablar el idioma secreto de las computadoras con un lenguaje llamado `lg`. Lo mejor de todo es que no necesitas un ordenador grande y caro. Puedes aprender y jugar con `lg` directamente en tu teléfono usando una aplicación mágica llamada Termux [[1]]. Este manual está diseñado para que cualquiera, incluso si nunca ha tocado un teclado de programación, pueda seguirlo y divertirse. Vamos a convertir cada concepto difícil en una aventura fácil de entender, usando historias y juegos. Así que coge tu teléfono, instala Termux y prepárate para desbloquear el poder de la programación.

Primero, necesitaremos preparar nuestro mundo de aventuras. Necesitaremos dos cosas principales: `Termux`, que será nuestra consola de comandos mágica, y `Git`, que es como un libro de viajes para nuestros programas, permitiéndonos guardarlos y compartirlos en Internet en un lugar llamado GitHub [[18,19]]. Para empezar, abre Termux y sigue estos pasos para instalarnos:

```bash
# Actualizamos la lista de herramientas de Termux
pkg update && pkg upgrade

# Instalamos Git y otras herramientas necesarias para construir y usar lg
pkg install git gcc make python
```

Una vez instalado Git, vamos a decirle quién eres. Esto es importante porque cada vez que guardemos un programa en nuestro libro de viajes (el repositorio), sabremos quién lo escribió.

```bash
# Reemplaza "Tu Nombre" y "tu@email.com" con tu información real
git config --global user.name "Tu Nombre"
git config --global user.email "tu@email.com"
```

Ahora, vamos a crear nuestro primer proyecto. Imagina que vamos a construir una pequeña ciudad. Usaremos Git para tener un registro de cada piedra que añadimos. Vamos a clonar el mapa principal del lenguaje `lg` desde su hogar en GitHub:

```bash
# Clonamos el repositorio de lg, que contiene todas sus partes
git clone https://github.com/pedrojosealvarezgutierrez2005-art/lg-language.git
```

Esto crea una carpeta llamada `lg-language` que contiene toda la magia del lenguaje. Ahora, entremos en esa carpeta:

```bash
cd lg-language
```

Para probar que todo funciona, intentemos construir la versión más simple de `lg`. Esta es la parte donde juntamos todas las piezas del juego para crear el intérprete, la herramienta que leerá nuestro código. Si tienes éxito, verás un nuevo archivo llamado `lg`.

```bash
# Intentamos construir el intérprete de lg
make
```

Si todo sale bien, tendrás un archivo ejecutable llamado `lg`. Podemos probarlo con un pequeño mensaje mágico:

```bash
# Creamos un archivo de texto llamado "hola.pj" con nuestro primer mensaje
echo 'imprimir("¡Hola, Mundo! Has iniciado tu viaje en lg.")' > hola.pj

# Le pedimos a lg que lea el archivo y nos muestre el mensaje
./lg hola.pj
```

¡Si ves "¡Hola, Mundo! Has iniciado tu viaje en lg.", has completado tu primera misión! Estás hablando el idioma de las máquinas. Desde aquí, puedes editar esos archivos `.pj` para crear tus propias historias y programas. Puedes usar cualquier editor de texto, pero si quieres algo sencillo dentro de Termux, prueba el comando `nano hola.pj` [[3]]. Otra opción es usar aplicaciones de terceros como Markor en tu teléfono, que pueden abrir y editar archivos directamente desde la carpeta de Termux [[1]].

Recuerda que cada vez que hagas un cambio interesante, deberías guardar tu progreso en tu libro de viajes de Git. Aquí tienes un mini-flujo de trabajo para ello:

```bash
# 1. Verificamos qué archivos hemos cambiado
git status

# 2. Añadimos los archivos nuevos o modificados al libro de viajes
git add .

# 3. Escribimos una nota sobre los cambios que hiciste
git commit -m "Añadí mi primer programa de saludo"

# 4. Enviamos el libro de viajes actualizado a tu perfil en GitHub
git push
```

Este ciclo (`add`, `commit`, `push`) es la forma en que los programadores profesionales trabajan en equipo en proyectos grandes. Ahora tú también puedes hacerlo. Con cada `commit`, creas un punto de salvamento en tu aventura de aprendizaje. Si alguna vez pierdes el camino, siempre puedes volver a un punto anterior. ¡Diviértete explorando!

## Los Bloques Mágicos: Tu Primer Código y las Funciones de Imprimir

¡Felicitaciones por llegar hasta aquí! Ahora que tenemos nuestro mundo preparado, es hora de aprender los bloques de construcción básicos del lenguaje `lg`. Imagina que estamos construyendo un castillo usando bloques de LEGO. Cada bloque es una pieza de código que hace algo especial. Comencemos con los bloques más simples y fundamentales.

### Las Palabras Mágicas: `funcion` y `fin`

En `lg`, cuando quieres crear una nueva pieza de código que puedas usar varias veces, la llamas una "función". Una función es como una receta mágica. Dices "hechizo: haz esto", y la receta se ejecuta cada vez que la usas. Para empezar una receta, usas la palabra mágica `funcion`. Y para terminarla, usas la palabra mágica `fin`. Todo lo que esté entre ellas es la receta.

```lg
funcion saludar()
  imprimir("¡Hola, amiguito!")
fin

funcion dar_bienvenida(nombre)
  imprimir("¡Bienvenido a la aventura, ")
  imprimir(nombre)
  imprimir("!")
fin
```

En el ejemplo de arriba, `saludar()` es una receta simple que solo imprime un mensaje. `dar_bienvenida(nombre)` es una receta más inteligente porque necesita una ayuda: el nombre del jugador. Esa ayuda se llama un **parámetro**. Es como si le dijeras a la receta: "Usa esta pieza de información cuando me la pidas".

### El Mensajero: La Función `imprimir()`

La función `imprimir()` es nuestro mensajero mágico. Cada vez que usas `imprimir("algo")`, el mensajero corre y muestra ese "algo" en la pantalla para que tú lo veas. El "algo" que imprimes se llama un **string**, que es solo una palabra mágica para una cadena de letras y símbolos entre comillas dobles (`"`). Por ejemplo:

```lg
imprimir("¡Me encanta programar en lg!") // Esto mostrará: ¡Me encanta programar en lg!
imprimir(42)                             // Esto mostrará: 42
imprimir(5 + 3)                          // Esto mostrará: 8
```

Nota algo genial: `imprimir()` puede mostrar no solo palabras, sino también números y resultados de cálculos. Es muy versátil.

### El Gran Reto: `retornar`

Imagina que tu receta mágica no solo hace algo, sino que también devuelve un objeto especial, como un diamante brillante. La palabra clave `retornar` es la que usa la receta para devolver ese objeto. Después de que una función `retorna` algo, puedes guardar ese algo en una variable para usarlo más tarde.

```lg
funcion sumar_dos(numero)
  resultado = numero + 2
  retornar resultado
fin

// Ahora podemos usar la receta
mi_numero = 5
el_numero_magico = sumar_dos(mi_numero)
imprimir("El número mágico es: ")
imprimir(el_numero_magico)
// Esto mostrará: El número mágico es: 7
```

Aquí, `sumar_dos` toma un `numero`, le suma 2, y `retorna` el resultado. Luego, llamamos a la receta con `sumar_dos(mi_numero)` y guardamos lo que devuelve en la variable `el_numero_magico`.

### Juguemos con Números: Aritmética Básica

`lg` es muy bueno con los números. Puedes sumar, restar, multiplicar y dividir usando los símbolos tradicionales:

| Símbolo | Operación       |
| :------ | :-------------- |
| `+`     | Suma            |
| `-`     | Resta           |
| `*`     | Multiplicación  |
| `/`     | División        |

Prueba estos ejercicios mágicos en tu archivo `.pj`:

```lg
imprimir("10 dividido entre 3 es: ")
imprimir(10 / 3) // ¿Qué crees que mostrará?

imprimir("2 elevado a la potencia de 3 es: ")
imprimir(2 * 2 * 2) // O usando paréntesis: imprimir((2 + 1) * (2 + 1))

imprimir("El resto de 10 dividido entre 3 es: ")
imprimir(10 % 3) // El símbolo % se llama "módulo" y da el resto
```

### El Mundo de los Verdaderos y Falsos: Booleans y Condicionales

No todo en la programación son números. A veces, necesitas decidir qué hacer basándote en una pregunta que solo tiene dos respuestas: sí o no. En `lg`, estas respuestas son `verdadero` y `falso`. Son como interruptores de luz: encendido o apagado.

Con estas ideas, podemos usar la función mágica `si...sino...fin` para tomar decisiones.

```lg
edad = 10

si edad >= 13
  imprimir("¡Eres mayor de edad en este reino!")
sino
  imprimir("¡Necesitas ser mayor de 13 para entrar a esta zona secreta!")
fin
```

Aquí, `edad >= 13` es una pregunta. Si la pregunta es `verdadero`, se ejecuta la primera línea. Si es `falso`, se ejecuta la línea después de `sino`. Nota que las condiciones van seguidas de `:` y el código dentro de la condición está sangrado hacia adentro, como un párrafo en un libro.

### Los Ciclos: Hacer la Misma Cosita Muchas Veces

¿Quieres que tu mensajero repita un mensaje 5 veces? No tienes que escribir `imprimir()` cinco veces. Puedes usar un ciclo. La función `para ... en ... fin` es perfecta para esto.

```lg
imprimir("Cuenta regresiva:")
para i en [5, 4, 3, 2, 1]
  imprimir(i)
fin

imprimir("¡Despegue!")
```

Aquí, `i` actúa como un contador mágico. En cada vuelta del ciclo, `i` tomará el valor de la siguiente pieza en la lista `[5, 4, 3, 2, 1]`. También puedes usar la función `rango(n)` para crear una lista de números del 0 al n-1.

```lg
imprimir("Los primeros 5 múltiplos de 3 son:")
para j en rango(5)
  numero = (j + 1) * 3
  imprimir(numero)
fin
```

¡Has aprendido los bloques de construcción fundamentales! Con `funcion`, `imprimir`, `retornar`, `si`, `para` y los números, puedes crear casi cualquier historia imaginaria. Practica combinando estas ideas. Intenta crear una función que dibuje un cuadrado de asteriscos o una calculadora simple. El poder está en tus manos.

## La Búsqueda del Tesoro: El Poderoso Operador `en`

¡Has hecho un gran trabajo construyendo tu mundo de código! Ahora, imagina que tienes una mochila muy grande llena de tesoros. ¿Cómo sabrías si tienes una moneda de oro especial dentro de esa mochila? Podrías mirar uno por uno, pero eso llevaría mucho tiempo. Sería mucho mejor tener un hechizo mágico que hiciera la búsqueda por ti. ¡Pues en `lg` tenemos exactamente eso! Se llama el operador `en` y es como un detector de tesoros para encontrar cosas rápidamente.

### El Hechizo `en`: Buscando Cosas en Listas

Las listas son como bolsas mágicas que pueden contener muchas cosas a la vez. Imagina que tienes una lista de tus juguetes favoritos:

```lg
mis_juguetes = ["coche rojo", "robot gigante", "peluche de dragón", "avión de papel"]
```

Ahora, puedes preguntarle a `lg` si tu peluche favorito está en esa bolsa de juguetes usando el hechizo `en`:

```lg
si "robot gigante" en mis_juguetes
  imprimir("¡Sí! Mi robot gigante está en mi mochila.")
sino
  imprimir("Oh no, parece que mi robot gigante se perdió.")
fin
```

El operador `en` devuelve `verdadero` si encuentra la cosa que buscas en la lista, y `falso` si no la encuentra. Es tan simple como eso. Puedes usarlo con números también:

```lg
numeros_primos = [2, 3, 5, 7, 11]
si 13 en numeros_primos
  imprimir("¡13 es primo!")
sino
  imprimir("13 no es un número primo en esta lista.")
fin
```

### El Mapa del Tesoro: Buscando Claves en Diccionarios

Las listas son geniales, pero a veces necesitas algo más organizado. Imagina un mapa del tesoro, donde cada letra indica dónde está un cofre. Un diccionario es como ese mapa. Te dice dónde encontrar algo usando una etiqueta especial llamada "clave".

```lg
mapa_del_tesoro = {
  "norte": "un cofre lleno de monedas",
  "sur": "una espada mágica",
  "este": "una poción de energía",
  "oeste": "un mapa secreto"
}
```

Con un diccionario, el hechizo `en` busca si hay una **clave** disponible, no el contenido del cofre.

```lg
dirección = "sur"
si dirección en mapa_del_tesoro
  imprimir("¡Hay un tesoro en esa dirección!")
  tesoro = mapa_del_tesoro[dirección]
  imprimir("Es...")
  imprimir(tesoro)
sino
  imprimir("No hay nada en esa dirección.")
fin
```

Aquí, `direccion en mapa_del_tesoro` devuelve `verdadero` porque existe una clave llamada `"sur"` en el mapa. Pero `si "una espada mágica" en mapa_del_tesoro` devolvería `falso`, porque "una espada mágica" es el contenido de un cofre, no una clave para abrirlo.

### El Secreto de las Palabras: Buscando Substrings en Textos

El hechizo `en` es aún más poderoso. También puede buscar una pequeña palabra o secuencia de letras (llamada "substring") dentro de una frase más grande. Imagina que tienes una antigua carta y quieres saber si menciona la palabra "dragón".

```lg
carta_antigua = "En un lugar muy lejano vivía un dragón dormido."

si "dragón" en carta_antigua
  imprimir("¡La palabra 'dragón' fue encontrada en la carta!")
sino
  imprimir("La palabra 'dragón' no aparece en la carta.")
fin
```

Esta es una habilidad increíblemente útil para buscar texto, analizar mensajes o encontrar patrones. Puedes probarlo con diferentes palabras y frases para ver cómo funciona.

### El Poder Polimórfico de `en`

Lo más sorprendente de `en` es que es un mago polimórfico. Eso significa que puede cambiar su forma para funcionar con diferentes tipos de objetos: listas, diccionarios y textos. Solo necesitas saber un hechizo para dominar tres formas de búsqueda. ¡Así de elegante es `lg`!

Aquí tienes un ejemplo completo que combina todo:

```lg
# Un inventario de aventurero
inventario = ["poción de curación", "espada de hierro", "pan duro"]

# Un mapa de criaturas del bosque
mapa_criaturas = {
  "elfo": "bosque encantado",
  "ogro": "cueva mugrienta",
  "unicornio": "pradera dorada"
}

# El grito de batalla del héroe
grito = "¡Venganza contra el ogro!"

imprimir("=== Explorando el inventario y el mapa ===")

# ¿Tengo la espada?
si "espada de hierro" en inventario
  imprimir("¡Mi espada está lista para la batalla!")
fin

# ¿Hay un unicornio en el mapa?
si "unicornio" en mapa_criaturas
  imprimir("¡He encontrado el camino al prado dorado!")
fin

# ¿Mi grito menciona al ogro?
si "ogro" en grito
  imprimir("¡El ogro es mi objetivo!")
fin
```

Guarda este código en un archivo llamado `tesoro.pj` y ejecútalo con `./lg tesoro.pj`. Verás cómo el hechizo `en` te ayuda a navegar por tu mundo de juego. Usa este poder para filtrar datos, validar entradas del usuario o simplemente para hacer que tus historias sean más interactivas y mágicas.

## El Mapa de Memoria: Cómo tu Computadora Guarda tus Cosas

Cuando juegas un videojuego o usas una aplicación en tu teléfono, la aplicación necesita espacio para guardar todos sus datos: las vidas del personaje, el mapa del nivel, las imágenes y mucho más. Este espacio es llamado memoria, y la principal es como una caja de arena muy rápida y eficiente llamada RAM [[20,22]]. Es como si tu computadora tuviera un escritorio infinito donde solo puede trabajar con las cosas que están directamente sobre él. Cuando apagas la computadora, todo lo que estaba en ese escritorio desaparece [[22]]. Es muy rápido, pero temporal.

Imagina que estás construyendo un enorme castillo de bloques. Cada bloque que colocas ocupa un poco de espacio en tu habitación. Si construyes un castillo demasiado grande, tu habitación podría quedarse sin espacio. Lo mismo pasa con la RAM de la computadora. Si una aplicación intenta guardar demasiados datos, puede quedarse sin espacio, y la aplicación podría detenerse. Por eso, es importante saber cuánto espacio está usando tu aplicación en cada momento.

### La Regla Mágica: La Función `memoria()`

Gracias a `lg`, tienes una regla mágica que te permite medir este espacio. La función `memoria()` es como una cinta métrica mágica que te dice exactamente cuántos megabytes (MB) de RAM está ocupando tu programa en este preciso segundo [[13]]. Es una herramienta increíblemente poderosa para entender cómo se comporta tu código.

Aquí tienes un ejemplo práctico. Vamos a ver cómo aumenta la memoria a medida que creamos más y más datos:

```lg
// Primero, miramos cuánta RAM usamos al principio
imprimir("RAM inicial: ")
imprimir(memoria())

// Ahora, vamos a crear una lista enorme para consumir mucha memoria
imprimir("Creando una lista con 10,000 números...")
lista_grande = []
i = 0
mientras i < 10000
  lista_grande = lista_grande + [i * i]
  i = i + 1
fin

// Miramos cuánta RAM usamos ahora
imprimir("RAM después de crear la lista grande: ")
imprimir(memoria())
```

Guárdalo como `memoria.pj` y ejecútalo. Verás dos números. El primero es la cantidad de RAM que usaba `lg` antes de que empezáramos a hacer nada. El segundo número será significativamente mayor porque forzamos a la computadora a reservar un montón de espacio en su escritorio (RAM) para almacenar los 10,000 números en nuestra lista `lista_grande`.

### ¿Por Qué es Importante?

Entender la memoria es fundamental para ser un buen programador, especialmente cuando se trata de IA. Los modelos de IA, como los que puedes construir con el sistema MLP de `lg`, son como artistas que necesitan memorizar miles o millones de ejemplos. Cada ejemplo que memorizan consume una pequeña cantidad de RAM. Si no controlas el uso de memoria, tu programa podría volverse lento o incluso detenerse al intentar cargar un modelo demasiado grande.

La función `memoria()` te da el poder de supervisar esto. Puedes usarla para:

1.  **Detectar problemas:** Si notas que la memoria aumenta de forma constante sin razón aparente, podría haber un error en tu código que está dejando de lado datos que ya no necesitas. Esto se llama una "fuga de memoria".
2.  **Optimizar tu código:** Si un programa es lento, a menudo es porque está usando demasiada RAM. Al usar `memoria()`, puedes identificar las partes de tu código que más consumen y tratar de optimizarlas.
3.  **Planificar tus proyectos:** Antes de intentar construir un proyecto grande, puedes probar cuánta RAM necesita con pequeñas versiones y asegurarte de que tu dispositivo tenga suficiente espacio.

### El Sistema de Gestión de Memoria de `lg`

`lg` está construido sobre C, un lenguaje que da al programador un control muy granular sobre la memoria. En el fondo, cuando creas una lista grande o un diccionario, `lg` le pide a la computadora que reserve un trozo de RAM usando una función llamada `malloc` (que es como pedir un lote de tierra vacío) y luego libera ese espacio con `free` cuando ya no lo necesitas (borrando la casa de la tierra). La función `memoria()` que acabamos de usar lee directamente de un archivo especial del sistema operativo de Android (`/proc/self/statm`) para obtener esta información [[4]].

Aunque `lg` maneja la mayoría de esto automáticamente, conocer su existencia es como tener un superpoder. Te conecta directamente con la máquina y te enseña cómo piensa una IA: buscando, almacenando y gestionando información en su inmensa "caja de arena" de RAM. Así que no dudes en usar tu regla mágica `memoria()` siempre que tengas curiosidad sobre el coste de tus creaciones.

## Las Funciones Secretas: Anidar y Recordar con Cierres

Hasta ahora, has estado creando recetas mágicas en las afueras del gran castillo. Cada receta era independiente. Pero, ¿y si pudieras escribir una receta dentro de otra receta? ¿Y si la receta interior pudiera recordar secretos que solo ella y su receta madre sabían? ¡Pues en `lg` puedes hacer exactamente eso! Esto se llama funciones anidadas y el poder que tienen se llama "cierre". Es uno de los conceptos más poderosos y misteriosos de la programación, pero lo explicaremos como una historia de aventuras.

### La Receta Oculta: Funciones Anidadas

Imagina que estás construyendo una torre mágica. Dentro de esa torre, necesitas una pequeña habitación secreta con un artefacto único. La habitación solo puede ser accedida desde la torre. De manera similar, puedes definir una función dentro de otra función.

```lg
funcion construir_torre(materiales_requeridos)
  imprimir("¡Comenzando a construir la torre con ")
  imprimir(materiales_requeridos)

  // ¡Aquí está la receta secreta!
  funcion construir_pared()
    imprimir("  Forjando una pared usando materiales especiales...")
    // La función interna puede usar la variable 'materiales_requeridos'
    // de la función externa. ¡Es su secreto!
    si materiales_requeridos == "bronce"
      imprimir("  ¡La pared brilla con un extraño fulgor!")
    fin
  fin

  // Llamamos a la receta secreta
  construir_pared()
  imprimir("¡Torre construida con éxito!")
fin

// Ahora usamos la receta principal
construir_torre("bronce")
```

En este ejemplo, `construir_pared()` es una función anidada dentro de `construir_torre()`. Está escondida y solo puede ser usada desde dentro de `construir_torre`. Sin embargo, hay algo increíble: `construir_pared()` puede usar la variable `materiales_requeridos` que fue dada a `construir_torre()`. La función interna tiene acceso a los secretos de su creadora.

### El Poder del Cierre: Recordar el Pasado

Aquí es donde entra el verdadero poder del cierre. Supongamos que la torre mágica se derrumba después de construirla (su scope termina). ¿La receta secreta `construir_pared()` todavía sabe qué materiales especiales se usaron? En muchos lenguajes de programación, no. Perdería su "contexto". Pero en `lg`, gracias a los cierres, ¡ella los recuerda!

El cierre es como si la receta secreta tomara una foto mental de las variables de su creadora en el momento exacto en que fue creada y la llevara consigo siempre. Así, incluso si la torre original desaparece, la receta todavía sabe el secreto.

```lg
funcion crear_alfil(puntos_de_vida)
  imprimir("Se ha creado un alfil con ")
  imprimir(puntos_de_vida)
  imprimir(" puntos de vida.")

  funcion atacar()
    // El cierre 'atacar' recuerda el valor de 'puntos_de_vida'
    // incluso después de que 'crear_alfil' termine.
    puntos_de_vida = puntos_de_vida - 10
    imprimir("El alfil ataca y le quedan ")
    imprimir(puntos_de_vida)
    imprimir(" puntos de vida.")
  fin

  // Devolvemos la receta 'atacar' como un objeto especial.
  retornar atacar
fin

// Creamos un alfil y guardamos su receta de ataque
mi_alfil = crear_alfil(100)
imprimir("Tenemos un alfil. Su ataque se guarda en una variable.")

// Ahora usamos la receta de ataque guardada
mi_alfil() // Ataca por primera vez
mi_alfil() // Ataca por segunda vez
mi_alfil() // Ataca por tercera vez
```

En este ejemplo, `crear_alfil` no solo crea un alfil, sino que también devuelve la función `atacar` como resultado. Cuando guardamos `crear_alfil(100)` en `mi_alfil`, estamos guardando no solo la receta, sino también el cierre: el recuerdo de que ese alfil tenía 100 puntos de vida. Cada vez que llamamos a `mi_alfil()`, la receta `atacar` se ejecuta, pero ahora ya no puede acceder a `puntos_de_vida` de `crear_alfil` (esa función ya terminó), pero el cierre la conserva y la actualiza.

### ¿Por Qué son tan Importantes los Cierres?

Los cierres son fundamentales en la programación moderna y en la IA por varias razones:

1.  **Encapsulamiento:** Permiten crear "cajas negras" que contienen tanto datos (sus secretos) como funciones (sus acciones). Como vimos con el alfil, el dato `puntos_de_vida` está protegido y solo puede ser modificado por la función `atacar`.
2.  **Funciones de Orden Superior:** Permiten que una función cree y devuelva otra función personalizada. Esto es muy potente para crear configuraciones flexibles.
3.  **Fundamentos de la IA:** En redes neuronales, los cierres pueden usarse para encapsular capas de la red y sus pesos (datos) asociados, creando componentes reutilizables y autónomos.

Al aprender y usar cierres en `lg`, no solo estás aprendiendo una característica avanzada, sino que estás entendiendo uno de los pilares sobre los que se construyen los sistemas de software más sofisticados del mundo, incluyendo los modelos de IA. Es como recibir un diploma de "Mago de Segundo Nivel".

## Letras Mágicas y Robots Inteligentes: UTF-8 y el Sistema MLP

Hemos aprendido a construir castillos de código, a buscar tesoros y a crear recetas secretas. Ahora, es hora de explorar dos de las características más fascinantes y únicas de `lg`: su capacidad para manejar letras especiales correctamente y su sistema de inteligencia artificial integrado. Estas no son cosas que encuentres en la mayoría de los lenguajes para niños, ¡y te darán poderes extraordinarios!

### El Encantamiento de las Letras Mágicas: Soporte UTF-8 Real

Imagina que estás escribiendo una carta a un amigo en otro país. Quieres incluir tu emotivo saludo: "¡Hola, amiga querida!". Pero cuando tu amigo la abra, vea "¡Hola, amiga querida!". ¿Qué pasó? Tu computadora interpretó mal la letra 'ñ'. Esto sucedió porque, en el pasado, algunos sistemas de computación solo sabían contar los "lados" de las letras (bytes), y la 'ñ' necesita dos lados. Contar los lados, "ñ" tiene 2, "a" tiene 1, "n" tiene 1, "d" tiene 1, "ú" tiene 2. Sumando, da 7, ¡pero debería ser 5 letras diferentes! [[13]].

`lg` no tiene este problema. Tiene un encantamiento especial llamado soporte UTF-8. UTF-8 es como un diccionario mágico que enseña a la computadora a reconocer miles de caracteres de todos los idiomas del mundo, no solo los de nuestro alfabeto. Gracias a esto, la función `longitud()` de `lg` cuenta las letras mágicas completas (llamadas codepoints) en lugar de los lados individuales [[33]].

```lg
// Probemos el encantamiento de UTF-8
palabra = "ño"

imprimir("Usando la antigua longitud(): ")
imprimir(longitud(palabra)) // ¡Antes daba 3!

imprimir("Usando la nueva longitud() con UTF-8: ")
imprimir(longitud(palabra)) // ¡Ahora da 2, que es correcto!
```

Este encantamiento es crucial para crear programas que funcionen en todo el mundo, no solo en países donde se usa el alfabeto latino. Puedes usar emojis 🚀, letras griegas αβγ, caracteres chinos 或者, ¡todo lo que tu imaginación te diga! `lg` los entenderá y los contará correctamente.

### El Robot Pensante: El Sistema MLP Integrado

Ahora viene lo más emocionante. `lg` no es solo un lenguaje para hacer cosas divertidas; ¡es un lenguaje para construir mentes artificiales! Dentro de `lg`, hay un sistema de IA llamado MLP (Perceptrón Multicapa) integrado [[17]]. Un MLP es una forma simple de red neuronal artificial, que es el corazón de la IA moderna.

Piensa en un MLP como un "mentiroso inteligente" [[11]]. Le das muchos ejemplos de algo, y él aprende a predecir la respuesta. Por ejemplo, le puedes dar miles de ejemplos de números y él aprenderá a sumar. No es magia, es matemáticas y aprendizaje.

Aquí tienes un ejemplo básico de cómo usarlo:

```lg
// Creamos un MLP simple con 1 entrada, 3 neuronas ocultas y 1 salida
// (Este es un ejemplo simplificado de la API real)
modelo = ia_mlp_crear(1, 3, 1)

// Ahora le damos ejemplos de multiplicar por 2
// Entrada: un número, Salida: el número multiplicado por 2
entradas = [0, 1, 2, 3, 4, 5]
salidas_deseadas = [0, 2, 4, 6, 8, 10]

// Entrenamos al modelo con estos ejemplos
// (El entrenamiento es como repetir los ejercicios miles de veces)
para i en rango(1000)
  indice = i % 6
  error = ia_mlp_entrenar(modelo, entradas[indice], [salidas_deseadas[indice]])
fin

// Ahora probemos si aprendió
numero_a_predecir = 7
prediccion = ia_mlp_predecir(modelo, [numero_a_predecir])

imprimir("Predicción para ")
imprimir(numero_a_predecir)
imprimir(": ")
imprimir(prediccion[0]) // Mostramos la predicción

// ¡Verifiquemos!
esperado = numero_a_predecir * 2
si prediccion[0] == esperado
  imprimir("¡El modelo predijo correctamente! Ha aprendido a multiplicar por 2.")
sino
  imprimir("El modelo no ha aprendido bien. ¡Sigue practicando!")
fin
```

Este código crea un modelo de IA, le da ejemplos para que aprenda, y luego lo usa para predecir un resultado. Es como criar a un joven druida y enseñarle un hechizo.

### ¿Qué Puede Hacer la IA de `lg`?

Aunque el MLP es simple, es muy versátil. Puedes usarlo para:

*   **Predecir valores:** Como en el ejemplo, predecir el siguiente número en una secuencia.
*   **Clasificar datos:** Decir si un correo electrónico es spam o no, o si una imagen muestra un gato o un perro (con más datos).
*   **Generar texto:** Crear poemas o diálogos simples.
*   **Controlar robots:** Decidir qué movimiento debe hacer un robot en un laberinto.

El hecho de que `lg` tenga esta capacidad de IA integrada desde el principio es lo que lo hace tan especial. Mientras que otros lenguajes requieren instalar librerías de terceros como TensorFlow o PyTorch, `lg` lo tiene en su núcleo. Esto significa que puedes empezar a experimentar con la IA desde el primer día, directamente en tu teléfono. Es una oportunidad única para que los jóvenes aprendan los fundamentos de la IA de una manera práctica y tangible [[31]].

## Proyectos Finales: Construye tu Propia Aventura con `lg`

¡Felicidades, valiente explorador! Has llegado al final de este manual de instrucciones y has aprendido los secretos más profundos de `lg`. Ahora es tu turno de crear algo increíble. Estos proyectos finales están diseñados para que apliques todo lo que has aprendido y construyas tu propia aventura.

### Proyecto 1: El Detector de Spam de la Abuela

Tu abuela ha recibido muchos correos electrónicos basura y no sabe cómo distinguirlos. ¡Crea un detector de spam simple usando `lg`! El programa leerá un texto y dirá si es probable que sea spam.

**Pasos:**
1.  Crea una lista de palabras "sospechosas" que suelen estar en correos de spam: `["GRATIS", "GANA DINERO", "HEREDAD", "VIAGUA"]`.
2.  Crea una función `es_spam(texto)` que use el operador `en` para buscar estas palabras en el `texto`.
3.  Si encuentra una palabra sospechosa, la función debe retornar `verdadero`. Si no, debe retornar `falso`.
4.  Prueba tu detector con varios textos, algunos spam y otros normales.

```lg
// Ejemplo de inicio
funcion es_spam(texto)
  palabras_sospechosas = ["GRATIS", "GANA DINERO", "HEREDAD"]
  // Tu código aquí: usar 'en' para buscar en 'texto' y en 'palabras_sospechosas'
  // Retornar verdadero o falso según corresponda
fin

// Pruebas
mensaje1 = "¡GANA DINERO fácil y rápido!"
si es_spam(mensaje1)
  imprimir("¡ALERTA DE SPAM!")
sino
  imprimir("Mensaje seguro.")
fin
```

### Proyecto 2: El Laberinto de la Memoria

Vamos a crear un pequeño juego de texto en la terminal. El jugador caminará por un laberinto y deberá encontrar el tesoro. Usaremos el motor TUI de `lg` para dibujar el laberinto en la pantalla y la función `memoria()` para hacer que el juego sea más difícil.

**Pasos:**
1.  Define un laberinto como un string con saltos de línea.
2.  Usa la función `imprimir()` para dibujar el laberinto en la pantalla en cada movimiento.
3.  Usa la función `memoria()` al principio del juego y después de cada movimiento para mostrar al jugador cuánto espacio está usando el juego.
4.  Usa un bucle `mientras` para que el juego continúe hasta que el jugador encuentre el tesoro ('T').
5.  Usa `si...sino` para manejar los movimientos del jugador (arriba, abajo, izquierda, derecha).

```lg
// Ejemplo de inicio
funcion jugar_laberinto()
  laberinto = "
  ############
  #          T#
  # ######## #
  # #      # #
  # # #### # #
  #      #   #
  ###########"

  // Coordenadas del jugador
  x = 1
  y = 1

  imprimir("¡Bienvenido al Laberinto! Encuentra la 'T' para ganar.")
  imprimir("Usa 'w', 'a', 's', 'd' para moverte. Presiona 'q' para salir.")

  mientras true
    // Dibujar el laberinto (limpiar pantalla primero si fuera posible con TUI)
    imprimir(laberinto)
    imprimir("Memoria usada: ")
    imprimir(memoria())

    // Leer la entrada del jugador (usando una función de lectura si existe)
    // entrada = leer()

    // Actualizar coordenadas según 'entrada'
    // Validar si el movimiento es válido (no chocar con una pared '#')
    // Si el jugador encuentra 'T', imprimir "¡Ganaste!" y salir del bucle

  fin
fin

// jugar_laberinto()
```

### Proyecto 3: El Mentor de IA Personal

Crea un mentor de IA que te ayude a resolver problemas matemáticos. Usaremos el sistema MLP de `lg` para que aprenda a sumar, restar y multiplicar.

**Pasos:**
1.  Crea un MLP que acepte dos números como entrada y devuelva un número como salida.
2.  Prepara conjuntos de datos para entrenar al modelo para cada operación:
    *   **Suma:** `(2, 3)` -> `5`, `(1, 1)` -> `2`, etc.
    *   **Resta:** `(5, 3)` -> `2`, `(10, 4)` -> `6`, etc.
    *   **Multiplicación:** `(2, 4)` -> `8`, `(3, 3)` -> `9`, etc.
3.  Entrena el modelo con todos estos datos.
4.  Crea un bucle interactivo donde el usuario pueda preguntar al modelo "cuánto es 5 + 3?".
5.  Tu programa debe procesar la pregunta del usuario, pasar los números al MLP y mostrar la predicción.

Este proyecto te da una visión profunda de cómo funcionan los modelos de IA. No es magia; es aprender patrones a partir de ejemplos. Has aprendido a construir tu propio pequeño cerebro artificial.

## Extensiones nuevas (`lg_extras.h`)

El interprete incluye el modulo `lg_extras.h` (se incluye en `lg.c` antes de
`llamar_funcion`). Todas las funciones se llaman como las demas: `funcion(args)`.

### Simplicidad y recomendaciones
- `recomendacion()` devuelve un consejo de programacion.
- `revisar("archivo.pj")` devuelve una lista de avisos: lineas muy largas,
  tabuladores, espacios al final y bloques sin `fin`.
- `ayuda()` devuelve la lista de funciones nuevas.

### Multiplataforma, .exe, APK y servidor
- `sistema_operativo()` devuelve `linux`, `macos`, `windows` o `android`.
- `orden_compilacion("linux|macos|windows|android|servidor")` devuelve el comando
  listo para construir o ejecutar en ese destino.
- `make compilar-linux`, `make compilar-macos`, `make compilar-windows` (MinGW),
  `bash scripts/compilar_todo.sh apk` y `bash scripts/compilar_todo.sh servidor`.
- El workflow `.github/workflows/multiplataforma.yml` compila en Linux, macOS y Windows.

### Seguridad / hacking etico
- `sha256(texto)` devuelve el hash SHA-256 en hexadecimal.
- `base64(texto)` y `base64_decodificar(texto)`.
- `hex_codificar(texto)` y `hex_decodificar(texto)`.
- `cifrar_xor(texto, clave)` devuelve hexadecimal; `descifrar_xor(hex, clave)` recupera el texto.
- `generar_clave(largo)` genera una clave aleatoria; `fuerza_clave(clave)` da 0 a 100.
- `puerto_abierto(host, puerto)` devuelve 1 si el puerto TCP acepta conexion.

Usa estas funciones solo en sistemas que te pertenecen o con autorizacion escrita.

### Computacion cuantica
- `q = qubit_crear(n)` crea un registro de n qubits (1 a 10), todos en |0>.
- `qubit_h(q, i)`, `qubit_x(q, i)`, `qubit_z(q, i)` aplican compuertas de un qubit.
- `qubit_cnot(q, control, objetivo)`.
- `qubit_medir(q, i)` mide y colapsa el qubit i. Devuelve 0 o 1.
- `qubit_prob(q, estado)` devuelve la probabilidad del estado (entero 0..2^n-1).
- `qubit_estado(q)` devuelve las amplitudes como texto.
- `qubit_liberar(q)` libera el registro.

Ejemplo (estado de Bell):
```
q = qubit_crear(2)
qubit_h(q, 0)
qubit_cnot(q, 0, 1)
imprimir(qubit_estado(q))   # 0.7071|00> + 0.7071|11>
```

### Llave de destruccion / autodestruccion
- `llave_destruccion("clave")` registra la llave (se guarda como hash SHA-256).
- `hay_llave()` devuelve 1 si hay llave registrada.
- `autodestruir("clave")` verifica la llave. Si es correcta, borra de forma segura
  (sin que el compilador lo optimice) todas las variables y su memoria reservada
  (textos, listas, diccionarios, matrices), las variables de closures, el codigo
  fuente cargado, la clave, los qubits y la musica; cierra archivos, bases de datos
  y servidores, y termina el proceso. Si es incorrecta, devuelve 0 y el programa continua.
- Si la variable de entorno `LG_BORRAR_ORIGEN=1` esta activa, tambien borra el
  archivo `.pj` que se ejecuta. Por defecto no se borra ningun archivo.

### Musica
- `p = musica_crear()` crea una pista.
- `musica_nota(p, frecuencia, ms)` agrega una onda senoidal.
- `musica_tono(p, "LA4", ms)` acepta notas `DO RE MI FA SOL LA SI` con octava 0-8
  y alteraciones `#` o `b`; tambien acepta nombres en ingles `C D E F G A B`.
- `musica_acorde(p, "DO4,MI4,SOL4", ms)` mezcla varias notas.
- `musica_silencio(p, ms)` agrega silencio.
- `musica_guardar(p, "cancion.wav")` exporta un WAV mono 16 bits a 44100 Hz.
- `musica_duracion(p)` devuelve la duracion en milisegundos.
- `musica_liberar(p)` libera la pista.

## Mejoras nuevas (`lg_mejoras.h` y `lg_crypto.h`)

Forman parte del interprete: no hace falta instalar nada extra.

### Texto y conversion
- `a_cadena(valor)` convierte numero, texto, lista, diccionario o matriz a texto.
- `reemplazar(texto, viejo, nuevo)` cambia todas las apariciones.
- `recortar(texto)` quita espacios al inicio y al final.
- `invertir(texto)` invierte el texto (respeta tildes y enie); `invertir(lista)` invierte una lista.
- `repetir(texto, n)` repite el texto n veces.
- `empieza_con(t, s)`, `termina_con(t, s)`, `contiene(t, s)` devuelven 1 o 0.
- `formato("Hola {}, tienes {}", ["Ana", 3])` rellena cada `{}` con un elemento de la lista.

### Listas y numeros
- `rango(ini, fin [, paso])` devuelve una lista de numeros (no incluye `fin`).
- `ordenar(lista)` devuelve una lista nueva ordenada (numeros o textos).
- `min(x)`, `max(x)` aceptan una lista o dos numeros; `suma(lista)` o `suma(a, b, ...)`.
- `redondear(x [, decimales])`, `piso(x)`, `techo(x)`.
- `aleatorio(ini, fin)` devuelve un entero entre ini y fin (ambos incluidos). Usa `semilla(n)` para repetir la misma serie.

### Entrada y tiempo
- `leer_linea(["pregunta"])` muestra la pregunta (si se pasa) y lee una linea del teclado.
- `hora()` devuelve los segundos desde 1970; `fecha()` devuelve texto `AAAA-MM-DD HH:MM:SS`.

### Cifrado moderno autenticado
- `cifrar_seguro(texto, clave)` devuelve un paquete en hexadecimal.
  Formato: version (1 byte, valor 1) + sal aleatoria (16 bytes) + nonce aleatorio (12 bytes)
  + texto cifrado + etiqueta Poly1305 (16 bytes).
  La clave de 32 bytes se deriva con PBKDF2-HMAC-SHA256 (600000 iteraciones).
  El cifrado y la etiqueta usan ChaCha20-Poly1305 (RFC 8439).
- `descifrar_seguro(paquete, clave)` devuelve el texto original.
  Si la clave es incorrecta o el paquete fue modificado, devuelve `""` y muestra un aviso;
  el programa continua.
- Guarda el paquete completo: si cambias un solo caracter, la comprobacion falla.
- Los vectores de prueba de las primitivas (OpenSSL y RFC 8439) estan en
  `tests/vectores_crypto.txt`; `tests/test_crypto.c` los comprueba.

Ejemplos: `demo_mejoras.pj` y `test_mejoras.pj`.

### Nivel 6: biblioteca ampliada y herramientas propias

- **Tipos y listas:** `tipo_de`, `es_numero`, `es_texto`, `es_lista`, `es_dict`, `es_matriz`,
  `contar`, `primero`, `ultimo`, `aplanar`, `rebanar(lista|texto, ini, fin)`, `indice`,
  `insertar`, `quitar`, `concatenar`, `clonar`, `valores`, `tiene_clave`, `unica`.
- **Texto:** `capitalizar`, `separar(texto, sep)`, `contar_ocurrencias`, `coincide(texto, patron)`
  (comodines propios `*` y `?`), `codigo_caracter`, `caracter_de`, `solo_espacios`.
- **Matematicas:** `aseno`, `acoseno`, `atano`, `atan2`, `log10`, `log2`, `raiz_cubica`,
  `signo`, `limitar`, `truncar`, `mcd`, `mcm`, `factorial`, `es_primo`, `promedio`,
  `mediana`, `desviacion`, `pi`, `e`, `grado_a_radian`, `radian_a_grado`, `aleatorio_seguro`.
- **Archivos y rutas:** `leer_texto`, `guardar_texto`, `anexar_texto`, `existe_archivo`,
  `tamano_archivo`, `borrar_archivo`, `listar_archivos`, `crear_carpeta`, `ruta_unir`, `ruta_actual`.
- **Tiempo:** `dormir(ms)`, `fecha_formato(segundos, formato)`.
- **Pruebas:** `prueba_iniciar(nombre)`, `verificar(cond, [msg])`, `verificar_igual(a, b, [msg])`,
  `verificar_distinto(a, b, [msg])`, `prueba_resumen()`.
- **Formateador:** `formatear_texto(texto)`, `formatear_archivo(ruta)` crea `ruta.bak`.
- **Paquetes:** `paquete_instalar("archivo.lgpkg")`, `paquete_listar()`, `paquete_importar("nombre")`.
  La herramienta `herramientas/gestor.pj` ofrece `instalar`, `listar` e `importar`.
- **FFI:** `nativa_cargar(ruta)`, `nativa_existe(id, "funcion")`,
  `nativa_llamar_real(id, "funcion", [args])`, `nativa_llamar_entero(id, "funcion", [args])`,
  `nativa_cerrar(id)`. Usar solo bibliotecas propias o autorizadas.
- **Procesos (POSIX):** `proceso_lanzar("archivo.pj")` devuelve el PID,
  `proceso_esperar(pid)` devuelve el codigo de salida, `proceso_terminar(pid)` lo detiene.
- **Diagnostico:** `traza(1|0)`, `argumentos()`, `argumento(n)`, `version()`.
  La pila de llamadas se muestra en errores no capturados.

La especificacion completa esta en `docs/ESPECIFICACION.md` y la auditoria en
`docs/AUDITORIA.md`. Ejemplos: `tests/test_nivel6.pj` y `tests/test_ffi.pj`.

## Nivel 7: motores propios nuevos

- **Expresiones regulares propias** (NFA Thompson, sin retroceso):
  `regex_coincide(texto, patron)` devuelve 1 si todo el texto coincide.
  `regex_buscar(texto, patron)` devuelve `[inicio, fin]` o `[]`.
  `regex_todos(texto, patron)` devuelve la lista de coincidencias.
  `regex_reemplazar(texto, patron, reemplazo)` reemplaza todas.
  Patron: `.`, `*`, `+`, `?`, `|`, `(...)`, `[abc]`, `[^abc]`, `[a-z]`,
  `\d`, `\w`, `\s` (y `\D`, `\W`, `\S`), `\n`, `\t`, `\r`, escapes y anclas `^`, `$`.
- **Compresion LZ propia** (formato `LZL1`): `comprimir_texto(texto)` devuelve hex,
  `descomprimir_texto(hex)` devuelve el texto, `comprimir_archivo(origen, destino)`
  y `descomprimir_archivo(origen, destino)` trabajan con bytes.
- **Base clave-valor propia en archivo** (formato `LGKV1`, guardado atomico):
  `kv_abrir(ruta)` devuelve el id; `kv_cerrar(id)`; `kv_poner(id, clave, valor)`;
  `kv_obtener(id, clave)`; `kv_existe(id, clave)`; `kv_borrar(id, clave)`;
  `kv_listar(id)`; `kv_contar(id)`; `kv_limpiar(id)`; `kv_volcar(id)` devuelve diccionario.
- **Analizador estatico propio**: `analizar_texto(texto)` y `analizar_archivo(ruta)`
  devuelven un diccionario con `ok`, `lineas`, `funciones`, `errores`, `avisos`.
  La herramienta `herramientas/analizador.pj` imprime el informe.
  Ejemplos: `demo_nivel7.pj` y `tests/test_nivel7.pj`.

## Nivel 8: bytecode, VM propia y recolector de memoria

- **Terminal:** `./lg --vm archivo.pj` compila y ejecuta en la VM;
  `./lg --bc archivo.pj` muestra el bytecode desensamblado.
- **Compilar y ejecutar desde PJScript:**
  - `vm_evaluar(texto)` compila y ejecuta; devuelve la salida como texto.
  - `vm_compilar(texto)` y `vm_compilar_archivo(ruta)` devuelven un id de modulo.
  - `vm_ejecutar(id)` ejecuta el modulo y devuelve su salida.
  - `vm_desensamblar(id)` devuelve el listado de bytecode legible.
  - `vm_info(id)` devuelve un diccionario con `codigo`, `constantes`,
    `funciones`, `globales`, `inicio` y `clases`.
  - `vm_liberar(id)` quita el modulo de la tabla (hasta 16 abiertos a la vez).
- **Bytecode portable:** formato `LGBYT1` (con una seccion opcional al final
  para las clases). `vm_bytecode_hex(id)` devuelve el modulo en hex;
  `vm_cargar_bytecode(hex)` lo carga y devuelve un id nuevo.
- **Recolector mark-sweep propio:** `vm_gc_recolectar()` fuerza una recoleccion
  y devuelve cuantos objetos libero; `vm_gc_estado()` devuelve un diccionario
  con `objetos`, `bytes`, `umbral`, `recolecciones` y `liberados`.
- **Subconjunto que compila la VM:** numeros, texto, listas, diccionarios
  (`{"clave": valor}`, indices `d["k"]`, punto `d.k`, `para ... en` recorre
  claves), variables globales, variables locales y parametros en funciones,
  `retornar`, `imprimir`, `si`/`sino`/`sino si`, `mientras`, `para ... en`,
  `intentar`/`capturar` (deja el texto del error en la variable `error`),
  clases con metodos (`clase`, `funcion` dentro de la clase, `nuevo Clase(args)`,
  `esto.campo`, `objeto.metodo(args)`; el constructor es el metodo `crear`),
  funciones recursivas, operadores aritmeticos, comparaciones, `&&`, `||`,
  `!`/`no`, y las nativas de la VM: `abs`, `raiz`, `piso`, `techo`, `redondeo`,
  `seno`, `coseno`, `potencia`, `min`, `max`, `longitud`, `tipo_de`, `cadena`,
  `numero`, `agregar`, `rango`, `tiene_clave`, `claves`.
  No compila todavia `importar` ni `leer`; las clases solo van en el nivel
  superior y la asignacion con punto admite `a.b = v`, `a.b[i] = v` y `a[i] = v`.
  Ejemplos: `demo_nivel8.pj`, `tests/test_nivel8.pj`, `tests/test_nivel8_extra.pj`,
  `tests/vm_programa.pj`, `tests/vm_objetos.pj`.

## Nivel 9: pipelines (`|>`) y ADN nativo

- **Pipelines:** `valor |> funcion(args)` llama a `funcion` pasando `valor` como
  primer argumento, seguido de `args`. Se pueden encadenar:
  `5 |> doble() |> sumar(3)` da `13`. La etapa puede ser una funcion propia o
  una nativa (`"atggcc" |> secuencia_adn() |> transcribir()`). `|>` tiene menor
  precedencia que `*` y `||`; si se combina con `&&` o `||`, usar parentesis:
  `(5 |> doble()) == 10`.
- **Pipelines en la VM:** la VM compila `|>` a una llamada `LLAMA` con un
  argumento adicional. Solo sirven con funciones que la VM conoce (propias o
  nativas de la VM); las nativas ADN no estan en la VM.
- **Tipo ADN:** `secuencia_adn(texto)` crea un valor de tipo `adn` (las bases
  se guardan en mayusculas y solo se admite A, C, G y T). `tipo_de(adn)`
  devuelve `"adn"`; `a_cadena(adn)` devuelve la secuencia; `es_adn(v)` indica
  si es ADN; `longitud_bases(adn)` cuenta bases; `adn1 == adn2` compara
  secuencias.
- **Transcripcion:** `transcribir(adn)` devuelve texto de ARN con
  A→U, T→A, G→C, C→G.
- **Codones y traduccion:** `codones(adn)` devuelve una lista de tripletes
  completos (ignora bases sobrantes al final). `traducir(adn)` (alias
  `proteina`) devuelve la cadena de aminoacidos con la tabla estandar y se
  detiene en el primer codon de parada; tambien acepta texto de ARN con `U`
  (o texto de ADN con `T`).
- **Mutacion:** `mutar(adn, posicion, base)` o con nombres
  `mutar(adn, posicion: 3, base: "C")` (el orden de los nombres es libre).
  `posicion` es un entero 0-based dentro de la secuencia; `base` es A, C, G o T
  (minusculas permitidas). Devuelve un ADN nuevo y no modifica el original.
- **Errores capturables:** base invalida, secuencia invalida, posicion fuera de
  rango o no entera, argumentos faltantes o desconocidos, y funciones ADN
  aplicadas a valores que no son ADN.
- **Ejemplos:** `demo_nivel9.pj` y `tests/test_nivel9.pj`.

## Modulos opcionales

- **Juegos (Raylib):** `pj_raylib_wrapper.h`, `pj_raylib_wrapper.c` y `lg_juegos.h` ofrecen una API basica de ventana, dibujo, texto, teclado y raton. Requieren Raylib y no forman parte del build principal.
- **IDE (Flutter):** el directorio `pj_studio/` contiene una base de IDE multiplataforma para editar y ejecutar archivos `.pj`.
