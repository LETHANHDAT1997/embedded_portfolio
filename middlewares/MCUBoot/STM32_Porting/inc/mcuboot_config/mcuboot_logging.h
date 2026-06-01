/**
 * @file mcuboot_logging.h
 * @brief Logging macros mapping for MCUBoot V2.x
 */
#ifndef MCUBOOT_LOGGING_H
#define MCUBOOT_LOGGING_H

#ifdef __cplusplus
extern "C" {
#endif
#include "system_log.h"

#define MCUBOOT_LOG_LEVEL_OFF      0
#define MCUBOOT_LOG_LEVEL_ERR      1
#define MCUBOOT_LOG_LEVEL_WRN      2
#define MCUBOOT_LOG_LEVEL_INFO     3
#define MCUBOOT_LOG_LEVEL_DBG      4

#define MCUBOOT_LOG_MODULE_DECLARE(domain)	static const char *__log_module_name = #domain
#define MCUBOOT_LOG_MODULE_REGISTER(domain)	static const char *__log_module_name = #domain

#define MCUBOOT_LOG_ERR(...) LOG_ERROR(__VA_ARGS__)
#define MCUBOOT_LOG_WRN(...) LOG_WARNING(__VA_ARGS__)
#define MCUBOOT_LOG_INF(...) LOG_INFOR(__VA_ARGS__)
#define MCUBOOT_LOG_DBG(...) LOG_DEBUG(__VA_ARGS__)
#define MCUBOOT_LOG_SIM(...) LOG_INFOR(__VA_ARGS__)

#ifdef __cplusplus
}
#endif

#endif /* MCUBOOT_LOGGING_H */
