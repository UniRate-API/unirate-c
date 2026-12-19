/* unirate-c: C client for the UniRate currency exchange-rate API.
 * https://unirateapi.com  -  MIT License */
#ifndef UNIRATE_H
#define UNIRATE_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#define UNIRATE_VERSION "0.1.0"

typedef enum {
    UNIRATE_OK = 0,
    UNIRATE_ERR_ARGUMENT,   /* invalid currency code, amount or NULL pointer */
    UNIRATE_ERR_NETWORK,    /* connection failed or timed out */
    UNIRATE_ERR_AUTH,       /* HTTP 401: invalid API key */
    UNIRATE_ERR_FORBIDDEN,  /* HTTP 403: endpoint needs a paid plan */
    UNIRATE_ERR_NOT_FOUND,  /* HTTP 404: unknown currency */
    UNIRATE_ERR_RATE_LIMIT, /* HTTP 429 */
    UNIRATE_ERR_HTTP,       /* any other non-200 status */
    UNIRATE_ERR_PARSE,      /* unexpected response body */
    UNIRATE_ERR_MEMORY
} unirate_status;

typedef struct unirate_client unirate_client;

/* Transport hook (for tests or custom HTTP stacks). Must store a malloc'd,
 * NUL-terminated body in *body and the HTTP status in *http_status, and
 * return 0, or return non-zero on a network error. */
typedef int (*unirate_transport)(const char *url, char **body, long *http_status, void *userdata);

/* Creates a client. Call unirate_global_init() once per process first when
 * using the default libcurl transport. Returns NULL on allocation failure. */
unirate_client *unirate_client_new(const char *api_key);
void unirate_client_free(unirate_client *client);

void unirate_client_set_timeout(unirate_client *client, long seconds);
void unirate_client_set_base_url(unirate_client *client, const char *base_url);
void unirate_client_set_transport(unirate_client *client, unirate_transport fn, void *userdata);

/* 1 unit of `from` expressed in `to`. */
unirate_status unirate_get_rate(unirate_client *client, const char *from, const char *to, double *out);
/* `amount` of `from` converted to `to`. */
unirate_status unirate_convert(unirate_client *client, double amount, const char *from, const char *to, double *out);

const char *unirate_strerror(unirate_status status);
/* HTTP status of the last request (0 if none or a network error). */
long unirate_last_http_status(const unirate_client *client);

/* Thin wrappers around curl_global_init / curl_global_cleanup. */
int unirate_global_init(void);
void unirate_global_cleanup(void);

#ifdef __cplusplus
}
#endif

#endif
