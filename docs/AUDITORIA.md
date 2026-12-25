# Auditoría PJScript

## Estado actual

- **Versión**: PJScript 10.0
- **Rama**: freebuff/1d6d462ad7edc0cc63b45e20
- **Suite**: `tests/run_tests.sh` en verde (exit 0) en build normal y ASAN.

## Cambios realizados

### Infraestructura dinámica (Fase 1)
- `lg_dynarray.h`: arrays dinámicos genéricos.
- `lg_hashtable.h`: tabla hash para variables.
- `funcs[MAXF]` → `funcs_da` (dynamic array).
- `scopes[MAX_SCOPES]` → `scopes_da` (dynamic array).
- Variables por scope → `LgHashTable` (eliminado `MAX_VARS_PER_SCOPE`).
- `L[MAXL]`, `es_modulo[MAXL]` → arrays dinámicos.
- `clases`, `archivos`, `dbs`, `servidores`, `clientes` → arrays dinámicos.

### Garbage Collector (Fase 2)
- `lg_gc.h`: mark-and-sweep ligero integrado en `val_str`, `val_lista`, `val_dict`, `val_copy`.
- `val_free` seguro (no-op para memoria gestionada).
- ASAN: 0 leaks, 0 bad-frees.

### Lexer y AST (Fase 3/4)
- `lg_ast.h`: lexer, parser recursivo, AST, evaluador (`--ast`).
- Liberación de memoria del AST (`lg_ast_liberar_nodo`).

### Bytecode/VM (Fase 5/6)
- `lg8_*`: VM propia con mark-and-sweep.
- Modos: `--vm`, `--bc`, `--dbg`, `--ast`.

## Verificación
- Build normal: `gcc -O2 ...` exit 0.
- Build ASAN: `gcc -O1 -g -fsanitize=address,undefined ...` exit 0.
- `bash tests/run_tests.sh`: exit 0 (incluye smoke `--ast`).
