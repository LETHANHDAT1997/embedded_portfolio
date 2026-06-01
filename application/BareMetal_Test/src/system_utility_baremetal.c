#include "system_utility.h"
#include "system_log.h"
#include "middlewares_support.h"
#include "services_support.h"
#include "libraries_support.h"

/* Biến toàn cục lưu giữ giá trị hệ thống SDCard */
static SystemSDCARDState_e g_Status_SDCARD_System = SYSTEM_DEVICE_SDCARD_TOTAL_STATES;

#if defined(USE_SD_CARD) || defined(USE_FATFS)
/* Biến toàn cục lưu trữ chuỗi đường dẫn, phục vụ cho OpenDir */
char g_Path_To_OpenDir[SDCARD_MAX_PATH_LENGTH] = "";
#endif

/* Biến toàn cục chứa queue chờ xử lí */
unsigned char g_system_manager_queue_buffer[SYSTEM_MANAGER_QUEUE_SIZE];
ring_buffer_t g_system_manager_rb;

/* Biến toàn cục dùng để lưu giá trị thoát khỏi vòng lặp cho nhưng ứng dụng chạy liên tục */
char g_IsExitLoop = false;

CallBackFunction_t g_CallBackFunction = NULL;

/**
 *  @brief  Delay us
 */
static volatile void System_Utility_DelayUs(uint32_t us)
{
    uint32_t cycles = (SystemCoreClock / 1000000) * us / 4;
    for (uint32_t i = 0; i < cycles; i++)
    {
        __NOP();
    }
}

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
#if !defined(USE_SD_CARD) || !defined(USE_FATFS)
    LOG_ERROR("SD_CARD is not defined!");
    return;
#else
    static bool last_isPresent = false;
    bool isPresent = SDCard_Device_IsPresent();

    if (isPresent != last_isPresent)
    {
        last_isPresent = isPresent;
        if (isPresent)
        {
            LOG_DEBUG("[System Utility] SD Card Inserted. Posting Event.");
            g_Status_SDCARD_System = SYSTEM_DEVICE_SDCARD_INSERT_STATE;
            if (g_CallBackFunction != NULL)
            {
                g_CallBackFunction(SYSTEM_QUEUE_VALUE_SDCARD_INSERT);
            }
            else
            {
                SystemQUEUEState_e leValue = SYSTEM_QUEUE_VALUE_SDCARD_INSERT;
                rb_write(&g_system_manager_rb, (const unsigned char *)&leValue, 1);
            }
        }
        else
        {
            LOG_DEBUG("[System Utility] SD Card Removed. Posting Event.");
            g_Status_SDCARD_System = SYSTEM_DEVICE_SDCARD_REMOVE_STATE;
            if (g_CallBackFunction != NULL)
            {
                g_CallBackFunction(SYSTEM_QUEUE_VALUE_SDCARD_REMOVE);
            }
            else
            {
                SystemQUEUEState_e leValue = SYSTEM_QUEUE_VALUE_SDCARD_REMOVE;
                rb_write(&g_system_manager_rb, (const unsigned char *)&leValue, 1);
            }
        }
    }
#endif

#if defined(USE_USB_DRIVE)
    /* 3. Gọi hàm Polling của Dịch vụ USB Drive (Tự quét máy trạng thái nội bộ) */
    USB_Drive_Poll();
#endif
}

/**
 * @brief Set status SDCARD
 */
void System_Utility_SDCARD_SetState(SystemSDCARDState_e nStateSDCARD)
{
#if !defined(USE_SD_CARD) || !defined(USE_FATFS)
    LOG_ERROR("SD_CARD is not defined!");
    return;
#else
    g_Status_SDCARD_System = nStateSDCARD;
#endif
}

/**
 * @brief Get status SDCARD
 * @return Member of SystemSDCARDState_e.
 */
SystemSDCARDState_e System_Utility_SDCARD_GetState(void)
{
#if !defined(USE_SD_CARD) || !defined(USE_FATFS)
    LOG_ERROR("SD_CARD is not defined!");
#endif
    return g_Status_SDCARD_System;
}

/**
 * @brief System Manager SDCARD Init
 * @return Member of SystemSDCARDState_e.
 */
SystemSDCARDState_e System_Utility_SDCARD_Init(void)
{
#if !defined(USE_SD_CARD) || !defined(USE_FATFS)
    LOG_ERROR("SD_CARD is not defined!");
    return g_Status_SDCARD_System;  
#else
    /* Khởi tạo tầng Dịch vụ SDCard */
    SDCard_Drive_Init();
    
    if (SDCard_Device_IsPresent())
    {
        g_Status_SDCARD_System = SYSTEM_DEVICE_SDCARD_SUCCESS_STATE;
    }
    else
    {
        g_Status_SDCARD_System = SYSTEM_DEVICE_SDCARD_FAILED_STATE;
    }
    return g_Status_SDCARD_System;
#endif
}

/**
 * @brief Deinitializes the system.
 */
void System_Utility_DeInit(void)
{

}

/**
 * @brief Get and clear the pending OpenDir path.
 */
void System_Utility_Get_PathOpenDir(char* PathToOpenDir)
{
#if !defined(USE_SD_CARD) || !defined(USE_FATFS)
    LOG_ERROR("SD_CARD is not defined!");
    return; 
#else
    strcpy(PathToOpenDir, g_Path_To_OpenDir);
    memset(g_Path_To_OpenDir, 0, sizeof(g_Path_To_OpenDir));
#endif
}

/**
 *  @brief  Quét các thiết bị I2C
 */
void System_Utility_I2C_Scan_Test(void)
{
    BSP_Delay(50);
    LOG_INFOR("I2C1 Initialization Successful!");
    for (uint8_t addr = 1; addr < 127; addr++)
    {
        if (BSP_I2C_Check_Device_ID(addr) != false)
        {
            LOG_WARNING("Device found at 0x%02X\r\n", addr);
            BSP_Delay(100);
        }
    }
}

/**
 *  @brief  Init cho MPU6050
 */
bool System_Utility_I2C_MPU6050_Init(void)
{
#ifndef USE_MPU6050
    LOG_ERROR("MPU6050 is not defined!");
    return false;
#else
    if (MPU6050_Init(&MPU6050DefaultInfor, &MPU6050DefaultConfig) == false)
    {
        LOG_ERROR("MPU6050 Initialization Failed!");
        return false;
    }
    return true;
#endif
}

/**
 *  @brief  Test cho MPU6050
 */
void System_Utility_I2C_MPU6050_Test(void)
{
#ifndef USE_MPU6050
    LOG_ERROR("MPU6050 is not defined!");
    return;
#else
    while (System_Utility_IsExitLoop() == false)
    {
        MPU6050_GetData(&MPU6050DefaultInfor, &MPU6050DefaultConfig);
        LOG_FILEEX(".acc_x:  %.6f", MPU6050DefaultInfor.acc_x);
        LOG_FILEEX(".acc_y:  %.6f", MPU6050DefaultInfor.acc_y);
        LOG_FILEEX(".acc_z:  %.6f", MPU6050DefaultInfor.acc_z);
        LOG_FILEEX(".gyro_x: %.6f", MPU6050DefaultInfor.gyro_x);
        LOG_FILEEX(".gyro_y: %.6f", MPU6050DefaultInfor.gyro_y);
        LOG_FILEEX(".gyro_z: %.6f", MPU6050DefaultInfor.gyro_z);
        System_Utility_DelayUs(50000);
    }
#endif
}

/**
 *  @brief  Init cho QMC5883L
 */
bool System_Utility_I2C_QMC5883L_Init(void)
{
#ifndef USE_QMC5883L
    LOG_ERROR("QMC5883L is not defined!");
    return false;
#else
    if (QMC5883LInit(&QMC5883LDefaultInfor, &QMC5883LDefaultConfig) == false)
    {
        LOG_ERROR("QMC5883L Initialization Failed!");
        return false;
    }
    return true;
#endif
}

/**
 *  @brief  Test cho QMC5883L
 */
void System_Utility_I2C_QMC5883L_Test(void)
{
#ifndef USE_QMC5883L
    LOG_ERROR("QMC5883L is not defined!");
    return;
#else
    static float heading_filtered = 0;
    QMC5883LCalibrate(&QMC5883LDefaultInfor, &QMC5883LDefaultConfig);
    while (System_Utility_IsExitLoop() == false)
    {
        float value = QMC5883LReadHeading(&QMC5883LDefaultInfor, &QMC5883LDefaultConfig);
        heading_filtered = 0.9f * heading_filtered + 0.1f * value;
        LOG_FILEEX("value: %.6f", heading_filtered);
        System_Utility_DelayUs(50000);
    }
#endif
}

/***************************************************************** Mục hỗ trợ CallBack phục vụ cho việc giao tiếp terminal *****************************************************************/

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
 * @brief  Callback used by application for Open Directory on SD Card.
 */
static void System_Utility_OpenDir_CallBack(const char* const *nFolderPath, unsigned int nuiCodeValue)
{
#if !defined(USE_SD_CARD) || !defined(USE_FATFS)
    LOG_ERROR("SD_CARD is not defined!");
    return;
#else
    UNUSED(nuiCodeValue);
    SystemQUEUEState_e leValue = SYSTEM_QUEUE_VALUE_SDCARD_OPENDIR;
    strcpy(g_Path_To_OpenDir, nFolderPath[0]);
    rb_write(&g_system_manager_rb, (const unsigned char *)&leValue, 1);
#endif
}

/**
 * @brief  Callback used by application for Make Directory on SD Card.
 */
static void System_Utility_MakeDir_CallBack(const char* const *nFolderPath, unsigned int nuiCodeValue)
{
#if !defined(USE_SD_CARD) || !defined(USE_FATFS)
    LOG_ERROR("SD_CARD is not defined!");
    return;
#else
    UNUSED(nuiCodeValue);
    SystemQUEUEState_e leValue = SYSTEM_QUEUE_VALUE_SDCARD_MAKEDIR;
    rb_write(&g_system_manager_rb, (const unsigned char *)&leValue, 1);
#endif
}

/**
 * @brief  Callback used by application for Remove Directory on SD Card.
 */
static void System_Utility_RemoveDir_CallBack(const char* const *nFolderPath, unsigned int nuiCodeValue)
{
#if !defined(USE_SD_CARD) || !defined(USE_FATFS)
    LOG_ERROR("SD_CARD is not defined!");
    return;
#else
    UNUSED(nuiCodeValue);
    SystemQUEUEState_e leValue = SYSTEM_QUEUE_VALUE_SDCARD_REMOVEDIR;
    rb_write(&g_system_manager_rb, (const unsigned char *)&leValue, 1);
#endif
}

/**
 * @brief  Callback used by application for Make File on SD Card.
 */
static void System_Utility_MakeFile_CallBack(const char* const *nFilePath, unsigned int nuiCodeValue)
{
#if !defined(USE_SD_CARD) || !defined(USE_FATFS)
    LOG_ERROR("SD_CARD is not defined!");
    return;
#else
    UNUSED(nuiCodeValue);
    SystemQUEUEState_e leValue = SYSTEM_QUEUE_VALUE_SDCARD_MAKEFILE;
    rb_write(&g_system_manager_rb, (const unsigned char *)&leValue, 1);
#endif
}

/**
 * @brief  Callback used by application for List Directory Resources on SD Card.
 */
static void System_Utility_ListDirResources_CallBack(const char* const *nFilePath, unsigned int nuiCodeValue)
{
#if !defined(USE_SD_CARD) || !defined(USE_FATFS)
    LOG_ERROR("SD_CARD is not defined!");
    return;
#else
    UNUSED(nFilePath);
    UNUSED(nuiCodeValue);
    SystemQUEUEState_e leValue = SYSTEM_QUEUE_VALUE_SDCARD_LISTDIRRESOURCES;
    rb_write(&g_system_manager_rb, (const unsigned char *)&leValue, 1);
#endif
}

/**
 * @brief  Callback used by application for Delete File on SD Card.
 */
static void System_Utility_DeleteFile_CallBack(const char* const *nFilePath, unsigned int nuiCodeValue)
{
#if !defined(USE_SD_CARD) || !defined(USE_FATFS)
    LOG_ERROR("SD_CARD is not defined!");
    return;
#else
    UNUSED(nuiCodeValue);
    SystemQUEUEState_e leValue = SYSTEM_QUEUE_VALUE_SDCARD_DELETEFILE;
    rb_write(&g_system_manager_rb, (const unsigned char *)&leValue, 1);
#endif
}

/**
 * @brief  Callback used by application for I2C command.
 */
static void System_Utility_I2C_CallBack(const char* const *nStringInfor, unsigned int nuiCodeValue)
{
    UNUSED(nuiCodeValue);
    SystemQUEUEState_e leValue = SYSTEM_QUEUE_VALUE_DEFAULT;
    LOG_DEBUG("I2C Command Received: %s", nStringInfor[0]);
    if (strcmp(nStringInfor[0], "scan") == 0)
    {
        leValue = SYSTEM_QUEUE_VALUE_DEVICE_I2C_SCAN;
        rb_write(&g_system_manager_rb, (const unsigned char *)&leValue, 1);
    }
#ifndef USE_QMC5883L
    else if (   strcmp(nStringInfor[0], "qmc5883l") == 0 &&
                strcmp(nStringInfor[1], "test")     == 0
            )
    {
        leValue = SYSTEM_QUEUE_VALUE_DEVICE_I2C_QMC5883L_TEST;
        rb_write(&g_system_manager_rb, (const unsigned char *)&leValue, 1);
    }
#endif

#ifndef USE_MPU6050
    else if (   strcmp(nStringInfor[0], "mpu6050") == 0 &&
                strcmp(nStringInfor[1], "test")    == 0
            )
    {
        leValue = SYSTEM_QUEUE_VALUE_DEVICE_I2C_MPU6050_TEST;
        rb_write(&g_system_manager_rb, (const unsigned char *)&leValue, 1);
    }
#endif

    else
    {
        LOG_DEBUG("Cannot recognize command!");
    }
}

/**
 * @brief  Callback used by application for Madgwick command.
 */
static void System_Utility_Madgwick_CallBack(const char* const *nStringInfor, unsigned int nuiCodeValue)
{
#ifndef USE_MADGWICK_FILTER
    LOG_ERROR("Madgwick is not defined!");
    return;
#else
    UNUSED(nStringInfor);
    UNUSED(nuiCodeValue);
    SystemQUEUEState_e leValue = SYSTEM_QUEUE_VALUE_DEFAULT;
    rb_write(&g_system_manager_rb, (const unsigned char *)&leValue, 1);
#endif
}

/**
 * @brief  Callback used by application for RFID Check Card.
 */
static void System_Utility_RFID_CheckCard_CallBack(const char* const *nStringInfor, unsigned int nuiCodeValue)
{
#ifndef USE_RFID
    LOG_ERROR("RFID is not defined!");
    return;
#else
    UNUSED(nStringInfor);
    UNUSED(nuiCodeValue);
    SystemQUEUEState_e leValue = SYSTEM_QUEUE_RFID_CHECK_CARD;
    rb_write(&g_system_manager_rb, (const unsigned char *)&leValue, 1);
#endif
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
        .maNameCMD = "cd",
        .mpFunction = System_Utility_OpenDir_CallBack
    },
    {
        .maNameCMD = "mkdir",
        .mpFunction = System_Utility_MakeDir_CallBack
    },
    {
        .maNameCMD = "rmdir",
        .mpFunction = System_Utility_RemoveDir_CallBack
    },
    {
        .maNameCMD = "touch",
        .mpFunction = System_Utility_MakeFile_CallBack
    },
    {
        .maNameCMD = "ls",
        .mpFunction = System_Utility_ListDirResources_CallBack
    },
    {
        .maNameCMD = "rm",
        .mpFunction = System_Utility_DeleteFile_CallBack
    },
    {
        .maNameCMD = "i2c",
        .mpFunction = System_Utility_I2C_CallBack
    },
#ifdef USE_MADGWICK_FILTER
    {
        .maNameCMD = "madgwick",
        .mpFunction = System_Utility_Madgwick_CallBack
    },
#endif
#ifdef USE_RFID
    {
        .maNameCMD = "rfid",
        .mpFunction = System_Utility_RFID_CheckCard_CallBack
    },
#endif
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

/**
 * @brief  Set Callback for System Manager from Application.
 */
void System_Utility_Set_CallBack_From_App(CallBackFunction_t nCallBackFunction)
{
    g_CallBackFunction = nCallBackFunction;
}
