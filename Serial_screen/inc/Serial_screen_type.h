/**
 * @file    Serical_screen_type.h
 * @author  Donzel
 * @date    2025-10-14
 * @version 1.0
 * @brief   serial screen type definitions header file
 */

#ifndef SERICAL_SCREEN_TYPE_H
#define SERICAL_SCREEN_TYPE_H

#include <stdint.h>
#include "Driver_usart.h"

/** serial screen communication status codes */
typedef enum
{
    SERICAL_SCREEN_OK = 0,
    SERICAL_SCREEN_ERR_PARAM_INVALID,
    SERIAL_SCREEN_ERR_DRIVER_NOT_READY,
    SERICAL_SCREEN_ERR_REPEAT_OPERATE
}serial_screen_status_t;

/** Hardware interface type enumeration */
typedef enum
{
    SERIAL_SCREEN_IF_DACHAI = 0,
    SERIAL_SCREEN_IF_TAOJINCHI  = 1,/* Add new hardware here */
    SERIAL_SCREEN_IF_TYPE_COUNT
}serial_screen_interfacetype;

typedef union {
    int32_t i;    
    float f;  
    char *string;  
    void *p;
}four_bytes_t; 

typedef enum
{
    S32 = 0,
    FLOAT,
    STRING,
    POINT
}data_type_t;

typedef enum 
{
    TEXT = 0,
    BUTTON, 
    RTC_T,
    INTERFACE_T,
    CUSTOM       
}control_type_t;

typedef void (*pf_control_cb_t)(char *const name, four_bytes_t four_bytes);

typedef struct 
{
    char *const name;
    uint8_t screen_id;
    uint8_t control_id;    
    data_type_t data_type;
    uint32_t count;
    control_type_t  control_type;
    pf_control_cb_t pf_control_cb;
}control_t;

typedef struct 
{
    uint8_t year;
    uint8_t month;
    uint8_t week;
    uint8_t day;
    uint8_t hour;
    uint8_t minute;
    uint8_t second;
}rtc_t;//BCD

/**
 * @brief serial screen configuration structure
 */
typedef struct
{
    uart_io_cfg_t *p_uart_io_cfg;
    uint32_t baud_rate;
    control_t *const p_list;
    uint8_t list_num;
}serial_screen_config_t;




#endif /* SERICAL_SCREEN_TYPE_H */
