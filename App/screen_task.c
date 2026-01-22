/** Implementation file for screen task module. */

/******************************************************************************


******************************************************************************/

/** Header includes. */
#include "screen_task.h"
#include "FreeRTOS.h"
#include "task.h"
#include "Yk_Task.h"
#include "fatfs_wapper.h"
#include "App_adaptor.h"
#include "app_env_dev_handler.h"
#include "Driver_dachai.h"

/** Macro definitions and constants. */
#define SCREEN_DATA_PATH "0:/screen_data.bin"
#define SCREEN_RECORD_PATH "0:/record_data.txt"
#define RECODE_STORAGE_SIZE_HOUR 8192   /** 128*64, 60 min(4 reserved). */
#define RECODE_STORAGE_SIZE_MAX 2359296 /** 128*64*24*12, 10 day(2 reserved). */

#define ASSERT(EXPR)                                                              \
    if (!(EXPR))                                                                  \
    {                                                                             \
        SCREEN_TASK_DEBUG_OUT("ASSERTION FAILED: %s:%d\r\n", __FILE__, __LINE__); \
        return -1;                                                                \
    }

#define DUMMY_ID 0xFF

#define WARNNING_INDEX 0
#define RTC_INDEX 1
#define WARNNING_INTERFACE_INDEX 2

/** Enum for dynamic data ranking/indexing. */
typedef enum
{
    DY_TEMPERATURE = 0, /**< Index for temperature data. */
    DY_HUMIDITY,        /**< Index for humidity data. */
    DY_PRESSURE,        /**< Index for atmospheric pressure data. */
    DY_ACCELERATE_ROOT, /**< Index for acceleration vector magnitude (root sum squared). */

    DYNAMIC_DATA_CNT, /**< Total count of dynamic data types, used for array sizing and loops. */
} dy_rank_t;

/** Enum for warning numbers. */
typedef enum
{
    HIGH_TEMPERATURE = 0, /** High temperature warning. */
    LOW_TEMPERATURE,      /** Low temperature warning. */
    HIGH_PRESSURE,        /** High pressure warning. */
    LOW_PRESSURE,         /** Low pressure warning. */
    HIGH_ACCELERATION,    /** High acceleration warning. */
    HIGH_HUMIDITY,        /** High humidity warning. */
    LOW_HUMIDITY,         /** Low humidity warning. */

    DUMMY_MARK /** Dummy marker. */
} warning_num_t;

/** Struct for threshold warnings. */
typedef struct
{
    int32_t warning_data;      /** Warning data value. */
    warning_num_t warning_num; /** Warning number. */
} threshold_warning_t;

/** Struct for record data. */
typedef struct
{
    bool is_cpl;             /** Complete flag. */
    float temperatur;        /** Temperature value. */
    float humidity;          /** Humidity value. */
    int32_t pressure;        /** Pressure value. */
    float acceleration_root; /** Acceleration root value. */
    rtc_t *time;             /** Pointer to RTC time. */
} record_data_t;

/** Struct for record buffer. */
typedef struct
{
    uint32_t index;                                /** Buffer index. */
    uint8_t storage_buf[RECODE_STORAGE_SIZE_HOUR]; /** Storage buffer. */
} record_buf_t;

/** Global variables. */
static TaskHandle_t screen_task_handle = NULL;

static rtc_t g_cur_time = {0};
static record_data_t g_record =
    {
        .time = &g_cur_time};

static record_buf_t g_record_buf = {0};

/** Control functions. */
/**
 * Control light on/off.
 * @param on_off Light state.
 */
void ctl_light(bool on_off)
{
    SCREEN_TASK_DEBUG_OUT("light[%d]", on_off);
}
/**
 * Control fan on/off.
 * @param on_off Fan state.
 */
void ctl_fan(bool on_off)
{
    SCREEN_TASK_DEBUG_OUT("fan[%d]", on_off);
}
/**
 * Control electrical switch.
 * @param in_out Switch direction.
 * @param on_off Switch state.
 */
void ctl_ele_switch(bool in_out, bool on_off)
{
    SCREEN_TASK_DEBUG_OUT("[%d]switch[%d]", in_out, on_off);
}
/**
 * Control air conditioner.
 * @param cold_hot Mode.
 * @param on_off State.
 */
void ctl_air_conditoner(bool cold_hot, bool on_off)
{
    SCREEN_TASK_DEBUG_OUT("[%d]switch[%d]", cold_hot, on_off);
}

/** Callback functions. */
static void data_control_cb(char *const name, four_bytes_t four_bytes);
static void dynamic_data_control_cb(char *const name, four_bytes_t four_bytes);

/**
 * Light control callback.
 * @param name Control name.
 * @param four_bytes Data.
 */
static void light_cb(char *const name, four_bytes_t four_bytes)
{
    bool on_off = four_bytes.i > 0 ? 1 : 0;
    ctl_light(on_off);
    data_control_cb(name, four_bytes);
}
/**
 * Fan control callback.
 * @param name Control name.
 * @param four_bytes Data.
 */
static void fan_cb(char *const name, four_bytes_t four_bytes)
{
    bool on_off = four_bytes.i > 0 ? 1 : 0;
    ctl_fan(on_off);
    data_control_cb(name, four_bytes);
}
/**
 * Electrical switch callback.
 * @param name Control name.
 * @param four_bytes Data.
 */
static void ele_switch_cb(char *const name, four_bytes_t four_bytes)
{
    bool in_out = 0 == strcmp(name, "switch_in") ? 0 : 1;
    bool on_off = four_bytes.i > 0 ? 1 : 0;
    ctl_ele_switch(in_out, on_off);
}
/**
 * Air conditioner callback.
 * @param name Control name.
 * @param four_bytes Data.
 */
static void air_conditoner_cb(char *const name, four_bytes_t four_bytes)
{
    bool cold_hot = 0 == strcmp(name, "air_cold") ? 0 : 1;
    bool on_off = four_bytes.i > 0 ? 1 : 0;
    ctl_air_conditoner(cold_hot, on_off);
}

/**
 * RTC callback.
 * @param name Control name.
 * @param four_bytes Data.
 */
static void rtc_cb(char *const name, four_bytes_t four_bytes)
{
    /** Copy RTC time. */
    memcpy(&g_cur_time, four_bytes.p, sizeof(rtc_t));
    static int8_t hour = -1;
    static int8_t minute = -1;
    int8_t ret;
    (void)ret;
    char time_string[48] = {0};
    sprintf(time_string, "time = 20%02x-%02x-%02x, %02x:%02x:%02x.\r\n", g_cur_time.year, g_cur_time.month, g_cur_time.day,
            g_cur_time.hour, g_cur_time.minute, g_cur_time.second);
    if (1 == g_record.is_cpl)
    {
        g_record.is_cpl = 0;
        if ((minute != g_cur_time.minute)) /** Fill record to buffer per minute. */
        {
            minute = (int8_t)g_cur_time.minute;
            char record_string[128] = {0};
            sprintf(record_string, "temperature=%.2f, humidity=%.2f, pressure=%d, acceleration_root=%.2f. ",
                    g_record.temperatur, g_record.humidity, g_record.pressure, g_record.acceleration_root);
            strcat(record_string, time_string);
            // SCREEN_TASK_DEBUG_OUT("%s",record_string);
            if (g_record_buf.index >= RECODE_STORAGE_SIZE_HOUR || 0 != (g_record_buf.index % 128))
            {
                SCREEN_TASK_DEBUG_OUT("fatal err index=%d", g_record_buf.index);
                memset(g_record_buf.storage_buf, 0, RECODE_STORAGE_SIZE_HOUR);
                g_record_buf.index = 0;
                return;
            }
            memcpy(g_record_buf.storage_buf + g_record_buf.index, record_string, sizeof(record_string));
            g_record_buf.index = (g_record_buf.index + 128) % RECODE_STORAGE_SIZE_HOUR;
        }
        if ((hour != g_cur_time.hour)) /** Save record per hour. */
        {
            hour = (int8_t)g_cur_time.hour;
            uint32_t file_size = 0;
            ret = get_file_size(SCREEN_RECORD_PATH, &file_size);
            SCREEN_TASK_DEBUG_OUT("file_size=%d", file_size);
            file_size %= RECODE_STORAGE_SIZE_MAX; /** Scrolling flush. */
            ret = write_file(SCREEN_RECORD_PATH, file_size, g_record_buf.storage_buf,
                             g_record_buf.index);
            if (0 != ret)
            {
                SCREEN_TASK_DEBUG_OUT("[ERR]write file fail");
            }
            SCREEN_TASK_DEBUG_OUT("index=%d, cnt=%d", g_record_buf.index, g_record_buf.index / 128);
            for (uint8_t i = 0; i < g_record_buf.index / 128 + 1; i++)
            {
                SCREEN_TASK_DEBUG_OUT("%s", &g_record_buf.storage_buf[128 * i]);
            }
            ret = get_file_size(SCREEN_RECORD_PATH, &file_size);
            SCREEN_TASK_DEBUG_OUT("file_size2=%d", file_size);
            memset(g_record_buf.storage_buf, 0, RECODE_STORAGE_SIZE_HOUR);
            g_record_buf.index = 0;
        }
    }
    // SCREEN_TASK_DEBUG_OUT("%s",time_string);
}

/** Control list. */
static control_t control_list[] =
    {
        {"warning_record", 7, 1, S32, 0, CUSTOM, NULL},

        {"RTC", DUMMY_ID, DUMMY_ID, S32, 0, RTC_T, rtc_cb},

        {"warning_interface", 7, DUMMY_ID, S32, 0, INTERFACE_T, NULL},

        {"data_start", DUMMY_ID, DUMMY_ID, S32, 0, TEXT, NULL},

        {"is_auto_temperature", 0, 29, S32, 0, BUTTON, data_control_cb},
        {"is_auto_pressure", 0, 34, S32, 0, BUTTON, data_control_cb},
        {"is_fan_on", 0, 40, S32, 0, BUTTON, fan_cb},
        {"is_light_on", 0, 38, S32, 0, BUTTON, light_cb},

        {"pressure_low_threshold", 0, 27, S32, 0, TEXT, data_control_cb},
        {"pressure_high_threshold", 0, 28, S32, 0, TEXT, data_control_cb},
        {"temperature_low_threshold", 0, 25, S32, 0, TEXT, data_control_cb},
        {"temperature_high_threshold", 0, 22, S32, 0, TEXT, data_control_cb},

        {"accelate_root_high_threshold", 1, 11, S32, 0, TEXT, data_control_cb},
        {"humidity_low_threshold", 1, 25, S32, 0, TEXT, data_control_cb},
        {"humidity_high_threshold", 1, 3, S32, 0, TEXT, data_control_cb},

        {"screen_sleep_time_min", 1, 21, S32, 0, TEXT, data_control_cb},
        {"code_timeout_min", 1, 24, S32, 0, TEXT, data_control_cb},

        {"data_end", DUMMY_ID, DUMMY_ID, S32, 0, TEXT, NULL},

        {"dynamic_data_start", DUMMY_ID, DUMMY_ID, S32, 0, TEXT, NULL},

        {"temperature", 0, 2, FLOAT, 0, TEXT, dynamic_data_control_cb},
        {"humidity", 0, 1, FLOAT, 0, TEXT, dynamic_data_control_cb},
        {"pressure", 0, 3, S32, 0, TEXT, dynamic_data_control_cb},
        {"accelerate_root", 0, 7, FLOAT, 0, TEXT, dynamic_data_control_cb},

        {"dynamic_data_end", DUMMY_ID, DUMMY_ID, S32, 0, TEXT, NULL},

        {"dynamic_string_start", DUMMY_ID, DUMMY_ID, S32, 0, TEXT, NULL},

        {"temperature_s", 0, 2, STRING, 0, TEXT, NULL},
        {"humidity_s", 0, 1, STRING, 0, TEXT, NULL},
        {"pressure_s", 0, 3, STRING, 0, TEXT, NULL},
        {"accelerate_root_s", 0, 7, STRING, 0, TEXT, NULL},

        {"dynamic_string_end", DUMMY_ID, DUMMY_ID, S32, 0, TEXT, NULL},

        {"switch_in", 8, 40, S32, 0, BUTTON, ele_switch_cb},
        {"switch_out", 8, 38, S32, 0, BUTTON, ele_switch_cb},
        {"air_cold", 8, 4, S32, 0, BUTTON, air_conditoner_cb},
        {"air_hot", 8, 2, S32, 0, BUTTON, air_conditoner_cb},

};

/** Default screen data. */
static screen_data_t screen_data_default =
    {
        .is_auto_temperature = 1,
        .is_auto_pressure = 1,
        .is_fan_on = 0,
        .is_light_on = 0,

        .pressure_low_threshold = 2000,
        .pressure_high_threshold = 3500,
        .temperature_low_threshold = 15,
        .temperature_high_threshold = 25,

        .accelate_root_high_threshold = 5,
        .humidity_low_threshold = 30,
        .humidity_high_threshold = 70,

        .screen_sleep_time_min = 1,
        .code_timeout_min = 5,
};

/** Current screen data. */
static screen_data_t g_cur_screen_data = {0};

/** Data start to end count. */
static uint8_t g_data_start_2_end = 0;

/** Function definitions. */

/**
 * Update screen data.
 * @param name Control name.
 * @param four_bytes Data.
 * @return Status.
 */
static int8_t update_screen_data(char *const name, four_bytes_t four_bytes)
{
    int8_t ret;
    int8_t start_index = -1;
    for (uint8_t i = 0; i < ARRAY_SIZE(control_list); i++)
    {
        if (0 == strcmp("data_start", control_list[i].name))
            start_index = i;
        if (-1 == start_index)
            continue;
        for (uint8_t j = 0; j < g_data_start_2_end - 1; j++)
        {
            if (0 == strcmp(name, control_list[i + 1 + j].name))
            {
                *((int32_t *)&g_cur_screen_data + j) = four_bytes.i;
                ret = write_file(SCREEN_DATA_PATH, 0, (uint8_t *)&g_cur_screen_data, sizeof(screen_data_t));
                if (0 != ret)
                {
                    ASSERT(0);
                }
            }
        }
        break;
    }
    return 0;
}

/**
 * Data control callback.
 * @param name Control name.
 * @param four_bytes Data.
 */
static void data_control_cb(char *const name, four_bytes_t four_bytes)
{
    update_screen_data(name, four_bytes);
}

#if 1
/** NULL means not use, just support low_threshold and high_threshold with same data type. Return 1 means warning set. */
/**
 * Float threshold warning.
 * @param actual_value Actual value.
 * @param name Name.
 * @param p_high_threshold High threshold.
 * @param p_low_threshold Low threshold.
 * @return Warning status.
 */
static int8_t float_threshold_warning(float actual_value, char *const name,
                                      threshold_warning_t *const p_high_threshold, threshold_warning_t *const p_low_threshold)
{
    if ((!p_high_threshold && !p_low_threshold))
    {
        ASSERT(0);
    }
    int32_t high_threshold, low_threshold;
    uint8_t high_threshold_index, low_threshold_index;
    serial_screen_status_t seri_ret;
    char record_string[128] = {0};
    char time_string[48] = {0};
    bool if_record_high = 0;
    bool if_record_low = 0;
    int8_t ret;
    (void)ret;
    if (p_high_threshold && DUMMY_MARK != p_high_threshold->warning_num)
    {
        high_threshold = p_high_threshold->warning_data;
        high_threshold_index = p_high_threshold->warning_num;
        if (actual_value >= high_threshold)
        {
            seri_ret = serial_screen_record_set(&control_list[WARNNING_INDEX], high_threshold_index, 0);
            if (SERICAL_SCREEN_OK == seri_ret)
            {
                sprintf(record_string, "[Warning on high threshold]%s is %.2f higher than %d. ",
                        name, actual_value, high_threshold);
                if_record_high = 1;
            }
        }
        else if (actual_value <= high_threshold - 1)
        {
            seri_ret = serial_screen_record_reset(&control_list[WARNNING_INDEX], high_threshold_index, 0);
            if (SERICAL_SCREEN_OK == seri_ret)
            {
                sprintf(record_string, "[Warning off high threshold]%s is %.2f lower than %d. ",
                        name, actual_value, high_threshold);
                if_record_high = 1;
            }
        }
        if (1 == if_record_high)
        {
            sprintf(time_string, "time = 20%02x-%02x-%02x, %02x:%02x:%02x.\r\n", g_cur_time.year, g_cur_time.month, g_cur_time.day,
                    g_cur_time.hour, g_cur_time.minute, g_cur_time.second);
            strcat(record_string, time_string);
            uint32_t file_size = 0;
            ret = get_file_size(SCREEN_RECORD_PATH, &file_size);
            ret = write_file(SCREEN_RECORD_PATH, file_size, (uint8_t *)record_string, sizeof(record_string));
            SCREEN_TASK_DEBUG_OUT("%s", record_string);
        }
    }
    if (p_low_threshold && DUMMY_MARK != p_low_threshold->warning_num)
    {
        low_threshold = p_low_threshold->warning_data;
        low_threshold_index = p_low_threshold->warning_num;
        if (actual_value <= low_threshold)
        {
            seri_ret = serial_screen_record_set(&control_list[WARNNING_INDEX], low_threshold_index, 0);
            if (SERICAL_SCREEN_OK == seri_ret)
            {
                sprintf(record_string, "[Warning on low threshold]%s is %.2f lower than %d. ",
                        name, actual_value, high_threshold);
                if (1 == if_record_high)
                    memset(record_string, 0, sizeof(record_string));
                if_record_low = 1;
            }
        }
        else if (actual_value >= low_threshold + 1)
        {
            seri_ret = serial_screen_record_reset(&control_list[WARNNING_INDEX], low_threshold_index, 0);
            if (SERICAL_SCREEN_OK == seri_ret)
            {
                sprintf(record_string, "[Warning off low threshold]%s is %.2f higher than %d. ",
                        name, actual_value, high_threshold);
                if (1 == if_record_high)
                    memset(record_string, 0, sizeof(record_string));
                if_record_low = 1;
            }
        }
        if (1 == if_record_low)
        {
            sprintf(time_string, "time = 20%02x-%02x-%02x, %02x:%02x:%02x.\r\n", g_cur_time.year, g_cur_time.month, g_cur_time.day,
                    g_cur_time.hour, g_cur_time.minute, g_cur_time.second);
            strcat(record_string, time_string);
            uint32_t file_size = 0;
            ret = get_file_size(SCREEN_RECORD_PATH, &file_size);
            ret = write_file(SCREEN_RECORD_PATH, file_size, (uint8_t *)record_string, sizeof(record_string));
            SCREEN_TASK_DEBUG_OUT("%s", record_string);
        }
    }
    if (if_record_high || if_record_low)
    {
        return 1;
    }
    return 0;
}
#endif

/** Return 1 means warning set. */
/**
 * Int32 threshold warning.
 * @param actual_value Actual value.
 * @param name Name.
 * @param p_high_threshold High threshold.
 * @param p_low_threshold Low threshold.
 * @return Warning status.
 */
static int8_t int32_t_threshold_warning(int32_t actual_value, char *const name,
                                        threshold_warning_t *const p_high_threshold, threshold_warning_t *const p_low_threshold)
{
    if ((!p_high_threshold && !p_low_threshold))
    {
        ASSERT(0);
    }
    int32_t high_threshold, low_threshold;
    uint8_t high_threshold_index, low_threshold_index;
    serial_screen_status_t seri_ret;
    char record_string[128] = {0};
    char time_string[48] = {0};
    bool if_record_high = 0;
    bool if_record_low = 0;
    int8_t ret;
    (void)ret;
    if (p_high_threshold && DUMMY_MARK != p_high_threshold->warning_num)
    {
        high_threshold = p_high_threshold->warning_data;
        high_threshold_index = p_high_threshold->warning_num;
        if (actual_value >= high_threshold)
        {
            seri_ret = serial_screen_record_set(&control_list[WARNNING_INDEX], high_threshold_index, 0);
            if (SERICAL_SCREEN_OK == seri_ret)
            {
                sprintf(record_string, "[Warning on high threshold]%s is %d higher than %d. ",
                        name, actual_value, high_threshold);
                if_record_high = 1;
            }
        }
        else if (actual_value <= high_threshold - 1)
        {
            seri_ret = serial_screen_record_reset(&control_list[WARNNING_INDEX], high_threshold_index, 0);
            if (SERICAL_SCREEN_OK == seri_ret)
            {
                sprintf(record_string, "[Warning off high threshold]%s is %d lower than %d. ",
                        name, actual_value, high_threshold);
                if_record_high = 1;
            }
        }
        if (1 == if_record_high)
        {
            sprintf(time_string, "time = 20%02x-%02x-%02x, %02x:%02x:%02x.\r\n", g_cur_time.year, g_cur_time.month, g_cur_time.day,
                    g_cur_time.hour, g_cur_time.minute, g_cur_time.second);
            strcat(record_string, time_string);
            uint32_t file_size = 0;
            ret = get_file_size(SCREEN_RECORD_PATH, &file_size);
            ret = write_file(SCREEN_RECORD_PATH, file_size, (uint8_t *)record_string, sizeof(record_string));
            SCREEN_TASK_DEBUG_OUT("%s", record_string);
        }
    }
    if (p_low_threshold && DUMMY_MARK != p_low_threshold->warning_num)
    {
        low_threshold = p_low_threshold->warning_data;
        low_threshold_index = p_low_threshold->warning_num;
        if (actual_value <= low_threshold)
        {
            seri_ret = serial_screen_record_set(&control_list[WARNNING_INDEX], low_threshold_index, 0);
            if (SERICAL_SCREEN_OK == seri_ret)
            {
                sprintf(record_string, "[Warning on low threshold]%s is %d lower than %d. ",
                        name, actual_value, high_threshold);
                if (1 == if_record_high)
                    memset(record_string, 0, sizeof(record_string));
                if_record_low = 1;
            }
        }
        else if (actual_value >= low_threshold + 1)
        {
            seri_ret = serial_screen_record_reset(&control_list[WARNNING_INDEX], low_threshold_index, 0);
            if (SERICAL_SCREEN_OK == seri_ret)
            {
                sprintf(record_string, "[Warning off low threshold]%s is %d higher than %d. ",
                        name, actual_value, high_threshold);
                if (1 == if_record_high)
                    memset(record_string, 0, sizeof(record_string));
                if_record_low = 1;
            }
        }
        if (1 == if_record_low)
        {
            sprintf(time_string, "time = 20%02x-%02x-%02x, %02x:%02x:%02x.\r\n", g_cur_time.year, g_cur_time.month, g_cur_time.day,
                    g_cur_time.hour, g_cur_time.minute, g_cur_time.second);
            strcat(record_string, time_string);
            uint32_t file_size = 0;
            ret = get_file_size(SCREEN_RECORD_PATH, &file_size);
            ret = write_file(SCREEN_RECORD_PATH, file_size, (uint8_t *)record_string, sizeof(record_string));
            SCREEN_TASK_DEBUG_OUT("%s", record_string);
        }
    }
    if (if_record_high || if_record_low)
    {
        return 1;
    }
    return 0;
}

/**
 * Dynamic data control callback.
 * @param name Control name.
 * @param four_bytes Data.
 */
static void dynamic_data_control_cb(char *const name, four_bytes_t four_bytes)
{
    char *data_name[] = {"temperature", "humidity", "accelerate_root"};
    int8_t ret;
    threshold_warning_t threshold_warning[2 * ARRAY_SIZE(data_name)] =
        {
            {
                .warning_data = g_cur_screen_data.temperature_high_threshold,
                .warning_num = HIGH_TEMPERATURE,
            },
            {
                .warning_data = g_cur_screen_data.temperature_low_threshold,
                .warning_num = LOW_TEMPERATURE,
            },
            {
                .warning_data = g_cur_screen_data.humidity_high_threshold,
                .warning_num = HIGH_HUMIDITY,
            },
            {
                .warning_data = g_cur_screen_data.humidity_low_threshold,
                .warning_num = LOW_HUMIDITY,
            },
            {
                .warning_data = g_cur_screen_data.accelate_root_high_threshold,
                .warning_num = HIGH_ACCELERATION,
            },
            {
                .warning_num = DUMMY_MARK,
            },
        };

    for (uint8_t i = 0; i < ARRAY_SIZE(data_name); i++)
    {
        if (0 == strcmp(name, data_name[i]))
            ret = float_threshold_warning(four_bytes.f, data_name[i], &threshold_warning[2 * i], &threshold_warning[2 * i + 1]);

        if (1 == ret)
            serial_screen_set_screen(&control_list[WARNNING_INTERFACE_INDEX]);
    }
    char *data_name_s[] = {"pressure"};
    threshold_warning_t threshold_warning_s[2 * ARRAY_SIZE(data_name_s)] =
        {
            {
                .warning_data = g_cur_screen_data.pressure_high_threshold,
                .warning_num = HIGH_PRESSURE,
            },
            {
                .warning_data = g_cur_screen_data.pressure_low_threshold,
                .warning_num = LOW_PRESSURE,
            },
        };
    for (uint8_t i = 0; i < ARRAY_SIZE(data_name_s); i++)
    {
        if (0 == strcmp(name, data_name_s[i]))
            ret = int32_t_threshold_warning(four_bytes.i, data_name_s[i], &threshold_warning_s[2 * i], &threshold_warning_s[2 * i + 1]);
        if (1 == ret)
            serial_screen_set_screen(&control_list[WARNNING_INTERFACE_INDEX]);
    }
    return;
}

/**
 * Screen initialization.
 * @return Status.
 */
static int8_t screen_init(void)
{
    int8_t ret;
    dachai_register();
    uart_io_cfg_t uart_io_cfg =
        {
            .tx_io = {.port = GPIOE, .pin = GPIO_PIN_1},
            .rx_io = {.port = GPIOE, .pin = GPIO_PIN_0},
            .usart_x = UART7,
        };
    serial_screen_config_t serial_screen_config =
        {
            .baud_rate = 9600,
            .p_uart_io_cfg = &uart_io_cfg,
            .p_list = control_list,
            .list_num = ARRAY_SIZE(control_list)};
    serial_screen_init(&serial_screen_config);
    screen_data_t screen_data = {0};
    ret = read_file(SCREEN_DATA_PATH, 0, (uint8_t *)&screen_data, sizeof(screen_data_t));
    if (0 != ret)
    {
        ret = write_file(SCREEN_DATA_PATH, 0, (uint8_t *)&screen_data_default, sizeof(screen_data_t));
        if (0 != ret)
        {
            ASSERT(0);
        }
        memcpy(&g_cur_screen_data, (uint8_t *)&screen_data_default, sizeof(screen_data_t));
    }
    else
    {
        memcpy(&g_cur_screen_data, &screen_data, sizeof(screen_data_t));
    }

    Yk_Write(e_yk_visual_power, e_io_hight);
    vTaskDelay(1000);
    return 0;
}

/**
 * List interval calculation.
 * @param from Start name.
 * @param to End name.
 * @param interval Output interval.
 * @return Status.
 */
static int8_t list_interval(char *const from, char *const to, uint8_t *const interval)
{
    int8_t start_index = -1;
    int8_t end_index = -1;
    for (uint8_t i = 0; i < ARRAY_SIZE(control_list); i++)
    {
        if (0 == strcmp(from, control_list[i].name))
            start_index = i;
        else if (0 == strcmp(to, control_list[i].name))
        {
            end_index = i;
            break;
        }
    }
    if (end_index > start_index && -1 != start_index && -1 != end_index)
    {
        *interval = end_index - start_index;
        return SCREEN_OK;
    }
    else
        return SCREEN_ERROR;
}

/**
 * Flush data to screen.
 * @param data_start_2_end Data count.
 * @return Status.
 */
static int8_t flush_data_2_screen(uint8_t data_start_2_end)
{
    int8_t start_index = -1;
    for (uint8_t i = 0; i < ARRAY_SIZE(control_list); i++)
    {
        if (0 == strcmp("data_start", control_list[i].name))
            start_index = i;
        if (-1 == start_index)
            continue;
        for (uint8_t j = 0; j < data_start_2_end - 1; j++)
        {
            int32_t value = *((int32_t *)&g_cur_screen_data + j);
            four_bytes_t four_bytes =
                {
                    .i = value};
            serial_screen_setvalue_hybird(&control_list[i + 1 + j], four_bytes);
        }
        break;
    }
    return 0;
}

/**
 * Dynamic data flush.
 * @param dynamic_text_2_string Text to string offset.
 * @return Status.
 */
static int8_t dynamic_data_flush(uint8_t dynamic_text_2_string)
{
    bool dynamic_data_state[DYNAMIC_DATA_CNT] = {0};
    /** Get temperature data. */
    float temper = g_app_env_dev_handler.p_tem_hum_sensor_handler->p_tem_hum_sensor_data->temperature;
    if (INVALID_U32_VALUE != temper)
        dynamic_data_state[DY_TEMPERATURE] = 1; /* online */
    else
        dynamic_data_state[DY_TEMPERATURE] = 0; /* offline*/

    /** Get humidity data. */
    float humid = g_app_env_dev_handler.p_tem_hum_sensor_handler->p_tem_hum_sensor_data->humidity;
    if (INVALID_U32_VALUE != humid)
        dynamic_data_state[DY_HUMIDITY] = 1; /* online */
    else
        dynamic_data_state[DY_HUMIDITY] = 0; /* offline*/
    /** Get pressure data. */
    int32_t press = g_app_env_dev_handler.p_pressure_sensor_handler->p_pressure_sensor_data->pressure_value;
    if (INVALID_U32_VALUE != press)
        dynamic_data_state[DY_PRESSURE] = 1; /* online */
    else
        dynamic_data_state[DY_PRESSURE] = 0; /* offline*/
    /** Calculate acceleration root. */
    float acc_root = 0.0f;
    for (uint8_t i = 0; i < ACC_CNT; i++)
    {
        float acc_dim = g_app_env_dev_handler.p_accelerometer_handler->p_accelerometer_data->accele_data[i].acceleration;
        if (INVALID_U32_VALUE != acc_dim)
        {
            acc_root += acc_dim * acc_dim;
            dynamic_data_state[DY_ACCELERATE_ROOT] = 1; /* online */
        }
        else
        {
            dynamic_data_state[DY_ACCELERATE_ROOT] = 0; /* offline*/
            break;
        }
    }
    acc_root = acc_root;
    acc_root = sqrtf(acc_root);

    void *value_addr[DYNAMIC_DATA_CNT] = {&temper, &humid, &press, &acc_root};
    int8_t start_index = -1;
    bool full_online_flag = 1;
    for (uint8_t i = 0; i < ARRAY_SIZE(control_list); i++)
    {
        if (0 == strcmp("dynamic_data_start", control_list[i].name))
            start_index = i;
        if (-1 == start_index)
            continue;
        for (uint8_t j = 0; j < DYNAMIC_DATA_CNT; j++)
        {
            four_bytes_t four_bytes;
            uint8_t index;
            if (1 == dynamic_data_state[j]) /* online */
            {
                memcpy(&four_bytes, value_addr[j], sizeof(four_bytes_t));
                uint32_t tmp = 0;
                if (0 == memcmp(&four_bytes, &tmp, sizeof(four_bytes_t)))
                {
                    four_bytes.string = "³õÊ¼";
                    index = i + 1 + j + dynamic_text_2_string;
                }
                else
                {
                    index = i + 1 + j;
                }
            }
            else
            {
                four_bytes.string = "ÀëÏß";
                index = i + 1 + j + dynamic_text_2_string;
                full_online_flag = 0;
            }
            serial_screen_setvalue_hybird(&control_list[index], four_bytes);
        }
        break;
    }
    /** Handle record related logic. */
    {
        if (1 == full_online_flag)
        {
            if (0 != g_cur_time.year)
            {
                g_record.is_cpl = 1;
                g_record.temperatur = temper;
                g_record.humidity = humid;
                g_record.pressure = press;
                g_record.acceleration_root = acc_root;
            }
        }
    }
    return 0;
}

/**
 * Screen task function.
 * @param arg Task argument.
 */
static void screen_task(void *arg)
{
    uint8_t ret;
    uint8_t data_start_2_end = 0;
    uint8_t dynamic_text_2_string = 0;
    ret = list_interval("data_start", "data_end", &data_start_2_end);
    g_data_start_2_end = data_start_2_end;
    if (0 != ret)
    {
        vTaskDelete(NULL);
    }
    ret = list_interval("dynamic_data_start", "dynamic_string_start", &dynamic_text_2_string);
    if (0 != ret)
    {
        vTaskDelete(NULL);
    }
    screen_init();
    flush_data_2_screen(data_start_2_end);
    while (1)
    {
        /** Update RTC. */
        serial_screen_notify_get_value(&control_list[RTC_INDEX]);
        /** Get data and flush. */
        dynamic_data_flush(dynamic_text_2_string);

        vTaskDelay(1000);
    }
}

/**
 * Screen thread initialization.
 * @return Status.
 */
int8_t screen_thread_init(void)
{
    ret = xTaskCreate(screen_task, "screen_task", 1024 * 8, NULL, configMAX_PRIORITIES - 3, &screen_task_handle);
    if (pdPASS != ret)
    {
        return -1;
    }
    return 0;
}
