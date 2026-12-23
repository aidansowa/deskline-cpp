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

  try {
    deskline::Client client("https://deskline.dev", secretKey);
    std::cout << client.listCustomers(connectionId) << "\n";
  } catch (const deskline::Error& error) {
    std::cerr << "Deskline request failed with status " << error.status
              << " and code " << error.code << ": " << error.what() << "\n";
    return 1;
  }
  return 0;
}
