/**
 * @file    Middle_adaptor.c
 * @author  Donzel
 * @date    2025-10-14
 * @version 1.0
 * @brief   serial screen middle layer adaptor implementation file
 */

#include "Middle_adaptor.h"

/**
 * @brief  Initialize serial screen adaptor
 * @param  cfg Pointer to serial_screen_config_t structure
 * @retval serial_screen_status_t Initialization status code
 */
serial_screen_status_t serial_screen_adaptor_init(const serial_screen_config_t *const cfg) {
    serial_screen_interfacetype hw_type = SELECTED_HW_TYPE;
    serial_screen_status_t ret = SERIAL_SCREEN_ERR_DRIVER_NOT_READY;

    if (driver_handler[hw_type].init) {
        ret = driver_handler[hw_type].init(cfg);
    }

    return ret;
}

/**
 * @brief  Deinitialize serial screen adaptor
 * @retval serial_screen_status_t Deinitialization status code
 */
serial_screen_status_t serial_screen_adaptor_deinit(void) {
    serial_screen_interfacetype hw_type = SELECTED_HW_TYPE;
    serial_screen_status_t ret = SERIAL_SCREEN_ERR_DRIVER_NOT_READY;

    if (driver_handler[hw_type].deinit) {
        ret = driver_handler[hw_type].deinit();
    }
    return ret;
}


serial_screen_status_t serial_screen_adaptor_setvalue_hybird(control_t *const self, four_bytes_t value)
{
    serial_screen_interfacetype hw_type = SELECTED_HW_TYPE;
    serial_screen_status_t ret = SERIAL_SCREEN_ERR_DRIVER_NOT_READY;

    if (driver_handler[hw_type].setvalue_hybird) {
        ret = driver_handler[hw_type].setvalue_hybird(self, value);
    }
    return ret;
}

serial_screen_status_t serial_screen_adaptor_notify_get_value(control_t *const self)
{
    serial_screen_interfacetype hw_type = SELECTED_HW_TYPE;
    serial_screen_status_t ret = SERIAL_SCREEN_ERR_DRIVER_NOT_READY;

    if (driver_handler[hw_type].notify_get_value) {
        ret = driver_handler[hw_type].notify_get_value(self);
    }
    return ret;
}

serial_screen_status_t serial_screen_adaptor_record_set(control_t *const self, uint8_t warning_id, uint32_t time_stamp)
{
    serial_screen_interfacetype hw_type = SELECTED_HW_TYPE;
    serial_screen_status_t ret = SERIAL_SCREEN_ERR_DRIVER_NOT_READY;

    if (driver_handler[hw_type].record_set) {
        ret = driver_handler[hw_type].record_set(self, warning_id, time_stamp);
    }
    return ret;
}

serial_screen_status_t serial_screen_adaptor_record_reset(control_t *const self, uint8_t warning_id, uint32_t time_stamp)
{
    serial_screen_interfacetype hw_type = SELECTED_HW_TYPE;
    serial_screen_status_t ret = SERIAL_SCREEN_ERR_DRIVER_NOT_READY;

    if (driver_handler[hw_type].record_reset) {
        ret = driver_handler[hw_type].record_reset(self, warning_id, time_stamp);
    }
    return ret;
}

serial_screen_status_t serial_screen_adaptor_set_screen(control_t *const self)
{
    serial_screen_interfacetype hw_type = SELECTED_HW_TYPE;
    serial_screen_status_t ret = SERIAL_SCREEN_ERR_DRIVER_NOT_READY;

    if (driver_handler[hw_type].set_screen) {
        ret = driver_handler[hw_type].set_screen(self);
    }
    return ret;
}
