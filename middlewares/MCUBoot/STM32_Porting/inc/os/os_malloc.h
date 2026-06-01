/**
 * @file os_malloc.h
 * @brief MCUBoot compatibility shim for os/os_malloc.h (Apache Mynewt API).
 *
 * MCUBoot's loader.c includes this header for malloc()/free() when running
 * in swap mode.  On bare-metal STM32 we redirect to our boot_malloc/boot_free
 * static heap allocator defined in os_abstraction.c.
 */

#ifndef __OS_OS_MALLOC_H__
#define __OS_OS_MALLOC_H__

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Provided by os_abstraction.c */
extern void *boot_malloc(size_t size);
extern void  boot_free(void *ptr);

#define malloc(sz)      boot_malloc(sz)
#define free(p)         boot_free(p)

#ifdef __cplusplus
}
#endif

#endif /* __OS_OS_MALLOC_H__ */
