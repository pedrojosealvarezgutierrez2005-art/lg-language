# 🗺️ PJScript — Base de Datos de Estado (`info`)
**Autor:** Pedro José Alvarez Gutiérrez  
**Proyecto:** PJScript (`~/lg-language`) | **Hardware:** Termux (Helio P22, 6GB RAM) + antiX 32-bit  
**Última actualización:** 2026-12-18 | **Nivel actual:** 5 (Bytecode / VM + Suite Ofimática + IA nativa `ia.h`)

---

## 📦 QUÉ TENGO (Archivos, módulos y capacidades en el repo)
- `lg.c` — Intérprete en C: parser, scopes, OOP, JSON, módulos (`importar()`), servidor HTTP/API, IA y dispatch nativo (`demo_cubo3d_solido`, `exportar_svg`, `servir_grafica`).
- `motor_tui.h` — Motor TUI con `ncurses`, Scene Graph, easing, keyframes, interactividad, difusión molecular, cubo 3D sólido con Z-buffer y backface culling, `exportar_svg()` y `servir_grafica()`.
- `vm.h` — Prototipo inicial de Bytecode (`Chunk`, `OpCode`) y pila de ejecución (`VM`) para el Nivel 5.
- `oficio.h` — Suite Ofimática extensible en C con soporte para `TXT`, `CSV`, `MD`, `HTML`, `PDF`, `DOCX`, `PPTX` y registro dinámico (`oficio_registrar`).
- `ia.h` — Módulo de IA nativa en C puro: tensores 2D (`IaTensor`), `matmul`, red neuronal MLP con backpropagation (`IaMLP`), guardado/carga binaria de pesos y memoria episódica local.
- `pj_nativas_ext.h` — Capa de handles y parseo CSV para exponer `oficio.h` e `ia.h` desde `lg.c`.
- `PJSCRIPT_ROADMAP.md` — Base de datos de estado consultable con `info`.
- Scripts `.pj` de pruebas y demos (`test_cubo_solido.pj`, `test_visor_web.pj`, `test_difusion.pj`, `test_cubo.pj`, etc.).

---

## ✅ QUÉ HE CONSEGUIDO
- [x] Intérprete en C, OOP, JSON, sistema de módulos y servidor HTTP/API.
- [x] Motor TUI con animaciones, easing, interactividad y difusión molecular.
- [x] Cubo 3D sólido con Z-buffer y backface culling en terminal.
- [x] Exportación a SVG (`exportar_svg`) y visor HTTP (`servir_grafica`) con `cubo_pjscript.svg` verificado y visor funcionando.
- [x] Corrección de `val_copy()` para preservar campos nuevos de `struct Valor`.
- [x] Esqueleto inicial de `vm.h` (`Chunk`, `OpCode`, `VM`) para Fase 1 de Bytecode/VM.
- [x] Suite Ofimática extensible (`oficio.h`) verificada (`TXT`, `CSV`, `MD`, `HTML`, `PDF`, `DOCX`, `PPTX`).
- [x] Módulo de IA nativa (`ia.h`) validado con XOR (`Loss` 0.0015), persistencia binaria y memoria local.

---

## ⬜ QUÉ ME FALTA (Nivel 5)
- [ ] Conectar `pj_nativas_ext.h` dentro del dispatch de `lg.c` y probar un `.pj` de punta a punta.
- [ ] Bytecode / VM: conectar `vm.h` con `lg.c`, emitir bytecode desde expresiones/globales/control y completar fases 2–4.
- [x] Preparar capa de handles para `oficio.h` e `ia.h` (`pj_nativas_ext.h`).
- [ ] Garbage Collector (GC) más allá de `val_free` manual.
- [ ] Mensajes de error más detallados y suite de tests automatizada.
- [ ] Formateador y documentación actualizada.
