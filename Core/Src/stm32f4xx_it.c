/**
 * @file    Core/Src/stm32f4xx_it.c
 * @brief   Cortex-M4 interrupt handlers for the OTA project.
 *
 * Only the vectors used by the OTA transport are forwarded to HAL handlers.
 */

#include "main.h"
#include "stm32f4xx_it.h"

void NMI_Handler(void) { }
void HardFault_Handler(void) { while (1) { } }
void MemManage_Handler(void) { while (1) { } }
void BusFault_Handler(void) { while (1) { } }
void UsageFault_Handler(void) { while (1) { } }
void SVC_Handler(void) { }
void DebugMon_Handler(void) { }
void PendSV_Handler(void) { }
void SysTick_Handler(void)
{
    HAL_IncTick();
}

void USART1_IRQHandler(void)
{
    HAL_UART_IRQHandler(&huart1);
}
