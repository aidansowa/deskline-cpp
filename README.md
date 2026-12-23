# Deskline C++ SDK

C++17 client for the Deskline unified API. Deskline connects business
tools through one API, with Vault sessions for end user authorization,
unified dispatch, connector records, reports, webhooks, mapping, and
platform logs. QuickBooks Desktop is one connector among many.

## Status

Version 0.1.0 is prepared but not published to vcpkg or Conan Center
yet. The registry name is not reserved. Do not expect
`vcpkg install deskline` or `conan install --requires=deskline/0.1.0`
to work until Deskline announces registry acceptance.

Until then, install from a source checkout or add this folder with
CMake `add_subdirectory`.

Dependencies: libcurl, nlohmann/json, and OpenSSL.

## CMake install

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
cmake --install build --prefix /path/to/prefix
```

Consumer project:

```cmake
find_package(deskline 0.1 CONFIG REQUIRED)
target_link_libraries(my_app PRIVATE deskline::deskline)
```

The installed package config finds libcurl, OpenSSL, and
nlohmann/json for the consumer.

## Example

```cpp
#include "deskline/deskline.hpp"

#include <cstdlib>
#include <iostream>

int main() {
  const char* secretKey = std::getenv("DESKLINE_SECRET_KEY");
  const char* connectionId = std::getenv("DESKLINE_CONNECTION_ID");
  if (secretKey == nullptr || *secretKey == '\0' ||
      connectionId == nullptr || *connectionId == '\0') {
    std::cerr << "Set DESKLINE_SECRET_KEY and DESKLINE_CONNECTION_ID.\n";
    return 2;
  }

  deskline::Client client("https://deskline.dev", secretKey);
  std::cout << client.listCustomers(connectionId) << "\n";
  return 0;
}
```

`listCustomers` is a connector record helper. Use
`unifiedDispatch` for unified API dispatch, `createVaultSession` for
Vault sessions, and `request` for Deskline endpoints without a typed
helper.

Writes send an idempotency key by default. List helpers paginate
with stable cursors. Errors carry status, code, message, fix, guide
URL, request ID, and details where Deskline returns them. Webhook
signatures verify against the raw body.

Evidence for this package is local build, unit test, install, and
clean consumer checks. Provider behavior is verified only where
deskline.dev states it for that connector.
