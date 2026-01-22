/**
 * @file    Middle_adaptor.h
 * @author  Donzel
 * @date    2025-10-14
 * @version 1.0
 * @brief   serial screen middle layer adaptor interface header file
 */

#ifndef SERIAL_SCREEN_ADAPTOR_H
#define SERIAL_SCREEN_ADAPTOR_H
#include "Serial_screen_config.h"
#include "App_adaptor.h"
#include "Middle_normal.h"

/*Middle layer interface*/ 
serial_screen_status_t serial_screen_adaptor_init(const serial_screen_config_t *const cfg);
serial_screen_status_t serial_screen_adaptor_deinit(void);
serial_screen_status_t serial_screen_adaptor_setvalue_hybird(control_t *const self, four_bytes_t value);
serial_screen_status_t serial_screen_adaptor_notify_get_value(control_t *const self);
serial_screen_status_t serial_screen_adaptor_record_set(control_t *const self, uint8_t warning_id, uint32_t time_stamp);
serial_screen_status_t serial_screen_adaptor_record_reset(control_t *const self, uint8_t warning_id, uint32_t time_stamp);
serial_screen_status_t serial_screen_adaptor_set_screen(control_t *const self);

#endif /* SERIAL_SCREEN_ADAPTOR_H */
