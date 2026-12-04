//
// Created by armfazh on 6/15/16.
//
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <openssl/ec.h>
#include <openssl/crypto.h>
#include <openssl/provider.h>
#include <openssl/evp.h>
#include <openssl/bn.h>
#include <openssl/objects.h>
#include "../bench/clocks.h"

#define P384 NID_secp384r1

void print_point_affine(const EC_GROUP *ec_group, const EC_POINT *P)
{
	BIGNUM *x = BN_new();
	BIGNUM *y = BN_new();

	if (x && y && EC_POINT_get_affine_coordinates(ec_group, P, x, y, NULL))
	{
		printf("x: ");	BN_print_fp(stdout, x);	printf("\n");
		printf("y: ");	BN_print_fp(stdout, y);	printf("\n");
	}
	BN_free(x);
	BN_free(y);
}

void print_str_bytes(const uint8_t *A)
{
	printf("0x");
	for (int i = 48 - 1; i >= 0; i--)
	{
		printf("%02x", A[i]);
	}
	printf("\n");
}

static int enable_fips_mode(void)
{
	if (!OSSL_PROVIDER_load(NULL, "fips"))
	{
		return 0;
	}
	if (!EVP_set_default_properties(NULL, "fips=yes"))
	{
		return 0;
	}
	return 1;
}

static int ecdh_derive_p384(EVP_PKEY *local_key, EVP_PKEY *peer_key,
                            uint8_t *out, size_t *out_len)
{
	int ok = 0;
	size_t secret_len = 0;
	uint8_t *secret = NULL;
	EVP_PKEY_CTX *ctx = EVP_PKEY_CTX_new(local_key, NULL);
	if (!ctx)
	{
		goto cleanup;
	}
	if (EVP_PKEY_derive_init(ctx) <= 0)
	{
		goto cleanup;
	}
	if (EVP_PKEY_derive_set_peer(ctx, peer_key) <= 0)
	{
		goto cleanup;
	}
	if (EVP_PKEY_derive(ctx, NULL, &secret_len) <= 0 || secret_len == 0)
	{
		goto cleanup;
	}
	secret = malloc(secret_len);
	if (!secret)
	{
		goto cleanup;
	}
	if (EVP_PKEY_derive(ctx, secret, &secret_len) <= 0)
	{
		goto cleanup;
	}
	if (secret_len > *out_len)
	{
		goto cleanup;
	}
	memcpy(out, secret, secret_len);
	*out_len = secret_len;
	ok = 1;

cleanup:
	free(secret);
	EVP_PKEY_CTX_free(ctx);
	return ok;
}

int main(void)
{
	int i = 0;
	BIGNUM *ec_order = BN_new();

	printf("OpenSSL version: %s\n", SSLeay_version(SSLEAY_VERSION));
	printf("compiled with: %s\n", SSLeay_version(SSLEAY_CFLAGS));
	printf("built on: %s\n", SSLeay_version(SSLEAY_BUILT_ON));
	printf("located on: %s\n", SSLeay_version(SSLEAY_DIR));
	enable_fips_mode();
	printf("OpenSSL FIPS: %s\n", OSSL_PROVIDER_available(NULL, "fips") ? "On" : "Off");

	printf("ECC Key type: %s\n", OBJ_nid2sn(P384));
	EVP_PKEY *alice_key = EVP_PKEY_Q_keygen(NULL, NULL, "EC", "P-384");
	EVP_PKEY *bob_key   = EVP_PKEY_Q_keygen(NULL, NULL, "EC", "P-384");

	EC_GROUP *ec_group = EC_GROUP_new_by_curve_name_ex(NULL, NULL, P384);
	EC_GROUP_get_order(ec_group, ec_order, NULL);
	const EC_POINT *G = EC_GROUP_get0_generator(ec_group);
	printf("G: \n");
	print_point_affine(ec_group, G);

	BIGNUM *n = BN_new();
	BIGNUM *m = BN_new();

	EC_POINT *_2G = EC_POINT_new(ec_group);
	EC_POINT *_3G = EC_POINT_new(ec_group);

	EC_POINT_dbl(ec_group, _2G, G, NULL);
	EC_POINT_add(ec_group, _3G, _2G, G, NULL);

	EC_POINT *kG = EC_POINT_new(ec_group);
	EC_POINT *OSSL_G  = EC_POINT_new(ec_group);
	EC_POINT *OSSL_2G = EC_POINT_new(ec_group);
	EC_POINT *OSSL_3G = EC_POINT_new(ec_group);
	BIGNUM *k = BN_new();

	do
	{
		BN_rand_range(k, ec_order);
	} while (BN_is_zero(k));

	printf("k: ");
	BN_print_fp(stdout, k);
	printf("\n");
	EC_POINT_mul(ec_group, kG, k, NULL, NULL, NULL);

	printf("kG: \n");
	print_point_affine(ec_group, kG);

	int field_size = EC_GROUP_get_degree(ec_group);
	size_t size = (size_t)((field_size + 7) / 8);
	uint8_t *shared_secret = calloc(1, size > 48 ? size : 48);
	size_t derived_len = size;
	if (shared_secret && ecdh_derive_p384(alice_key, bob_key, shared_secret, &derived_len))
	{
		print_str_bytes(shared_secret);
	}

	uint8_t message[128] = {0};
	long BENCH;

	BN_CTX *ctx = BN_CTX_new();
	const BN_MONT_CTX *mctx = EC_GROUP_get_mont_data(ec_group);
	BIGNUM *c = BN_new();
	BIGNUM *a = BN_new();
	BIGNUM *b = BN_new();
	const BIGNUM *prime = BN_get0_nist_prime_384();

	BENCH = 1000;

	printf("Mod add:\n");
	CLOCKS_RANDOM(
		BN_rand_range(a, prime),
		BN_mod_add(c, a, b, prime, ctx)
	);
	printf("Mod sub:\n");
	CLOCKS_RANDOM(
		BN_rand_range(a, prime),
		BN_mod_sub(c, a, b, prime, ctx)
	);
	printf("Mod mult:\n");
	CLOCKS_RANDOM(
		BN_rand_range(a, prime);
		BN_rand_range(b, prime),
		BN_mod_mul(c, a, b, prime, ctx)
	);
	CLOCKS_RANDOM(
		BN_rand_range(a, prime);
		BN_rand_range(b, prime),
		BN_mod_mul_montgomery(c, a, b, (BN_MONT_CTX *)mctx, ctx)
	);

	printf("Mod sqr:\n");
	CLOCKS_RANDOM(
		BN_rand_range(a, prime),
		BN_mod_sqr(c, a, prime, ctx)
	);
	CLOCKS_RANDOM(
		BN_rand_range(a, prime),
		BN_mod_mul_montgomery(c, a, a, (BN_MONT_CTX *)mctx, ctx)
	);

	BENCH = 200;
	printf("Mod inv:\n");
	CLOCKS_RANDOM(
		BN_rand_range(a, prime),
		BN_mod_inverse(c, a, prime, ctx)
	);
	printf("Mod inv exp:\n");
	CLOCKS_RANDOM(
		BN_rand_range(a, prime),
		BN_mod_exp(c, a, prime, prime, ctx)
	);
	printf("Mod inv exp ctegit st:\n");
	CLOCKS_RANDOM(
		BN_rand_range(a, prime),
		BN_mod_exp_mont_consttime(c, a, prime, prime, ctx, (BN_MONT_CTX *)mctx);
	);

	BENCH = 1000;
	EC_POINT_copy(OSSL_G, EC_GROUP_get0_generator(ec_group));
	EC_POINT_copy(OSSL_2G, EC_GROUP_get0_generator(ec_group));
	EC_POINT_copy(OSSL_3G, EC_GROUP_get0_generator(ec_group));
	printf("Point Doubling:\n");
	CLOCKS_RANDOM(
		EC_POINT_copy(OSSL_G, OSSL_2G),
		EC_POINT_dbl(ec_group, OSSL_2G, OSSL_G, NULL);
	);

	printf("Point Addition:\n");
	CLOCKS_RANDOM(
		EC_POINT_copy(OSSL_2G, OSSL_3G),
		EC_POINT_add(ec_group, OSSL_3G, OSSL_2G, OSSL_G, NULL);
	);

	BN_free(a);
	BN_free(b);
	BN_free(c);
	BN_CTX_free(ctx);

	BENCH=200;
	printf("Variable point:\n");
	CLOCKS_RANDOM(
		BN_rand_range(k, ec_order),
		EC_POINT_mul(ec_group, kG, NULL, kG, k, NULL);
		EC_POINT_get_affine_coordinates(ec_group, kG, n, m, NULL)
	);
	printf("Scalar mult_G:\n");
	CLOCKS_RANDOM(
		BN_rand_range(k, ec_order),
		EC_POINT_mul(ec_group, kG, k, NULL, NULL, NULL);
	);
	printf("Fixed point:\n");
	CLOCKS_RANDOM(
		BN_rand_range(k, ec_order),
		EC_POINT_mul(ec_group, kG, k, NULL, NULL, NULL);
		EC_POINT_get_affine_coordinates(ec_group, kG, n, m, NULL)
	);

	printf("Double point:\n");
	CLOCKS_RANDOM(
		BN_rand_range(k, ec_order),
		EC_POINT_mul(ec_group, kG, k, _3G, m, NULL);
		EC_POINT_get_affine_coordinates(ec_group, kG, n, m, NULL)
	);

	printf("ECDH Key:\n");
	CLOCKS(
		derived_len = size;
		ecdh_derive_p384(alice_key, bob_key, shared_secret, &derived_len);
	);

	EVP_MD_CTX *mdctx = EVP_MD_CTX_new();
	size_t sig_len = 0;
	uint8_t *sig_buf = NULL;
	if (mdctx && EVP_DigestSignInit(mdctx, NULL, EVP_sha384(), NULL, alice_key) > 0 &&
	    EVP_DigestSign(mdctx, NULL, &sig_len, message, sizeof(message)) > 0)
	{
		sig_buf = malloc(sig_len);
	}

	printf("ECDSA Sign:\n");
	if (sig_buf)
	{
		CLOCKS(
			size_t cur_len = sig_len;
			EVP_DigestSignInit(mdctx, NULL, EVP_sha384(), NULL, alice_key);
			EVP_DigestSign(mdctx, sig_buf, &cur_len, message, sizeof(message));
		);
	}

	printf("ECDSA Verif:\n");
	if (sig_buf)
	{
		size_t final_sig_len = sig_len;
		EVP_DigestSignInit(mdctx, NULL, EVP_sha384(), NULL, alice_key);
		EVP_DigestSign(mdctx, sig_buf, &final_sig_len, message, sizeof(message));

		CLOCKS_RANDOM(
			((void)0),
			EVP_DigestVerifyInit(mdctx, NULL, EVP_sha384(), NULL, alice_key);
			EVP_DigestVerify(mdctx, sig_buf, final_sig_len, message, sizeof(message));
		);
	}

	free(sig_buf);
	EVP_MD_CTX_free(mdctx);
	free(shared_secret);
	BN_free(k);
	BN_free(n);
	BN_free(m);
	BN_free(ec_order);
	EC_POINT_free(kG);
	EC_POINT_free(_2G);
	EC_POINT_free(_3G);
	EC_POINT_free(OSSL_G);
	EC_POINT_free(OSSL_2G);
	EC_POINT_free(OSSL_3G);
	EC_GROUP_free(ec_group);
	EVP_PKEY_free(alice_key);
	EVP_PKEY_free(bob_key);
	return i;
}
