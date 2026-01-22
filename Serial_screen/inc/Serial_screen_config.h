/**
 * @file    Serial_screen_config.h
 * @author  Donzel
 * @date    2025-10-14
 * @version 1.0
 * @brief   serial screen configuration header file
 */

#ifndef SERIAL_SCREEN_CONFIG_H
#define SERIAL_SCREEN_CONFIG_H

#include <stdio.h>
#include <stdbool.h>
#include "Serial_screen_type.h"

/**
 * @brief  Hardware driver selection
 */
#define USE_DACHAI      1           /**< Enable dachai driver */
#define USE_TAOJINCHI   0            /**< Enable taojinchi driver */

/**
 * @brief  Ensure only one hardware driver is enabled
 */
#if (USE_DACHAI + USE_TAOJINCHI) > 1
    #error "Only one hardware driver can be enabled"
#endif

/**
 * @brief  Define hardware type based on enabled driver
 */
#if USE_DACHAI
    #define SELECTED_HW_TYPE SERIAL_SCREEN_IF_DACHAI
#elif USE_TAOJINCHI
    #define SELECTED_HW_TYPE SERIAL_SCREEN_IF_TAOJINCHI
#endif

#endif /* SERIAL_SCREEN_CONFIG_H */
