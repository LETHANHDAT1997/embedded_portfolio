/**
  ******************************************************************************
  * @file           : dht22.c
  * @brief          : DHT22 sensor driver implementation
  ******************************************************************************
  */

#include "dht22.h"
#include "dht22_Wrapper.h"

/**
  * @brief  Start DHT22 communication sequence
  * @retval None
  */
void DHT22_Start(void)
{
    DHT22_SetPinOutput();                    // Set the pin as output
    DHT22_WritePin(0);                       // Pull the pin low
    DHT22_Delay_us(1200);                    // Wait for > 1ms
    DHT22_WritePin(1);                       // Pull the pin high
    DHT22_Delay_us(20);                      // Wait for 20us
    DHT22_SetPinInput();                     // Set as input
}

/**
  * @brief  Check response from DHT22 sensor
  * @retval Response status (DHT22_OK, DHT22_ERROR, DHT22_TIMEOUT)
  */
uint8_t DHT22_Check_Response(void)
{
    uint8_t response = DHT22_TIMEOUT;
    
    DHT22_SetPinInput();                     // Set as input
    DHT22_Delay_us(40);                      // Wait for 40us
    
    if (!DHT22_ReadPin())                    // If the pin is low
    {
        DHT22_Delay_us(80);                  // Wait for 80us
        
        if (DHT22_ReadPin())                 // If the pin is high, response is ok
            response = DHT22_OK;
        else
            response = DHT22_ERROR;
    }
    
    while (DHT22_ReadPin());                 // Wait for the pin to go low
    
    return response;
}

/**
  * @brief  Read one byte from DHT22 sensor
  * @retval Byte value read from sensor
  */
uint8_t DHT22_Read(void)
{
    uint8_t i, j;
    
    for (j = 0; j < 8; j++)
    {
        while (!DHT22_ReadPin());            // Wait for the pin to go high
        DHT22_Delay_us(40);                  // Wait for 40 us
        
        if (!DHT22_ReadPin())                // If the pin is low
        {
            i &= ~(1 << (7 - j));            // Write 0
        }
        else
        {
            i |= (1 << (7 - j));             // If the pin is high, write 1
        }
        
        while (DHT22_ReadPin());             // Wait for the pin to go low
    }
    
    return i;
}

/**
  * @brief  Read complete data from DHT22 sensor
  * @param  data: Pointer to DHT22_Data_t structure to store results
  * @retval Response status (DHT22_OK or DHT22_ERROR)
  */
uint8_t DHT22_Read_Data(DHT22_Data_t *data)
{
    uint8_t rh_byte1, rh_byte2, temp_byte1, temp_byte2, checksum;
    uint16_t rh_raw, temp_raw;
    
    DHT22_Start();
    data->presence = DHT22_Check_Response();
    
    if (data->presence != DHT22_OK)
    {
        return DHT22_ERROR;
    }
    
    rh_byte1 = DHT22_Read();
    rh_byte2 = DHT22_Read();
    temp_byte1 = DHT22_Read();
    temp_byte2 = DHT22_Read();
    checksum = DHT22_Read();
    
    // Verify checksum
    uint8_t sum = rh_byte1 + rh_byte2 + temp_byte1 + temp_byte2;
    if (sum != checksum)
    {
        return DHT22_ERROR;
    }
    
    // Combine bytes and convert to actual values
    temp_raw = (temp_byte1 << 8) | temp_byte2;
    rh_raw = (rh_byte1 << 8) | rh_byte2;
    
    data->temperature = (float)(temp_raw / 10.0);
    data->humidity = (float)(rh_raw / 10.0);
    
    return DHT22_OK;
}
