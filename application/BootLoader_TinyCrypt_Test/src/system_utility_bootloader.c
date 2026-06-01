#include "system_utility.h"
#include "system_log.h"
#include "ring_buffer.h"
#include "platform_support.h"

/* Biến toàn cục chứa queue chờ xử lí */
unsigned char g_system_manager_queue_buffer[SYSTEM_MANAGER_QUEUE_SIZE];
ring_buffer_t g_system_manager_rb;

/* Biến toàn cục dùng để lưu giá trị thoát khỏi vòng lặp cho nhưng ứng dụng chạy liên tục */
char g_IsExitLoop = false;

CallBackFunction_t g_CallBackFunction = NULL;

/**
 * @brief System Manager Queue Init.
 */
void System_Utility_Queue_Init(void)
{
    rb_init(&g_system_manager_rb, g_system_manager_queue_buffer, sizeof(g_system_manager_queue_buffer));
}

/**
 * @brief System Manager Queue Read.
 */
SystemQUEUEState_e System_Utility_Queue_Read(void)
{
    unsigned char ldata = 0;
    rb_read(&g_system_manager_rb, &ldata, 1);
    return (SystemQUEUEState_e)ldata;
}

/**
 *  @brief  Kiểm tra giá trị exit loop
 */
bool System_Utility_IsExitLoop(void)
{
    bool lreturnvalue = g_IsExitLoop;
    g_IsExitLoop = false;
    return lreturnvalue;
}

/**
 *  @brief  Set giá trị exit loop
 */
void System_Utility_SetValueExitLoop(bool setvalue)
{
    g_IsExitLoop = setvalue;
}

/**
 * @brief  Callback used by system manager (called from ISR context).
 *         Keep this function short and non-blocking.
 */
void System_Utility_Callback(void)
{
    /* SD Card detection disabled in bootloader build */
}

/**
 * @brief Deinitializes the system.
 */
void System_Utility_DeInit(void)
{

}

/***************************************************************** Mục hỗ trợ CallBack phục vụ cho việc giao tiếp terminal *****************************************************************/
#ifndef USE_FREERTOS

/**
 * @brief  Callback used by application for LED1.
 */
static void System_Utility_LED1_CallBack(const char* const *nastringinfor, unsigned int nuiCodeValue)
{
    UNUSED(nuiCodeValue);
    if (strcmp(nastringinfor[0], "off") == 0)
    {
        LOG_DEBUG("LED1 OFF!");
        BSP_LED1_OFF();
        rb_write(&g_system_manager_rb, (const unsigned char[]){SYSTEM_QUEUE_VALUE_LED_ON}, 1);
    }
    else if (strcmp(nastringinfor[0], "on") == 0)
    {
        LOG_DEBUG("LED1 ON!");
        BSP_LED1_ON();
        rb_write(&g_system_manager_rb, (const unsigned char[]){SYSTEM_QUEUE_VALUE_LED_OFF}, 1);
    }
    else
    {
        LOG_DEBUG("Cannot recognize command!");
    }
}

/**
 * @brief  Callback used by application for exit loop.
 */
static void System_Utility_Exit_CallBack(const char* const *nStringInfor, unsigned int nuiCodeValue)
{
    UNUSED(nStringInfor);
    UNUSED(nuiCodeValue);
    g_IsExitLoop = true;
}

/* Mảng lưu trữ thông tin các CallBack */
const System_Log_CallBack g_CallBackInfor[] =
{
    {
        .maNameCMD = "led1",
        .mpFunction = System_Utility_LED1_CallBack
    },
    {
        .maNameCMD = "exit",
        .mpFunction = System_Utility_Exit_CallBack
    }
};

/**
 * @brief  Register all callbacks.
 */
bool System_Utility_Set_Callback(void)
{
    unsigned int lToTalCallBack = sizeof(g_CallBackInfor) / sizeof(g_CallBackInfor[0]);
    for (unsigned int index = 0; index < lToTalCallBack; index++)
    {
        if (System_Log_Set_CallBack(g_CallBackInfor[index]) == false)
        {
            LOG_ERROR("Set CallBack For %s Failed!", g_CallBackInfor[index].maNameCMD);
            return false;
        }
    }
    return true;
}

#else /* USE_FREERTOS */

/**
 * @brief  Callback used by application for LED1 (OS variant).
 */
static void System_Utility_LED1_CallBack_OS(const char* const *nastringinfor, unsigned int nuiCodeValue)
{
    UNUSED(nuiCodeValue);
    if (strcmp(nastringinfor[0], "off") == 0)
    {
        LOG_DEBUG("LED1 OFF!");
        BSP_LED1_OFF();
        g_CallBackFunction(SYSTEM_QUEUE_VALUE_LED_ON);
    }
    else if (strcmp(nastringinfor[0], "on") == 0)
    {
        LOG_DEBUG("LED1 ON!");
        BSP_LED1_ON();
        g_CallBackFunction(SYSTEM_QUEUE_VALUE_LED_OFF);
    }
    else
    {
        LOG_DEBUG("Cannot recognize command!");
    }
}

/**
 * @brief  Callback used by application for exit loop (OS variant).
 */
static void System_Utility_Exit_CallBack_OS(const char* const *nStringInfor, unsigned int nuiCodeValue)
{
    UNUSED(nStringInfor);
    UNUSED(nuiCodeValue);
    g_IsExitLoop = true;
}

/* Mảng lưu trữ thông tin các CallBack */
const System_Log_CallBack g_CallBackInfor_OS[] =
{
    {
        .maNameCMD = "led1",
        .mpFunction = System_Utility_LED1_CallBack_OS
    },
    {
        .maNameCMD = "exit",
        .mpFunction = System_Utility_Exit_CallBack_OS
    },
};

/**
 * @brief  Register all callbacks (OS variant).
 */
bool System_Utility_Set_Callback_OS(void)
{
    unsigned int lToTalCallBack = sizeof(g_CallBackInfor_OS) / sizeof(g_CallBackInfor_OS[0]);
    for (unsigned int index = 0; index < lToTalCallBack; index++)
    {
        if (System_Log_Set_CallBack(g_CallBackInfor_OS[index]) == false)
        {
            LOG_ERROR("Set CallBack For %s Failed!", g_CallBackInfor_OS[index].maNameCMD);
            return false;
        }
    }
    return true;
}

#endif /* USE_FREERTOS */

/**
 * @brief  Set Callback for System Manager from Application.
 */
void System_Utility_Set_CallBack_From_App(CallBackFunction_t nCallBackFunction)
{
    g_CallBackFunction = nCallBackFunction;
}
