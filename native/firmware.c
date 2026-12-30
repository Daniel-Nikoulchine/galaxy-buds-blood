#include <glib.h>
#include <openssl/evp.h>
#include <openssl/pem.h>
#include <stdio.h>

// The trust anchor lives outside the download directory. Verify the same
// immutable bytes that the transfer uses, including headers and padding.
int buds_verify_firmware(const unsigned char *data, size_t length) {
  g_autofree char *dir = g_build_filename(g_get_user_config_dir(),
                                         "galaxy-buds-blood", "firmware", NULL);
  g_autofree char *key_path = g_build_filename(dir, "trusted.pem", NULL);
  g_autofree char *digest =
      g_compute_checksum_for_data(G_CHECKSUM_SHA256, data, length);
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
  EVP_PKEY *key = PEM_read_PUBKEY(pem, NULL, NULL, NULL);
  fclose(pem);
  EVP_MD_CTX *ctx = EVP_MD_CTX_new();
  int ok = key && EVP_PKEY_is_a(key, "ED25519") && ctx &&
           EVP_DigestVerifyInit(ctx, NULL, NULL, NULL, key) == 1 &&
           EVP_DigestVerify(ctx, signature, count, data, length) == 1;
  EVP_MD_CTX_free(ctx);
  EVP_PKEY_free(key);
  return ok;
}
