/* =====================================================================
 * LG / PJScript - Primitivas criptograficas sin dependencias externas
 *   - SHA-256 (en streaming)
 *   - HMAC-SHA256
 *   - PBKDF2-HMAC-SHA256 (RFC 8018)
 *   - ChaCha20 (RFC 8439)
 *   - Poly1305 (RFC 8439)
 *   - AEAD ChaCha20-Poly1305 (RFC 8439)
 *   - Azar del sistema (/dev/urandom; en Windows, BCryptGenRandom)
 * Se prueba solo: no depende del interprete.
 * ===================================================================== */
#ifndef LG_CRYPTO_H
#define LG_CRYPTO_H

#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

/* Borrado seguro local (no depende de lg_extras.h). */
static __attribute__((unused)) void lgc_wipe(void *ptr, size_t len) {
    volatile unsigned char *q = (volatile unsigned char *)ptr;
    while (len--) *q++ = 0;
}

static const uint32_t lgc_k[64] = {
    0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,
    0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
    0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
    0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
    0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,
    0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
    0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,
    0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2
};

#define LGC_ROR32(x, n) (((x) >> (n)) | ((x) << (32 - (n))))
#define LGC_ROTL32(x, n) (((x) << (n)) | ((x) >> (32 - (n))))

static __attribute__((unused)) void lgc_sha_transform(uint32_t st[8], const uint8_t blk[64]) {
    uint32_t w[64];
    for (int i = 0; i < 16; i++) {
        w[i] = ((uint32_t)blk[i*4] << 24) | ((uint32_t)blk[i*4+1] << 16) |
               ((uint32_t)blk[i*4+2] << 8) | (uint32_t)blk[i*4+3];
    }
    for (int i = 16; i < 64; i++) {
        uint32_t s0 = LGC_ROR32(w[i-15], 7) ^ LGC_ROR32(w[i-15], 18) ^ (w[i-15] >> 3);
        uint32_t s1 = LGC_ROR32(w[i-2], 17) ^ LGC_ROR32(w[i-2], 19) ^ (w[i-2] >> 10);
        w[i] = w[i-16] + s0 + w[i-7] + s1;
    }
    uint32_t a=st[0], b=st[1], c=st[2], d=st[3], e=st[4], f=st[5], g=st[6], h=st[7];
    for (int i = 0; i < 64; i++) {
        uint32_t S1 = LGC_ROR32(e, 6) ^ LGC_ROR32(e, 11) ^ LGC_ROR32(e, 25);
        uint32_t ch = (e & f) ^ ((~e) & g);
        uint32_t t1 = h + S1 + ch + lgc_k[i] + w[i];
        uint32_t S0 = LGC_ROR32(a, 2) ^ LGC_ROR32(a, 13) ^ LGC_ROR32(a, 22);
        uint32_t maj = (a & b) ^ (a & c) ^ (b & c);
        uint32_t t2 = S0 + maj;
        h=g; g=f; f=e; e=d+t1; d=c; c=b; b=a; a=t1+t2;
    }
    st[0]+=a; st[1]+=b; st[2]+=c; st[3]+=d; st[4]+=e; st[5]+=f; st[6]+=g; st[7]+=h;
}

/* ---------------------------------------------------------------------
 * SHA-256 en streaming (sin malloc)
 * ------------------------------------------------------------------- */
typedef struct {
    uint32_t h[8];
    uint64_t total;
    uint8_t buf[64];
    size_t buflen;
} lgc_sha256_ctx;

static __attribute__((unused)) void lgc_sha256_init(lgc_sha256_ctx *c) {
    c->h[0] = 0x6a09e667; c->h[1] = 0xbb67ae85; c->h[2] = 0x3c6ef372; c->h[3] = 0xa54ff53a;
    c->h[4] = 0x510e527f; c->h[5] = 0x9b05688c; c->h[6] = 0x1f83d9ab; c->h[7] = 0x5be0cd19;
    c->total = 0;
    c->buflen = 0;
}

static __attribute__((unused)) void lgc_sha256_update(lgc_sha256_ctx *c, const void *data, size_t len) {
    const uint8_t *p = (const uint8_t *)data;
    c->total += len;
    if (c->buflen) {
        size_t take = 64 - c->buflen;
        if (take > len) take = len;
        if (take) memcpy(c->buf + c->buflen, p, take);
        c->buflen += take; p += take; len -= take;
        if (c->buflen == 64) { lgc_sha_transform(c->h, c->buf); c->buflen = 0; }
    }
    while (len >= 64) {
        lgc_sha_transform(c->h, p);
        p += 64; len -= 64;
    }
    if (len) {
        memcpy(c->buf, p, len);
        c->buflen = len;
    }
}

static __attribute__((unused)) void lgc_sha256_final(lgc_sha256_ctx *c, uint8_t out[32]) {
    uint64_t bits = c->total * 8;
    uint8_t pad[128];
    size_t padlen = (c->buflen < 56) ? (56 - c->buflen) : (120 - c->buflen);
    memset(pad, 0, padlen);
    pad[0] = 0x80;
    lgc_sha256_update(c, pad, padlen);
    memset(pad, 0, 8);
    for (int j = 0; j < 8; j++) pad[7 - j] = (uint8_t)(bits >> (j * 8));
    lgc_sha256_update(c, pad, 8);
    for (int j = 0; j < 8; j++) {
        out[j*4]   = (uint8_t)(c->h[j] >> 24);
        out[j*4+1] = (uint8_t)(c->h[j] >> 16);
        out[j*4+2] = (uint8_t)(c->h[j] >> 8);
        out[j*4+3] = (uint8_t)(c->h[j]);
    }
    lgc_wipe(c, sizeof(*c));
}

static __attribute__((unused)) void lgc_sha256(const void *data, size_t len, uint8_t out[32]) {
    lgc_sha256_ctx c;
    lgc_sha256_init(&c);
    lgc_sha256_update(&c, data, len);
    lgc_sha256_final(&c, out);
}

/* ---------------------------------------------------------------------
 * HMAC-SHA256 (sin malloc; reutiliza los estados internos)
 * ------------------------------------------------------------------- */
static __attribute__((unused)) void lgc_hmac_sha256_start(const void *key, size_t klen,
                                  lgc_sha256_ctx *ictx, lgc_sha256_ctx *octx) {
    uint8_t k[64], ipad[64], opad[64];
    memset(k, 0, 64);
    if (klen > 64) lgc_sha256(key, klen, k);
    else if (klen) memcpy(k, key, klen);
    for (int i = 0; i < 64; i++) {
        ipad[i] = (uint8_t)(k[i] ^ 0x36);
        opad[i] = (uint8_t)(k[i] ^ 0x5c);
    }
    lgc_sha256_init(ictx);
    lgc_sha256_update(ictx, ipad, 64);
    lgc_sha256_init(octx);
    lgc_sha256_update(octx, opad, 64);
    lgc_wipe(k, 64); lgc_wipe(ipad, 64); lgc_wipe(opad, 64);
}

static __attribute__((unused)) void lgc_hmac_sha256(const void *key, size_t klen, const void *msg, size_t mlen, uint8_t out[32]) {
    lgc_sha256_ctx i, o;
    uint8_t inner[32];
    lgc_hmac_sha256_start(key, klen, &i, &o);
    lgc_sha256_update(&i, msg, mlen);
    lgc_sha256_final(&i, inner);
    lgc_sha256_update(&o, inner, 32);
    lgc_sha256_final(&o, out);
    lgc_wipe(inner, 32);
}

/* ---------------------------------------------------------------------
 * PBKDF2-HMAC-SHA256 (RFC 8018, seccion 5.2)
 * Devuelve 1 si todo salio bien; 0 si los parametros no son validos.
 * ------------------------------------------------------------------- */
static __attribute__((unused)) int lgc_pbkdf2_hmac_sha256(const void *pw, size_t pwlen,
                                  const uint8_t *salt, size_t saltlen,
                                  uint32_t iter, uint8_t *out, size_t outlen) {
    if (!out || !iter || !outlen || outlen > (size_t)-32) return 0;
    size_t nblocks = (outlen + 31) / 32;
    if (nblocks == 0 || nblocks > 0xFFFFFFFFUL) return 0;
    uint32_t blocks = (uint32_t)nblocks;
    lgc_sha256_ctx ikey, okey;
    lgc_hmac_sha256_start(pw, pwlen, &ikey, &okey);
    size_t done = 0;
    for (uint32_t b = 1; b <= blocks; b++) {
        uint8_t be[4];
        be[0] = (uint8_t)(b >> 24); be[1] = (uint8_t)(b >> 16);
        be[2] = (uint8_t)(b >> 8);  be[3] = (uint8_t)(b);
        uint8_t u[32], t[32], inner[32];
        lgc_sha256_ctx ci = ikey;
        lgc_sha256_update(&ci, salt, saltlen);
        lgc_sha256_update(&ci, be, 4);
        lgc_sha256_final(&ci, inner);
        lgc_sha256_ctx co = okey;
        lgc_sha256_update(&co, inner, 32);
        lgc_sha256_final(&co, u);
        memcpy(t, u, 32);
        for (uint32_t i = 1; i < iter; i++) {
            lgc_sha256_ctx c2 = ikey;
            lgc_sha256_update(&c2, u, 32);
            lgc_sha256_final(&c2, inner);
            lgc_sha256_ctx d2 = okey;
            lgc_sha256_update(&d2, inner, 32);
            lgc_sha256_final(&d2, u);
            for (int j = 0; j < 32; j++) t[j] ^= u[j];
        }
        size_t take = outlen - done;
        if (take > 32) take = 32;
        memcpy(out + done, t, take);
        done += take;
        lgc_wipe(u, sizeof(u));
        lgc_wipe(t, sizeof(t));
        lgc_wipe(inner, sizeof(inner));
    }
    lgc_wipe(&ikey, sizeof(ikey));
    lgc_wipe(&okey, sizeof(okey));
    return 1;
}

/* ---------------------------------------------------------------------
 * ChaCha20 (RFC 8439)
 * ------------------------------------------------------------------- */
static uint32_t lgc_load32le(const uint8_t *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static __attribute__((unused)) void lgc_store32le(uint8_t *p, uint32_t v) {
    p[0] = (uint8_t)(v); p[1] = (uint8_t)(v >> 8);
    p[2] = (uint8_t)(v >> 16); p[3] = (uint8_t)(v >> 24);
}

#define LGC_QR(a, b, c, d) do { \
    a += b; d ^= a; d = LGC_ROTL32(d, 16); \
    c += d; b ^= c; b = LGC_ROTL32(b, 12); \
    a += b; d ^= a; d = LGC_ROTL32(d, 8);  \
    c += d; b ^= c; b = LGC_ROTL32(b, 7);  \
} while (0)

static __attribute__((unused)) void lgc_chacha20_block(const uint32_t in[16], uint8_t out[64]) {
    uint32_t x[16];
    memcpy(x, in, sizeof(x));
    for (int i = 0; i < 10; i++) {
        LGC_QR(x[0], x[4], x[8],  x[12]);
        LGC_QR(x[1], x[5], x[9],  x[13]);
        LGC_QR(x[2], x[6], x[10], x[14]);
        LGC_QR(x[3], x[7], x[11], x[15]);
        LGC_QR(x[0], x[5], x[10], x[15]);
        LGC_QR(x[1], x[6], x[11], x[12]);
        LGC_QR(x[2], x[7], x[8],  x[13]);
        LGC_QR(x[3], x[4], x[9],  x[14]);
    }
    for (int i = 0; i < 16; i++) lgc_store32le(out + i*4, x[i] + in[i]);
    lgc_wipe(x, sizeof(x));
}

static __attribute__((unused)) void lgc_chacha20_state(const uint8_t key[32], const uint8_t nonce[12], uint32_t counter, uint32_t st[16]) {
    st[0] = 0x61707865; st[1] = 0x3320646e; st[2] = 0x79622d32; st[3] = 0x6b206574;
    for (int i = 0; i < 8; i++) st[4 + i] = lgc_load32le(key + i*4);
    st[12] = counter;
    for (int i = 0; i < 3; i++) st[13 + i] = lgc_load32le(nonce + i*4);
}

/* Cifra o descifra (es la misma operacion XOR con el flujo de chaCha20). */
static __attribute__((unused)) void lgc_chacha20_xor(const uint8_t key[32], const uint8_t nonce[12], uint32_t counter,
                             const uint8_t *in, uint8_t *out, size_t len) {
    uint32_t st[16];
    lgc_chacha20_state(key, nonce, counter, st);
    uint8_t ks[64];
    size_t off = 0;
    while (off < len) {
        lgc_chacha20_block(st, ks);
        st[12]++;
        size_t take = (len - off < 64) ? (len - off) : 64;
        for (size_t i = 0; i < take; i++) out[off + i] = (uint8_t)(in[off + i] ^ ks[i]);
        off += take;
    }
    lgc_wipe(ks, sizeof(ks));
    lgc_wipe(st, sizeof(st));
}

/* ---------------------------------------------------------------------
 * Poly1305 (RFC 8439, seccion 2.5) con ramas de 26 bits
 * ------------------------------------------------------------------- */
typedef struct {
    uint32_t r[5];
    uint32_t h[5];
    uint32_t pad[4];
    uint8_t buf[16];
    size_t leftover;
} lgc_poly1305_ctx;

static __attribute__((unused)) void lgc_poly1305_init(lgc_poly1305_ctx *ctx, const uint8_t key[32]) {
    /* r con el mascara de fijado de RFC 8439 */
    ctx->r[0] = (lgc_load32le(&key[0])) & 0x3ffffff;
    ctx->r[1] = (lgc_load32le(&key[3]) >> 2) & 0x3ffff03;
    ctx->r[2] = (lgc_load32le(&key[6]) >> 4) & 0x3ffc0ff;
    ctx->r[3] = (lgc_load32le(&key[9]) >> 6) & 0x3f03fff;
    ctx->r[4] = (lgc_load32le(&key[12]) >> 8) & 0x00fffff;
    ctx->h[0] = ctx->h[1] = ctx->h[2] = ctx->h[3] = ctx->h[4] = 0;
    for (int i = 0; i < 4; i++) ctx->pad[i] = lgc_load32le(&key[16 + i*4]);
    ctx->leftover = 0;
}

static __attribute__((unused)) void lgc_poly1305_blocks(lgc_poly1305_ctx *ctx, const uint8_t *m, size_t bytes, uint32_t padbit) {
    uint32_t r0 = ctx->r[0], r1 = ctx->r[1], r2 = ctx->r[2], r3 = ctx->r[3], r4 = ctx->r[4];
    uint32_t s1 = r1 * 5, s2 = r2 * 5, s3 = r3 * 5, s4 = r4 * 5;
    uint32_t h0 = ctx->h[0], h1 = ctx->h[1], h2 = ctx->h[2], h3 = ctx->h[3], h4 = ctx->h[4];
    while (bytes >= 16) {
        h0 += (lgc_load32le(m + 0)) & 0x3ffffff;
        h1 += (lgc_load32le(m + 3) >> 2) & 0x3ffffff;
        h2 += (lgc_load32le(m + 6) >> 4) & 0x3ffffff;
        h3 += (lgc_load32le(m + 9) >> 6) & 0x3ffffff;
        h4 += (lgc_load32le(m + 12) >> 8) | (padbit << 24);

        uint64_t d0 = (uint64_t)h0*r0 + (uint64_t)h1*s4 + (uint64_t)h2*s3 + (uint64_t)h3*s2 + (uint64_t)h4*s1;
        uint64_t d1 = (uint64_t)h0*r1 + (uint64_t)h1*r0 + (uint64_t)h2*s4 + (uint64_t)h3*s3 + (uint64_t)h4*s2;
        uint64_t d2 = (uint64_t)h0*r2 + (uint64_t)h1*r1 + (uint64_t)h2*r0 + (uint64_t)h3*s4 + (uint64_t)h4*s3;
        uint64_t d3 = (uint64_t)h0*r3 + (uint64_t)h1*r2 + (uint64_t)h2*r1 + (uint64_t)h3*r0 + (uint64_t)h4*s4;
        uint64_t d4 = (uint64_t)h0*r4 + (uint64_t)h1*r3 + (uint64_t)h2*r2 + (uint64_t)h3*r1 + (uint64_t)h4*r0;

        uint32_t c;
        c = (uint32_t)(d0 >> 26); h0 = (uint32_t)d0 & 0x3ffffff;
        d1 += c; c = (uint32_t)(d1 >> 26); h1 = (uint32_t)d1 & 0x3ffffff;
        d2 += c; c = (uint32_t)(d2 >> 26); h2 = (uint32_t)d2 & 0x3ffffff;
        d3 += c; c = (uint32_t)(d3 >> 26); h3 = (uint32_t)d3 & 0x3ffffff;
        d4 += c; c = (uint32_t)(d4 >> 26); h4 = (uint32_t)d4 & 0x3ffffff;
        h0 += c * 5; c = h0 >> 26; h0 &= 0x3ffffff;
        h1 += c;

        m += 16;
        bytes -= 16;
    }
    ctx->h[0] = h0; ctx->h[1] = h1; ctx->h[2] = h2; ctx->h[3] = h3; ctx->h[4] = h4;
}

static __attribute__((unused)) void lgc_poly1305_update(lgc_poly1305_ctx *ctx, const uint8_t *m, size_t bytes) {
    if (!bytes) return;
    if (ctx->leftover) {
        size_t want = 16 - ctx->leftover;
        if (want > bytes) want = bytes;
        memcpy(ctx->buf + ctx->leftover, m, want);
        ctx->leftover += want;
        m += want;
        bytes -= want;
        if (ctx->leftover == 16) {
            lgc_poly1305_blocks(ctx, ctx->buf, 16, 1);
            ctx->leftover = 0;
        }
    }
    if (bytes >= 16) {
        size_t full = bytes & ~(size_t)15;
        lgc_poly1305_blocks(ctx, m, full, 1);
        m += full;
        bytes -= full;
    }
    if (bytes) {
        memcpy(ctx->buf, m, bytes);
        ctx->leftover = bytes;
    }
}

static __attribute__((unused)) void lgc_poly1305_finish(lgc_poly1305_ctx *ctx, uint8_t out[16]) {
    if (ctx->leftover) {
        uint8_t tmp[16];
        memset(tmp, 0, sizeof(tmp));
        memcpy(tmp, ctx->buf, ctx->leftover);
        tmp[ctx->leftover] = 1;
        lgc_poly1305_blocks(ctx, tmp, 16, 0);
        ctx->leftover = 0;
    }
    uint32_t h0 = ctx->h[0], h1 = ctx->h[1], h2 = ctx->h[2], h3 = ctx->h[3], h4 = ctx->h[4];
    uint32_t c;
    c = h1 >> 26; h1 &= 0x3ffffff; h2 += c;
    c = h2 >> 26; h2 &= 0x3ffffff; h3 += c;
    c = h3 >> 26; h3 &= 0x3ffffff; h4 += c;
    c = h4 >> 26; h4 &= 0x3ffffff; h0 += c * 5;
    c = h0 >> 26; h0 &= 0x3ffffff; h1 += c;

    uint32_t g0 = h0 + 5; c = g0 >> 26; g0 &= 0x3ffffff;
    uint32_t g1 = h1 + c; c = g1 >> 26; g1 &= 0x3ffffff;
    uint32_t g2 = h2 + c; c = g2 >> 26; g2 &= 0x3ffffff;
    uint32_t g3 = h3 + c; c = g3 >> 26; g3 &= 0x3ffffff;
    uint32_t g4 = h4 + c - (1u << 26);

    uint32_t mask = (g4 >> 31) - 1;
    g0 &= mask; g1 &= mask; g2 &= mask; g3 &= mask; g4 &= mask;
    mask = ~mask;
    h0 = (h0 & mask) | g0;
    h1 = (h1 & mask) | g1;
    h2 = (h2 & mask) | g2;
    h3 = (h3 & mask) | g3;
    h4 = (h4 & mask) | g4;

    uint32_t w0 = (h0 | (h1 << 26));
    uint32_t w1 = ((h1 >> 6) | (h2 << 20));
    uint32_t w2 = ((h2 >> 12) | (h3 << 14));
    uint32_t w3 = ((h3 >> 18) | (h4 << 8));

    uint64_t f;
    f = (uint64_t)w0 + ctx->pad[0]; w0 = (uint32_t)f;
    f = (uint64_t)w1 + ctx->pad[1] + (f >> 32); w1 = (uint32_t)f;
    f = (uint64_t)w2 + ctx->pad[2] + (f >> 32); w2 = (uint32_t)f;
    f = (uint64_t)w3 + ctx->pad[3] + (f >> 32); w3 = (uint32_t)f;

    lgc_store32le(out + 0, w0);
    lgc_store32le(out + 4, w1);
    lgc_store32le(out + 8, w2);
    lgc_store32le(out + 12, w3);
    lgc_wipe(ctx, sizeof(*ctx));
}

static __attribute__((unused)) void lgc_poly1305(const uint8_t key[32], const uint8_t *msg, size_t len, uint8_t out[16]) {
    lgc_poly1305_ctx ctx;
    lgc_poly1305_init(&ctx, key);
    lgc_poly1305_update(&ctx, msg, len);
    lgc_poly1305_finish(&ctx, out);
}

/* ---------------------------------------------------------------------
 * AEAD ChaCha20-Poly1305 (RFC 8439, seccion 2.8)
 *   nonce de 12 bytes, etiqueta de 16 bytes.
 *   seal devuelve 1; open devuelve 1 si la etiqueta es valida.
 * ------------------------------------------------------------------- */
static __attribute__((unused)) int lgc_ct_equal(const uint8_t *a, const uint8_t *b, size_t n) {
    volatile uint8_t d = 0;
    for (size_t i = 0; i < n; i++) d |= (uint8_t)(a[i] ^ b[i]);
    return d == 0;
}

static __attribute__((unused)) void lgc_aead_mac(const uint8_t polykey[32],
                         const uint8_t *aad, size_t aadlen,
                         const uint8_t *ct, size_t ctlen, uint8_t tag[16]) {
    static const uint8_t zeros[16] = {0};
    lgc_poly1305_ctx p;
    lgc_poly1305_init(&p, polykey);
    if (aadlen) {
        lgc_poly1305_update(&p, aad, aadlen);
        size_t r = aadlen & 15;
        if (r) lgc_poly1305_update(&p, zeros, 16 - r);
    }
    if (ctlen) {
        lgc_poly1305_update(&p, ct, ctlen);
        size_t r = ctlen & 15;
        if (r) lgc_poly1305_update(&p, zeros, 16 - r);
    }
    uint8_t lens[16];
    uint64_t al = (uint64_t)aadlen, cl = (uint64_t)ctlen;
    for (int j = 0; j < 8; j++) {
        lens[j]     = (uint8_t)(al >> (j * 8));
        lens[8 + j] = (uint8_t)(cl >> (j * 8));
    }
    lgc_poly1305_update(&p, lens, 16);
    lgc_poly1305_finish(&p, tag);
}

static __attribute__((unused)) int lgc_aead_seal(const uint8_t key[32], const uint8_t nonce[12],
                         const uint8_t *aad, size_t aadlen,
                         const uint8_t *pt, size_t ptlen,
                         uint8_t *ct, uint8_t tag[16]) {
    uint32_t st[16];
    uint8_t polykey[64];
    lgc_chacha20_state(key, nonce, 0, st);
    lgc_chacha20_block(st, polykey);
    lgc_chacha20_xor(key, nonce, 1, pt, ct, ptlen);
    lgc_aead_mac(polykey, aad, aadlen, ct, ptlen, tag);
    lgc_wipe(polykey, sizeof(polykey));
    lgc_wipe(st, sizeof(st));
    return 1;
}

static __attribute__((unused)) int lgc_aead_open(const uint8_t key[32], const uint8_t nonce[12],
                         const uint8_t *aad, size_t aadlen,
                         const uint8_t *ct, size_t ctlen,
                         uint8_t *pt, const uint8_t tag[16]) {
    uint32_t st[16];
    uint8_t polykey[64], expected[16];
    lgc_chacha20_state(key, nonce, 0, st);
    lgc_chacha20_block(st, polykey);
    lgc_aead_mac(polykey, aad, aadlen, ct, ctlen, expected);
    int ok = lgc_ct_equal(expected, tag, 16);
    lgc_wipe(polykey, sizeof(polykey));
    lgc_wipe(st, sizeof(st));
    lgc_wipe(expected, sizeof(expected));
    if (!ok) return 0;
    lgc_chacha20_xor(key, nonce, 1, ct, pt, ctlen);
    return 1;
}

#ifdef _WIN32
#include <windows.h>
#include <bcrypt.h>
static __attribute__((unused)) int lgc_aleatorio(uint8_t *buf, size_t len) {
    return BCryptGenRandom(NULL, buf, (ULONG)len, BCRYPT_USE_SYSTEM_PREFERRED_RNG) == 0;
}
#else
static __attribute__((unused)) int lgc_aleatorio(uint8_t *buf, size_t len) {
    FILE *f = fopen("/dev/urandom", "rb");
    if (!f) return 0;
    size_t got = fread(buf, 1, len, f);
    fclose(f);
    return got == len;
}
#endif

#endif /* LG_CRYPTO_H */
