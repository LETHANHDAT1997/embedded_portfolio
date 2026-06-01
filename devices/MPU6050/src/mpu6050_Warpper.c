#include "mpu6050.h"

//################################################### RASPBERRY_PI_ZERO_2W ############################################################
#ifdef RASPBERRY_PI_ZERO_2W

// Delay microseconds
void MPU6050_DelayUs(uint32_t us)
{
    if (us > 0) 
    {
        Delay_Time_Us(us);
    }
}

// Khởi tạo I2C protocal cho MPU6050
bool MPU6050_I2C_Init(Mpu6050Infor *mpu6050) 
{
    mpu6050->i2c_handle = i2cOpen(1, MPU6050_ADDR, 0);
    if (mpu6050->i2c_handle < 0) 
    {
        // printf("Không thể mở kênh I2C\n");
        gpioTerminate();
        return false;
    }
    else
    {
        // printf("Kênh I2C cho MPU6050 đã được mở thành công\n");
    }

    return true;
}

// Ghi một byte vào MPU6050
bool MPU6050_Writebyte(Mpu6050Infor *mpu6050, uint8_t reg_addr, uint8_t val)
{
    if (i2cWriteByteData(mpu6050->i2c_handle, reg_addr, val) < 0) 
    {
        // printf("Không thể ghi dữ liệu vào thiết bị I2C\n");
        return false;
    } else 
    {
        // printf("Ghi thành công: Thanh ghi 0x%02X, Giá trị 0x%02X\n", reg_addr, val);
        return true;
    }
}

// Ghi nhiều byte vào MPU6050
bool MPU6050_Readbyte(Mpu6050Infor *mpu6050, uint8_t reg_addr, uint8_t* data)
{
    *data = i2cReadByteData(mpu6050->i2c_handle, reg_addr);
    if (*data < 0) 
    {
        // printf("Không thể đọc dữ liệu từ thiết bị I2C\n");
        return false;
    } else 
    {
        // printf("Đọc thành công: Thanh ghi 0x%02X, Giá trị 0x%02X\n", reg_addr, *data);
        return true;
    }
}

// Đọc nhiều byte từ MPU6050
bool MPU6050_Readbytes(Mpu6050Infor *mpu6050, uint8_t reg_addr, uint8_t len, uint8_t* data)
{
    int result = i2cWriteByte(mpu6050->i2c_handle, reg_addr); 
    result = i2cReadDevice(mpu6050->i2c_handle, data, len);
    if (result < 0) 
    {
        // printf("Đọc dữ liệu thất bại\n");
        return false;
    } 
    else 
    {
        /*
            // printf("Dữ liệu đọc: ");
            for (int i = 0; i < len; i++) 
            {
                // printf("0x%X ", data[i]);
            }
            // printf("\n");
        */
       return true;
    }
}

// Đóng kết nối I2C và giải phóng tài nguyên
void MPU6050_Close(Mpu6050Infor *mpu6050) 
{
    i2cClose(mpu6050->i2c_handle);
    gpioTerminate();
}

#endif

//################################################## STM32F446xx #############################################################
#ifdef STM32F446xx

// Delay microseconds
void volatile MPU6050_DelayUs(uint32_t us)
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
        for (uint32_t i = 0; i < cycles; i++) 
        {
            __NOP();
        }
    }
}

// Khởi tạo I2C protocal cho MPU6050
bool MPU6050_I2C_Init(Mpu6050Infor *mpu6050) 
{
    mpu6050->i2c_handle = POINTER_TO_I2C_HANDLE_MPU6050;
    if (mpu6050->i2c_handle == NULL)
    {
        // printf("I2C handle chưa được khởi tạo\n");
        return false;
    }
    else
    {
    }

    return true;
}

// Ghi một byte vào MPU6050
bool MPU6050_Writebyte(Mpu6050Infor *mpu6050, uint8_t reg_addr, uint8_t val)
{
    HAL_StatusTypeDef status = HAL_I2C_Mem_Write(mpu6050->i2c_handle, MPU6050_ADDR, reg_addr, 
                                                  I2C_MEMADD_SIZE_8BIT, &val, 1, MPU6050_I2C_TIMEOUT);
    if (status != HAL_OK) 
    {
        // printf("Không thể ghi dữ liệu vào thiết bị I2C\n");
        return false;
    } 
    else 
    {
        // printf("Ghi thành công: Thanh ghi 0x%02X, Giá trị 0x%02X\n", reg_addr, val);
        return true;
    }
}

// Đọc một byte từ MPU6050
bool MPU6050_Readbyte(Mpu6050Infor *mpu6050, uint8_t reg_addr, uint8_t* data)
{
    HAL_StatusTypeDef status = HAL_I2C_Mem_Read(mpu6050->i2c_handle, MPU6050_ADDR, reg_addr, 
                                                 I2C_MEMADD_SIZE_8BIT, data, 1, MPU6050_I2C_TIMEOUT);
    if (status != HAL_OK) 
    {
        // printf("Không thể đọc dữ liệu từ thiết bị I2C\n");
        return false;
    } 
    else 
    {
        // printf("Đọc thành công: Thanh ghi 0x%02X, Giá trị 0x%02X\n", reg_addr, *data);
        return true;
    }
}

// Đọc nhiều byte từ MPU6050
bool MPU6050_Readbytes(Mpu6050Infor *mpu6050, uint8_t reg_addr, uint8_t len, uint8_t* data)
{
    HAL_StatusTypeDef status = HAL_I2C_Mem_Read(mpu6050->i2c_handle, MPU6050_ADDR, reg_addr, 
                                                 I2C_MEMADD_SIZE_8BIT, data, len, MPU6050_I2C_TIMEOUT);
    if (status != HAL_OK) 
    {
        // printf("Đọc dữ liệu thất bại\n");
        return false;
    } 
    else 
    {
        /*
            // printf("Dữ liệu đọc: ");
            for (int i = 0; i < len; i++) 
            {
                // printf("0x%X ", data[i]);
            }
            // printf("\n");
        */
       return true;
    }
}

// Đóng kết nối I2C và giải phóng tài nguyên
void MPU6050_Close(Mpu6050Infor *mpu6050) 
{
    // For STM32 HAL, we typically don't close the I2C handle here
    // as it's managed by the HAL initialization code
    // Just set the pointer to NULL to indicate it's not active
    mpu6050->i2c_handle = NULL;
}

#endif