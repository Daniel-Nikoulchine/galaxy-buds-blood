#include <glib.h>
#include <openssl/evp.h>
#include <openssl/pem.h>
#include <stdio.h>

#define FUNCTIONS(X) \
  X(EVP_Digest) \
  X(EVP_DigestVerify) \
  X(EVP_DigestVerifyInit) \
  X(EVP_MD_CTX_free) \
  X(EVP_MD_CTX_new) \
  X(EVP_PKEY_free) \
  X(EVP_PKEY_is_a) \
  X(EVP_sha256) \
  X(PEM_read_PUBKEY)
#define LIBRARY "libcrypto.so.4"
#define FALLBACK "libcrypto.so.3"
#include "optional.h"
// The trust anchor lives outside the download directory. Verify the same
// immutable bytes that the transfer uses, including headers and padding.
int buds_verify_firmware(const unsigned char *data, size_t length) {
  if (!available()) return 0;
  g_autofree char *dir = g_build_filename(g_get_user_config_dir(),
                                         "galaxy-buds-blood", "firmware", NULL);
  g_autofree char *key_path = g_build_filename(dir, "trusted.pem", NULL);
  // OpenSSL uses the SHA instructions of the processor, GLib does not.
  unsigned char sum[32];
  char digest[65];
  if (!api.EVP_Digest(data, length, sum, NULL, api.EVP_sha256(), NULL)) return 0;
  for (int i = 0; i < 32; i++) g_snprintf(digest + 2 * i, 3, "%02x", sum[i]);
  g_autofree char *path = g_strdup_printf("%s/%s.sig", dir, digest);
  unsigned char signature[65];
  FILE *file = fopen(path, "rb");
  if (!file) return 0;
  size_t count = fread(signature, 1, sizeof signature, file);
  int complete = count == 64 && feof(file) && !ferror(file);
  fclose(file);
  if (!complete) return 0;

  FILE *pem = fopen(key_path, "r");
  if (!pem) return 0;
  EVP_PKEY *key = api.PEM_read_PUBKEY(pem, NULL, NULL, NULL);
  fclose(pem);
  EVP_MD_CTX *ctx = api.EVP_MD_CTX_new();
  int ok = key && api.EVP_PKEY_is_a(key, "ED25519") && ctx &&
           api.EVP_DigestVerifyInit(ctx, NULL, NULL, NULL, key) == 1 &&
           api.EVP_DigestVerify(ctx, signature, count, data, length) == 1;
  api.EVP_MD_CTX_free(ctx);
  api.EVP_PKEY_free(key);
  return ok;
}
