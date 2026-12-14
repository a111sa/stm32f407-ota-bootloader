/**
 * @file    Core/Inc/bsp.h
 * @brief   Board support package API shared by bootloader and app.
 *
 * Owns clock, GPIO, UART and interrupt setup for the OTA project.
 */

#ifndef BSP_H
#define BSP_H

#include "main.h"

void BSP_Init(void);

#endif /* BSP_H */
