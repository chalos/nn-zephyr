/*
 * threading_alt.h — Zephyr k_mutex / k_condvar implementation of
 * MBEDTLS_THREADING_ALT for TF-PSA-crypto v1.x.
 *
 * Required when MBEDTLS_THREADING_C + MBEDTLS_THREADING_ALT are defined
 * in the mbedtls user config.  TF-PSA-crypto uses this to serialise its
 * internal key-slot table and other shared state across the threads
 * that call into PSA crypto (e.g. our identity_sign thread + OpenThread's
 * MLE security thread).  Without it, concurrent PSA access from
 * OpenThread corrupts the slot table and `psa_sign_hash` eventually
 * returns PSA_ERROR_INSUFFICIENT_MEMORY (-141) even though the mbedtls
 * heap is effectively empty.  Root cause traced 2026-05-18.
 *
 * IMPORTANT: this header is included transitively by anything that
 * pulls in <mbedtls/threading.h> when MBEDTLS_THREADING_ALT is on —
 * notably OpenThread's mbedtls.cpp.  We therefore CANNOT #include
 * <zephyr/kernel.h> here; that would force a generated header
 * (heap_constants.h) into the OpenThread sub-build dependency chain
 * before Zephyr has produced it, deadlocking the build.
 *
 * We define mbedtls_platform_mutex_t / _condition_variable_t as
 * fixed-size opaque byte buffers, aligned for pointers.  The
 * `MBEDTLS_THREADING_ZEPHYR_MUTEX_SIZE` / `_CONDVAR_SIZE` values are
 * overprovisioned — a static_assert in mbedtls_threading_zephyr.c
 * checks at compile time that they meet the real sizeof(struct
 * k_mutex) / sizeof(struct k_condvar) for the current Zephyr build.
 * The callbacks just cast the buffer pointer to struct k_mutex* /
 * k_condvar*.
 */

#ifndef THREADING_ALT_H_
#define THREADING_ALT_H_

#include <stdalign.h>
#include <stddef.h>

/* Size budgets — see mbedtls_threading_zephyr.c for the build-time
 * static_assert that pins these to the real Zephyr types.  64/32 B
 * leaves comfortable headroom on a 32-bit RISC-V build where
 * sizeof(struct k_mutex) is ~24 B and sizeof(struct k_condvar) ~8 B. */
#define MBEDTLS_THREADING_ZEPHYR_MUTEX_SIZE   64
#define MBEDTLS_THREADING_ZEPHYR_CONDVAR_SIZE 32

typedef struct {
	/* attribute form, not alignas: this header is included from C99
	 * translation units (tf-psa-crypto) where alignas is not a keyword */
	unsigned char opaque[MBEDTLS_THREADING_ZEPHYR_MUTEX_SIZE]
		__attribute__((aligned(__alignof__(void *))));
} mbedtls_platform_mutex_t;

typedef struct {
	unsigned char opaque[MBEDTLS_THREADING_ZEPHYR_CONDVAR_SIZE]
		__attribute__((aligned(__alignof__(void *))));
} mbedtls_platform_condition_variable_t;

#endif /* THREADING_ALT_H_ */
