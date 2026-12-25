#ifndef PJSCRIPT_IA_H
#define PJSCRIPT_IA_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>


typedef struct {
    int rows;
    int cols;
    float *data;
    float *grad;
} IaTensor;

typedef struct {
    int in_dim;
    int hidden_dim;
    int out_dim;
    IaTensor *w1;
    IaTensor *b1;
    IaTensor *w2;
    IaTensor *b2;
    IaTensor *h_act;
    IaTensor *out;
} IaMLP;

typedef struct {
    char clave[64];
    char valor[256];
    int activo;
} IaMemEntry;

static IaMemEntry *g_ia_memoria = NULL;
static int g_ia_mem_count = 0;
static int g_ia_mem_cap = 0;

static float ia_rand_f(float min_v, float max_v) {
    float r = (float)rand() / (float)RAND_MAX;
    return min_v + r * (max_v - min_v);
}

static IaTensor *ia_tensor_new(int rows, int cols) {
    IaTensor *t = (IaTensor *)calloc(1, sizeof(IaTensor));
    if (!t) return NULL;
    t->rows = rows;
    t->cols = cols;
    size_t n = (size_t)rows * (size_t)cols;
    t->data = (float *)calloc(n, sizeof(float));
    t->grad = (float *)calloc(n, sizeof(float));
    return t;
}

static void ia_tensor_free(IaTensor *t) {
    if (!t) return;
    free(t->data);
    free(t->grad);
    free(t);
}

static void ia_tensor_zero_grad(IaTensor *t) {
    if (!t) return;
    memset(t->grad, 0, (size_t)t->rows * (size_t)t->cols * sizeof(float));
}

static void ia_tensor_init_xavier(IaTensor *t) {
    if (!t) return;
    float lim = sqrtf(6.0f / (float)(t->rows + t->cols));
    int n = t->rows * t->cols;
    for (int i = 0; i < n; i++) t->data[i] = ia_rand_f(-lim, lim);
}

static float ia_sigmoid(float x) {
    if (x > 15.0f) return 1.0f;
    if (x < -15.0f) return 0.0f;
    return 1.0f / (1.0f + expf(-x));
}

static float ia_sigmoid_deriv_from_y(float y) {
    return y * (1.0f - y);
}

static IaTensor *ia_matmul(const IaTensor *a, const IaTensor *b) {
    if (!a || !b || a->cols != b->rows) return NULL;
    IaTensor *c = ia_tensor_new(a->rows, b->cols);
    for (int i = 0; i < a->rows; i++) {
        for (int k = 0; k < a->cols; k++) {
            float aik = a->data[i * a->cols + k];
            for (int j = 0; j < b->cols; j++) {
                c->data[i * b->cols + j] += aik * b->data[k * b->cols + j];
            }
        }
    }
    return c;
}

/* --- Red Neuronal MLP minima con backpropagation real --- */

static IaMLP *ia_mlp_new(int in_dim, int hidden_dim, int out_dim) {
    IaMLP *m = (IaMLP *)calloc(1, sizeof(IaMLP));
    if (!m) return NULL;
    m->in_dim = in_dim;
    m->hidden_dim = hidden_dim;
    m->out_dim = out_dim;
    m->w1 = ia_tensor_new(in_dim, hidden_dim);
    m->b1 = ia_tensor_new(1, hidden_dim);
    m->w2 = ia_tensor_new(hidden_dim, out_dim);
    m->b2 = ia_tensor_new(1, out_dim);
    m->h_act = ia_tensor_new(1, hidden_dim);
    m->out = ia_tensor_new(1, out_dim);
    ia_tensor_init_xavier(m->w1);
    ia_tensor_init_xavier(m->w2);
    return m;
}

static void ia_mlp_free(IaMLP *m) {
    if (!m) return;
    ia_tensor_free(m->w1);
    ia_tensor_free(m->b1);
    ia_tensor_free(m->w2);
    ia_tensor_free(m->b2);
    ia_tensor_free(m->h_act);
    ia_tensor_free(m->out);
    free(m);
}

static void ia_mlp_forward(IaMLP *m, const float *x) {
    for (int j = 0; j < m->hidden_dim; j++) {
        float sum = m->b1->data[j];
        for (int i = 0; i < m->in_dim; i++) {
            sum += x[i] * m->w1->data[i * m->hidden_dim + j];
        }
        m->h_act->data[j] = ia_sigmoid(sum);
    }
    for (int k = 0; k < m->out_dim; k++) {
        float sum = m->b2->data[k];
        for (int j = 0; j < m->hidden_dim; j++) {
            sum += m->h_act->data[j] * m->w2->data[j * m->out_dim + k];
        }
        m->out->data[k] = ia_sigmoid(sum);
    }
}

static float ia_mlp_train_sample(IaMLP *m, const float *x, const float *target, float lr) {
    ia_mlp_forward(m, x);

    float loss = 0.0f;
    float *d_out = (float *)calloc((size_t)m->out_dim, sizeof(float));
    float *d_hid = (float *)calloc((size_t)m->hidden_dim, sizeof(float));

    for (int k = 0; k < m->out_dim; k++) {
        float err = m->out->data[k] - target[k];
        loss += 0.5f * err * err;
        d_out[k] = err * ia_sigmoid_deriv_from_y(m->out->data[k]);
    }

    for (int j = 0; j < m->hidden_dim; j++) {
        float sum = 0.0f;
        for (int k = 0; k < m->out_dim; k++) {
            sum += d_out[k] * m->w2->data[j * m->out_dim + k];
        }
        d_hid[j] = sum * ia_sigmoid_deriv_from_y(m->h_act->data[j]);
    }

    /* Actualizar capa 2 */
    for (int j = 0; j < m->hidden_dim; j++) {
        for (int k = 0; k < m->out_dim; k++) {
            m->w2->data[j * m->out_dim + k] -= lr * d_out[k] * m->h_act->data[j];
        }
    }
    for (int k = 0; k < m->out_dim; k++) {
        m->b2->data[k] -= lr * d_out[k];
    }

    /* Actualizar capa 1 */
    for (int i = 0; i < m->in_dim; i++) {
        for (int j = 0; j < m->hidden_dim; j++) {
            m->w1->data[i * m->hidden_dim + j] -= lr * d_hid[j] * x[i];
        }
    }
    for (int j = 0; j < m->hidden_dim; j++) {
        m->b1->data[j] -= lr * d_hid[j];
    }

    free(d_out);
    free(d_hid);
    return loss;
}

static int ia_mlp_save(const IaMLP *m, const char *ruta) {
    FILE *fp = fopen(ruta, "wb");
    if (!fp) return 0;
    int dims[3] = {m->in_dim, m->hidden_dim, m->out_dim};
    fwrite(dims, sizeof(int), 3, fp);
    fwrite(m->w1->data, sizeof(float), (size_t)m->w1->rows * (size_t)m->w1->cols, fp);
    fwrite(m->b1->data, sizeof(float), (size_t)m->b1->cols, fp);
    fwrite(m->w2->data, sizeof(float), (size_t)m->w2->rows * (size_t)m->w2->cols, fp);
    fwrite(m->b2->data, sizeof(float), (size_t)m->b2->cols, fp);
    fclose(fp);
    return 1;
}

static IaMLP *ia_mlp_load(const char *ruta) {
    FILE *fp = fopen(ruta, "rb");
    if (!fp) return NULL;
    int dims[3];
    if (fread(dims, sizeof(int), 3, fp) != 3) { fclose(fp); return NULL; }
    IaMLP *m = ia_mlp_new(dims[0], dims[1], dims[2]);
    if (!m) { fclose(fp); return NULL; }
    if (fread(m->w1->data, sizeof(float), (size_t)m->w1->rows * (size_t)m->w1->cols, fp) == 0) {}
    if (fread(m->b1->data, sizeof(float), (size_t)m->b1->cols, fp) == 0) {}
    if (fread(m->w2->data, sizeof(float), (size_t)m->w2->rows * (size_t)m->w2->cols, fp) == 0) {}
    if (fread(m->b2->data, sizeof(float), (size_t)m->b2->cols, fp) == 0) {}
    fclose(fp);
    return m;
}

/* --- Memoria episódica / mini-RAG local --- */

static int ia_mem_guardar(const char *clave, const char *valor) {
    if (!clave || !clave[0] || !valor) return 0;
    for (int i = 0; i < g_ia_mem_count; i++) {
        if (g_ia_memoria[i].activo && strcmp(g_ia_memoria[i].clave, clave) == 0) {
            snprintf(g_ia_memoria[i].valor, sizeof(g_ia_memoria[i].valor), "%s", valor);
            return 1;
        }
    }
    if (g_ia_mem_count >= g_ia_mem_cap) {
        int nc = g_ia_mem_cap ? g_ia_mem_cap*2 : 16;
        IaMemEntry *tmp = realloc(g_ia_memoria, nc*sizeof(IaMemEntry));
        if (!tmp) return 0;
        memset(tmp + g_ia_mem_cap, 0, (nc - g_ia_mem_cap)*sizeof(IaMemEntry));
        g_ia_memoria = tmp;
        g_ia_mem_cap = nc;
    }
    snprintf(g_ia_memoria[g_ia_mem_count].clave, sizeof(g_ia_memoria[0].clave), "%s", clave);
    snprintf(g_ia_memoria[g_ia_mem_count].valor, sizeof(g_ia_memoria[0].valor), "%s", valor);
    g_ia_memoria[g_ia_mem_count].activo = 1;
    g_ia_mem_count++;
    return 1;
}

static const char *ia_mem_buscar(const char *clave) {
    if (!clave || !clave[0]) return NULL;
    for (int i = 0; i < g_ia_mem_count; i++) {
        if (g_ia_memoria[i].activo && strcmp(g_ia_memoria[i].clave, clave) == 0) {
            return g_ia_memoria[i].valor;
        }
    }
    return NULL;
}

#endif
