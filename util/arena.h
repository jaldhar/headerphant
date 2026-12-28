/**
 * @file arena.h
 * @author you
 * @brief Arena allocator exercise.
 *
 * An 'arena' is a fancy pants term for a bunch of memory
 * that shares the same lifetime. Meaning when that memory
 * needs to be freed, all of them will be freed at the exact
 * same time. Roughly, an arena works by allocating a big chunk
 * of memory right up front. It then hands out smaller chunks of
 * that as needed, without having to do any more allocations.
 *
 * The benefit is that instead of freeing every object
 * individually with like, 5,000 free() calls, you can deallocate
 * everything all at once with just a pointer reset. Freeing the
 * underlying memory is also just one free() call.
 *
 * They see use in video games for example, as each frame could
 * contain a bunch of objects that need to be thrown out after
 * the frame is rendered, all at the same time.
 *
 * An arena is nothing more than a big chunk of memory that
 * is then handed out in smaller chunks, and all you have to do
 * is keep track of how much has been handed out so far :)
 */

#pragma once

#include <stddef.h>
#include <stdbool.h>
#include <stdlib.h>

typedef enum {
	ARENA_ERR_OK,
	ARENA_ERR_ALLOC,
} arena_err_e;

/**
 * @brief Fixed-capacity arena that releases allocations together.
 * @req
 * - `arena_err_e err`: Status of the last call, including `ARENA_ERR_OK`.
 * - `size_t n`: Capacity in bytes.
 * - `size_t len`: Bytes allocated since initialization or reset.
 */
typedef struct arena_s {
	void*       store;
	arena_err_e err;
	size_t      n;
	size_t      len;
} arena_t;

/**
 * @brief Initialize an empty arena in caller-provided storage.
 * @param[out] are Arena to initialize.
 * @param[in] n Capacity in bytes.
 * @post err is ARENA_ERR_ALLOC if backing storage cannot be allocated.
 */
static inline void arena_pinit(arena_t *const are, const size_t n) {
	are->n = n;
	if (n == 0) {
		are->store = NULL;
		are->err = ARENA_ERR_OK;
	} else {
		are->store = malloc(n);
		are->err = are->store == NULL ? ARENA_ERR_ALLOC : ARENA_ERR_OK;
	}
	are->len = 0U;
}

/**
 * @brief Initialize an empty arena.
 * @param[in] n Capacity in bytes.
 * @return Arena to release with arena_destroy(are, true), or NULL if the arena object cannot be allocated.
 * @post On backing storage allocation failure, the returned arena has err set to ARENA_ERR_ALLOC.
 */
static inline arena_t *arena_init(const size_t n) {
	arena_t* arena = (arena_t*) malloc(sizeof(arena_t));
	if (arena == NULL) {
		return NULL;
	}

	arena_pinit(arena, n);

	return arena;
}

/**
 * @brief Discard allocations while retaining arena storage.
 * @param[in,out] are Initialized arena.
 * @post Clear len and restore ARENA_ERR_OK. The next allocation reuses the start
 * of the same storage with the full capacity available.
 */
static inline void arena_reset(arena_t *const are) {
	are->len = 0U;
	are->err = ARENA_ERR_OK;
}

/**
 * @brief Free the arena's backing storage.
 * @param[in,out] are Initialized arena or NULL.
 * @param[in] free_self Free the arena object if true or reset it if false.
 * @post Clear len and restore ARENA_ERR_OK. The next allocation reuses the start
 * of the same storage with the full capacity available.
 * @note If `free_self` is true, the pointer to the arena may become invalid after this call.
 */
static inline void arena_destroy(arena_t *const are, const bool free_self) {
	if (are) {
		if (are->store) {
			free(are->store);
			are->store = NULL;
		}

		if (free_self) {
			free(are);
		} else {
			arena_reset(are);
		}
	}
}

/**
 * @brief Reserve len bytes until reset or destruction.
 * @param[in,out] are Initialized arena.
 * @param[in] len Number of bytes to reserve.
 * @return Pointer to arena-owned bytes, or NULL if the request does not fit.
 * @post An exact fit succeeds. Increase are->len by the requested byte count on success.
 * @post Even for a request of SIZE_MAX bytes, failure sets ARENA_ERR_ALLOC without
 * changing len, capacity or previous allocations.
 */
static inline void *arena_alloc(arena_t *const are, const size_t len) {
	if (len == SIZE_MAX || len > are->n - are->len) {
		are->err = ARENA_ERR_ALLOC;
		return NULL;
	}
	void* allocated = ((char*)are->store) + are->len;
	are->err = ARENA_ERR_OK;
	are->len += len;
	return allocated;
}
