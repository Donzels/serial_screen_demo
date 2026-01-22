/**
 * @file    App_adaptor.h
 * @author  Donzel
 * @date    2025-10-14
 * @version 1.0
 * @brief   serial screen middle layer driver implementation file
 */

#ifndef __APP_ADAPTOR_H__
#define __APP_ADAPTOR_H__

#include "Middle_adaptor.h"

/* Application layer interface */
serial_screen_status_t serial_screen_init(const serial_screen_config_t *const cfg);
serial_screen_status_t serial_screen_deinit(void);
serial_screen_status_t serial_screen_setvalue_hybird(control_t *const self, four_bytes_t value);
serial_screen_status_t serial_screen_notify_get_value(control_t *const self);
serial_screen_status_t serial_screen_record_set(control_t *const self, uint8_t warning_id, uint32_t time_stamp);
serial_screen_status_t serial_screen_record_reset(control_t *const self, uint8_t warning_id, uint32_t time_stamp);
serial_screen_status_t serial_screen_set_screen(control_t *const self);



#endif //__APP_ADAPTOR_H__
