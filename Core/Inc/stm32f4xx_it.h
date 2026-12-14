/**
 * @file    Core/Inc/stm32f4xx_it.h
 * @brief   Interrupt handler declarations for the OTA project.
 *
 * System exceptions are handled by the HAL/CMSIS startup code.
 */

#ifndef STM32F4XX_IT_H
#define STM32F4XX_IT_H

void NMI_Handler(void);
void HardFault_Handler(void);
void MemManage_Handler(void);
void BusFault_Handler(void);
void UsageFault_Handler(void);
void SVC_Handler(void);
void DebugMon_Handler(void);
void PendSV_Handler(void);
void SysTick_Handler(void);
void USART1_IRQHandler(void);

#endif /* STM32F4XX_IT_H */
