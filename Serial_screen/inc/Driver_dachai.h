/**
 * @file    Driver_dachai.h
 * @author  Donzel
 * @date    2025-09-25
 * @version 1.0
 * @brief   dachai serial screen driver structure definition header file
 */

#ifndef __DERIVER_DACHAI_H_
#define __DERIVER_DACHAI_H_

#include "egdp_typedef.h"

#include "hmi_driver.h"
#include "Middle_normal.h"

#define DACHAI_DEBUG_OUT(format, ...)          printf(format"\r\n", ##__VA_ARGS__)


int8_t dachai_send_char(uint8_t data);
serial_screen_status_t dachai_register(void);

#endif /* __DERIVER_DACHAI_H_ */
