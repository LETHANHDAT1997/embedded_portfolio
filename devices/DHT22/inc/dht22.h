/**
  ******************************************************************************
  * @file           : dht22.h
  * @brief          : DHT22 sensor driver header file
  ******************************************************************************
  */

#ifndef DHT22_H
#define DHT22_H

#include <stdint.h>

/* DHT22 Response Status */
#define DHT22_OK       1
#define DHT22_ERROR   -1
#define DHT22_TIMEOUT  0

/* DHT22 Data Structure */
typedef struct 
{
    float temperature;
    float humidity;
    uint8_t presence;
} DHT22_Data_t;

/* DHT22 Function Prototypes */
void DHT22_Start(void);
uint8_t DHT22_Check_Response(void);
uint8_t DHT22_Read(void);
uint8_t DHT22_Read_Data(DHT22_Data_t *data);

#endif /* DHT22_H */
