# 🗺️ PJScript — Base de Datos de Estado (`info`)
**Autor:** Pedro José Alvarez Gutiérrez  
**Proyecto:** PJScript (`~/lg-language`) | **Hardware:** Termux (Helio P22, 6GB RAM) + antiX 32-bit  
**Última actualización:** 2026-12-17 | **Nivel actual:** 4/6 (Motor nativo + TUI + 3D wireframe)

---

## 📦 QUÉ TENGO (Archivos, módulos y capacidades en el repo)

### Núcleo y motores
- `lg.c` — Intérprete en C: parser, variables, scopes anidados, funciones de usuario, closures, `intentar/capturar`, control de flujo (`si`, `sino si`, `mientras`) y dispatch nativo.
- `motor_tui.h` — Motor TUI con `ncurses`, Scene Graph, colores, easing (9 curvas), keyframes, interactividad (`leer_tecla_especial`), `cambiar_texto()` y `demo_cubo3d()` wireframe.
- `PJSCRIPT_ROADMAP.md` — Esta base de datos de estado (accesible con el alias `info`).
- `README.md` — Documentación base del proyecto.

### Capacidades ya construidas en el historial del repo
- **OOP:** `clase`, `nuevo`, `esto.propiedad`, constructores con argumentos y mutación de estado.
- **JSON:** `a_json()` y `desde_json()` con serialización dinámica.
- **Módulos:** `importar()` (sintaxis dual con/sin paréntesis).
- **Red y Web:** servidor HTTP no-bloqueante (`select()`) y API REST.
- **IA / Cálculo:** redes neuronales (ej. XOR resuelto), operaciones matriciales/numéricas.
- **Archivos y tiempo:** manejo de archivos, fechas/tiempos y funciones de lista/texto.

### Scripts de prueba y demos relevantes (`.pj`)
- **TUI y animación:** `test_tui.pj`, `test_motor_tui.pj`, `test_colores.pj`, `test_rainbow.pj`, `test_texto.pj`, `test_animacion.pj`, `test_demo.pj`, `test_easing.pj`, `test_keyframes.pj`, `test_interactivo.pj`.
- **Simulación y 3D:** `test_difusion.pj` (difusión molecular en TUI), `test_cubo.pj` (cubo 3D wireframe rotando).
- **Lenguaje, OOP, JSON, módulos e IA:** `test_oop.pj`, `test_closures.pj`, `test_json.pj`, `test_modulos.pj`, `test_importar_doble.pj`, `test_ia.pj`, `red_neuronal.pj`, `red_xor_final.pj`, `repl.pj`.

---

## ✅ QUÉ HE CONSEGUIDO (Hitos cumplidos)
- [x] Intérprete nativo en C compilable en Termux (`lg.c`).
- [x] OOP completo con instancias, métodos y propiedades.
- [x] Serialización y parseo JSON nativo (`a_json()`, `desde_json()`).
- [x] Sistema de módulos (`importar()`).
- [x] Servidor HTTP no-bloqueante y demos de API/web/IA.
- [x] Motor TUI con Scene Graph, 7 colores, texto en tiempo real y lectura de teclas.
- [x] 9 curvas de easing y secuencias de keyframes.
- [x] Simulación de difusión molecular en TUI (`test_difusion.pj`).
- [x] Primer ladrillo 3D por software: cubo wireframe rotando en terminal (`demo_cubo3d` / `test_cubo.pj`).
- [x] Bug resuelto: `val_copy()` debe copiar siempre todos los campos nuevos de `struct Valor` (como `nodo_idx` y `escena_idx`) para evitar nodos apuntando al índice `0`.

---

## ⬜ QUÉ ME FALTA (Pendientes y próximos pasos)

### Corto plazo (Gráficos 3D, Web/SVG y orden)
- [ ] **3D sólido con Z-buffer:** rellenar caras y ocultar superficies traseras en `motor_tui.h`.
- [ ] **Exportación SVG + salida hacia navegador:** generar vectores/HTML desde PJScript para visualizar en navegador.
- [ ] **Commit limpio en GitHub:** subir `lg.c`, `motor_tui.h`, `PJSCRIPT_ROADMAP.md` y pruebas `.pj` sin los scripts temporales de `_ruido_local/`.

### Nivel 5 (Madurez del lenguaje)
- [ ] **Garbage Collector (GC):** sustituir o complementar la liberación manual (`val_free`).
- [ ] **Bytecode / VM:** evolucionar desde tree-walking a ejecución por bytecode para mayor velocidad.
- [ ] **Errores robustos:** mensajes con línea/columna y recuperación más limpia.
- [ ] **Suite de tests automatizada:** correr pruebas de regresión con un solo comando.
- [ ] **Formateador y documentación:** estándar de estilo y guía de referencia actualizada.
