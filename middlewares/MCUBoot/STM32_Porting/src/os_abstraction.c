/**
 * @file os_abstraction.c
 * @brief MCUBoot OS / RTOS abstraction layer for bare-metal STM32.
 *
 * MCUBoot is designed to run on top of an RTOS (Zephyr, FreeRTOS) but also
 * supports bare-metal targets through a thin shim.  This file provides:
 *
 *   1. Logging back-end  (BOOT_LOG_*)
 *   2. Heap allocation   (boot_malloc / boot_free)  – static pool, no libc heap
 *   3. Assertion handler (BOOT_ASSERT / __ASSERT)
 *   4. System reset      (NVIC_SystemReset wrapper)
 *   5. Watchdog feed     (optional, compile with -DMCUBOOT_WATCHDOG_FEED)
 *   6. Tick / delay      (used by swap-move timeout logic if enabled)
 */

#include <stdint.h>
#include <stddef.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <stdbool.h>

/* STM32 HAL ---------------------------------------------------------------- */
#include "weact_stm32446.h"   /* swap for your STM32 family                   */
#include "system_log.h"

/* MCUBoot headers ---------------------------------------------------------- */
#include "bootutil/bootutil_log.h"
#include "mcuboot_config/mcuboot_config.h"

/* ═══════════════════════════════════════════════════════════════════════════
 * 2.  Static memory pool  (boot_malloc / boot_free)
 *
 * MCUBoot uses dynamic allocation internally for TLV parsing and key loading.
 * Rather than pulling in libc malloc (which brings in a heap region and
 * increases flash/RAM usage), we provide a simple first-fit allocator backed
 * by a statically sized pool.
 *
 * Tune BOOT_HEAP_SIZE to the minimum that passes your full image verification.
 * A typical ECDSA-P256 verification needs ~2 KB; RSA-2048 needs ~6–8 KB.
 * ═══════════════════════════════════════════════════════════════════════════ */

#if defined(MCUBOOT_ENC_IMAGES) && defined(MCUBOOT_ENCRYPT_EC256)
#define BOOT_HEAP_SIZE   (16U * 1024U)  /* Cần nhiều RAM để thực thi ECDH giải mã */
#else
#define BOOT_HEAP_SIZE   (8U * 1024U)   /* 8KB là đủ cho xác thực chữ ký thông thường */
#endif
#define BOOT_HEAP_ALIGN  8U             /* natural alignment for Cortex-M     */

typedef struct heap_block {
    struct heap_block *next;
    size_t             size;      /* usable payload size, not including header */
    bool               used;
} heap_block_t;

/* The heap lives in .bss (zero-initialised at startup). */
static uint8_t       s_heap_mem[BOOT_HEAP_SIZE] __attribute__((aligned(BOOT_HEAP_ALIGN)));
static heap_block_t *s_heap_head = NULL;
static bool          s_heap_init = false;

static void heap_init(void)
{
    s_heap_head = (heap_block_t *)s_heap_mem;
    s_heap_head->next = NULL;
    s_heap_head->size = BOOT_HEAP_SIZE - sizeof(heap_block_t);
    s_heap_head->used = false;
    s_heap_init = true;
}

/**
 * @brief Allocate @p size bytes from the static boot heap.
 *
 * Thread-safety: none (single-threaded bootloader).
 */
void *boot_malloc(size_t size)
{
    if (!s_heap_init) { heap_init(); }

    /* Round up to natural alignment */
    size = (size + BOOT_HEAP_ALIGN - 1U) & ~(BOOT_HEAP_ALIGN - 1U);

    heap_block_t *blk = s_heap_head;
    while (blk) {
        if (!blk->used && blk->size >= size) {
            /* Split block if leftover is large enough to be useful */
            size_t leftover = blk->size - size;
            if (leftover > sizeof(heap_block_t) + BOOT_HEAP_ALIGN) {
                heap_block_t *next = (heap_block_t *)((uint8_t *)(blk + 1) + size);
                next->next = blk->next;
                next->size = leftover - sizeof(heap_block_t);
                next->used = false;
                blk->next  = next;
                blk->size  = size;
            }
            blk->used = true;
            return (void *)(blk + 1);
        }
        blk = blk->next;
    }

    BOOT_LOG_ERR("boot_malloc: out of heap (requested %u)", (unsigned)size);
    return NULL;
}

/**
 * @brief Free a pointer previously returned by boot_malloc().
 *
 * Performs immediate coalescing of adjacent free blocks to limit fragmentation.
 */
void boot_free(void *ptr)
{
    if (!ptr) { return; }

    heap_block_t *blk = (heap_block_t *)ptr - 1;
    blk->used = false;

    /* Coalesce forward */
    while (blk->next && !blk->next->used) {
        blk->size += sizeof(heap_block_t) + blk->next->size;
        blk->next  = blk->next->next;
    }
}

/* Provide calloc for mbedTLS which uses it for context allocation. */
void *boot_calloc(size_t nmemb, size_t size)
{
    size_t total = nmemb * size;
    void  *p     = boot_malloc(total);
    if (p) { memset(p, 0, total); }
    return p;
}

/* ═══════════════════════════════════════════════════════════════════════════
 * 3.  mbedTLS platform hooks
 *
 * Memory allocation is now handled at compile time via
 * MBEDTLS_PLATFORM_CALLOC_MACRO / MBEDTLS_PLATFORM_FREE_MACRO in
 * mbedtls_config.h, which point to boot_calloc() and boot_free() above.
 * No runtime setup is required.
 * ═══════════════════════════════════════════════════════════════════════════ */

/* ═══════════════════════════════════════════════════════════════════════════
 * 4.  Assertion handler
 *
 * MCUBoot's BOOT_ASSERT / Zephyr-style __ASSERT macro calls
 * z_fatal_error() which we redirect here.  On assertion failure we:
 *   1. Log the location.
 *   2. Spin forever so a JTAG probe can catch the state (debug builds).
 *      – or –
 *   3. Reset immediately (production builds with NDEBUG).
 * ═══════════════════════════════════════════════════════════════════════════ */

/**
 * @brief Called by MCUBoot on unrecoverable internal errors.
 */
void boot_assert_fail(const char *file, int line, const char *expr)
{
    (void)expr;
    char buf[128];
    snprintf(buf, sizeof(buf), "[ASSERT] %s:%d: %s\r\n", file, line, expr);
    LOG_ERROR("%s", buf);

#ifdef NDEBUG
    /* Production: hard-reset the MCU after a short delay so the log flushes */
    HAL_Delay(100U);
    NVIC_SystemReset();
#else
    /* Debug: halt so a debugger can inspect the call stack */
    __disable_irq();
    while (1) { __NOP(); }
#endif
}

/* ═══════════════════════════════════════════════════════════════════════════
 * 5.  Watchdog feed (optional)
 *
 * If your board has an IWDG running during the boot phase, MCUBoot can call
 * mcuboot_watchdog_feed() at safe points.  Enable by defining
 *   MCUBOOT_WATCHDOG_FEED()   mcuboot_watchdog_feed()
 * in mcuboot_config.h and implementing the function below.
 * ═══════════════════════════════════════════════════════════════════════════ */

/**
 * @brief Refresh the IWDG to prevent reset during long erase/write operations.
 *
 * Called by MCUBoot at the start of each flash operation if
 * MCUBOOT_WATCHDOG_FEED is defined.
 */
void mcuboot_watchdog_feed(void)
{
#ifdef HAL_IWDG_MODULE_ENABLED
    BSP_IWDT_Feed();
#endif
}


