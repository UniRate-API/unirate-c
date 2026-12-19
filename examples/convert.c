/* Usage: UNIRATE_API_KEY=... ./unirate_example 100 USD EUR */
#include <stdio.h>
#include <stdlib.h>

#include <unirate/unirate.h>

int main(int argc, char **argv) {
    const char *key = getenv("UNIRATE_API_KEY");
    unirate_client *c;
    unirate_status s;
    double out;
    if (argc != 4 || !key) {
        fprintf(stderr, "usage: UNIRATE_API_KEY=... %s AMOUNT FROM TO\n", argv[0]);
        return 2;
    }
    unirate_global_init();
    c = unirate_client_new(key);
    s = unirate_convert(c, atof(argv[1]), argv[2], argv[3], &out);
    if (s == UNIRATE_OK) printf("%s %s = %.2f %s\n", argv[1], argv[2], out, argv[3]);
    else fprintf(stderr, "error: %s\n", unirate_strerror(s));
    unirate_client_free(c);
    unirate_global_cleanup();
    return s == UNIRATE_OK ? 0 : 1;
}
