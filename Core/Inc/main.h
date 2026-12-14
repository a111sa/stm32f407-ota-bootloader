/**
 * @file    Core/Inc/main.h
 * @brief   Global UART handle for the OTA project.
 *
 * The UART handle is shared by bootloader transport and the application.
 */

#ifndef MAIN_H
#define MAIN_H

#include "stm32f4xx_hal.h"

extern UART_HandleTypeDef huart1;

#define LED_GPIO_PORT GPIOA
#define LED_GPIO_PIN  GPIO_PIN_5

#endif /* MAIN_H */
