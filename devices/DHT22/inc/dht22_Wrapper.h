/**
  ******************************************************************************
  * @file           : dht22_Wrapper.h
  * @brief          : DHT22 hardware wrapper header for STM32
  ******************************************************************************
  */

#ifndef DHT22_WRAPPER_H
#define DHT22_WRAPPER_H

#include <stdint.h>
#include "platform_support.h"

/* DHT22 Pin Configuration */
#define DHT22_PORT GPIOA
#define DHT22_PIN  GPIO_PIN_1

/* Hardware Wrapper Function Prototypes */
void DHT22_SetPinOutput(void);
void DHT22_SetPinInput(void);
void DHT22_WritePin(uint8_t state);
uint8_t DHT22_ReadPin(void);
void DHT22_Delay_us(uint16_t time);

#endif /* DHT22_WRAPPER_H */
