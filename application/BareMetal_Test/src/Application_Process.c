#include <stdint.h>
#include "Application_Process.h"

/* Biền toàn cục dùng để lưu cấu trúc thư mục kh hiển thị trên serial */
#ifdef USE_SD_CARD
static DIR dir;
static char nPathLifeCycle[SDCARD_MAX_PATH_LENGTH]      = "";   // Thư mục hiện tại (working dir)
static char g_OutputPrompt[SDCARD_MAX_PATH_LENGTH + 3]  = "";   // +3 để chứa ": " và ký tự null-terminator
#endif
SystemQUEUEState_e g_App_Get_Queue_Value                = SYSTEM_QUEUE_VALUE_DEFAULT;

/**
 * @brief  Ứng dụng kiểm tra trạng thái SDCard và xử lí tương ứng
 */
void Application_SDCardState_Polling(void)
{
#ifndef USE_SD_CARD
    LOG_ERROR("SD_CARD is not defined!");
    return;
#else
    /* Kiểm tra trạng SDCard và xử lí tương ứng */
    SystemSDCARDState_e lStatusSDCard = System_Utility_SDCARD_GetState();
    switch (lStatusSDCard)
    {
        case SYSTEM_DEVICE_SDCARD_INSERT_STATE:
            if( System_Utility_SDCARD_Init() == SYSTEM_DEVICE_SDCARD_SUCCESS_STATE )
            {
                LOG_INFOR("SD Card Connected Successful!");   
                if( SDCard_FATFS_Init() == FR_OK )
                {
                    LOG_INFOR("FATFS File System Initialization Successful!");
                }
                else
                {
                    LOG_ERROR("FATFS File System Initialization Failed!");
                    System_Utility_SDCARD_SetState(SYSTEM_DEVICE_SDCARD_FAILED_STATE);
                }
            }
            else
            {
                LOG_ERROR("SD Card Connected Failed, Please Check Hardware Or Replace Another SD Card!");
            }
            break;
        case SYSTEM_DEVICE_SDCARD_REMOVE_STATE:
            SDCard_FATFS_Denit();
            LOG_WARNING("SD Card Removed!");
            BSP_Delay(500);
            System_Utility_SDCARD_SetState(SYSTEM_DEVICE_SDCARD_TOTAL_STATES);
            break;
        case SYSTEM_DEVICE_SDCARD_SUCCESS_STATE:
            break;
        case SYSTEM_DEVICE_SDCARD_FAILED_STATE:
            break;
        default:
            break;
    }
#endif
}

/**
 * @brief  Tính toán và hiển thị góc từ dữ liệu cảm biến
 */
void Orientation_Calculate(void) 
{
#ifndef USE_ORIENTATION_SENSOR
    LOG_ERROR("MPU6050 is not defined!");
    return;
#else
    float sample_rate_hz = 10.0f;
    float delay_ms       = ((float)1/sample_rate_hz) * 1000;
    AHRS_System ahrs;
    AHRS_Orientation orientation;
    ahrs.qmc5883l = QMC5883LDefaultInfor;
    ahrs.mpu6050  = MPU6050DefaultInfor;
    // Initialize AHRS at 100 Hz
    if (!Orientation_AHRS_Init(&ahrs, sample_rate_hz)) 
    {
        LOG_ERROR("AHRS initialization failed\n");
    }
    
    LOG_INFOR("AHRS initialized successfully\n");
    
    // Calibrate magnetometer
    if (!Orientation_AHRS_CalibrateMagnetometer(&ahrs)) 
    {
        LOG_ERROR("Magnetometer calibration failed\n");
        Orientation_AHRS_Close(&ahrs);
    }
    
    uint32_t count = 0;
    while(System_Utility_IsExitLoop() == false) 
    {
        // Update AHRS
        if (Orientation_AHRS_Update(&ahrs)) 
        {
            // Get orientation
            Orientation_AHRS_GetOrientation(&ahrs, &orientation);
            
            // Print every 10 updates (10 Hz display)
            if (count % 10 == 0) 
            {
                LOG_FILEEX("\r");
                LOG_FILEEX("R: %7.2f° P: %7.2f° Y: %7.2f° | ", 
                       orientation.roll, 
                       orientation.pitch, 
                       orientation.yaw);
                LOG_FILEEX("Rates: %6.1f %6.1f %6.1f °/s",
                       orientation.roll_rate,
                       orientation.pitch_rate,
                       orientation.yaw_rate);
            }
            count++;
        }
        else
        {
            LOG_ERROR("AHRS update failed\n");
        }
        
        BSP_Delay( (uint32_t)delay_ms );
    }
#endif
}

/**
 * @brief  Quét thẻ từ và hiển thị kết quả
 */
void RFID_CheckCard(void)
{
#ifndef USE_RFID
    LOG_ERROR("RFID is not defined!");
    return;
#else
    // Khởi tạo dịch vụ đọc thẻ
    if (RFID_Service_Init() != RFID_APP_OK) 
    {
        LOG_ERROR("Loi khoi tao he thong the!\n");
        while(1); 
    }
    RFID_CardInfo_t current_card;
    while (System_Utility_IsExitLoop() == false)
    {
        // // Liên tục kiểm tra thẻ
        if (RFID_Service_CheckAndReadCard(&current_card, false) == RFID_APP_OK) 
        {
            LOG_INFOR("Detect: %02X:%02X:%02X:%02X\n", 
                                                            current_card.uid[0], current_card.uid[1], 
                                                            current_card.uid[2], current_card.uid[3]);

            if (current_card.is_authorized) 
            {
                LOG_INFOR("=> CAP QUYEN TRUY CAP. Mo cua!\n");
                // Mở Relay, nháy LED xanh...
            } 
            else 
            {
                LOG_WARNING("=> THE TU CHOI.\n");
                // Beep còi cảnh báo...
            }
        }
        // HAL_Delay(1000); // Tránh quét quá nhanh
    }
#endif
}

/**
 * @brief  Mở thư mục từ SD Card
 */
void Application_OpenDir_From_SDCard(void)
{
#ifndef USE_SD_CARD
    LOG_ERROR("SD_CARD is not defined!");
    return;
#else
    char PathToOpenDir[SDCARD_MAX_PATH_LENGTH] = "";
    System_Utility_Get_PathOpenDir(PathToOpenDir);
    if  (   (strstr("0:/",PathToOpenDir) != NULL) && 
            (strlen(nPathLifeCycle) == 0)
        )
    {
        SDCard_FATFS_ReturnParentDir(nPathLifeCycle);
    }
    else if(strcmp(PathToOpenDir,"..") == 0)
    {
        SDCard_FATFS_ReturnParentDir(nPathLifeCycle);
    }
    else
    {
        SDCard_FATFS_OpenDir(&dir,nPathLifeCycle,(const char*)PathToOpenDir);
    }
    
    memset(g_OutputPrompt,0,sizeof(g_OutputPrompt));
    snprintf(g_OutputPrompt, sizeof(g_OutputPrompt), "%s> ", nPathLifeCycle);
    System_Log_Set_Prompt(g_OutputPrompt);
#endif
}

/**
 * @brief  Mở thư mục từ SD Card
 */
void Application_MakeDir_From_SDCard(void)
{   
#ifndef USE_SD_CARD
    LOG_ERROR("SD_CARD is not defined!");
    return;
#else
    char PathToOpenDir[SDCARD_MAX_PATH_LENGTH] = "";
    System_Utility_Get_PathOpenDir(PathToOpenDir);
    SDCard_FATFS_MakeDir(nPathLifeCycle,(const char*)PathToOpenDir);
#endif
}

/**
 * @brief  Xóa thư mục từ SD Card
 */
void Application_RemoveDir_From_SDCard(void)
{
#ifndef USE_SD_CARD
    LOG_ERROR("SD_CARD is not defined!");
    return;
#else
    char PathToOpenDir[SDCARD_MAX_PATH_LENGTH] = "";
    System_Utility_Get_PathOpenDir(PathToOpenDir);
    SDCard_FATFS_RemoveDir(nPathLifeCycle,(const char*)PathToOpenDir);
#endif
}

/**
 * @brief  Tạo tệp từ SD Card
 */
void Application_CreateFile_From_SDCard(void)
{
#ifndef USE_SD_CARD
    LOG_ERROR("SD_CARD is not defined!");
    return;
#else
    char PathToOpenDir[SDCARD_MAX_PATH_LENGTH] = "";
    System_Utility_Get_PathOpenDir(PathToOpenDir);
    SDCard_FATFS_CreateFile(nPathLifeCycle,(const char*)PathToOpenDir);
#endif
}

/**
 * @brief  Xuất thông tin thư mục
 */
void Application_ListDirResources(void)
{
#ifndef USE_SD_CARD
    LOG_ERROR("SD_CARD is not defined!");
    return;
#else
    SDCard_FATFS_ListDirResources(&dir,nPathLifeCycle);
#endif
}

/**
 * @brief  Xóa thư mục
 */
void Application_DeleteFile(void)
{
#ifndef USE_SD_CARD
    LOG_ERROR("SD_CARD is not defined!");
    return;
#else
    char PathToOpenDir[SDCARD_MAX_PATH_LENGTH] = "";
    System_Utility_Get_PathOpenDir(PathToOpenDir);
    SDCard_FATFS_DeleteFile(nPathLifeCycle,(const char*)PathToOpenDir);
#endif
}

/**
 * @brief  Polling xử lí theo Queue trả về từ System Manager
 */
void Application_Process_Queue_From_SystemManager(void)
{
    g_App_Get_Queue_Value = (SystemQUEUEState_e)System_Utility_Queue_Read();
    // LOG_DEBUG("g_App_Get_Queue_Value is %d",g_App_Get_Queue_Value);
    switch (g_App_Get_Queue_Value)
    {
        case SYSTEM_QUEUE_VALUE_SDCARD_INSERT:
        case SYSTEM_QUEUE_VALUE_SDCARD_REMOVE:
            Application_SDCardState_Polling();
            break;

        case SYSTEM_QUEUE_VALUE_SDCARD_OPENDIR:
            Application_OpenDir_From_SDCard();
            break;
            
        case SYSTEM_QUEUE_VALUE_SDCARD_MAKEDIR:
            Application_MakeDir_From_SDCard();
            break;

        case SYSTEM_QUEUE_VALUE_SDCARD_REMOVEDIR:
            Application_RemoveDir_From_SDCard();
            break;

        case SYSTEM_QUEUE_VALUE_SDCARD_MAKEFILE:
            Application_CreateFile_From_SDCard();
            break;

        case SYSTEM_QUEUE_VALUE_SDCARD_LISTDIRRESOURCES:
            Application_ListDirResources();
            break;

        case SYSTEM_QUEUE_VALUE_SDCARD_DELETEFILE:
            Application_DeleteFile();
            break;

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

        case SYSTEM_QUEUE_ALGORITHM_MADGWICKAHRS:
            Orientation_Calculate();
            break;

        case SYSTEM_QUEUE_RFID_CHECK_CARD:
            RFID_CheckCard();
            break;
        
        default:

            break;
    }
    // BSP_Delay(5000);
    
}
