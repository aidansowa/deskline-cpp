#include "deskline/deskline.hpp"
#include <cassert>
#include <cstdio>
#include <ctime>
#include <string>
#include <openssl/hmac.h>
int main() {
  assert(deskline::recordTypes().size() == 63);
  assert(deskline::reportTypes().size() == 90);
  assert(std::string(deskline::version()) == "0.1.0");
  // Webhook signature: valid verifies, tampered rejects.
  long ts = (long)std::time(nullptr);
  std::string body = "{}";
  std::string msg = std::to_string(ts) + "." + body;
  unsigned char mac[32]; unsigned int len = 0;
  HMAC(EVP_sha256(), "secret", 6, (const unsigned char*)msg.data(), msg.size(), mac, &len);
  char hex[65];
  for (int i = 0; i < 32; i++) snprintf(hex + i * 2, 3, "%02x", mac[i]);
  std::string header = "t=" + std::to_string(ts) + ",v1=" + hex;
  assert(deskline::verifyWebhookSignature("secret", body, header));
  assert(!deskline::verifyWebhookSignature("secret", "{\"x\":1}", header));
  std::printf("cpp sdk ok\n");
  return 0;
}
