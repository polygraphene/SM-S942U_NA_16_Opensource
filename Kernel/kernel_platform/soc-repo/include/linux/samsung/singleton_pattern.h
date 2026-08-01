/* SPDX-License-Identifier: GPL-2.0 */
/*
 * COPYRIGHT(C) 2024 Samsung Electronics Co., Ltd. All Right Reserved.
 */

#ifndef __SINGLETON_PATTERN_H__
#define __SINGLETON_PATTERN_H__

#include <linux/random.h>
#include <linux/spinlock.h>
#include <linux/string.h>
#include <linux/swab.h>

#if defined(__SINGLETON_TYPE_0)
/* NOTE: Type-0: encapsulated in the function */
struct __singleton_vault {
	uint64_t instance;
};

static __always_inline void *____ptr_decode(struct __singleton_vault *st)
{
	return (void *)st->instance;
}

static __always_inline void ____ptr_encode(struct __singleton_vault *st,
					   void *ptr)
{
	st->instance = (uint64_t)ptr;
}
#elif defined(__SINGLETON_TYPE_1)
/* NOTE: Type-1: Type-0 + randomize structure layout */
struct __singleton_vault {
	uint64_t instance;
	uint64_t reserved_1;
	uint64_t reserved_2;
	uint64_t reserved_3;
	uint64_t reserved_4;
	uint64_t reserved_5;
	uint64_t reserved_6;
	uint64_t reserved_7;
	uint64_t reserved_8;
	uint64_t reserved_9;
	uint64_t reserved_10;
	uint64_t reserved_11;
	uint64_t reserved_12;
	uint64_t reserved_13;
	uint64_t reserved_14;
	uint64_t reserved_15;
} __randomize_layout;

static __always_inline void *____ptr_decode(struct __singleton_vault *st)
{
	return (void *)st->instance;
}

static __always_inline void ____ptr_encode(struct __singleton_vault *st,
					   void *ptr)
{
	st->instance = (uint64_t)ptr;
}
#elif defined(__SINGLETON_TYPE_2)
/* NOTE: Type-2: Type-1 + XOR encryption */
struct __singleton_vault {
	uint64_t instance;
	uint64_t random;
	uint64_t reserved_2;
	uint64_t reserved_3;
	uint64_t reserved_4;
	uint64_t reserved_5;
	uint64_t reserved_6;
	uint64_t reserved_7;
	uint64_t reserved_8;
	uint64_t reserved_9;
	uint64_t reserved_10;
	uint64_t reserved_11;
	uint64_t reserved_12;
	uint64_t reserved_13;
	uint64_t reserved_14;
	uint64_t reserved_15;
} __randomize_layout;

static __always_inline void *____ptr_decode(struct __singleton_vault *st)
{
	uint64_t a = st->instance;
	uint64_t b = st->random;
	void *instance;

	if (a == 0x0)
		return NULL;

	instance = (void *)(a ^ b);

	return instance;
}

static __always_inline void ____ptr_encode(struct __singleton_vault *st,
					   void *ptr)
{
	st->instance = ((uint64_t)ptr) ^ st->random;
}
#else
/* NOTE: Type-3: Type-2 + fragmented insnace and random */
#define __SINGLETON_RESERVE(name) \
	uint8_t name##_8_0;       \
	uint8_t name##_8_1;       \
	uint8_t name##_8_2;       \
	uint16_t name##_16_0;     \
	uint8_t name##_8_3;       \
	uint16_t name##_16_1

struct __singleton_vault {
	uint8_t instance_8_0;

	__SINGLETON_RESERVE(reserved_2);
	uint8_t instance_8_1;

	__SINGLETON_RESERVE(reserved_3);
	uint8_t instance_8_2;

	__SINGLETON_RESERVE(reserved_4);
	uint16_t instance_16_0;

	__SINGLETON_RESERVE(reserved_5);
	uint16_t instance_16_1;

	__SINGLETON_RESERVE(reserved_6);
	uint8_t instance_8_3;

	__SINGLETON_RESERVE(reserved_7);
	uint8_t random_8_0;

	__SINGLETON_RESERVE(reserved_8);
	uint8_t random_8_1;

	__SINGLETON_RESERVE(reserved_9);
	uint8_t random_8_2;

	__SINGLETON_RESERVE(reserved_10);
	uint8_t random_8_3;

	__SINGLETON_RESERVE(reserved_11);
	uint16_t random_16_0;

	__SINGLETON_RESERVE(reserved_12);
	uint16_t random_16_1;

	__SINGLETON_RESERVE(reserved_13);
	__SINGLETON_RESERVE(reserved_14);
	__SINGLETON_RESERVE(reserved_15);
} __randomize_layout;

union __sington_entry {
	struct {
		uint64_t _8_0 : 8;
		uint64_t _8_1 : 8;
		uint64_t _8_2 : 8;
		uint64_t _8_3 : 8;
		uint64_t _16_0 : 16;
		uint64_t _16_1 : 16;
	};
	uint64_t raw;
};

static __always_inline void *____ptr_decode(struct __singleton_vault *st)
{
	union __sington_entry a = {
		._8_0 = st->instance_8_0,
		._8_1 = st->instance_8_1,
		._8_2 = st->instance_8_2,
		._8_3 = st->instance_8_3,
		._16_0 = st->instance_16_0,
		._16_1 = st->instance_16_1,
	};
	union __sington_entry b = {
		._8_0 = st->random_8_0,
		._8_1 = st->random_8_1,
		._8_2 = st->random_8_2,
		._8_3 = st->random_8_3,
		._16_0 = st->random_16_0,
		._16_1 = st->random_16_1,
	};
	void *instance;

	if (a.raw == 0x0)
		return NULL;

	instance = (void *)(a.raw ^ b.raw);

	return instance;
}

static __always_inline void ____ptr_encode(struct __singleton_vault *st,
					   void *ptr)
{
	union __sington_entry a;
	union __sington_entry b = {
		._8_0 = st->random_8_0,
		._8_1 = st->random_8_1,
		._8_2 = st->random_8_2,
		._8_3 = st->random_8_3,
		._16_0 = st->random_16_0,
		._16_1 = st->random_16_1,
	};

	a.raw = ((uint64_t)ptr) ^ b.raw;

	st->instance_8_0 = a._8_0;
	st->instance_8_1 = a._8_1;
	st->instance_8_2 = a._8_2;
	st->instance_8_3 = a._8_3;
	st->instance_16_0 = a._16_0;
	st->instance_16_1 = a._16_1;
}
#endif /* __SINGLETON_TYPE_X*/

#define SINGLETON(name)                                                   \
	static __always_inline void *____##name##_singleton_instance(     \
		void *ptr, bool destroy)                                  \
	{                                                                 \
		static struct __singleton_vault st;                       \
		static DEFINE_SPINLOCK(lock);                             \
		void *instance;                                           \
		unsigned long flags;                                      \
		spin_lock_irqsave(&lock, flags);                          \
		if (destroy) {                                            \
			instance = ____ptr_decode(&st);                   \
			memset(&st, 0x0, sizeof(st));                     \
		} else if (____ptr_decode(&st) == NULL && ptr != NULL) {  \
			spin_unlock_irqrestore(&lock, flags);             \
			if (in_atomic())                                  \
				return NULL;                              \
			else {                                            \
				struct __singleton_vault __st;            \
				get_random_bytes(&__st, sizeof(__st));    \
				spin_lock_irqsave(&lock, flags);          \
				if (____ptr_decode(&st) == NULL) {        \
					memcpy(&st, &__st, sizeof(st));   \
					memset(&__st, 0x0, sizeof(__st)); \
					____ptr_encode(&st, ptr);         \
					instance = ptr;                   \
				} else {                                  \
					instance = ____ptr_decode(&st);   \
				}                                         \
			}                                                 \
		} else {                                                  \
			instance = ____ptr_decode(&st);                   \
		}                                                         \
		spin_unlock_irqrestore(&lock, flags);                     \
		return instance;                                          \
	}                                                                 \
                                                                          \
	static __always_inline void *__##name##_constructor(void *ptr)    \
	{                                                                 \
		return ____##name##_singleton_instance(ptr, false);       \
	}                                                                 \
                                                                          \
	static __always_inline void *__##name##_get_instance(void)        \
	{                                                                 \
		return ____##name##_singleton_instance(NULL, false);      \
	}                                                                 \
                                                                          \
	static __always_inline void *__##name##_destructor(void)          \
	{                                                                 \
		return ____##name##_singleton_instance(NULL, true);       \
	}

/* NOTE:
 * constructor can only be called in __init section.
 * destructor can only be called in __exit section.
 */
#define DEFINE_SINGLETON(name)                      \
	SINGLETON(name);                            \
	void *__init name##_constructor(void *ptr)  \
	{                                           \
		return __##name##_constructor(ptr); \
	}                                           \
                                                    \
	void *name##_get_instance(void)             \
	{                                           \
		return __##name##_get_instance();   \
	}                                           \
                                                    \
	void *__exit name##_destructor(void)        \
	{                                           \
		return __##name##_destructor();     \
	}

/* NOTE: bad...
 * both constructor and destructor can be called all sections.
 */
#define DEFINE_SINGLETON_WEAK(name)                 \
	SINGLETON(name);                            \
	void *name##_constructor(void *ptr)         \
	{                                           \
		return __##name##_constructor(ptr); \
	}                                           \
                                                    \
	void *name##_get_instance(void)             \
	{                                           \
		return __##name##_get_instance();   \
	}                                           \
                                                    \
	void *name##_destructor(void)               \
	{                                           \
		return __##name##_destructor();     \
	}

#define DECLARE_SINGLETON(name)                     \
	extern void *name##_constructor(void *ptr); \
	extern void *name##_get_instance(void);     \
	extern void *name##_destructor(void);

#endif /* __SINGLETON_PATTERN_H__ */
