# PJScript: El Sistema Operativo de la Realidad

## Manifiesto de Aceptación

Hoy, los lenguajes de programación obligan al ser humano a traducir su intención en instrucciones mecánicas. Python, Rust, JavaScript y C++ asumen que la máquina es tonta y el programador es paciente. PJScript rompe ese contrato.

PJScript no es un lenguaje. Es un **sistema operativo para la realidad**. Su objetivo es que el programador exprese *qué quiere*, y el lenguaje decida *cómo*, *dónde* y *cuándo* ejecutarlo, con conciencia de física, seguridad y hardware.

Los 7 pilares siguientes no son ideas. Son especificaciones concretas, con sintaxis y arquitectura en C. Cada una es implementable sobre la base actual de PJScript (escrito 100% en C, con VM propia, GC, FFI, HTTP, SQLite, criptografía y simulador cuántico).

---

## Pilar 1: Programación por Intención

### Concepto filosófico

El programador deja de escribir algoritmos. Describe el resultado deseado y las restricciones (tiempo, energía, precisión). Un motor de IA local embebido (un modelo pequeño y cuantizado, corriendo en la propia VM) compila esa intención al bytecode óptimo. El código deja de ser una receta y se convierte en un contrato.

Esto cambia las reglas del juego: el lenguaje deja de ser un traductor literal y se vuelve un **compañero de razonamiento**. El programador piensa en objetivos; la máquina piensa en caminos.

### Sintaxis

```pj
intención ordenar_clientes_por_riesgo {
    datos: clientes.csv
    objetivo: minimizar morosidad
    restricciones: tiempo < 2s, memoria < 100MB
    salida: ranking
}

# El motor genera automáticamente el algoritmo óptimo
resultado = ejecutar_intención(ordenar_clientes_por_riesgo)
```

### Arquitectura técnica (C)

```c
typedef struct {
    char nombre[64];
    char datos[256];          /* fuente de datos */
    char objetivo[256];      /* descripción en lenguaje natural */
    int tiempo_max_ms;
    long memoria_max_bytes;
    char salida[64];
} LgIntencion;

typedef struct {
    LgIntencion intenciones[64];
    int n;
    /* Motor de IA embebido: modelo cuantizado en memoria */
    void *modelo_ia;         /* pesos del modelo local */
    int (*inferir)(const char *texto, char *bytecode, size_t cap);
} LgMotorIntencion;

/* Compila una intención a bytecode optimizado */
int lg_intencion_compilar(LgMotorIntencion *m, LgIntencion *i, Lg8Modulo *out);
```

El motor de IA local (un modelo de ~10MB cuantizado a int8) recibe la descripción en texto y genera una secuencia de operaciones. Esa secuencia se compila al bytecode existente de la VM (`Lg8Modulo`). El programador nunca ve el algoritmo; solo ve el resultado.

---

## Pilar 2: Tipos Cuánticos

### Concepto filosófico

Una variable puede estar en **superposición**: no tiene un valor único hasta que se la "observa". Mientras no se observe, toda operación se aplica a todos los estados posibles a la vez. Al observarla, colapsa a un valor clásico. Esto permite escribir algoritmos que exploran exponencialmente más caminos que los clásicos, y mapean directamente a QPUs reales cuando están disponibles.

### Sintaxis

```pj
q = superposicion(0, 1)          # q está en |0⟩ y |1⟩ a la vez
q = hadamard(q)                  # superposición uniforme
resultado = observar(q)          # colapsa a 0 o 1
imprimir resultado
```

### Arquitectura técnica (C)

```c
typedef struct {
    int n_qubits;
    /* Amplitudes complejas: 2^n estados */
    double *amplitud_real;
    double *amplitud_imag;
    int observado;
    double valor_colapsado;
} LgTipoCuantico;

typedef struct {
    LgTipoCuantico *estado;
    int qpu_disponible;       /* 1 si hay QPU real */
    int (*ejecutar_en_qpu)(LgTipoCuantico *e);
} LgBackendCuantico;

/* Aplica una puerta cuántica a un qubit */
void lg_qpu_puerta(LgTipoCuantico *e, int qubit, const char *puerta);

/* Observa (colapsa) el estado */
double lg_qpu_observar(LgTipoCuantico *e);
```

En memoria, un tipo cuántico es un vector de amplitudes de tamaño `2^n`. Las operaciones cuánticas son multiplicaciones de matrices unitarias. Si `qpu_disponible == 1`, el estado se envía a la QPU real mediante FFI; si no, se simula localmente (hasta ~30 qubits en hardware clásico).

---

## Pilar 3: Memoria Viva y Consciente

### Concepto filosófico

Los datos no son inertes. Tienen **comportamiento emergente**: se auto-organizan, se auto-validan, se comprimen o se cifran según el contexto, sin intervención manual. Un dato "sabe" si es sensible, si es grande, si se accede mucho, y actúa en consecuencia.

### Sintaxis

```pj
datos = memoria_viva(clientes.csv)
# El dato se auto-comprime si es grande
# Se auto-cifra si contiene campos sensibles (DNI, tarjeta)
# Se auto-valida contra un esquema inferido
datos.agregar(nuevo_cliente)
```

### Arquitectura técnica (C)

```c
typedef enum { LG_MEM_PLANO, LG_MEM_COMPRIMIDO, LG_MEM_CIFRADO } LgMemEstado;

typedef struct {
    void *payload;
    size_t tamaño;
    LgMemEstado estado;
    int accesos_recientes;
    int sensible;              /* detectado por heurística */
    /* Comportamiento emergente */
    void (*auto_organizar)(struct LgMemViva *self);
    void (*auto_validar)(struct LgMemViva *self);
} LgMemViva;

void lg_mem_viva_actualizar(LgMemViva *m) {
    if (m->tamaño > 1024*1024 && m->estado == LG_MEM_PLANO)
        lg_mem_comprimir(m);
    if (m->sensible && m->estado != LG_MEM_CIFRADO)
        lg_mem_cifrar(m);
    if (m->accesos_recientes > 1000)
        lg_mem_reorganizar(m);   /* cambiar layout para cache */
}
```

Cada estructura de dato lleva un "comportamiento" (punteros a funciones) que se invoca automáticamente cuando el dato cambia. El programador no llama a `comprimir()` ni `cifrar()`: el dato decide por sí mismo.

---

## Pilar 4: Ejecución Multi-Realidad

### Concepto filosófico

El código es agnóstico al hardware. Un decorador nativo decide en qué dispositivo (CPU, GPU, QPU, Edge, Nube) se ejecuta cada función, según eficiencia y seguridad. El programador escribe una vez; la realidad elige dónde corre.

### Sintaxis

```pj
@en_gpu
funcion procesar_imagen(img) {
    # se ejecuta en la GPU automáticamente
}

@en_edge
funcion sensor_temperatura() {
    # se ejecuta en el dispositivo Edge
}

@en_nube
funcion analizar_datos_bigdata(datos) {
    # se despliega en la nube
}

@en_qpu
funcion factorizar(n) {
    # se ejecuta en una QPU real
}
```

### Arquitectura técnica (C)

```c
typedef enum { LG_TARGET_CPU, LG_TARGET_GPU, LG_TARGET_QPU,
               LG_TARGET_EDGE, LG_TARGET_NUBE } LgTarget;

typedef struct {
    char nombre[64];
    LgTarget target_preferido;
    LgTarget target_actual;
    int (*compilar_para)(LgTarget t, Lg8Modulo *m, void **binario);
    int (*ejecutar_en)(LgTarget t, void *binario);
} LgFuncionMultiRealidad;

/* Despachador: elige el target óptimo */
LgTarget lg_mr_elegir_target(LgFuncionMultiRealidad *f, Lg8Modulo *m) {
    if (f->target_preferido != LG_TARGET_CPU) return f->target_preferido;
    /* Heurística: si hay muchas operaciones matriciales -> GPU */
    if (lg_mr_cuenta_matmul(m) > 100) return LG_TARGET_GPU;
    return LG_TARGET_CPU;
}
```

El compilador genera variantes del bytecode para cada target. El despachador elige la mejor según el hardware disponible y las restricciones del decorador. Si el target preferido no está disponible, cae a CPU con un aviso.

---

## Pilar 5: Programación Reversible

### Concepto filosófico

Basada en el principio de Landauer: borrar información cuesta energía. La programación reversible permite deshacer operaciones sin pérdida de información ni costo energético. Ideal para criptografía (no dejar rastros) y simulaciones (rebobinar el tiempo).

### Sintaxis

```pj
reversible funcion cifrar_reversible(texto, clave) {
    # Toda operación es invertible
    resultado = texto xor clave
    retornar resultado
}

# Deshacer la operación sin costo
original = deshacer(cifrar_reversible, resultado, clave)
```

### Arquitectura técnica (C)

```c
typedef struct {
    char op[16];              /* operación realizada */
    void *estado_antes;       /* snapshot del estado previo */
    size_t tamaño;
} LgPasoReversible;

typedef struct {
    LgPasoReversible *pasos;
    int n_pasos;
    int capacidad;
} LgHistorialReversible;

/* Ejecuta una operación y registra cómo deshacerla */
void lg_rev_ejecutar(LgHistorialReversible *h, const char *op, void *estado_antes, size_t tam) {
    /* Guardar estado antes (no borrar, solo referenciar) */
    h->pasos[h->n_pasos].estado_antes = estado_antes;
    strcpy(h->pasos[h->n_pasos].op, op);
    h->pasos[h->n_pasos].tamaño = tam;
    h->n_pasos++;
}

/* Deshace la última operación */
void lg_rev_deshacer(LgHistorialReversible *h) {
    if (h->n_pasos == 0) return;
    h->n_pasos--;
    /* Restaurar estado_antes sin borrar información */
    memcpy(estado_actual, h->pasos[h->n_pasos].estado_antes,
           h->pasos[h->n_pasos].tamaño);
}
```

Toda operación reversible guarda un puntero al estado anterior (no una copia, para evitar costo). Al deshacer, se restaura el puntero. No se borra nada: la información se conserva, cumpliendo Landauer.

---

## Pilar 6: Simulación del Universo Nativa

### Concepto filosófico

La física (cuántica, relatividad, termodinámica) son ciudadanos de primera clase del lenguaje. No son bibliotecas: son primitivas. El programador puede simular el universo con la misma naturalidad que suma dos números.

### Sintaxis

```pj
# Relatividad: dilatación temporal
t = tiempo_relativo(v = 0.9c, t0 = 10s)   # t ≈ 22.94s

# Termodinámica: entropía de un sistema
s = entropia(sistema)

# Física cuántica: entrelazamiento
a, b = entrelazar(q1, q2)
# Medir a colapsa b instantáneamente

# Gravedad: curvatura del espacio-tiempo
g = curvatura_espaciotiempo(masa = sol, distancia = 1UA)
```

### Arquitectura técnica (C)

```c
typedef struct { double x, y, z, t; } LgEspacioTiempo;

/* Dilatación temporal relativista */
double lg_fisica_tiempo_relativo(double v, double t0) {
    double c = 299792458.0;
    double gamma = 1.0 / sqrt(1.0 - (v*v)/(c*c));
    return gamma * t0;
}

/* Entropía de Shannon/Boltzmann */
double lg_fisica_entropia(double *probabilidades, int n) {
    double s = 0.0;
    for (int i = 0; i < n; i++)
        if (probabilidades[i] > 0)
            s -= probabilidades[i] * log(probabilidades[i]);
    return s;
}

/* Entrelazamiento: crea un estado de Bell */
void lg_fisica_entrelazar(LgTipoCuantico *a, LgTipoCuantico *b) {
    /* |Ψ⟩ = (|00⟩ + |11⟩) / √2 */
    a->amplitud_real[0] = 1.0/sqrt(2.0);
    a->amplitud_real[3] = 1.0/sqrt(2.0);
    b->amplitud_real[0] = 1.0/sqrt(2.0);
    b->amplitud_real[3] = 1.0/sqrt(2.0);
}
```

Las primitivas físicas son funciones nativas de la VM, compiladas a bytecode como cualquier otra. Se ejecutan con la precisión de `double` (IEEE 754) y pueden delegarse a GPU si el decorador `@en_gpu` está presente.

---

## Pilar 7: Lenguaje que Aprende de Ti

### Concepto filosófico

El ecosistema observa cómo codificas, qué patrones usas, qué errores cometes, y se adapta. Sugiere atajos, completa código y evoluciona su propia sintaxis para ajustarse a tu estilo cognitivo. El lenguaje deja de ser estático y se vuelve un **espejo del programador**.

### Sintaxis

```pj
# El lenguaje aprende tu estilo automáticamente
aprender("guardar", "Ctrl+S")   # registras un patrón
sug = sugerencias()             # sugiere atajos personalizados
# sug = ["guardar -> Ctrl+S"]

# Evolución del estilo
estilo = aprender_estilo("auto")  # detecta tu estilo de indentación
```

### Arquitectura técnica (C)

```c
typedef struct {
    char nombre[64];          /* patrón de uso */
    char sugerencia[256];     /* atajo sugerido */
    int usos;                 /* frecuencia */
} LgPatronAprendido;

typedef struct {
    LgPatronAprendido patrones[32];
    int n_patrones;
    char estilo_indentacion[8]; /* "4 espacios", "2 espacios", "tabs" */
    int aprendizaje_activo;
    /* Persistencia */
    int (*guardar)(const char *ruta);
    int (*cargar)(const char *ruta);
} LgMotorAprendizaje;

/* Registra un patrón de uso */
int lg_aprender(LgMotorAprendizaje *m, const char *uso, const char *sugerencia);

/* Sugiere atajos con usos >= 3 */
Valor lg_sugerencias(LgMotorAprendizaje *m);
```

El motor observa cada comando ejecutado, cada error y cada patrón de escritura. Los patrones con frecuencia ≥ 3 se convierten en sugerencias. El estilo se persiste en un archivo local (`.pj_estilo`) y se carga al iniciar.

---

## Características Disruptivas Adicionales

### Tipos Biológicos Nativos (ADN)

```pj
# Secuencia de ADN como tipo nativo
sec = secuencia_adn("ATGCGTACG")
arn = transcribir(sec)              # ATGCGTACG -> AUGCGUACG
prot = traducir(arn)               # AUGCGUACG -> M R T
mut = mutar(sec, posicion=3, base="T")  # mutación puntual
```

Arquitectura en C:

```c
typedef struct {
    char *bases;              /* "ATGC..." */
    int longitud;
    int complementario;       /* 1 si es cadena complementaria */
} LgSecuenciaADN;

LgSecuenciaADN *lg_adn_crear(const char *bases);
char *lg_adn_transcribir(LgSecuenciaADN *s);   /* ADN -> ARN */
char *lg_adn_traducir(const char *arn);        /* ARN -> proteína */
void lg_adn_mutar(LgSecuenciaADN *s, int pos, char base);
```

### Programación Fluida (Pipelines)

```pj
resultado = datos
    |> filtrar(x => x > 0)
    |> mapear(x => x * 2)
    |> reducir((a, b) => a + b)
```

El operador `|>` toma la salida de la izquierda y la pasa como primer argumento de la función de la derecha. Se compila a una secuencia de `LLAMA` en el bytecode, sin variables intermedias.

### Criptografía Post-Cuántica por Defecto

Toda comunicación (HTTP, sockets, archivos) usa por defecto:
- **ChaCha20-Poly1305** para cifrado simétrico (ya implementado).
- **Kyber** (ML-KEM) para intercambio de claves post-cuántico.
- **Dilithium** (ML-DSA) para firmas digitales.

```pj
# Todo es seguro por defecto
servidor_iniciar(8080)   # TLS post-cuántico automático
http_get("https://api.ejemplo.com")  # cifrado post-cuántico
```

---

## Conclusión

PJScript no busca ser un lenguaje más. Busca ser el **lenguaje final**: aquel en el que el programador describe la realidad y la máquina la ejecuta, con conciencia de física, seguridad y hardware.

Los 7 pilares presentados aquí son especificaciones técnicas, no sueños. Cada uno tiene sintaxis, estructuras en C y un camino de implementación sobre la base existente. El futuro no es incremental: es singular.

> *"El mejor lenguaje es aquel que desaparece, porque el programador solo ve su intención."* — Manifiesto PJScript
EOF
echo done