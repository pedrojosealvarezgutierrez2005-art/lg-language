/* Prueba de lg_crypto.h contra vectores de OpenSSL 3.0.13 y RFC 8439.
 * Compilar: gcc -O2 -Wall -Wextra -I. tests/test_crypto.c -o test_crypto
 * Los vectores estan documentados en tests/vectores_crypto.txt. */
#include <stdio.h>
#include <string.h>
#include "../lg_crypto.h"

static int fallos = 0;
static int total = 0;

static int hexval(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

static size_t fromhex(const char *s, uint8_t *out, size_t max) {
    size_t n = 0;
    while (s[0] && s[1] && n < max) {
        int hi = hexval(s[0]), lo = hexval(s[1]);
        if (hi < 0 || lo < 0) break;
        out[n++] = (uint8_t)((hi << 4) | lo);
        s += 2;
    }
    return n;
}

static void check(const char *nombre, int ok) {
    total++;
    if (!ok) {
        fallos++;
        printf("FALLO: %s\n", nombre);
    }
}

static void checkhex(const char *nombre, const uint8_t *got, size_t n, const char *esperado) {
    uint8_t exp[512];
    size_t en = fromhex(esperado, exp, sizeof(exp));
    int ok = (en == n) && (n == 0 || memcmp(got, exp, n) == 0);
    if (!ok) {
        printf("FALLO: %s\n  obtenido: ", nombre);
        for (size_t i = 0; i < n; i++) printf("%02x", got[i]);
        printf("\n  esperado: %s\n", esperado);
        fallos++;
    }
    total++;
}

static void prueba_sha256(void) {
    uint8_t out[32];
    lgc_sha256("", 0, out);
    checkhex("sha256 vacio", out, 32, "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
    lgc_sha256("abc", 3, out);
    checkhex("sha256 abc", out, 32, "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
    const char *largo = "abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq";
    lgc_sha256(largo, strlen(largo), out);
    checkhex("sha256 dos bloques", out, 32, "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1");
    lgc_sha256("lg-language", 11, out);
    checkhex("sha256 lg-language", out, 32, "125d4e68eacb85aacda4be634242c1d426a5b644a8aac8ee46431a6c71d4c12c");
}

static void prueba_hmac(void) {
    uint8_t out[32];
    const char *key = "Jefe";
    const char *msg = "what do ya want for nothing?";
    lgc_hmac_sha256(key, strlen(key), msg, strlen(msg), out);
    checkhex("hmac rfc 4231 caso 2", out, 32, "5bdcc146bf60754e6a042426089575c75a003f089d2739839dec58b964ec3843");
}

static void prueba_pbkdf2(void) {
    uint8_t pw[32], salt[64], out[64];
    size_t pn, sn;

    pn = fromhex("70617373776f7264", pw, sizeof(pw));
    sn = fromhex("73616c74", salt, sizeof(salt));
    lgc_pbkdf2_hmac_sha256(pw, pn, salt, sn, 1, out, 32);
    checkhex("pbkdf2 iter 1", out, 32, "120fb6cffcf8b32c43e7225256c4f837a86548c92ccc35480805987cb70be17b");
    lgc_pbkdf2_hmac_sha256(pw, pn, salt, sn, 2, out, 32);
    checkhex("pbkdf2 iter 2", out, 32, "ae4d0c95af6b46d32d0adff928f06dd02a303f8ef3c251dfd6e2d85a95474c43");
    lgc_pbkdf2_hmac_sha256(pw, pn, salt, sn, 4096, out, 32);
    checkhex("pbkdf2 iter 4096", out, 32, "c5e478d59288c841aa530db6845c4c8d962893a001ce4e11a4963873aa98134a");

    pn = fromhex("636c6176652d736567757261", pw, sizeof(pw));
    sn = fromhex("00112233445566778899aabbccddeeff", salt, sizeof(salt));
    lgc_pbkdf2_hmac_sha256(pw, pn, salt, sn, 1000, out, 32);
    checkhex("pbkdf2 clave-segura 1000", out, 32, "d42fb55f2b29f3fa65d82704212096814320bc4cb2c2a970f23b7db68a061c68");

    pn = fromhex("636c6176652dc3b16f", pw, sizeof(pw));
    sn = fromhex("00112233445566778899aabbccddeeff00112233445566778899aabbccddeeff", salt, sizeof(salt));
    lgc_pbkdf2_hmac_sha256(pw, pn, salt, sn, 4096, out, 64);
    checkhex("pbkdf2 utf8 64 bytes", out, 64,
             "db260c65483bc9e073fa252871cd4ee2c01bbdd626e45f34f5581f5ef896ee8d89615c9c4af26b2cffe8846470aae258f086afa8f3bb362c10eaf97e342f5602");

    check("pbkdf2 rechaza iter 0", lgc_pbkdf2_hmac_sha256("x", 1, salt, sn, 0, out, 32) == 0);
    check("pbkdf2 rechaza salida 0", lgc_pbkdf2_hmac_sha256("x", 1, salt, sn, 1, out, 0) == 0);
}

static void prueba_poly1305(void) {
    uint8_t key[32], msg[64], tag[16];
    size_t kn, mn;
    kn = fromhex("85d6be7857556d337f4452fe42d506a80103808afb0db2fd4abff6af4149f51b", key, sizeof(key));
    mn = fromhex("43727970746f6772617068696320466f72756d2052657365617263682047726f7570", msg, sizeof(msg));
    (void)kn;
    lgc_poly1305(key, msg, mn, tag);
    checkhex("poly1305 rfc 8439", tag, 16, "a8061dc1305136c6c22b8baf0c0127a9");

    fromhex("000102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f", key, sizeof(key));
    mn = fromhex("707275656261206f70656e73736c206c67", msg, sizeof(msg));
    lgc_poly1305(key, msg, mn, tag);
    checkhex("poly1305 openssl", tag, 16, "3dc46f4f752fdbede210e4e73a3bed77");
}

static void prueba_chacha20(void) {
    uint8_t key[32], nonce[12], out[64];
    uint32_t st[16];
    fromhex("000102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f", key, sizeof(key));
    fromhex("000000090000004a00000000", nonce, sizeof(nonce));
    lgc_chacha20_state(key, nonce, 1, st);
    lgc_chacha20_block(st, out);
    checkhex("chacha20 bloque rfc 8439", out, 64,
             "10f1e7e4d13b5915500fdd1fa32071c4c7d1f4c733c068030422aa9ac3d46c4ed2826446079faa0914c2d705d98b02a2b5129cd1de164eb9cbd083e8a2503c4e");
}

typedef struct {
    const char *nombre, *key, *nonce, *aad, *pt, *ct, *tag;
} VecAead;

static void prueba_aead(const VecAead *v) {
    uint8_t key[32], nonce[12], aad[64], pt[256], ct[256], expct[256], tag[16], exptag[16], out[256], out2[256];
    size_t al, pl, cl;
    fromhex(v->key, key, sizeof(key));
    fromhex(v->nonce, nonce, sizeof(nonce));
    al = fromhex(v->aad, aad, sizeof(aad));
    pl = fromhex(v->pt, pt, sizeof(pt));
    cl = fromhex(v->ct, expct, sizeof(expct));
    fromhex(v->tag, exptag, sizeof(exptag));

    lgc_aead_seal(key, nonce, aad, al, pt, pl, ct, tag);
    char nom[128];
    snprintf(nom, sizeof(nom), "aead seal ct %s", v->nombre);
    checkhex(nom, ct, pl, v->ct);
    snprintf(nom, sizeof(nom), "aead seal tag %s", v->nombre);
    checkhex(nom, tag, 16, v->tag);

    int ok = lgc_aead_open(key, nonce, aad, al, ct, pl, out, tag);
    snprintf(nom, sizeof(nom), "aead open acepta %s", v->nombre);
    check(nom, ok == 1);
    snprintf(nom, sizeof(nom), "aead open texto %s", v->nombre);
    check(nom, (pl == 0) || (memcmp(out, pt, pl) == 0));

    /* Etiqueta alterada: debe fallar y no escribir texto plano. */
    memset(out2, 0xAA, sizeof(out2));
    tag[0] ^= 1;
    ok = lgc_aead_open(key, nonce, aad, al, ct, pl, out2, tag);
    snprintf(nom, sizeof(nom), "aead rechaza etiqueta mala %s", v->nombre);
    check(nom, ok == 0 && out2[0] == 0xAA);
    tag[0] ^= 1;

    /* Clave incorrecta: debe fallar. */
    key[0] ^= 1;
    ok = lgc_aead_open(key, nonce, aad, al, ct, pl, out2, tag);
    snprintf(nom, sizeof(nom), "aead rechaza clave mala %s", v->nombre);
    check(nom, ok == 0);
    key[0] ^= 1;

    /* Texto cifrado alterado: debe fallar. */
    if (cl > 0) {
        ct[cl / 2] ^= 0x80;
        ok = lgc_aead_open(key, nonce, aad, al, ct, pl, out2, tag);
        snprintf(nom, sizeof(nom), "aead rechaza ct dañado %s", v->nombre);
        check(nom, ok == 0);
        ct[cl / 2] ^= 0x80;
    }
    /* AAD alterado: debe fallar. */
    if (al > 0) {
        aad[0] ^= 1;
        ok = lgc_aead_open(key, nonce, aad, al, ct, pl, out2, tag);
        snprintf(nom, sizeof(nom), "aead rechaza aad dañado %s", v->nombre);
        check(nom, ok == 0);
        aad[0] ^= 1;
    }
}

static void prueba_aead_todo(void) {
    static const VecAead vecs[] = {
        {
            "RFC8439-2.8.2",
            "808182838485868788898a8b8c8d8e8f909192939495969798999a9b9c9d9e9f",
            "070000004041424344454647",
            "50515253c0c1c2c3c4c5c6c7",
            "4c616469657320616e642047656e746c656d656e206f662074686520636c617373206f66202739393a204966204920636f756c64206f6666657220796f75206f6e6c79206f6e652074697020666f7220746865206675747572652c2073756e73637265656e20776f756c642062652069742e",
            "d31a8d34648e60db7b86afbc53ef7ec2a4aded51296e08fea9e2b5a736ee62d63dbea45e8ca9671282fafb69da92728b1a71de0a9e060b2905d6a5b67ecd3b3692ddbd7f2d778b8c9803aee328091b58fab324e4fad675945585808b4831d7bc3ff4def08e4b7a9de576d26586cec64b6116",
            "1ae10b594f09e26a7e902ecbd0600691"
        },
        {
            "openssl-multibloque",
            "000102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f",
            "101112131415161718191a1b",
            "aabbccddeeff00112233445566778899aabbccddeeff",
            "486f6c61206d756e646f2c206573746f20657320756e6120707275656261206465206369667261646f20617574656e74696361646f20636f6e2043686143686132302d506f6c793133303520e281a4",
            "16a529662674b3077fa91f43bcd8c11a5a038609f1acb754f2e1c2688edd838299aae310bff6dab81ab59a99f1c86da8796b3169db404706e5b7c4b5caa85aa16175b8917ec8a472861d4706165200",
            "61f0664fe02338a141608d342758e23a"
        },
        {
            "openssl-vacio",
            "1f1e1d1c1b1a191817161514131211100f0e0d0c0b0a09080706050403020100",
            "000000000000000000000001",
            "", "", "",
            "5572ec3d7c333255f0e03c2e4a9d456a"
        },
        {
            "openssl-solo-aad",
            "0000000000000000000000000000000000000000000000000000000000000000",
            "ffffffffffffffffffffffff",
            "0102030405060708090a0b0c0d0e0f101112131415",
            "", "",
            "eaabee9e7cb11a1ea561cbbb8ec36b6c"
        }
    };
    for (size_t i = 0; i < sizeof(vecs) / sizeof(vecs[0]); i++) prueba_aead(&vecs[i]);
}

static void prueba_aleatorio(void) {
    uint8_t rnd[32];
    memset(rnd, 0, sizeof(rnd));
    int ok = lgc_aleatorio(rnd, sizeof(rnd));
    int distinto = 0;
    for (size_t i = 0; i < sizeof(rnd); i++) if (rnd[i] != 0) distinto = 1;
    check("azar del sistema", ok == 1 && distinto);
}

static void prueba_aead_azar(void) {
    uint64_t s = 0x9e3779b97f4a7c15ULL;
    int ok = 1;
    for (int r = 0; r < 200 && ok; r++) {
        uint8_t key[32], nonce[12], aad[32], pt[64], ct[64], out[64], tag[16];
        for (size_t i = 0; i < sizeof(key); i++) { s ^= s << 13; s ^= s >> 7; s ^= s << 17; key[i] = (uint8_t)s; }
        for (size_t i = 0; i < sizeof(nonce); i++) { s ^= s << 13; s ^= s >> 7; s ^= s << 17; nonce[i] = (uint8_t)s; }
        size_t al = (size_t)(s % 33);
        for (size_t i = 0; i < al; i++) { s ^= s << 13; s ^= s >> 7; s ^= s << 17; aad[i] = (uint8_t)s; }
        size_t pl = (size_t)((s >> 8) % 65);
        for (size_t i = 0; i < pl; i++) { s ^= s << 13; s ^= s >> 7; s ^= s << 17; pt[i] = (uint8_t)s; }
        lgc_aead_seal(key, nonce, aad, al, pt, pl, ct, tag);
        if (!lgc_aead_open(key, nonce, aad, al, ct, pl, out, tag)) { ok = 0; break; }
        if (pl && memcmp(out, pt, pl) != 0) { ok = 0; break; }
        if (pl) {
            ct[pl / 2] ^= 0x01;
            if (lgc_aead_open(key, nonce, aad, al, ct, pl, out, tag)) { ok = 0; break; }
            ct[pl / 2] ^= 0x01;
        }
        tag[r % 16] ^= 0x80;
        if (lgc_aead_open(key, nonce, aad, al, ct, pl, out, tag)) { ok = 0; break; }
    }
    check("aead fuzz 200 rondas", ok);
}

int main(void) {
    prueba_aleatorio();
    prueba_sha256();
    prueba_hmac();
    prueba_pbkdf2();
    prueba_poly1305();
    prueba_chacha20();
    prueba_aead_todo();
    prueba_aead_azar();
    if (fallos) {
        printf("FALLARON %d de %d pruebas de cripto\n", fallos, total);
        return 1;
    }
    printf("OK: %d pruebas de cripto (OpenSSL + RFC 8439)\n", total);
    return 0;
}
