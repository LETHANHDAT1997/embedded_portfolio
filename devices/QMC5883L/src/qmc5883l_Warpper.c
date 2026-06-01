#include "qmc5883l_Warpper.h"
#include "qmc5883l.h"

//################################################### RASPBERRY_PI_ZERO_2W ############################################################
#ifdef RASPBERRY_PI_ZERO_2W
#include <pigpio.h>
#include <unistd.h>
#include "define_macro_time.h"

static bool pigpio_initialized = true;

//###############################################################################################################
void QMC5883l_DelayUs(uint32_t us) 
{
    if (us > 0) 
    {
        Delay_Time_Us(us);
    }
}

//###############################################################################################################
const char* pigpio_error(int error_code) 
{
    switch (error_code) 
    {
        case PI_BAD_HANDLE: return "Handle I2C không hợp lệ";
        case PI_BAD_PARAM: return "Tham số không hợp lệ";
        case PI_I2C_WRITE_FAILED: return "Ghi I2C thất bại";
        default: return "Lỗi không xác định";
    }
}

//###############################################################################################################
bool QMC5883LConfigByPassMPU6050(bool IsEnable,QMC5883LInfor *qmc) 
{
    if( IsEnable == false )
    {
        return true;
    }

    uint8_t value   = 0x02;
    uint8_t reg     = 0x37; //Thanh ghi MPU6050_RA_INT_PIN_CFG của mpu6050

    // Config bypass mode for mpu6050
    int handle = i2cOpen(1, QMC5883L_MPU6050_ADDR, 0);
    if (handle < 0) 
    {
        // printf("Failed ByPass QMC5883L by open I2C device for MPU6050\n");
        return false;
    }

    if (i2cWriteByteData(handle, reg, value) < 0) 
    {
        // printf("Failed to ByPass QMC5883L by write I2C device for MPU6050\n");
        i2cClose(handle);
        return false;
    }
    
    QMC5883l_DelayUs(100000);
    return true;
}

//###############################################################################################################
bool QMC5883L_I2C_Init(QMC5883LInfor *qmc) 
{
    if (gpioInitialise() < 0) 
    {
        pigpio_initialized = false;
        f// printf(stderr, "pigpio initialization failed\n");
        return false;
    }
    pigpio_initialized = true;

    // Set mode bypass in mpu6050
    if( QMC5883LConfigByPassMPU6050(QMC5883L_IS_BYPASS_MPU6050_ENABLE,qmc) == false )
    {
        // printf("Lỗi cấu hình bypass MPU6050\n");
        QMC5883L_SPI_DeInit();
        return false;
    }

    // Open I2C device (bus 1, QMC5883L address)
    qmc->i2c_handle = i2cOpen(1, QMC5883L_ADDRESS, 0);
    if (qmc->i2c_handle < 0) 
    {
        f// printf(stderr, "Failed to open I2C device\n");
        return false;
    }

    return true;
}

bool QMC5883L_SPI_DeInit(QMC5883LInfor *qmc) 
{
    // Close I2C handle
    if (qmc->i2c_handle >= 0) 
    {
        i2cClose(qmc->i2c_handle);
    }

    // Terminate pigpio
    if (pigpio_initialized) 
    {
        gpioTerminate();
        pigpio_initialized = false;
    }
    return true;
}

//###############################################################################################################
bool QMC5883L_WriteRegister(QMC5883LInfor *qmc, uint8_t reg, uint8_t value) 
{
    if (!pigpio_initialized) 
    {
        // printf("Chưa khởi tạo pigpio!\n");
        return false;
    }
    int result = i2cWriteByteData(qmc->i2c_handle, reg, value);
    QMC5883l_DelayUs(1000); // Đợi 1ms
    if (result < 0) 
    {
        // printf("Lỗi ghi vào thanh ghi 0x%02X: %s\n", reg, pigpio_error(result));
        return false;
    }
    return true;
}

//###############################################################################################################
bool QMC5883L_ReadRegister(QMC5883LInfor *qmc, uint8_t reg, uint8_t *data, uint8_t length) 
{
    if (!pigpio_initialized) 
    {
        // printf("Chưa khởi tạo pigpio!\n");
        return false;
    }
    int result = i2cReadI2CBlockData(qmc->i2c_handle, reg, (char *)data, length);
    QMC5883l_DelayUs(1000); // Đợi 1ms
    if (result < 0) 
    {
        // printf("Lỗi đọc thanh ghi 0x%02X: %s\n", reg, pigpio_error(result));
        return false;
    }
    return true;
}

//###############################################################################################################
#endif

//################################################## STM32F446xx #############################################################
#ifdef STM32F446xx

#include "qmc5883l_Warpper.h"
#include "qmc5883l.h"

//###############################################################################################################
void volatile QMC5883l_DelayUs(uint32_t us)
{
    if (us > 0) 
    {
        // Use HAL delay or DWT cycle counter for microsecond delays
        // This is a simple implementation using HAL_Delay for milliseconds
        // For precise microsecond delays, implement DWT-based delay or use TIM
        if (us >= 1000) 
        {
            HAL_Delay(us / 1000);
            us = us % 1000;
        }
        
        // For sub-millisecond delays, use busy-wait with SystemCoreClock
        // This is approximate and depends on optimization level
        uint32_t cycles = (SystemCoreClock / 1000000) * us / 3;
        for (uint32_t volatile i = 0; i < cycles; i++) 
        {
            __NOP();
        }
    }
}

//###############################################################################################################
bool QMC5883LConfigByPassMPU6050(bool IsEnable,QMC5883LInfor *qmc)
{
    if( IsEnable == false )
    {
        return true;
    }

    uint8_t value   = 0x02;
    uint8_t reg     = 0x37; //Thanh ghi MPU6050_RA_INT_PIN_CFG của mpu6050
    HAL_StatusTypeDef status = HAL_I2C_Mem_Write(qmc->i2c_handle, QMC5883L_MPU6050_ADDR, reg, I2C_MEMADD_SIZE_8BIT, &value, 1, 100);
    if (status != HAL_OK)
    {
        // printf("Failed to ByPass QMC5883L by write I2C device for MPU6050\n");
        return false;
    }
    QMC5883l_DelayUs(100000);
    return true;
}

//###############################################################################################################
bool QMC5883L_I2C_Init(QMC5883LInfor *qmc)
{

    /* Gán handle I2C */
    qmc->i2c_handle = POINTER_TO_I2C_HANDLE_QMC5883L;

    /* Cấu hình bypass MPU6050 nếu cần */
    if( QMC5883LConfigByPassMPU6050(QMC5883L_IS_BYPASS_MPU6050_ENABLE,qmc) == false )
    {
        // printf("Failed to config ByPass MPU6050\n");
        return false;
    }

    // Kiểm tra kết nối I2C
    if (HAL_I2C_IsDeviceReady(qmc->i2c_handle, (QMC5883L_ADDRESS << 1), 3, 100) != HAL_OK)
    {
        // printf("QMC5883L không phản hồi trên I2C\n");
        return false;
    }

    // Ghi giá trị mặc định vào thanh ghi reset
    if (!QMC5883L_WriteRegister(qmc, QMC5883L_REG_CONFIG_2, QMC5883L_DEFAULT_RESET_CONFIG_2))
    {
        // printf("Không thể ghi thanh ghi CONFIG_2\n");
        return false;
    }

    QMC5883l_DelayUs(1000);
    return true;
}

//###############################################################################################################
bool QMC5883L_SPI_DeInit(QMC5883LInfor *qmc)
{
    (void)qmc; // Không cần thao tác thêm cho STM32
    return true;
}

//###############################################################################################################
bool QMC5883L_WriteRegister(QMC5883LInfor *qmc, uint8_t reg, uint8_t value)
{
    HAL_StatusTypeDef status;
    /* Ghi 1 byte vào thanh ghi */
    status = HAL_I2C_Mem_Write(qmc->i2c_handle, (QMC5883L_ADDRESS << 1), reg,
                               I2C_MEMADD_SIZE_8BIT, &value, 1, HAL_MAX_DELAY);

    QMC5883l_DelayUs(1000); // đợi 1ms

    if (status != HAL_OK)
    {
        // printf("Lỗi ghi thanh ghi 0x%02X\r\n", reg);
        return false;
    }
    return true;
}

//###############################################################################################################
bool QMC5883L_ReadRegister(QMC5883LInfor *qmc, uint8_t reg, uint8_t *data, uint8_t length)
{
    HAL_StatusTypeDef status;
    /* Đọc nhiều byte từ thanh ghi */
    status = HAL_I2C_Mem_Read(qmc->i2c_handle, (QMC5883L_ADDRESS << 1), reg,
                              I2C_MEMADD_SIZE_8BIT, data, length, HAL_MAX_DELAY);

    QMC5883l_DelayUs(1000); // đợi 1ms

    if (status != HAL_OK)
    {
        // printf("Lỗi đọc thanh ghi 0x%02X\r\n", reg);
        return false;
    }
    return true;
}

#endif // STM32F446xx