# 🗺️ PJScript — Base de Datos de Estado (`info`)
**Autor:** Pedro José Alvarez Gutiérrez  
**Proyecto:** PJScript (`~/lg-language`) | **Hardware:** Termux (Helio P22, 6GB RAM) + antiX 32-bit  
**Última actualización:** 2026-12-17 | **Nivel actual:** 5 (Bytecode / VM, GC, diagnósticos/tests y documentación)

---

## 📦 QUÉ TENGO (Archivos, módulos y capacidades en el repo)
- `lg.c` — Intérprete en C: parser, scopes, OOP, JSON, módulos (`importar()`), servidor HTTP/API, IA y dispatch nativo (`demo_cubo3d_solido`, `exportar_svg`, `servir_grafica`).
- `motor_tui.h` — Motor TUI con `ncurses`, Scene Graph, easing, keyframes, interactividad, difusión molecular, cubo 3D sólido con Z-buffer y backface culling, `exportar_svg()` y `servir_grafica()`.
- `PJSCRIPT_ROADMAP.md` — Base de datos de estado consultable con `info`.
- Scripts `.pj` de pruebas y demos (`test_cubo_solido.pj`, `test_visor_web.pj`, `test_difusion.pj`, `test_cubo.pj`, etc.).

---

## ✅ QUÉ HE CONSEGUIDO
- [x] Intérprete en C, OOP, JSON, sistema de módulos y servidor HTTP/API.
- [x] Motor TUI con animaciones, easing, interactividad y difusión molecular.
- [x] Cubo 3D sólido con Z-buffer y backface culling en terminal.
- [x] Exportación a SVG (`exportar_svg`) y visor HTTP (`servir_grafica`) con `cubo_pjscript.svg` verificado y visor funcionando.
- [x] Corrección de `val_copy()` para preservar campos nuevos de `struct Valor`.

---

## ⬜ QUÉ ME FALTA (Nivel 5)
- [ ] Bytecode / VM para acelerar ejecución respecto al tree-walking (Fase 1 en planificación).
- [ ] Garbage Collector (GC) más allá de `val_free` manual.
- [ ] Mensajes de error más detallados y suite de tests automatizada.
- [ ] Formateador y documentación actualizada.
