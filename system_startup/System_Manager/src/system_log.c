
#include "system_log.h"
#include <stdarg.h>

/* Create microrl instance and pointer to it */
microrl_t rl;
microrl_t* prl = &rl;

/* SERIAL_LOG */
#ifdef SERIAL_LOG
    /* Buffer tạm để format log trước khi gửi qua DMA */
    static char log_buffer[STM32_PORT_MICRORL_TX_BUFFER_SIZE] = {0};
    void system_log_print(const char* prefix_color, const char* level, const char* file, int line, const char* func, const char* format, ...) 
    {
        /* Đợi đến khi truyền xong mới được đụng đến log_buffer không sẽ bị lỗi mất log */
        while (BSP_UART1_GetStateTX() != HAL_UART_STATE_READY)
        {
            /* Optionally, add a timeout mechanism here to prevent infinite blocking */
        }

        va_list args;
        va_start(args, format);
        
        // Xóa sạch buffer trước khi dùng để tránh rác dữ liệu
        memset(log_buffer, 0, sizeof(log_buffer));
        
        // BƯỚC 1: Format phần Header (Màu sắc, Tên Level, Tên File, Dòng, Tên Hàm)
        // snprintf trả về số byte đã ghi thành công
        int offset = snprintf(log_buffer, sizeof(log_buffer), "%s[%s] [%s:%d][%s] ", 
                            prefix_color, level, file, line, func);
        
        // Kiểm tra xem buffer còn chỗ trống không
        if (offset > 0 && offset < sizeof(log_buffer)) {
            
            // BƯỚC 2: Ghi tiếp nội dung (format + tham số biến đổi) vào sau khoảng offset
            // vsnprintf sẽ tự động dùng va_list để map dữ liệu
            int msg_len = vsnprintf(log_buffer + offset, sizeof(log_buffer) - offset, format, args);
            
            // Cộng dồn chiều dài chuỗi
            if (msg_len > 0) 
            {
                offset += msg_len;
            }
            
            // BƯỚC 3: Chốt chuỗi bằng ký tự xuống dòng và lệnh Reset màu
            // Chừa lại đủ không gian cho "\r\n" và COLOR_RESET (khoảng 8-10 byte)
            if (offset >= sizeof(log_buffer) - 10) 
            {
                offset = sizeof(log_buffer) - 10; // Lùi lại nếu chuỗi quá dài để tránh tràn viền
            }
            snprintf(log_buffer + offset, sizeof(log_buffer) - offset, "\r\n" COLOR_RESET);
        }
        
        va_end(args);
        
        // Gửi buffer ra UART qua DMA
        print_impl_dma(NULL, log_buffer);
    }

    void system_log_print_simple(const char* color, const char* format, ...) 
    {
        /* Đợi đến khi truyền xong mới được đụng đến log_buffer không sẽ bị lỗi mất log */
        while (BSP_UART1_GetStateTX() != HAL_UART_STATE_READY)
        {
            /* Optionally, add a timeout mechanism here to prevent infinite blocking */
        }

        va_list args;
        va_start(args, format);
        
        memset(log_buffer, 0, sizeof(log_buffer));
        
        int offset = snprintf(log_buffer, sizeof(log_buffer), "%s ", color);
        
        if (offset > 0 && offset < sizeof(log_buffer)) 
        {
            int msg_len = vsnprintf(log_buffer + offset, sizeof(log_buffer) - offset, format, args);
            if (msg_len > 0) offset += msg_len;
            
            if (offset >= sizeof(log_buffer) - 10) offset = sizeof(log_buffer) - 10;
            snprintf(log_buffer + offset, sizeof(log_buffer) - offset, "\r\n" COLOR_RESET);
        }
        
        va_end(args);
        print_impl_dma(NULL, log_buffer);
    }

    #if MICRORL_CFG_USE_CTRL_C
        extern void System_Utility_SetValueExitLoop(bool setvalue);
        /**
         * \brief           Set callback function for Crt + C of microrl
         * \param[in]       mrl: pointer to Structure microrl_t 
         * \return          None
         */
        void System_Log_Set_Sigint_CallBack(microrl_t* mrl) 
        {
            System_Utility_SetValueExitLoop(true);
            microrl_processing_input(prl, "\r\n", 2); 
        }
    #endif
#endif

/**
 * \brief           Initialize MicroRL library for system log
 * \return          \ref microrlOK on success, member of \ref microrlr_t enumeration otherwise
 */
microrlr_t System_Log_Init(void)
{
    microrlr_t lresult = microrlOK;
    /* Initialize library with microrl instance and print and execute callbacks */
    stm32_port_microrl_dma_init(prl);
    lresult = microrl_init(prl, print_impl_dma, execute);
    // lresult = microrl_set_prompt(prl, "> ");

#if MICRORL_CFG_USE_COMPLETE
    /* Set callback for auto-completion */
    lresult = microrl_set_complete_callback(prl, complete);
#endif /* MICRORL_CFG_USE_COMPLETE */

/* SERIAL_LOG */
#ifdef SERIAL_LOG
    #if MICRORL_CFG_USE_CTRL_C
        /* Set callback for Ctrl+C handling */
        lresult = microrl_set_sigint_callback(prl, System_Log_Set_Sigint_CallBack);
    #endif /* MICRORL_CFG_USE_CTRL_C */
#endif /* SERIAL_LOG */

    return lresult;
}

/**
 * \brief           Polling function to process user input from terminal
 * \return          \ref microrlOK on success, member of \ref microrlr_t enumeration otherwise
 */
microrlr_t System_Log_Polling(void)
{
    microrlr_t lresult = microrlOK;
    /* Put received char from stdin to microrl instance */
    char ch = get_char();
    lresult = microrl_processing_input(prl, &ch, 1);
    return lresult;
}

/**
 * \brief           Set callback function for system log command
 * \param[in]       nStructFunctionCallback: Structure contain command name and pointer to callback function
 * \return          true on success, false otherwise
 */
bool System_Log_Set_CallBack(System_Log_CallBack nStructFunctionCallback)
{
    if  (   nStructFunctionCallback.maNameCMD  == "\0" ||
            nStructFunctionCallback.mpFunction == NULL
        )
    {
        LOG_ERROR("Set CallBack With Invalid Argument!");
        return false;
    }
    else
    {
        Microrl_Set_CallBack(nStructFunctionCallback);
    }
    return true;
}

/**
 * \brief           Set prompt string for system log
 * \param[in]       nPromptString: Pointer to prompt string
 * \return          \ref microrlOK on success, member of \ref microrlr_t enumeration otherwise
 */
microrlr_t System_Log_Set_Prompt(const char* nPromptString)
{
    microrlr_t lresult = microrlOK;
    lresult = microrl_set_prompt(prl, nPromptString);
    if(lresult != microrlOK)
    {
        LOG_ERROR("System Log Set Prompt Failed!");
    }
    return lresult;
}
