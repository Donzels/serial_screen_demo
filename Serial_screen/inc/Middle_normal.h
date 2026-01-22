/**
 * @file    Middle_normal.h
 * @author  Donzel
 * @date    2025-10-14
 * @version 1.0
 * @brief   serial screen middle layer driver interface header file
 */

#ifndef SERIAL_SCREEN_NORMAL_H
#define SERIAL_SCREEN_NORMAL_H

#include "Serial_screen_config.h"

/** Hardware driver operation function pointer structure */
typedef struct serial_screen_driver_handler{
    serial_screen_status_t (*init)(const serial_screen_config_t *const config);
    serial_screen_status_t (*deinit)(void); 
    serial_screen_status_t (*setvalue_hybird)(control_t *const self, four_bytes_t value);
    serial_screen_status_t (*notify_get_value)(control_t *const self);
    serial_screen_status_t (*record_set)(control_t *const self, uint8_t warning_id, uint32_t time_stamp);
    serial_screen_status_t (*record_reset)(control_t *const self, uint8_t warning_id, uint32_t time_stamp);
    serial_screen_status_t (*set_screen)(control_t *const self);
} serial_screen_driver_handler_t;

/** Hardware driver operation function pointer array */
extern serial_screen_driver_handler_t driver_handler[SERIAL_SCREEN_IF_TYPE_COUNT];

serial_screen_status_t serial_screen_adaptor_register_driver(serial_screen_interfacetype type,\
                                                 const serial_screen_driver_handler_t *const handler);


#endif /* SERIAL_SCREEN_NORMAL_H */
