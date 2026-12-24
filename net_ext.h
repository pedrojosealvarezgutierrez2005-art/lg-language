#ifndef PJSCRIPT_NET_EXT_H
#define PJSCRIPT_NET_EXT_H

#include <stdlib.h>
#include <string.h>
#include <curl/curl.h>

#define PJ_HTTP_MAX_BYTES (512 * 1024)

typedef struct {
    char *data;
    size_t len;
    size_t cap;
    int truncated;
} PjHttpBuf;

static long g_last_http_status = 0;

static size_t pj_curl_write_cb(void *contents, size_t size, size_t nmemb, void *userp) {
    size_t total = size * nmemb;
    PjHttpBuf *buf = (PjHttpBuf *)userp;
    if (!buf || total == 0) return total;

    if (buf->len >= PJ_HTTP_MAX_BYTES) {
        buf->truncated = 1;
        return 0; /* corta la descarga si supera el limite */
    }

    size_t allowed = total;
    if (buf->len + allowed > PJ_HTTP_MAX_BYTES) {
        allowed = PJ_HTTP_MAX_BYTES - buf->len;
        buf->truncated = 1;
    }

    if (buf->len + allowed + 1 > buf->cap) {
        size_t new_cap = buf->cap ? buf->cap * 2 : 4096;
        while (new_cap < buf->len + allowed + 1) new_cap *= 2;
        char *tmp = (char *)realloc(buf->data, new_cap);
        if (!tmp) return 0;
        buf->data = tmp;
        buf->cap = new_cap;
    }

    memcpy(buf->data + buf->len, contents, allowed);
    buf->len += allowed;
    buf->data[buf->len] = '\0';

    return buf->truncated ? 0 : total;
}

static int pj_url_permitida(const char *url) {
    if (!url) return 0;
    return (strncmp(url, "https://", 8) == 0 || strncmp(url, "http://", 7) == 0);
}

static char *pj_http_get_seguro(const char *url, long timeout_seg) {
    g_last_http_status = 0;
    if (!pj_url_permitida(url)) return strdup("");

    CURL *curl = curl_easy_init();
    if (!curl) return strdup("");

    PjHttpBuf buf = {0};
    buf.data = (char *)calloc(1, 1);
    buf.cap = 1;

    long t = (timeout_seg > 0 && timeout_seg <= 60) ? timeout_seg : 10L;

    curl_easy_setopt(curl, CURLOPT_URL, url);
    curl_easy_setopt(curl, CURLOPT_HTTPGET, 1L);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, pj_curl_write_cb);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &buf);
    curl_easy_setopt(curl, CURLOPT_USERAGENT, "PJScript-HTTP/1.0");
    curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT, 5L);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, t);
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(curl, CURLOPT_MAXREDIRS, 5L);
    curl_easy_setopt(curl, CURLOPT_NOSIGNAL, 1L);
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 1L);
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 2L);
#ifdef CURLOPT_PROTOCOLS_STR
    curl_easy_setopt(curl, CURLOPT_PROTOCOLS_STR, "http,https");
#endif

    CURLcode rc = curl_easy_perform(curl);
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &g_last_http_status);
    curl_easy_cleanup(curl);

    if (rc != CURLE_OK && !(rc == CURLE_WRITE_ERROR && buf.truncated)) {
        free(buf.data);
        return strdup("");
    }
    return buf.data ? buf.data : strdup("");
}

#endif
