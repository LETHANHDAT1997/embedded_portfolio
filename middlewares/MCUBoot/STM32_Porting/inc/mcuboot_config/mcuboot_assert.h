/**
 * @file mcuboot_assert.h
 * @brief MCUBoot assert interface for STM32 bare-metal port.
 *
 * MCUBoot includes this file when MCUBOOT_HAVE_ASSERT_H is defined.
 * It provides the ASSERT macro that MCUBoot uses internally.
 */

#ifndef __MCUBOOT_ASSERT_H__
#define __MCUBOOT_ASSERT_H__

#ifdef __cplusplus
extern "C" {
#endif

/* Declared in mcuboot_config.h, implemented in os_abstraction.c */
void boot_assert_fail(const char *file, int line, const char *expr);

#define ASSERT(x) do {                                          \
    if (!(x)) {                                                 \
        boot_assert_fail(__FILE__, __LINE__, #x);               \
    }                                                           \
} while (0)

#ifdef __cplusplus
}
#endif

#endif /* __MCUBOOT_ASSERT_H__ */
