#include "hmc5883l_Warpper.h"

#ifdef RASPBERRY_PI_ZERO_2W
#include "define_macro_time.h"

// Delay microseconds
void HMC5883L_DelayUs(uint32_t us)
{
    if (us > 0) 
    {
        Delay_Time_Us(us);
    }
}

// Cấu hình cảm biến HMC5883L
static bool HMC5883L_ConfigByPassMPU6050(bool IsEnable,HMC5883LInfor *hmc) 
{
    if( IsEnable == false )
    {
        return true;
    }

    uint8_t value   = 0x02;
    uint8_t reg     = 0x37; //Thanh ghi MPU6050_RA_INT_PIN_CFG của mpu6050

    // Config bypass mode for mpu6050
    int handle = i2cOpen(1, HMC5883L_MPU6050_ADDR, 0);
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
    
    HMC5883L_DelayUs(100000);
    return true;
}

// Khởi tạo cảm biến HMC5883L
bool HMC5883L_I2C_Init(HMC5883LInfor *hmc) 
{
    // Khởi tạo GPIO nếu cần thiết
    if (gpioInitialise() < 0) 
    {
        // printf("Không thể khởi tạo pigpio\n");
        return false;
    }
    // Set mode bypass in mpu6050
    if( HMC5883L_ConfigByPassMPU6050(HMC5883L_IS_BYPASS_MPU6050_ENABLE,hmc) == false )
    {
        // printf("Lỗi cấu hình bypass MPU6050\n");
        HMC5883L_Close(hmc); // Dọn dẹp nếu thất bại
        return false;
    }
    // Mở kênh I2C (bus 1, địa chỉ 0x1E)
    hmc->handle_hi2c = i2cOpen(1, HMC5883L_ADDRESS, 0);
    if (hmc->handle_hi2c < 0) 
    {
        // printf("Không thể mở kênh I2C\n");
        HMC5883L_Close(hmc); // Dọn dẹp nếu thất bại
        return false;
    }   
    return true;
}

// Ghi một byte vào thanh ghi
static bool HMC5883L_WriteRegister(HMC5883LInfor *hmc, uint8_t reg, uint8_t value) 
{
    if (i2cWriteByteData(hmc->handle_hi2c, reg, value) < 0) 
    {
        // printf("Không thể ghi dữ liệu vào thiết bị I2C\n");
        return false;
    } 
    else 
    {
        // printf("Ghi thành công: Thanh ghi 0x%02X, Giá trị 0x%02X\n", reg_addr, val);
    }
    return true;
}

// Đọc một số byte từ thanh ghi
static bool HMC5883L_ReadRegister(HMC5883LInfor *hmc, uint8_t reg, uint8_t *data, uint8_t length) 
{
    int result = i2cWriteByte(hmc->handle_hi2c, reg); 
    // Đọc nhiều byte từ thiết bị
    result = i2cReadDevice(hmc->handle_hi2c, data, length);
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
    }
    return true;
}

// Giải phóng tài nguyên
void HMC5883L_Close(HMC5883LInfor *hmc) 
{
    i2cClose(hmc->handle_hi2c);
    gpioTerminate();
}

#endif // RASPBERRY_PI_ZERO_2W

#ifdef STM32F446xx

// Delay microseconds
void HMC5883L_DelayUs(uint32_t us)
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

// Cấu hình cảm biến HMC5883L
static bool HMC5883L_ConfigByPassMPU6050(bool IsEnable, HMC5883LInfor *hmc) 
{
    if( IsEnable == false )
    {
        return true;
    }

    // Config bypass mode for mpu6050
    uint8_t value   = HMC5883L_MPU6050_BYPASS_ENABLE;
    uint8_t reg     = HMC5883L_MPU6050_RA_INT_PIN_CFG; //Thanh ghi MPU6050_RA_INT_PIN_CFG của mpu6050

    HAL_StatusTypeDef status = HAL_I2C_Mem_Write(hmc->handle_hi2c, HMC5883L_MPU6050_ADDR, reg, I2C_MEMADD_SIZE_8BIT, &value, 1, HMC5883L_I2C_TIMEOUT);
    if (status != HAL_OK)
    {
        // printf("Failed to ByPass HMC5883L by write I2C device for MPU6050\n");
        return false;
    }
    HMC5883L_DelayUs(100000);

    return true;
}

// Khởi tạo cảm biến HMC5883L
bool HMC5883L_I2C_Init(HMC5883LInfor *hmc) 
{
    hmc->handle_hi2c = POINTER_TO_I2C_HANDLE_HMC5883L;
    if (hmc->handle_hi2c == NULL)
    {
        // printf("I2C handle chưa được khởi tạo\n");
        return false;
    }

    // Set mode bypass in mpu6050
    if( HMC5883L_ConfigByPassMPU6050(HMC5883L_IS_BYPASS_MPU6050_ENABLE,hmc) == false )
    {
        // printf("Lỗi cấu hình bypass MPU6050\n");
        HMC5883L_Close(hmc); // Dọn dẹp nếu thất bại
        return false;
    }
    // Kiểm tra kết nối I2C
    if (HAL_I2C_IsDeviceReady(hmc->handle_hi2c, (HMC5883L_ADDRESS), 3, 100) != HAL_OK)
    {
        // printf("MC5883L không phản hồi trên I2C\n");
        HMC5883L_Close(hmc); // Dọn dẹp nếu thất bại
        return false;
    }

    return true;
}

// Ghi một byte vào thanh ghi
bool HMC5883L_WriteRegister(HMC5883LInfor *hmc, uint8_t reg, uint8_t value) 
{

    HAL_StatusTypeDef status = HAL_I2C_Mem_Write(hmc->handle_hi2c, HMC5883L_ADDRESS, reg, 
                                                  I2C_MEMADD_SIZE_8BIT, &value, 1, HMC5883L_I2C_TIMEOUT);
    if (status != HAL_OK) 
    {
        // printf("Không thể ghi dữ liệu vào thiết bị I2C\n");
        return false;
    }

    return true;
}

// Đọc một số byte từ thanh ghi
bool HMC5883L_ReadRegister(HMC5883LInfor *hmc, uint8_t reg, uint8_t *data, uint8_t length) 
{
    HAL_StatusTypeDef status = HAL_I2C_Mem_Read(hmc->handle_hi2c, HMC5883L_ADDRESS, reg, I2C_MEMADD_SIZE_8BIT, data, length, HMC5883L_I2C_TIMEOUT);
    if (status != HAL_OK)
    {
        // printf("Lỗi đọc I2C tại reg 0x%02X (code %d)\n", reg, status);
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
    }

    HMC5883L_DelayUs(500);
    return true;
}

// Giải phóng tài nguyên
void HMC5883L_Close(HMC5883LInfor *hmc) 
{
    (void)hmc; // Không cần thao tác thêm cho STM32
    return;
}

#endif // STM32F446xx