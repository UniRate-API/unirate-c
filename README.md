# unirate-c

A small C99 client for the [UniRate currency exchange-rate API](https://unirateapi.com): current rates and currency conversion for 170+ currencies, over libcurl.

```c
#include <unirate/unirate.h>

unirate_global_init();
unirate_client *c = unirate_client_new(getenv("UNIRATE_API_KEY"));

double rate, eur;
if (unirate_get_rate(c, "USD", "EUR", &rate) == UNIRATE_OK)
    printf("1 USD = %.4f EUR\n", rate);

unirate_status s = unirate_convert(c, 100.0, "USD", "EUR", &eur);
if (s != UNIRATE_OK)
    fprintf(stderr, "error: %s\n", unirate_strerror(s));

unirate_client_free(c);
unirate_global_cleanup();
```

Get a free API key at [unirateapi.com](https://unirateapi.com). The free tier covers current rates and conversion; endpoint reference at [unirateapi.com/apidocs](https://unirateapi.com/apidocs/).

## Install

With vcpkg (once the port is merged): `vcpkg install unirate-c`, then

```cmake
find_package(unirate CONFIG REQUIRED)
target_link_libraries(main PRIVATE unirate::unirate)
```

From source (needs libcurl):

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build && cmake --install build
```

## API

| Function | |
|---|---|
| `unirate_client_new(key)` / `unirate_client_free(c)` | create / destroy a client |
| `unirate_get_rate(c, from, to, &out)` | 1 unit of `from` in `to` |
| `unirate_convert(c, amount, from, to, &out)` | convert an amount |
| `unirate_strerror(status)` | readable message for a status |
| `unirate_last_http_status(c)` | HTTP status of the last call |
| `unirate_client_set_timeout(c, seconds)` | default 30 s |
| `unirate_client_set_transport(c, fn, userdata)` | plug in your own HTTP stack (or a mock in tests) |

Every call returns a `unirate_status`: `UNIRATE_OK`, or an error such as `UNIRATE_ERR_AUTH` (401), `UNIRATE_ERR_FORBIDDEN` (403, paid endpoint), `UNIRATE_ERR_RATE_LIMIT` (429), `UNIRATE_ERR_NETWORK`.

A client is not thread-safe; use one per thread.

## Tests

```sh
cmake -S . -B build -DUNIRATE_BUILD_TESTS=ON && cmake --build build && ctest --test-dir build
```

## License

MIT
