/* =====================================================================
 * LG / PJScript - Primitivas criptograficas sin dependencias externas
 *   - SHA-256
 *   - HMAC-SHA256
 *   - ChaCha20 (RFC 8439)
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

static void lgc_sha_transform(uint32_t st[8], const uint8_t blk[64]) {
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

static void lgc_sha256(const void *data, size_t len, uint8_t out[32]) {
    uint32_t st[8] = {0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,
                      0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19};
    const uint8_t *p = (const uint8_t *)data;
    size_t i = 0;
    while (i + 64 <= len) {
        lgc_sha_transform(st, p + i);
        i += 64;
    }
    uint8_t blk[64];
    size_t rem = len - i;
    memset(blk, 0, 64);
    if (rem) memcpy(blk, p + i, rem);
    blk[rem] = 0x80;
    if (rem >= 56) {
        lgc_sha_transform(st, blk);
        memset(blk, 0, 64);
    }
    uint64_t bits = (uint64_t)len * 8;
    for (int j = 0; j < 8; j++) blk[63 - j] = (uint8_t)(bits >> (j * 8));
    lgc_sha_transform(st, blk);
    for (int j = 0; j < 8; j++) {
        out[j*4]   = (uint8_t)(st[j] >> 24);
        out[j*4+1] = (uint8_t)(st[j] >> 16);
        out[j*4+2] = (uint8_t)(st[j] >> 8);
        out[j*4+3] = (uint8_t)(st[j]);
    }
}

static void lgc_hmac_sha256(const uint8_t *key, size_t klen, const void *msg, size_t mlen, uint8_t out[32]) {
    uint8_t k[64], ipad[64], opad[64], inner[32];
    memset(k, 0, 64);
    if (klen > 64) lgc_sha256(key, klen, k);
    else if (klen) memcpy(k, key, klen);
    for (int i = 0; i < 64; i++) {
        ipad[i] = (uint8_t)(k[i] ^ 0x36);
        opad[i] = (uint8_t)(k[i] ^ 0x5c);
    }
    uint8_t *buf = malloc(96 + mlen);
    if (!buf) return;
    memcpy(buf, ipad, 64);
    if (mlen) memcpy(buf + 64, msg, mlen);
    lgc_sha256(buf, 64 + mlen, inner);
    memcpy(buf, opad, 64);
    memcpy(buf + 64, inner, 32);
    lgc_sha256(buf, 96, out);
    memset(k, 0, 64); memset(ipad, 0, 64); memset(opad, 0, 64);
    memset(inner, 0, 32); memset(buf, 0, 96); free(buf);
}

static uint32_t lgc_load32le(const uint8_t *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static void lgc_store32le(uint8_t *p, uint32_t v) {
    p[0] = (uint8_t)(v); p[1] = (uint8_t)(v >> 8);
    p[2] = (uint8_t)(v >> 16); p[3] = (uint8_t)(v >> 24);
}

#define LGC_QR(a, b, c, d) do { \
    a += b; d ^= a; d = LGC_ROTL32(d, 16); \
    c += d; b ^= c; b = LGC_ROTL32(b, 12); \
    a += b; d ^= a; d = LGC_ROTL32(d, 8);  \
    c += d; b ^= c; b = LGC_ROTL32(b, 7);  \
} while (0)

static void lgc_chacha20_block(const uint32_t in[16], uint8_t out[64]) {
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
}

/* Cifra o descifra (es la misma operacion XOR con el flujo de chaCha20). */
static void lgc_chacha20_xor(const uint8_t key[32], const uint8_t nonce[12], uint32_t counter,
                             const uint8_t *in, uint8_t *out, size_t len) {
    uint32_t st[16];
    st[0] = 0x61707865; st[1] = 0x3320646e; st[2] = 0x79622d32; st[3] = 0x6b206574;
    for (int i = 0; i < 8; i++) st[4 + i] = lgc_load32le(key + i*4);
    st[12] = counter;
    for (int i = 0; i < 3; i++) st[13 + i] = lgc_load32le(nonce + i*4);
    uint8_t ks[64];
    size_t off = 0;
    while (off < len) {
        lgc_chacha20_block(st, ks);
        st[12]++;
        size_t take = (len - off < 64) ? (len - off) : 64;
        for (size_t i = 0; i < take; i++) out[off + i] = (uint8_t)(in[off + i] ^ ks[i]);
        off += take;
    }
    memset(ks, 0, sizeof(ks));
}

#ifdef _WIN32
#include <windows.h>
#include <bcrypt.h>
static int lgc_aleatorio(uint8_t *buf, size_t len) {
    return BCryptGenRandom(NULL, buf, (ULONG)len, BCRYPT_USE_SYSTEM_PREFERRED_RNG) == 0;
}
#else
static int lgc_aleatorio(uint8_t *buf, size_t len) {
    FILE *f = fopen("/dev/urandom", "rb");
    if (!f) return 0;
    size_t got = fread(buf, 1, len, f);
    fclose(f);
    return got == len;
}
#endif

#endif /* LG_CRYPTO_H */
