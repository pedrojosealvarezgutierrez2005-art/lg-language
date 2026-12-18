# 🗺️ PJScript — Base de Datos de Estado (`info`)
**Autor:** Pedro José Alvarez Gutiérrez  
**Proyecto:** PJScript (`~/lg-language`) | **Hardware:** Termux (Helio P22, 6GB RAM) + antiX 32-bit  
**Última actualización:** 2026-12-18 | **Nivel actual:** 5 (Cerrado — VM puenteada + emitter.h + Red segura + Ofimática + IA nativa)

---

## 📦 QUÉ TENGO (Archivos, módulos y capacidades en el repo)
- `lg.c` — Intérprete en C con dispatch a `motor_tui.h`, `pj_nativas_ext.h`, `http_get`/`http_post`/`http_estado`, puente `pj_bridge_get_global`/`pj_bridge_set_global`, inclusión de `emitter.h` y `--vm-demo` sobre `vm.h`.
- `motor_tui.h` — Motor TUI con `ncurses`, 3D sólido, SVG y visor HTTP.
- `vm.h` — Bytecode (`Chunk`, `OpCode`), pila con `sp`, callbacks globales y ejecución (`VM`).
- `emitter.h` — Helpers base de emisión (`Emitter`, `emit_const_str`, `emit_jump_if_false`, `patch_jump`, `emit_set_global`, `emit_get_global`).
- `oficio.h` — Suite Ofimática extensible (`TXT`, `CSV`, `MD`, `HTML`, `PDF`, `DOCX`, `PPTX`).
- `ia.h` — Tensores 2D, MLP con backpropagation, persistencia y memoria local.
- `net_ext.h` — Helpers de red acotados con `libcurl`.
- `test_http.pj` y `test_ia_oficio.pj` — Pruebas de red, IA, memoria y exportación.
- `tests/run_tests.sh` — Runner de humo para regresión rápida (si está presente en el repo).

---

## ✅ QUÉ HE CONSEGUIDO (Nivel 5)
- [x] Parte gráfica (Nivel 4.5) cerrada y verificada con visor HTTP.
- [x] `vm.h` conectada en `lg.c` (`./lg --vm-demo`).
- [x] `OP_GET_GLOBAL` y `OP_SET_GLOBAL` implementados en `vm.h` y puenteados a `buscar_var`/`set_var` en `lg.c`.
- [x] `emitter.h` creado, corregido a `chunk_add_constant` e incluido tras `vm.h` en `lg.c`.
- [x] `oficio.h` e `ia.h` verificadas end-to-end (`./lg test_ia_oficio.pj`).
- [x] `http_get` con TLS verificado, timeout opcional y `http_post` compilando sin errores (`./lg test_http.pj`).

---

## ⬜ QUÉ ME FALTA (Fases siguientes)
- [ ] Emitir bytecode desde expresiones y control de flujo de `.pj` (Fases 2–4).
- [ ] Garbage Collector (GC) más allá de `val_free` manual.
- [ ] Mensajes de error más detallados y ampliación de la suite de tests automatizada.
