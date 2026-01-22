/** Header file for screen task module. */

/******************************************************************************


******************************************************************************/

#ifndef __SCREEN_TASK_H__
#define __SCREEN_TASK_H__

/*------------------------------- 头文件 --------------------------------------
*/

/** Macro definitions and constants. */
#define SCREEN_TASK_DEBUG_OUT(format, ...)          printf(format"\r\n", ##__VA_ARGS__)

/*------------------------------ 枚举定义 -------------------------------------
*/
typedef enum
{ 
    SCREEN_OK              = 0,          /** Operation completed successfully. */
    SCREEN_ERROR           = -1,         /** Run-time error without case matched. */
}screen_status_t;

/** Struct definitions. */
typedef struct 
{
    int32_t is_auto_temperature;         /** Auto temperature control flag. */
    int32_t is_auto_pressure;            /** Auto pressure control flag. */
    int32_t is_fan_on;                   /** Fan on/off status. */
    int32_t is_light_on;                 /** Light on/off status. */

    int32_t pressure_low_threshold;      /** Low pressure threshold. */
    int32_t pressure_high_threshold;     /** High pressure threshold. */
    int32_t temperature_low_threshold;   /** Low temperature threshold. */
    int32_t temperature_high_threshold;  /** High temperature threshold. */

    int32_t accelate_root_high_threshold; /** High acceleration root threshold. */
    int32_t humidity_low_threshold;       /** Low humidity threshold. */
    int32_t humidity_high_threshold;      /** High humidity threshold. */

    int32_t screen_sleep_time_min;        /** Screen sleep time in minutes. */
    int32_t code_timeout_min;             /** Code timeout in minutes. */
}screen_data_t;

/*----------------------------- 联合体定义 ------------------------------------
*/

/*---------------------------- 全局变量定义 -----------------------------------
*/

/** Function declarations. */
int8_t screen_thread_init(void);



#endif
