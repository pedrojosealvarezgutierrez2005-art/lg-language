#ifndef PJSCRIPT_VM_H
#define PJSCRIPT_VM_H

#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>

#define VM_STACK_MAX 512

typedef enum {
    OP_CONST = 0,
    OP_POP,
    OP_ADD,
    OP_SUB,
    OP_MUL,
    OP_DIV,
    OP_NEG,
    OP_NOT,
    OP_EQ,
    OP_GT,
    OP_LT,
    OP_GET_GLOBAL,
    OP_SET_GLOBAL,
    OP_JUMP,
    OP_JUMP_IF_FALSE,
    OP_LOOP,
    OP_PRINT,
    OP_RETURN
} OpCode;

typedef struct {
    int count;
    int cap;
    uint8_t *code;
    int *lines;
    Valor *constants;
    int const_count;
    int const_cap;
} Chunk;

typedef Valor (*pj_vm_get_global_fn)(const char *name, int *ok);
typedef int (*pj_vm_set_global_fn)(const char *name, Valor val);

typedef struct {
    Chunk *chunk;
    uint8_t *ip;
    Valor stack[VM_STACK_MAX];
    int sp;
    pj_vm_get_global_fn get_global;
    pj_vm_set_global_fn set_global;
} VM;

static void chunk_init(Chunk *c) {
    c->count = 0;
    c->cap = 0;
    c->code = NULL;
    c->lines = NULL;
    c->constants = NULL;
    c->const_count = 0;
    c->const_cap = 0;
}

static void chunk_write(Chunk *c, uint8_t byte, int line) {
    if (c->count + 1 > c->cap) {
        int old_cap = c->cap;
        c->cap = old_cap < 64 ? 64 : old_cap * 2;
        c->code = (uint8_t *)realloc(c->code, (size_t)c->cap * sizeof(uint8_t));
        c->lines = (int *)realloc(c->lines, (size_t)c->cap * sizeof(int));
    }
    c->code[c->count] = byte;
    c->lines[c->count] = line;
    c->count++;
}

static int chunk_add_constant(Chunk *c, Valor val) {
    if (c->const_count + 1 > c->const_cap) {
        int old_cap = c->const_cap;
        c->const_cap = old_cap < 16 ? 16 : old_cap * 2;
        c->constants = (Valor *)realloc(c->constants, (size_t)c->const_cap * sizeof(Valor));
    }
    c->constants[c->const_count] = val;
    return c->const_count++;
}

static void chunk_free(Chunk *c) {
    free(c->code);
    free(c->lines);
    for (int i = 0; i < c->const_count; i++) {
        val_free(c->constants[i]);
    }
    free(c->constants);
    chunk_init(c);
}

static void vm_init(VM *vm, Chunk *chunk) {
    vm->chunk = chunk;
    vm->ip = chunk->code;
    vm->sp = 0;
    vm->get_global = NULL;
    vm->set_global = NULL;
}

static int vm_push(VM *vm, Valor v) {
    if (vm->sp >= VM_STACK_MAX) {
        fprintf(stderr, "[VM] Stack overflow\n");
        return 0;
    }
    vm->stack[vm->sp++] = v;
    return 1;
}

static Valor vm_pop(VM *vm) {
    if (vm->sp <= 0) {
        fprintf(stderr, "[VM] Stack underflow\n");
        return val_num(0);
    }
    return vm->stack[--vm->sp];
}

static int vm_is_truthy(Valor v) {
    if (v.tipo == T_NUM) return v.num != 0.0;
    if (v.tipo == T_STR) return v.str != NULL && v.str[0] != '\0';
    return 0;
}

static int vm_run(VM *vm) {
    for (;;) {
        uint8_t inst = *vm->ip++;
        switch ((OpCode)inst) {
            case OP_CONST: {
                uint8_t idx = *vm->ip++;
                Valor c = val_copy(vm->chunk->constants[idx]);
                if (!vm_push(vm, c)) return 0;
                break;
            }
            case OP_POP: {
                Valor v = vm_pop(vm);
                val_free(v);
                break;
            }
            case OP_NEG: {
                Valor a = vm_pop(vm);
                double n = (a.tipo == T_NUM) ? -a.num : 0.0;
                val_free(a);
                if (!vm_push(vm, val_num(n))) return 0;
                break;
            }
            case OP_NOT: {
                Valor a = vm_pop(vm);
                int t = vm_is_truthy(a) ? 0 : 1;
                val_free(a);
                if (!vm_push(vm, val_num((double)t))) return 0;
                break;
            }
            case OP_ADD: {
                Valor b = vm_pop(vm);
                Valor a = vm_pop(vm);
                if (a.tipo == T_NUM && b.tipo == T_NUM) {
                    double res = a.num + b.num;
                    val_free(a);
                    val_free(b);
                    if (!vm_push(vm, val_num(res))) return 0;
                } else {
                    val_free(a);
                    val_free(b);
                    fprintf(stderr, "[VM] OP_ADD requiere numeros en Fase 1\n");
                    return 0;
                }
                break;
            }
            case OP_SUB: {
                Valor b = vm_pop(vm);
                Valor a = vm_pop(vm);
                double res = a.num - b.num;
                val_free(a);
                val_free(b);
                if (!vm_push(vm, val_num(res))) return 0;
                break;
            }
            case OP_MUL: {
                Valor b = vm_pop(vm);
                Valor a = vm_pop(vm);
                double res = a.num * b.num;
                val_free(a);
                val_free(b);
                if (!vm_push(vm, val_num(res))) return 0;
                break;
            }
            case OP_DIV: {
                Valor b = vm_pop(vm);
                Valor a = vm_pop(vm);
                if (b.num == 0.0) {
                    val_free(a);
                    val_free(b);
                    fprintf(stderr, "[VM] Division entre cero\n");
                    return 0;
                }
                double res = a.num / b.num;
                val_free(a);
                val_free(b);
                if (!vm_push(vm, val_num(res))) return 0;
                break;
            }
            case OP_EQ: {
                Valor b = vm_pop(vm);
                Valor a = vm_pop(vm);
                int eq = (a.tipo == b.tipo && a.tipo == T_NUM && a.num == b.num) ? 1 : 0;
                val_free(a);
                val_free(b);
                if (!vm_push(vm, val_num((double)eq))) return 0;
                break;
            }
            case OP_GT: {
                Valor b = vm_pop(vm);
                Valor a = vm_pop(vm);
                int gt = (a.num > b.num) ? 1 : 0;
                val_free(a);
                val_free(b);
                if (!vm_push(vm, val_num((double)gt))) return 0;
                break;
            }
            case OP_LT: {
                Valor b = vm_pop(vm);
                Valor a = vm_pop(vm);
                int lt = (a.num < b.num) ? 1 : 0;
                val_free(a);
                val_free(b);
                if (!vm_push(vm, val_num((double)lt))) return 0;
                break;
            }
            case OP_JUMP: {
                uint16_t offset = (uint16_t)((vm->ip[0] << 8) | vm->ip[1]);
                vm->ip += 2 + offset;
                break;
            }
            case OP_JUMP_IF_FALSE: {
                uint16_t offset = (uint16_t)((vm->ip[0] << 8) | vm->ip[1]);
                vm->ip += 2;
                Valor cond = vm->stack[vm->sp - 1];
                if (!vm_is_truthy(cond)) {
                    vm->ip += offset;
                }
                break;
            }
            case OP_LOOP: {
                uint16_t offset = (uint16_t)((vm->ip[0] << 8) | vm->ip[1]);
                vm->ip += 2;
                vm->ip -= offset;
                break;
            }
            case OP_PRINT: {
                Valor v = vm_pop(vm);
                if (v.tipo == T_NUM) printf("%.12g\n", v.num);
                else if (v.tipo == T_STR && v.str) printf("%s\n", v.str);
                val_free(v);
                break;
            }
            case OP_RETURN: {
                return 1;
            }
            case OP_GET_GLOBAL: {
                uint8_t idx = *vm->ip++;
                Valor name_val = vm->chunk->constants[idx];
                const char *name = (name_val.tipo == T_STR && name_val.str) ? name_val.str : "";
                int ok = 0;
                Valor v = val_num(0);
                if (vm->get_global) v = vm->get_global(name, &ok);
                if (!ok) {
                    fprintf(stderr, "[VM] Variable global no definida: %s\n", name);
                    return 0;
                }
                if (!vm_push(vm, val_copy(v))) return 0;
                break;
            }
            case OP_SET_GLOBAL: {
                uint8_t idx = *vm->ip++;
                Valor name_val = vm->chunk->constants[idx];
                const char *name = (name_val.tipo == T_STR && name_val.str) ? name_val.str : "";
                if (vm->sp <= 0) {
                    fprintf(stderr, "[VM] Stack underflow en OP_SET_GLOBAL\n");
                    return 0;
                }
                Valor v = vm->stack[vm->sp - 1];
                if (vm->set_global) {
                    if (!vm->set_global(name, val_copy(v))) return 0;
                }
                break;
            }
            default:
                fprintf(stderr, "[VM] Opcode no implementado en Fase 1: %d\n", (int)inst);
                return 0;
        }
    }
}

#endif
