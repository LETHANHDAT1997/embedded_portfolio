#include "main.h"
#include "Application_Process.h"

/* Khi configSUPPORT_STATIC_ALLOCATION=1, FreeRTOS sẽ yêu cầu bạn phải tự cấp phát bộ nhớ tĩnh cho Idle Task */
void vApplicationGetIdleTaskMemory( StaticTask_t **ppxIdleTaskTCBBuffer,
                                    StackType_t **ppxIdleTaskStackBuffer,
                                    uint32_t *pulIdleTaskStackSize )
{
    // Phải là biến static để vùng nhớ tồn tại mãi mãi
    static StaticTask_t xIdleTaskTCB;
    static StackType_t uxIdleTaskStack[ configMINIMAL_STACK_SIZE ];

    *ppxIdleTaskTCBBuffer   = &xIdleTaskTCB;
    *ppxIdleTaskStackBuffer = uxIdleTaskStack;
    *pulIdleTaskStackSize   = configMINIMAL_STACK_SIZE;
}

/**
 * @brief  main — initialise hardware, create FreeRTOS objects, start scheduler.
 *
 *  The bare-metal while(1) polling loop is gone.  After System_Manager_Init()
 *  all application logic lives inside FreeRTOS tasks created by
 *  Application_Tasks_Create().  vTaskStartScheduler() never returns under
 *  normal operation.
 */
int main(void)
{
    /* ── 1. Hardware / BSP initialisation ──────────────────────────────── */
    System_Utility_Queue_Init();
    
    if (System_Manager_Init() != SYSTEM_INIT_SUCCESS_STATE)
    {
        while (1)
        {
            LOG_ERROR("System Manager Initialization Failed!");
            BSP_Delay(1000);
        }
    }

#ifdef SERIAL_LOG
    if (System_Utility_Set_Callback_OS() == false)
    {
        while (1)
        {
            LOG_ERROR("Application Set Callback Failed!");
            BSP_Delay(500);
        }
    }
#endif /* SERIAL_LOG */

    BSP_Delay(500);
    LOG_INFOR("System Manager Initialization Successful!");

    /* ── 2. Create all FreeRTOS objects (queue, mutex, tasks) ──────────── */
    if (!Application_Tasks_Create())
    {
        while (1)
        {
            LOG_ERROR("FreeRTOS Object / Task Creation Failed!");
            BSP_Delay(1000);
        }
    }

    /* ── 3. Start the scheduler — never returns ────────────────────────── */
    vTaskStartScheduler();

    /* Unreachable under normal operation (insufficient RAM → assert here) */
    configASSERT(0);
    while (1);
}
