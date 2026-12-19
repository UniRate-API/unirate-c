#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "unirate/unirate.h"

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); failures++; } } while (0)

struct mock {
    const char *body;
    long status;
    int fail;
    int calls;
    char last_url[1024];
};

static int mock_transport(const char *url, char **body, long *status, void *ud) {
    struct mock *m = (struct mock *)ud;
    m->calls++;
    strncpy(m->last_url, url, sizeof(m->last_url) - 1);
    if (m->fail) return -1;
    *status = m->status;
    *body = (char *)malloc(strlen(m->body) + 1);
    strcpy(*body, m->body);
    return 0;
}

int main(void) {
    struct mock m;
    double v = 0;
    unirate_client *c = unirate_client_new("k123");
    CHECK(c != NULL);
    unirate_client_set_transport(c, mock_transport, &m);

    memset(&m, 0, sizeof(m));
    m.status = 200;
    m.body = "{\"amount\":1.0,\"base\":\"USD\",\"to\":\"EUR\",\"rate\":0.9341726640786766,\"result\":0.93}";
    CHECK(unirate_get_rate(c, "usd", "eur", &v) == UNIRATE_OK);
    CHECK(fabs(v - 0.9341726640786766) < 1e-12);
    CHECK(strcmp(m.last_url, "https://api.unirateapi.com/api/rates?from=USD&to=EUR&api_key=k123") == 0);
    CHECK(unirate_last_http_status(c) == 200);

    m.body = "{\"amount\":250.0,\"from\":\"USD\",\"to\":\"INR\",\"result\":23078.038980786703}";
    CHECK(unirate_convert(c, 250, "USD", "INR", &v) == UNIRATE_OK);
    CHECK(fabs(v - 23078.038980786703) < 1e-6);
    CHECK(strstr(m.last_url, "/api/convert?from=USD&to=INR&amount=250&api_key=k123") != NULL);

    m.body = "{ \"rate\" : \"1.25\" }"; /* quoted numbers are accepted */
    CHECK(unirate_get_rate(c, "GBP", "USD", &v) == UNIRATE_OK && fabs(v - 1.25) < 1e-12);

    m.calls = 0;
    CHECK(unirate_get_rate(c, "U SD", "EUR", &v) == UNIRATE_ERR_ARGUMENT);
    CHECK(unirate_get_rate(c, "USD", NULL, &v) == UNIRATE_ERR_ARGUMENT);
    CHECK(unirate_convert(c, NAN, "USD", "EUR", &v) == UNIRATE_ERR_ARGUMENT);
    CHECK(m.calls == 0);

    m.status = 401; CHECK(unirate_get_rate(c, "USD", "EUR", &v) == UNIRATE_ERR_AUTH);
    m.status = 403; CHECK(unirate_get_rate(c, "USD", "EUR", &v) == UNIRATE_ERR_FORBIDDEN);
    m.status = 404; CHECK(unirate_get_rate(c, "USD", "EUR", &v) == UNIRATE_ERR_NOT_FOUND);
    m.status = 429; CHECK(unirate_get_rate(c, "USD", "EUR", &v) == UNIRATE_ERR_RATE_LIMIT);
    m.status = 500; CHECK(unirate_get_rate(c, "USD", "EUR", &v) == UNIRATE_ERR_HTTP);
    m.status = 200; m.body = "<html>oops</html>"; CHECK(unirate_get_rate(c, "USD", "EUR", &v) == UNIRATE_ERR_PARSE);
    m.fail = 1; CHECK(unirate_get_rate(c, "USD", "EUR", &v) == UNIRATE_ERR_NETWORK);
    CHECK(unirate_last_http_status(c) == 0);

    CHECK(strcmp(unirate_strerror(UNIRATE_ERR_AUTH), "invalid API key") == 0);
    CHECK(unirate_client_new(NULL) == NULL);

    if (getenv("FORCE_FAIL")) CHECK(0 && "negative control");

    unirate_client_free(c);
    if (failures) { fprintf(stderr, "%d failure(s)\n", failures); return 1; }
    printf("all tests passed\n");
    return 0;
}
