#include "Middle_normal.h"
#include "string.h"
/**
 * @file    Middle_normal.c
 * @author  Donzel
 * @date    2025-10-14
 * @version 1.0
 * @brief   serial screen middle layer driver implementation file
 */

/**
 * @brief  Driver operation table (function pointers for each hardware type)
 */
serial_screen_driver_handler_t driver_handler[SERIAL_SCREEN_IF_TYPE_COUNT] = {0}; 

serial_screen_status_t serial_screen_adaptor_register_driver(serial_screen_interfacetype type,\
                                                 const serial_screen_driver_handler_t *const handler)
{
    if (type >= SERIAL_SCREEN_IF_TYPE_COUNT || !handler || !handler->init ||
        !handler->deinit) {
        return SERICAL_SCREEN_ERR_PARAM_INVALID;
    }

    memcpy(&driver_handler[type], handler, sizeof(serial_screen_driver_handler_t));

    return SERICAL_SCREEN_OK;
}     
