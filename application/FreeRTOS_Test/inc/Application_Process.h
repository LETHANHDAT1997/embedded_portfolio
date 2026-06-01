#ifndef __APPLICATION_PROCESS_H
#define __APPLICATION_PROCESS_H

#ifdef __cplusplus
extern "C" {
#endif

/* ── Includes platform ────────────────────────────────────────────────────────── */
#include "platform_support.h"

/* ── Includes system startup ────────────────────────────────────────────────────────── */
#include "system_manager.h"
#include "system_log.h"

/* ── Includes system utility ────────────────────────────────────────────────────────── */
#include "system_utility.h"

/* ── Includes libraries support ────────────────────────────────────────────────────────── */
#include "libraries_support.h"

/* ── Includes services support ────────────────────────────────────────────────────────── */
#include "services_support.h"

/* ── Includes middlewares support ────────────────────────────────────────────────────────── */
#include "middlewares_support.h"

/* ────────────────────────────────────────────────────────────────────── *
 *  Public API                                                            *
 * ────────────────────────────────────────────────────────────────────── */

/**
 * @brief  Allocate all FreeRTOS objects (event queue, SD-card mutex) and
 *         create the dispatcher task.  Call once from main() BEFORE
 *         vTaskStartScheduler().
 *
 * @retval true   All objects created successfully.
 * @retval false  One or more allocations failed (check LOG_ERROR output).
 */
bool Application_Tasks_Create(void);

/**
 * @brief  Post an application event from any context.
 *
 *  Automatically detects whether the caller is inside an ISR (using
 *  xPortIsInsideInterrupt()) and calls the appropriate FreeRTOS API:
 *    - ISR context   → xQueueSendFromISR  + portYIELD_FROM_ISR
 *    - Task context  → xQueueSend (blocks up to portMAX_DELAY)
 *
 * @param  event   Event value to enqueue.
 */
void Application_PostEvent(SystemQUEUEState_e event);

#ifdef __cplusplus
}
#endif

#endif /* __APPLICATION_PROCESS_H */
