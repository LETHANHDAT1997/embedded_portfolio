#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <stdio.h>

#include "Application_Process.h"

/* ════════════════════════════════════════════════════════════════════════
 *  FreeRTOS object handles (module-private)
 * ════════════════════════════════════════════════════════════════════════ */

static QueueHandle_t     xQueue_AppEvents = NULL; /* Receives SystemQUEUEState_e values   */
static SemaphoreHandle_t xMutex_SDCARD    = NULL; /* Serialises all FATFS operations      */
static TaskHandle_t      xTask_AHRS       = NULL; /* NULL when AHRS task is not running   */
static TaskHandle_t      xTask_RFID       = NULL; /* NULL when RFID task is not running   */
static TimerHandle_t     xTimer_Periodic  = NULL; /* 1-second periodic software timer handle */
static StaticTimer_t     xTimerBuffer;            /* Static buffer for software timer     */

/* ════════════════════════════════════════════════════════════════════════
 *  Task / queue configuration
 * ════════════════════════════════════════════════════════════════════════ */

#define APP_QUEUE_DEPTH      16U   /* Max outstanding events before sender blocks  */

#define STACK_APP_TASK       1024U /* Words (×4 = bytes on Cortex-M)              */
#define STACK_AHRS_TASK      512U  /* AHRS needs float math → generous stack       */
#define STACK_RFID_TASK      128U  /* RFID task does not do much, so small stack is fine */

#define PRIORITY_APP_TASK    (tskIDLE_PRIORITY + 2U)  /* Dispatcher — higher than leaves  */
#define PRIORITY_AHRS_TASK   (tskIDLE_PRIORITY + 1U)
#define PRIORITY_RFID_TASK   (tskIDLE_PRIORITY + 1U)

/* 1. Tự cấp phát vùng nhớ cho Stack (một mảng tĩnh) */
StackType_t xRFIDTaskStack[ STACK_RFID_TASK ];
StackType_t xAHRSTaskStack[ STACK_AHRS_TASK ];
StackType_t xAppTaskStack[ STACK_APP_TASK ];
/* 2. Tự cấp phát vùng nhớ cho TCB (một biến tĩnh) */
StaticTask_t xRFIDTaskTCB;
StaticTask_t xAHRSTaskTCB;
StaticTask_t xAppTaskTCB;

/* 3. Tự cấp phát vùng nhớ cho Queue (một mảng tĩnh) */
static uint8_t ucQueueStorageArea[ APP_QUEUE_DEPTH * sizeof(SystemQUEUEState_e) ]; // Bộ nhớ tĩnh cho queue (APP_QUEUE_DEPTH phần tử, mỗi phần tử sizeof(SystemQUEUEState_e) bytes)
/* 4. Tự cấp phát vùng nhớ cho Semaphore (một biến tĩnh) */
static StaticQueue_t xStaticQueue;

/* 5. Tự cấp phát vùng nhớ cho Mutex (một biến tĩnh) */
StaticQueue_t xMutexBuffer; // Dùng cấu trúc StaticQueue_t tĩnh làm bộ nhớ cho mutex

/* ════════════════════════════════════════════════════════════════════════
 *  Module-private state (mirrors the bare-metal globals)
 * ════════════════════════════════════════════════════════════════════════ */

#ifdef USE_SD_CARD
static DIR  dir;
static char nPathLifeCycle[SDCARD_MAX_PATH_LENGTH]     = "";
static char g_OutputPrompt[SDCARD_MAX_PATH_LENGTH + 3] = "";
#endif
/* ════════════════════════════════════════════════════════════════════════
 *  Forward declarations
 * ════════════════════════════════════════════════════════════════════════ */

static void vTask_Application(void *pvParameters);
static void vTask_AHRS       (void *pvParameters);
static void vTask_RFID       (void *pvParameters);
static void vTimerCallback   (TimerHandle_t xTimer);

/* ════════════════════════════════════════════════════════════════════════
 *  Public API implementation
 * ════════════════════════════════════════════════════════════════════════ */

bool Application_Tasks_Create(void)
{
    /* ── 1. Event queue ─────────────────────────────────────────────── */
    // xQueue_AppEvents = xQueueCreate(APP_QUEUE_DEPTH, sizeof(SystemQUEUEState_e));
    // if (xQueue_AppEvents == NULL)
    // {
    //     LOG_ERROR("Failed to create application event queue!");
    //     return false;
    // }
    System_Utility_Set_CallBack_From_App(Application_PostEvent); // Đăng ký callback để System Manager có thể gửi sự kiện đến ứng dụng thông qua queue
    
    xQueue_AppEvents = xQueueCreateStatic(
                                            APP_QUEUE_DEPTH,             // Số lượng phần tử tối đa trong queue
                                            sizeof(SystemQUEUEState_e),  // Kích thước mỗi phần tử (SystemQUEUEState_e)
                                            ucQueueStorageArea,          // Bộ nhớ tĩnh cho queue
                                            &xStaticQueue                // Không dùng cấu trúc StaticQueue_t tĩnh
                                        );
    if (xQueue_AppEvents == NULL)
    {
        LOG_ERROR("Failed to create application event queue!");
        return false;
    }
    else
    {
        LOG_INFOR("Application event queue created successfully.");
    }

    /* ── 2. FATFS mutex ─────────────────────────────────────────────── */
    // xMutex_SDCARD = xSemaphoreCreateMutex();
    // if (xMutex_SDCARD == NULL)
    // {
    //     LOG_ERROR("Failed to create SD card mutex!");
    //     return false;
    // }
    xMutex_SDCARD = xSemaphoreCreateMutexStatic(&xMutexBuffer); // Dùng cấu trúc StaticQueue_t tĩnh làm bộ nhớ cho mutex
    if (xMutex_SDCARD == NULL)
    {
        LOG_ERROR("Failed to create SD card mutex!");
        return false;
    }
    else
    {
        LOG_INFOR("SD card mutex created successfully.");
    }

    /* ── 3. Dispatcher task ─────────────────────────────────────────── */
    // if (xTaskCreate(vTask_Application,
    //                 "AppTask",
    //                 STACK_APP_TASK,
    //                 NULL,
    //                 PRIORITY_APP_TASK,
    //                 NULL) != pdPASS)
    // {
    //     LOG_ERROR("Failed to create Application dispatcher task!");
    //     return false;
    // }
    TaskHandle_t xHandle = xTaskCreateStatic(
                                                vTask_Application,   // Hàm thực thi task
                                                "AppTask",          // Tên task
                                                STACK_APP_TASK,     // Kích thước stack
                                                NULL,              // Tham số truyền vào
                                                PRIORITY_APP_TASK,  // Độ ưu tiên
                                                xAppTaskStack,     // Dùng stack tĩnh
                                                &xAppTaskTCB        // Dùng TCB tĩnh
                                            );
    if (xHandle == NULL)
    {
        LOG_ERROR("Failed to create Application dispatcher task!");
        return false;
    }
    else
    {
        LOG_INFOR("Application dispatcher task created successfully.");
    }

    /* ── 4. 1-Second Periodic Software Timer ────────────────────────── */
    xTimer_Periodic = xTimerCreateStatic(
                                            "PeriodicTimer",
                                            pdMS_TO_TICKS(1000), // 1 second
                                            pdTRUE,              // Periodic (auto-reload)
                                            (void *)0,           // Timer ID
                                            vTimerCallback,      // Callback function
                                            &xTimerBuffer        // Static buffer
                                        );
    if (xTimer_Periodic == NULL)
    {
        LOG_ERROR("Failed to create periodic software timer!");
        return false;
    }
    else
    {
        if (xTimerStart(xTimer_Periodic, 0) != pdPASS)
        {
            LOG_ERROR("Failed to start periodic software timer!");
            return false;
        }
        LOG_INFOR("Periodic software timer created and started successfully.");
    }

    return true;
}

/* ─────────────────────────────────────────────────────────────────────── */

void Application_PostEvent(SystemQUEUEState_e event)
{
    LOG_DEBUG("Posting event %d to application queue", event);
    if (xPortIsInsideInterrupt())
    {
        LOG_DEBUG("Posting from ISR context");
        /* Called from an ISR — must use the FromISR variant */
        BaseType_t xHigherPriorityTaskWoken = pdFALSE;
        xQueueSendFromISR(xQueue_AppEvents, &event, &xHigherPriorityTaskWoken);
        portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
    }
    else
    {
        LOG_DEBUG("Posting from task context");
        /* Called from a task — block up to portMAX_DELAY if queue is full */
        xQueueSend(xQueue_AppEvents, &event, portMAX_DELAY);
    }
}

/* ════════════════════════════════════════════════════════════════════════
 *  SD Card helpers
 *  These run entirely inside vTask_Application, always under xMutex_SDCARD.
 * ════════════════════════════════════════════════════════════════════════ */

static void App_SDCard_Polling(void)
{
#ifndef USE_SD_CARD
    LOG_ERROR("SD Card is not defined!");
    return;
#else
    SystemSDCARDState_e state = System_Utility_SDCARD_GetState();
    switch (state)
    {
        case SYSTEM_DEVICE_SDCARD_INSERT_STATE:
            if (System_Utility_SDCARD_Init() == SYSTEM_DEVICE_SDCARD_SUCCESS_STATE)
            {
                LOG_INFOR("SD Card connected successfully!");
                if (SDCard_FATFS_Init() == FR_OK)
                    LOG_INFOR("FATFS initialised successfully!");
                else
                {
                    LOG_ERROR("FATFS initialisation failed!");
                    System_Utility_SDCARD_SetState(SYSTEM_DEVICE_SDCARD_FAILED_STATE);
                }
            }
            else
            {
                LOG_ERROR("SD Card hardware error — check connection or replace card.");
            }
            break;

        case SYSTEM_DEVICE_SDCARD_REMOVE_STATE:
            SDCard_FATFS_Denit();
            LOG_WARNING("SD Card removed!");
            vTaskDelay(pdMS_TO_TICKS(500));          /* Use vTaskDelay, not BSP_Delay */
            System_Utility_SDCARD_SetState(SYSTEM_DEVICE_SDCARD_TOTAL_STATES);
            break;

        default:
            break;
    }
#endif
}

static void App_OpenDir(void)
{
#ifndef USE_SD_CARD
    LOG_ERROR("SD Card is not defined!");
    return;
#else
    char path[SDCARD_MAX_PATH_LENGTH] = "";
    System_Utility_Get_PathOpenDir(path);
    LOG_WARNING("path: %s", path);
    if ((strstr("0:/", path) != NULL) && (strlen(nPathLifeCycle) == 0))
    {
        SDCard_FATFS_ReturnParentDir(nPathLifeCycle);
    }
    else if (strcmp(path, "..") == 0)
    {
        SDCard_FATFS_ReturnParentDir(nPathLifeCycle);
    }
    else
    {
        SDCard_FATFS_OpenDir(&dir, nPathLifeCycle, (const char*)path);
    }
    LOG_WARNING("nPathLifeCycle: %s", nPathLifeCycle);
    memset(g_OutputPrompt, 0, sizeof(g_OutputPrompt));
    snprintf(g_OutputPrompt, sizeof(g_OutputPrompt), "%s> ", nPathLifeCycle);
    System_Log_Set_Prompt(g_OutputPrompt);
#endif
}

static void App_MakeDir(void)
{
#ifndef USE_SD_CARD
    LOG_ERROR("SD Card is not defined!");
    return;
#else
    char path[SDCARD_MAX_PATH_LENGTH] = "";
    System_Utility_Get_PathOpenDir(path);
    SDCard_FATFS_MakeDir(nPathLifeCycle, (const char*)path);
#endif
}

static void App_RemoveDir(void)
{
#ifndef USE_SD_CARD
    LOG_ERROR("SD Card is not defined!");
    return;
#else
    char path[SDCARD_MAX_PATH_LENGTH] = "";
    System_Utility_Get_PathOpenDir(path);
    SDCard_FATFS_RemoveDir(nPathLifeCycle, (const char*)path);
#endif
}

static void App_CreateFile(void)
{
#ifndef USE_SD_CARD
    LOG_ERROR("SD Card is not defined!");
    return;
#else
    char path[SDCARD_MAX_PATH_LENGTH] = "";
    System_Utility_Get_PathOpenDir(path);
    SDCard_FATFS_CreateFile(nPathLifeCycle, (const char*)path);
#endif
}

static void App_ListDir(void)
{
#ifndef USE_SD_CARD
    LOG_ERROR("SD Card is not defined!");
    return;
#else
    SDCard_FATFS_ListDirResources(&dir, nPathLifeCycle);
#endif
}

static void App_DeleteFile(void)
{
#ifndef USE_SD_CARD
    LOG_ERROR("SD Card is not defined!");
    return;
#else
    char path[SDCARD_MAX_PATH_LENGTH] = "";
    System_Utility_Get_PathOpenDir(path);
    SDCard_FATFS_DeleteFile(nPathLifeCycle, (const char*)path);
#endif
}

/* Convenience macro: take mutex, run body, give mutex.
   Skips the operation and logs a warning on timeout. */
#define WITH_SDCARD_MUTEX(body)                                                 \
    do {                                                                        \
        if (xSemaphoreTake(xMutex_SDCARD, pdMS_TO_TICKS(500)) == pdTRUE)        \
        {                                                                       \
            body;                                                               \
            xSemaphoreGive(xMutex_SDCARD);                                      \
        }                                                                       \
        else                                                                    \
        {                                                                       \
            LOG_WARNING("SD mutex timeout — operation skipped.");               \
        }                                                                       \
    } while (0)

/* ════════════════════════════════════════════════════════════════════════
 *  vTask_Application  —  the dispatcher
 *
 *  KEY DIFFERENCE FROM BARE-METAL:
 *    xQueueReceive(..., portMAX_DELAY) suspends this task completely
 *    when the queue is empty.  The CPU is free for other tasks or
 *    dropped into WFI (sleep) by the idle task — zero busy-polling.
 * ════════════════════════════════════════════════════════════════════════ */

static void vTask_Application(void *pvParameters)
{
    (void)pvParameters;
    SystemQUEUEState_e event;

    for (;;)
    {
        /* Block indefinitely until an event arrives */
        if (xQueueReceive(xQueue_AppEvents, &event, portMAX_DELAY) != pdTRUE)
            continue;

        switch (event)
        {
            /* ── SD Card state machine ─────────────────────────────── */
            case SYSTEM_QUEUE_VALUE_SDCARD_INSERT:
            case SYSTEM_QUEUE_VALUE_SDCARD_REMOVE:
                App_SDCard_Polling();
                break;

            /* ── FATFS filesystem operations (mutex-protected) ──────── */
            case SYSTEM_QUEUE_VALUE_SDCARD_OPENDIR:
                WITH_SDCARD_MUTEX(App_OpenDir());
                break;

            case SYSTEM_QUEUE_VALUE_SDCARD_MAKEDIR:
                WITH_SDCARD_MUTEX(App_MakeDir());
                break;

            case SYSTEM_QUEUE_VALUE_SDCARD_REMOVEDIR:
                WITH_SDCARD_MUTEX(App_RemoveDir());
                break;

            case SYSTEM_QUEUE_VALUE_SDCARD_MAKEFILE:
                WITH_SDCARD_MUTEX(App_CreateFile());
                break;

            case SYSTEM_QUEUE_VALUE_SDCARD_LISTDIRRESOURCES:
                WITH_SDCARD_MUTEX(App_ListDir());
                break;

            case SYSTEM_QUEUE_VALUE_SDCARD_DELETEFILE:
                WITH_SDCARD_MUTEX(App_DeleteFile());
                break;

            /* ── I2C device commands (quick — run in dispatcher) ────── */
            case SYSTEM_QUEUE_VALUE_DEVICE_I2C_SCAN:
                System_Utility_I2C_Scan_Test();
                break;

            case SYSTEM_QUEUE_VALUE_DEVICE_I2C_MPU6050_INIT:
                System_Utility_I2C_MPU6050_Init();
                break;

            case SYSTEM_QUEUE_VALUE_DEVICE_I2C_MPU6050_TEST:
                System_Utility_I2C_MPU6050_Test();
                break;

            case SYSTEM_QUEUE_VALUE_DEVICE_I2C_QMC5883L_INIT:
                System_Utility_I2C_QMC5883L_Init();
                break;

            case SYSTEM_QUEUE_VALUE_DEVICE_I2C_QMC5883L_TEST:
                System_Utility_I2C_QMC5883L_Test();
                break;

            /* ── Long-running loops — spawn a dedicated task ─────────
             *
             *  Sending the same event a second time acts as a toggle:
             *    1st event → xTaskCreate  → task runs
             *    2nd event → xTaskNotifyGive → task exits its loop,
             *                cleans up, and self-deletes via vTaskDelete(NULL)
             * ────────────────────────────────────────────────────────── */
            case SYSTEM_QUEUE_ALGORITHM_MADGWICKAHRS:
                if (xTask_AHRS == NULL)
                {
                    xTask_AHRS = xTaskCreateStatic  (
                                                        vTask_AHRS,            // Hàm thực thi task
                                                        "AHRS",                // Tên task
                                                        STACK_AHRS_TASK,       // Kích thước stack
                                                        NULL,                  // Tham số truyền vào
                                                        PRIORITY_AHRS_TASK,    // Độ ưu tiên
                                                        xAHRSTaskStack,        // Trỏ tới mảng Stack tĩnh 
                                                        &xAHRSTaskTCB          // Trỏ tới TCB tĩnh 
                                                    );
                    // if (xTaskCreate(vTask_AHRS,
                    //                 "AHRS",
                    //                 STACK_AHRS_TASK,
                    //                 NULL,
                    //                 PRIORITY_AHRS_TASK,
                    //                 &xTask_AHRS) == pdPASS)
                    //     LOG_INFOR("AHRS task started.");
                    // else
                    //     LOG_ERROR("Failed to create AHRS task — insufficient heap?");
                }
                else
                {
                    /* Task is already running — request graceful stop */
                    xTaskNotifyGive(xTask_AHRS);
                    LOG_INFOR("AHRS stop signal sent.");
                }
                break;

            case SYSTEM_QUEUE_RFID_CHECK_CARD:
                if (xTask_RFID == NULL)
                {
                    xTask_RFID = xTaskCreateStatic  (
                                                        vTask_RFID,             // Hàm thực thi task
                                                        "RFID",                 // Tên task
                                                        STACK_RFID_TASK,        // Kích thước stack
                                                        NULL,                   // Tham số truyền vào
                                                        PRIORITY_RFID_TASK,     // Độ ưu tiên
                                                        xRFIDTaskStack,         // Trỏ tới mảng Stack tĩnh BẠN ĐÃ TẠO
                                                        &xRFIDTaskTCB           // Trỏ tới TCB tĩnh BẠN ĐÃ TẠO
                                                    );
                    if( xTask_RFID != NULL )
                    {
                        LOG_INFOR("RFID task started.");
                    }
                    else
                    {
                        LOG_ERROR("Failed to create RFID task — insufficient heap?");
                    }
                    // if (xTaskCreate(vTask_RFID,
                    //                 "RFID",
                    //                 STACK_RFID_TASK,
                    //                 NULL,
                    //                 PRIORITY_RFID_TASK,
                    //                 &xTask_RFID) == pdPASS)
                    //     LOG_INFOR("RFID task started.");
                    // else
                    //     LOG_ERROR("Failed to create RFID task — insufficient heap?");
                }
                else
                {
                    xTaskNotifyGive(xTask_RFID);
                    LOG_INFOR("RFID stop signal sent.");
                }
                break;

            default:
                break;
        }
    }
}

/* ════════════════════════════════════════════════════════════════════════
 *  vTask_AHRS  —  Madgwick orientation loop
 *
 *  Stop mechanism:
 *    The dispatcher calls xTaskNotifyGive(xTask_AHRS).
 *    At the top of each loop iteration, ulTaskNotifyTake(pdTRUE, 0)
 *    checks for the pending notification without blocking.  When it
 *    arrives the task exits the loop, calls Orientation_AHRS_Close(),
 *    clears the global handle, and self-deletes.
 * ════════════════════════════════════════════════════════════════════════ */

static void vTask_AHRS(void *pvParameters)
{
#ifndef USE_ORIENTATION_SENSOR
    LOG_ERROR("AHRS is not defined!");
    return;
#else
    (void)pvParameters;

    const float      sample_rate_hz = 10.0f;
    const TickType_t delay_ticks    = pdMS_TO_TICKS((uint32_t)(1000.0f / sample_rate_hz));

    AHRS_System      ahrs;
    AHRS_Orientation orientation;

    ahrs.qmc5883l = QMC5883LDefaultInfor;
    ahrs.mpu6050  = MPU6050DefaultInfor;

    bool cleanup_needed = false;

    if (!Orientation_AHRS_Init(&ahrs, sample_rate_hz))
    {
        LOG_ERROR("AHRS initialisation failed.");
        cleanup_needed = true;
    }
    else
    {
        LOG_INFOR("AHRS initialised successfully.");

        if (!Orientation_AHRS_CalibrateMagnetometer(&ahrs))
        {
            LOG_ERROR("Magnetometer calibration failed.");
            cleanup_needed = true;
        }
    }

    uint32_t count = 0U;

    if (!cleanup_needed)
    {
        for (;;)
        {
            /* Non-blocking notification check — exit loop if stop was requested */
            if (ulTaskNotifyTake(pdTRUE, 0) != 0U)
            {
                break;
            }

            if (Orientation_AHRS_Update(&ahrs))
            {
                Orientation_AHRS_GetOrientation(&ahrs, &orientation);

                if (count % 10U == 0U)
                {
                    LOG_FILEEX("\r");
                    LOG_FILEEX("R: %7.2f° P: %7.2f° Y: %7.2f° | ", orientation.roll, orientation.pitch, orientation.yaw);
                    LOG_FILEEX("Rates: %6.1f %6.1f %6.1f °/s", orientation.roll_rate, orientation.pitch_rate, orientation.yaw_rate);
                }
                count++;
            }
            else
            {
                LOG_ERROR("AHRS update failed.");
            }

            /* Yield for the configured sample period */
            vTaskDelay(delay_ticks);
        }
    }

    Orientation_AHRS_Close(&ahrs);
    LOG_INFOR("AHRS task exiting.");

    /* Clear the handle BEFORE vTaskDelete so the dispatcher sees NULL
       immediately if another event arrives during deletion. */
    xTask_AHRS = NULL;
    vTaskDelete(NULL);
#endif
}

/* ════════════════════════════════════════════════════════════════════════
 *  vTask_RFID  —  continuous card scan loop
 *
 *  Same stop mechanism as vTask_AHRS.
 * ════════════════════════════════════════════════════════════════════════ */

static void vTask_RFID(void *pvParameters)
{
#ifndef USE_RFID
    LOG_ERROR("RFID is not defined!");
    return;
#else
    (void)pvParameters;

    if (RFID_Service_Init() != RFID_APP_OK)
    {
        LOG_ERROR("RFID service initialisation failed.");
        xTask_RFID = NULL;
        vTaskDelete(NULL);
        return;
    }

    RFID_CardInfo_t card;

    for (;;)
    {
        /* Non-blocking notification check */
        if (ulTaskNotifyTake(pdTRUE, 0) != 0U)
            break;

        if (RFID_Service_CheckAndReadCard(&card, false) == RFID_APP_OK)
        {
            LOG_INFOR("Detect: %02X:%02X:%02X:%02X",
                      card.uid[0], card.uid[1], card.uid[2], card.uid[3]);

            if (card.is_authorized)
            {
                LOG_INFOR("=> ACCESS GRANTED — opening door.");
                /* TODO: Activate relay, blink green LED */
            }
            else
            {
                LOG_WARNING("=> ACCESS DENIED.");
                /* TODO: Activate buzzer */
            }
        }

        /* Avoid scanning faster than the RFID module can respond */
        vTaskDelay(pdMS_TO_TICKS(200));
    }

    LOG_INFOR("RFID task exiting.");
    xTask_RFID = NULL;
    vTaskDelete(NULL);
#endif
}

/* ════════════════════════════════════════════════════════════════════════
 *  vTimerCallback  —  1-second software timer callback calling System_Utility_Callback
 * ════════════════════════════════════════════════════════════════════════ */
static void vTimerCallback(TimerHandle_t xTimer)
{
    (void)xTimer;
    System_Utility_Callback();
}
