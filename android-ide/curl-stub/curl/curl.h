/* Version minima de curl.h: en Android (primera version) no hay HTTP.
   http_get / http_post responden con un error amable. */
#ifndef LG_CURL_STUB_H
#define LG_CURL_STUB_H
#include <stddef.h>
typedef void CURL;
typedef int CURLcode;
struct curl_slist { char *data; struct curl_slist *next; };
#define CURLE_OK 0
#define CURL_GLOBAL_DEFAULT 0L
#define CURLOPT_URL 1
#define CURLOPT_WRITEFUNCTION 2
#define CURLOPT_FOLLOWLOCATION 3
#define CURLOPT_SSL_VERIFYPEER 4
#define CURLOPT_TIMEOUT 5
#define CURLOPT_USERAGENT 6
#define CURLOPT_POSTFIELDS 7
#define CURLOPT_HTTPHEADER 8
#define CURLINFO_RESPONSE_CODE 9
#define curl_easy_setopt(c, o, ...) 0
#define curl_easy_getinfo(c, o, ...) 0
static inline CURLcode curl_global_init(long f) { (void)f; return 0; }
static inline void curl_global_cleanup(void) {}
static inline CURL *curl_easy_init(void) { return NULL; }
static inline CURLcode curl_easy_perform(CURL *c) { (void)c; return 1; }
static inline void curl_easy_cleanup(CURL *c) { (void)c; }
static inline const char *curl_easy_strerror(CURLcode c) { (void)c; return "HTTP no disponible en esta version"; }
static inline struct curl_slist *curl_slist_append(struct curl_slist *l, const char *s) { (void)s; return l; }
static inline void curl_slist_free_all(struct curl_slist *l) { (void)l; }
#endif
