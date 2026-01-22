/**
 * @file    App_adaptor.c
 * @author  Donzel
 * @date    2025-10-14
 * @version 1.0
 * @brief   serial screen application adaptor implementation file
 */

#include "App_adaptor.h"

/**
  * @brief  Initialize the ARINC adapter
  * @param  cfg: Pointer to the ARINC configuration structure
  * @retval ARINC_Status: Initialization status code
  */
serial_screen_status_t serial_screen_init(const serial_screen_config_t *const cfg) {
    /** Parameter validation */
    if (!cfg || !cfg->p_uart_io_cfg || !cfg->p_list ||
        !cfg->list_num ) {
        return SERICAL_SCREEN_ERR_PARAM_INVALID;
    }
    
    /** Directly call the middle layer initialization */
    return serial_screen_adaptor_init(cfg);
}


/**
  * @brief  Deinitialize the ARINC adapter
  * @retval serial_screen_status_t: Deinitialization status code
  */
serial_screen_status_t serial_screen_deinit(void){

    return serial_screen_adaptor_deinit();
}

serial_screen_status_t serial_screen_setvalue_hybird(control_t *const self, four_bytes_t value)
{
    /** Parameter validation */
    if (!self) {
        return SERICAL_SCREEN_ERR_PARAM_INVALID;
    }
    
    /** Directly call the middle layer initialization */
    return serial_screen_adaptor_setvalue_hybird(self, value);
}

serial_screen_status_t serial_screen_notify_get_value(control_t *const self)
{
    /** Parameter validation */
    if (!self) {
        return SERICAL_SCREEN_ERR_PARAM_INVALID;
    }
    
    /** Directly call the middle layer initialization */
    return serial_screen_adaptor_notify_get_value(self);
}

serial_screen_status_t serial_screen_record_set(control_t *const self, uint8_t warning_id, uint32_t time_stamp)
{
    /** Parameter validation */
    if (!self) {
        return SERICAL_SCREEN_ERR_PARAM_INVALID;
    }
    
    /** Directly call the middle layer initialization */
    return serial_screen_adaptor_record_set(self, warning_id, time_stamp);
}

serial_screen_status_t serial_screen_record_reset(control_t *const self, uint8_t warning_id, uint32_t time_stamp)
{
    /** Parameter validation */
    if (!self) {
        return SERICAL_SCREEN_ERR_PARAM_INVALID;
    }
    
    /** Directly call the middle layer initialization */
    return serial_screen_adaptor_record_reset(self, warning_id, time_stamp);
}

serial_screen_status_t serial_screen_set_screen(control_t *const self)
{
    /** Parameter validation */
    if (!self) {
        return SERICAL_SCREEN_ERR_PARAM_INVALID;
    }
    
    /** Directly call the middle layer initialization */
    return serial_screen_adaptor_set_screen(self);
}


