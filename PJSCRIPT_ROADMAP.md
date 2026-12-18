# 🗺️ PJScript — Base de Datos de Estado (`info`)
**Autor:** Pedro José Alvarez Gutiérrez  
**Proyecto:** PJScript (`~/lg-language`) | **Hardware:** Termux (Helio P22, 6GB RAM) + antiX 32-bit  
**Última actualización:** 2026-12-18 | **Nivel actual:** 5 (VM conectada + Ofimática + IA nativa)

---

## 📦 QUÉ TENGO (Archivos, módulos y capacidades en el repo)
- `lg.c` — Intérprete en C con dispatch a `motor_tui.h`, `pj_nativas_ext.h` (`oficio.h` + `ia.h`) y modo `--vm-demo` sobre `vm.h`.
- `motor_tui.h` — Motor TUI con `ncurses`, 3D sólido, SVG y visor HTTP.
- `vm.h` — Bytecode (`Chunk`, `OpCode`) y pila de ejecución (`VM`).
- `oficio.h` — Suite Ofimática extensible (`TXT`, `CSV`, `MD`, `HTML`, `PDF`, `DOCX`, `PPTX`).
- `ia.h` — Tensores 2D, MLP con backpropagation, persistencia y memoria local.
- `pj_nativas_ext.h` — Handles y parseo CSV para `oficio.h` e `ia.h`.
- `test_ia_oficio.pj` — Prueba end-to-end de IA, memoria y exportación.

---

## ✅ QUÉ HE CONSEGUIDO
- [x] Parte gráfica (Nivel 4.5) cerrada y verificada con visor HTTP.
- [x] `vm.h` incluida a nivel de archivo en `lg.c` y verificada con `./lg --vm-demo` (`20`, `1`).
- [x] `oficio.h` e `ia.h` conectadas como nativas en `lg.c` y verificadas con `./lg test_ia_oficio.pj`.

---

## ⬜ QUÉ ME FALTA (Nivel 5)
- [ ] Añadir `OP_GET_GLOBAL` y `OP_SET_GLOBAL` en `vm.h` para compartir variables con el entorno.
- [ ] Emitir bytecode desde expresiones/control de flujo de `.pj` (Fases 2–4).
- [ ] Garbage Collector (GC) más allá de `val_free` manual.
- [ ] Mensajes de error más detallados y suite de tests automatizada.
- [ ] Formateador y documentación actualizada.
