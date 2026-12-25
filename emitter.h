#ifndef PJSCRIPT_EMITTER_H
#define PJSCRIPT_EMITTER_H

#include <stdint.h>
#include <stdio.h>

typedef struct {
    Chunk *chunk;
    int line;
    int had_error;
} Emitter;

static __attribute__((unused)) void emitter_init(Emitter *e, Chunk *chunk, int line) {
    e->chunk = chunk;
    e->line = line;
    e->had_error = 0;
}

static __attribute__((unused)) int emit_const_str(Emitter *e, const char *s) {
    return chunk_add_constant(e->chunk, val_str((char *)s));
}

static __attribute__((unused)) void emit_jump_if_false(Emitter *e, int *patch_pos) {
    chunk_write(e->chunk, OP_JUMP_IF_FALSE, e->line);
    *patch_pos = e->chunk->count;
    chunk_write(e->chunk, 0xFF, e->line);
}

static __attribute__((unused)) void patch_jump(Emitter *e, int patch_pos) {
    int dist = e->chunk->count - (patch_pos + 1);
    if (dist < 0 || dist > 255) {
        fprintf(stderr, "[emit] salto fuera de rango uint8 en linea %d\n", e->line);
        e->had_error = 1;
        return;
    }
    e->chunk->code[patch_pos] = (uint8_t)dist;
}

static __attribute__((unused)) void emit_set_global(Emitter *e, const char *name) {
    int idx = emit_const_str(e, name);
    chunk_write(e->chunk, OP_CONST, e->line);
    chunk_write(e->chunk, (uint8_t)idx, e->line);
    chunk_write(e->chunk, OP_SET_GLOBAL, e->line);
}

static __attribute__((unused)) void emit_get_global(Emitter *e, const char *name) {
    int idx = emit_const_str(e, name);
    chunk_write(e->chunk, OP_GET_GLOBAL, e->line);
    chunk_write(e->chunk, (uint8_t)idx, e->line);
}

#endif
