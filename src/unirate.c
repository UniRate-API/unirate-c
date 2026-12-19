/* unirate-c: C client for the UniRate currency exchange-rate API.
 * https://unirateapi.com  -  MIT License */
#include "unirate/unirate.h"

#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <curl/curl.h>

struct unirate_client {
    char *api_key;
    char *base_url;
    long timeout;
    long last_status;
    unirate_transport transport;
    void *userdata;
};

static char *dup_str(const char *s) {
    size_t n = strlen(s) + 1;
    char *p = (char *)malloc(n);
    if (p) memcpy(p, s, n);
    return p;
}

unirate_client *unirate_client_new(const char *api_key) {
    unirate_client *c;
    if (!api_key) return NULL;
    c = (unirate_client *)calloc(1, sizeof(*c));
    if (!c) return NULL;
    c->api_key = dup_str(api_key);
    c->base_url = dup_str("https://api.unirateapi.com");
    c->timeout = 30;
    if (!c->api_key || !c->base_url) {
        unirate_client_free(c);
        return NULL;
    }
    return c;
}

void unirate_client_free(unirate_client *c) {
    if (!c) return;
    free(c->api_key);
    free(c->base_url);
    free(c);
}

void unirate_client_set_timeout(unirate_client *c, long seconds) {
    if (c && seconds > 0) c->timeout = seconds;
}

void unirate_client_set_base_url(unirate_client *c, const char *base_url) {
    char *p;
    if (!c || !base_url) return;
    p = dup_str(base_url);
    if (!p) return;
    free(c->base_url);
    c->base_url = p;
}

void unirate_client_set_transport(unirate_client *c, unirate_transport fn, void *userdata) {
    if (!c) return;
    c->transport = fn;
    c->userdata = userdata;
}

long unirate_last_http_status(const unirate_client *c) { return c ? c->last_status : 0; }

int unirate_global_init(void) { return curl_global_init(CURL_GLOBAL_DEFAULT) == CURLE_OK ? 0 : -1; }
void unirate_global_cleanup(void) { curl_global_cleanup(); }

const char *unirate_strerror(unirate_status s) {
    switch (s) {
    case UNIRATE_OK: return "ok";
    case UNIRATE_ERR_ARGUMENT: return "invalid argument";
    case UNIRATE_ERR_NETWORK: return "network error";
    case UNIRATE_ERR_AUTH: return "invalid API key";
    case UNIRATE_ERR_FORBIDDEN: return "endpoint needs a paid plan";
    case UNIRATE_ERR_NOT_FOUND: return "currency not found";
    case UNIRATE_ERR_RATE_LIMIT: return "rate limit reached";
    case UNIRATE_ERR_HTTP: return "unexpected HTTP status";
    case UNIRATE_ERR_PARSE: return "unexpected response";
    case UNIRATE_ERR_MEMORY: return "out of memory";
    }
    return "unknown error";
}

/* ---- default libcurl transport ---- */

struct buf {
    char *data;
    size_t len;
};

static size_t on_write(char *ptr, size_t size, size_t nmemb, void *ud) {
    struct buf *b = (struct buf *)ud;
    size_t n = size * nmemb;
    char *p;
    if (b->len + n + 1 > 1024 * 1024) return 0; /* refuse bodies over 1 MiB */
    p = (char *)realloc(b->data, b->len + n + 1);
    if (!p) return 0;
    memcpy(p + b->len, ptr, n);
    b->len += n;
    p[b->len] = '\0';
    b->data = p;
    return n;
}

static int curl_transport(const unirate_client *c, const char *url, char **body, long *status) {
    CURL *h = curl_easy_init();
    struct curl_slist *hdrs = NULL;
    struct buf b = {NULL, 0};
    CURLcode rc;
    if (!h) return -1;
    hdrs = curl_slist_append(hdrs, "Accept: application/json");
    curl_easy_setopt(h, CURLOPT_URL, url);
    curl_easy_setopt(h, CURLOPT_HTTPHEADER, hdrs);
    curl_easy_setopt(h, CURLOPT_USERAGENT, "unirate-c/" UNIRATE_VERSION);
    curl_easy_setopt(h, CURLOPT_TIMEOUT, c->timeout);
    curl_easy_setopt(h, CURLOPT_NOSIGNAL, 1L);
    curl_easy_setopt(h, CURLOPT_WRITEFUNCTION, on_write);
    curl_easy_setopt(h, CURLOPT_WRITEDATA, &b);
    rc = curl_easy_perform(h);
    if (rc == CURLE_OK) curl_easy_getinfo(h, CURLINFO_RESPONSE_CODE, status);
    curl_slist_free_all(hdrs);
    curl_easy_cleanup(h);
    if (rc != CURLE_OK) {
        free(b.data);
        return -1;
    }
    if (!b.data) b.data = dup_str("");
    *body = b.data;
    return b.data ? 0 : -1;
}

/* ---- helpers ---- */

static int valid_code(const char *s) {
    size_t i, n;
    if (!s) return 0;
    n = strlen(s);
    if (n < 2 || n > 10) return 0;
    for (i = 0; i < n; i++)
        if (!isalnum((unsigned char)s[i])) return 0;
    return 1;
}

static void upper(char *dst, const char *src) {
    while (*src) *dst++ = (char)toupper((unsigned char)*src++);
    *dst = '\0';
}

/* Finds "key": <number> (number may be quoted) at the top level of a flat object. */
static int parse_number(const char *json, const char *key, double *out) {
    char needle[64];
    const char *p;
    char *end;
    double v;
    snprintf(needle, sizeof(needle), "\"%s\"", key);
    p = strstr(json, needle);
    if (!p) return -1;
    p += strlen(needle);
    while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r') p++;
    if (*p != ':') return -1;
    p++;
    while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r' || *p == '"') p++;
    v = strtod(p, &end);
    if (end == p || !isfinite(v)) return -1;
    *out = v;
    return 0;
}

static unirate_status request(unirate_client *c, const char *path_and_query, const char *key, double *out) {
    char url[1024];
    char *body = NULL;
    long status = 0;
    int rc;
    int n = snprintf(url, sizeof(url), "%s%s&api_key=%s", c->base_url, path_and_query, c->api_key);
    if (n < 0 || (size_t)n >= sizeof(url)) return UNIRATE_ERR_ARGUMENT;

    rc = c->transport ? c->transport(url, &body, &status, c->userdata) : curl_transport(c, url, &body, &status);
    c->last_status = rc == 0 ? status : 0;
    if (rc != 0) {
        free(body);
        return UNIRATE_ERR_NETWORK;
    }
    if (status != 200) {
        free(body);
        switch (status) {
        case 401: return UNIRATE_ERR_AUTH;
        case 403: return UNIRATE_ERR_FORBIDDEN;
        case 404: return UNIRATE_ERR_NOT_FOUND;
        case 429: return UNIRATE_ERR_RATE_LIMIT;
        default: return UNIRATE_ERR_HTTP;
        }
    }
    rc = body ? parse_number(body, key, out) : -1;
    free(body);
    return rc == 0 ? UNIRATE_OK : UNIRATE_ERR_PARSE;
}

unirate_status unirate_get_rate(unirate_client *c, const char *from, const char *to, double *out) {
    char f[11], t[11], q[64];
    if (!c || !out || !valid_code(from) || !valid_code(to)) return UNIRATE_ERR_ARGUMENT;
    upper(f, from);
    upper(t, to);
    snprintf(q, sizeof(q), "/api/rates?from=%s&to=%s", f, t);
    return request(c, q, "rate", out);
}

unirate_status unirate_convert(unirate_client *c, double amount, const char *from, const char *to, double *out) {
    char f[11], t[11], q[128];
    if (!c || !out || !valid_code(from) || !valid_code(to) || !isfinite(amount)) return UNIRATE_ERR_ARGUMENT;
    upper(f, from);
    upper(t, to);
    snprintf(q, sizeof(q), "/api/convert?from=%s&to=%s&amount=%.10g", f, t, amount);
    return request(c, q, "result", out);
}
