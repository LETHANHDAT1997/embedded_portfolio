#include "main.h"
#include "Application_Process.h"

/**
 * @brief  main function
 */
int main(void)
{

    System_Utility_Queue_Init();

    /* Khởi tạo hệ thống */
    if( System_Manager_Init() != SYSTEM_INIT_SUCCESS_STATE )
    {
        /* Xử lý lỗi khởi tạo hệ thống */
        while(1)
        {
            /* Khởi tạo hệ thống quản lí lỗi  */
            LOG_ERROR("System Manager Initialization Failed!");
            BSP_Delay(1000);
        }
    }
    else
    {

        /* ── Xác nhận image với MCUBoot ──────────────────────── */
        if (!dfu_is_image_confirmed()) 
        {
            if (dfu_confirm() == DFU_OK) 
            {
                LOG_INFOR("Image confirmed successfully!");
            } 
            else 
            {
                LOG_ERROR("Image confirm failed! Will revert on next reboot.");
            }
        }

#ifdef SERIAL_LOG
        /* Thiết lập callback cho ứng dụng serial */
        if( System_Utility_Set_Callback() == false )
        {
            while(1)
            {
                LOG_ERROR("Appication Set Callback Failed!");
                BSP_Delay(500);
            }
        }
#endif /* SERIAL_LOG */   
        BSP_Delay(500);
        LOG_INFOR("System Manager Initialization Successful!");      
    }
    
    while(1)
    {

        /* Xử lí polling cho các giá trị đọc từ queue */
        Application_Process_Queue_From_SystemManager();

         /* Xử lý các tác vụ khác của ứng dụng */
#ifdef SERIAL_LOG
        /* Kiểm tra log từ terminal người dùng nhập vào và xử lí tương ứng */
        // System_Log_Polling();
#endif /* SERIAL_LOG */
    }
}