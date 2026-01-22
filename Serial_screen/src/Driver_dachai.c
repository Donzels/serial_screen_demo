/**
 * @file    Driver_dachai.c
 * @author  Donzel
 * @date    2025-09-25
 * @version 1.0
 * @brief   dachai serial screen driver implementation file
 */

#include "Driver_dachai.h"
#include <ctype.h>
#include "Driver_usart.h"

#include "cmd_queue.h"

#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"
#include "timers.h"

/*****************      define   *******************/
#define NOTIFY_TOUCH_PRESS         0X01  //触摸屏按下通知
#define NOTIFY_TOUCH_RELEASE       0X03  //触摸屏松开通知
#define NOTIFY_WRITE_FLASH_OK      0X0C  //写FLASH成功
#define NOTIFY_WRITE_FLASH_FAILD   0X0D  //写FLASH失败
#define NOTIFY_READ_FLASH_OK       0X0B  //读FLASH成功
#define NOTIFY_READ_FLASH_FAILD    0X0F  //读FLASH失败
#define NOTIFY_MENU                0X14  //菜单事件通知
#define NOTIFY_TIMER               0X43  //定时器超时通知
#define NOTIFY_CONTROL             0XB1  //控件更新通知
#define NOTIFY_READ_RTC            0XF7  //读取RTC时间
#define MSG_GET_CURRENT_SCREEN     0X01  //画面ID变化通知
#define MSG_GET_DATA               0X11  //控件数据通知
#define NOTIFY_HandShake           0X55  //握手通知

#define PTR2U16(PTR) ((((uint8 *)(PTR))[0]<<8)|((uint8 *)(PTR))[1])  //从缓冲区取16位数据
#define PTR2U32(PTR) ((((uint8 *)(PTR))[0]<<24)|(((uint8 *)(PTR))[1]<<16)|(((uint8 *)(PTR))[2]<<8)|((uint8 *)(PTR))[3])  //从缓冲区取32位数据


#define DACHAI_RECV_BUF_SIZE    512


/*****************      typedef   *******************/

enum CtrlType
{
    kCtrlUnknown=0x0,
    kCtrlButton=0x10,                     //按钮
    kCtrlText,                            //文本
    kCtrlProgress,                        //进度条
    kCtrlSlider,                          //滑动条
    kCtrlMeter,                            //仪表
    kCtrlDropList,                        //下拉列表
    kCtrlAnimation,                       //动画
    kCtrlRTC,                             //时间显示
    kCtrlGraph,                           //曲线图控件
    kCtrlTable,                           //表格控件
    kCtrlMenu,                            //菜单控件
    kCtrlSelector,                        //选择控件
    kCtrlQRCode,                          //二维码
};

#pragma pack(push)
#pragma pack(1)                           //按字节对齐

typedef struct
{
    uint8    cmd_head;                    //帧头

    uint8    cmd_type;                    //命令类型(UPDATE_CONTROL)    
    uint8    ctrl_msg;                    //CtrlMsgType-指示消息的类型
    uint16   screen_id;                   //产生消息的画面ID
    uint16   control_id;                  //产生消息的控件ID
    uint8    control_type;                //控件类型

    uint8    param[256];                  //可变长度参数，最多256个字节

    uint8  cmd_tail[4];                   //帧尾
}CTRL_MSG,*PCTRL_MSG;

#pragma pack(pop)

typedef struct 
{
    control_t *p_list;
    uint8_t list_num;
}control_list_t;

/*****************      definition   *******************/

static uint8_t dachai_recv_buf[DACHAI_RECV_BUF_SIZE];

static driver_usart_t driver_usart_dachai = {0};

// static uart_io_cfg_t uart_io_cfg_list[] = //can be stack variable to save static ram sapce
// {
//     {
//         .tx_io      =   {.port = GPIOE, .pin = GPIO_PIN_1},     
//         .rx_io      =   {.port = GPIOE, .pin = GPIO_PIN_0},    
//         .usart_x     =   UART7, 
//     }       
// }; 

static SemaphoreHandle_t send_char_sema = NULL;
static SemaphoreHandle_t recv_cpl_counting_sema = NULL;
static TaskHandle_t dachai_process_thread = NULL;

static control_list_t g_control_list = {0};

static uint8  cmd_buffer[CMD_MAX_SIZE];//指令缓存

static rtc_t g_cur_time = {0}; 
/*****************      function   *******************/

static void dachai_idle_isr(uint8_t *buffer_data, u16 rx_len)
{
    for(u16 i = 0; i < rx_len; i++)
    {
        queue_push(buffer_data[i]);
    }
    // DACHAI_DEBUG_OUT("dc");
    xSemaphoreGiveFromISR(recv_cpl_counting_sema, NULL);
}

static void uart_send_cpl_cb_dachai(void *arg)
{
    xSemaphoreGiveFromISR(send_char_sema, NULL);    
}

static void ProcessMessage( PCTRL_MSG msg, uint16 size );

static void process_msg_dachai(void *arg)
{
    while(1)
    {
        xSemaphoreTake(recv_cpl_counting_sema, portMAX_DELAY);  
        qsize size;
        do
        {
            size = queue_find_cmd(cmd_buffer,CMD_MAX_SIZE);                              //从缓冲区中获取一条指令         

            if(size>0&&cmd_buffer[1]!=0x07)                                              //接收到指令 ，及判断是否为开机提示
            {                                                                           
                // DACHAI_DEBUG_OUT("DACHAI_CMD");
                ProcessMessage((PCTRL_MSG)cmd_buffer, size);                             //指令处理  
                // DACHAI_DEBUG_OUT("dachai_cmd");
            } 
            else if(cmd_buffer[1]==0x07)
            {
                DACHAI_DEBUG_OUT("system_reset");
            }
        } while (size>0);
          
          
        // vTaskDelay(100); 
    }
}

int8_t dachai_send_char(uint8_t data)
{
    xSemaphoreTake(send_char_sema, portMAX_DELAY);
    if(driver_usart_dachai.pf_usart_send)
    {
        uart_cpl_fn_t uart_cpl_fn = 
        {
            .arg = NULL,
            .uart_send_cpl_cb = uart_send_cpl_cb_dachai
        };
        driver_usart_dachai.pf_usart_send(&driver_usart_dachai, &data, 1, uart_cpl_fn);
    }
    return 0;    
}

static uint8_t get_signed_digits(int32_t value)
{
    if (value == 0)
        return 1;  // 0的位数为1
    
    uint8_t digits = 0;
    int32_t abs_value = value;  // 先保存绝对值
    
    // 如果是负数，符号位占1位，先处理绝对值
    if (value < 0)
    {
        digits++;  // 符号位计数
        abs_value = -value;  // 取绝对值（注意：INT32_MIN的绝对值可能溢出，这里简化处理）
    }
    
    // 计算绝对值的数字位数
    while (abs_value > 0)
    {
        digits++;
        abs_value /= 10;
    }
    
    return digits;
}

static int8_t setvalue(control_t *self, int32_t value)
{
    
     if (self == NULL)
        return -1;  // 空指针检查，避免崩溃
    
    // 计算数值的有效位数（包含符号位，无补零）
    uint8_t digits = get_signed_digits(value);
    
    // 调用SetTextInt32：
    // sign=1（有符号），fill_zero=digits（按实际位数显示，不补零）
    SetTextInt32(self->screen_id, self->control_id, value, 1, digits);
    
    return 0;  // 成功返回0 
}

static int8_t setvalue_float(control_t *self, float value)
{
    
     if (self == NULL)
        return -1;  // 空指针检查，避免崩溃
    
    SetTextFloat(self->screen_id, self->control_id, value, 2, 1);
    
    return 0;  // 成功返回0 
}

static int8_t setvalue_string(control_t *self, char *string)
{
    
     if (self == NULL)
        return -1;  // 空指针检查，避免崩溃
    
    SetTextValue(self->screen_id, self->control_id, (unsigned char *)string);
    
    return 0;  // 成功返回0 
}

static int8_t set_button(control_t *self, int32_t value)
{
    if (self == NULL)
        return -1;  // 空指针检查，避免崩溃
    uint8_t button_state =  value>0 ? 1:0;   
    SetButtonValue(self->screen_id, self->control_id, button_state);
    return 0;
}

/******************************************************************************
函数名称： int32_t Hw_Atoi(uint8_t *str)
功能说明： 将ASCII码的字符串转换成数值
输入参数： str ASCII字符串
输出参数： NONE
返回值  ： 转换后的数值
其它说明：
******************************************************************************/
static int32_t Hw_Atoi(uint8_t *str)
{
    // 1. 空指针检查
    // assert(str != NULL);
    if(str == NULL)
    {
        return 0;
    }
    if (*str == '\0') return 0;  // 空字符串返回0

    // 2. 跳过前导空格
    while (isspace((uint8_t)*str)) str++;

    // 3. 处理正负号
    int32_t sign = 1;
    if (*str == '+') str++;
    else if (*str == '-') {
        sign = -1;
        str++;
    }

    // 4. 转换数字并处理溢出
    s64 result = 0;  // 用long long检测溢出
    while (isdigit((uint8_t)*str)) {
        result = result * 10 + (*str - '0');
        // 溢出检查（INT_MAX=2147483647, INT_MIN=-2147483648）
        if (sign == 1 && result > INT32_MAX) return INT32_MAX;
        if (sign == -1 && -result < INT32_MIN) return INT32_MIN;
        str++;
    }
    return (int)(sign * result);
}

/*! 
*  \brief  按钮控件通知
*  \details  当按钮状态改变(或调用GetControlValue)时，执行此函数
*  \param screen_id 画面ID
*  \param control_id 控件ID
*  \param state 按钮状态：0弹起，1按下
*/
static void NotifyButton(uint16 screen_id, uint16 control_id, uint8  state)
{ 
    // DACHAI_DEBUG_OUT("buttonI");
    for(uint8_t i=0; i<g_control_list.list_num; i++)
    {
        if(BUTTON == g_control_list.p_list[i].control_type\
            &&screen_id == g_control_list.p_list[i].screen_id \
            &&control_id == g_control_list.p_list[i].control_id)
        {
            if(g_control_list.p_list[i].pf_control_cb)
            {
                four_bytes_t four_bytes;
                four_bytes.i = state;
                // DACHAI_DEBUG_OUT("%s,B",g_control_list.p_list[i].name);
                g_control_list.p_list[i].pf_control_cb(g_control_list.p_list[i].name, four_bytes);
                // DACHAI_DEBUG_OUT("%s,b",g_control_list.p_list[i].name);
            }                    
            break;
        }
    } 
    return;  
}

/*! 
*  \brief  文本控件通知
*  \details  当文本通过键盘更新(或调用GetControlValue)时，执行此函数
*  \details  文本控件的内容以字符串形式下发到MCU，如果文本控件内容是浮点值，
*  \details  则需要在此函数中将下发字符串重新转回浮点值。
*  \param screen_id 画面ID
*  \param control_id 控件ID
*  \param str 文本控件内容
*/
static void NotifyText(uint16 screen_id, uint16 control_id, uint8 *str)
{
    // DACHAI_DEBUG_OUT("textI");
    for(uint8_t i=0; i<g_control_list.list_num; i++)
    {
        if(TEXT == g_control_list.p_list[i].control_type\
            &&screen_id == g_control_list.p_list[i].screen_id \
            &&control_id == g_control_list.p_list[i].control_id)
        {
            if(g_control_list.p_list[i].pf_control_cb)
            {
                four_bytes_t four_bytes;
                if(STRING == g_control_list.p_list[i].data_type)
                {
                    four_bytes.string = (char *)str; 
                }
                else if(S32 == g_control_list.p_list[i].data_type)
                {
                    four_bytes.i = Hw_Atoi(str);   
                }
                // DACHAI_DEBUG_OUT("%s,T",g_control_list.p_list[i].name);
                g_control_list.p_list[i].pf_control_cb(g_control_list.p_list[i].name, four_bytes); 
                // DACHAI_DEBUG_OUT("%s,t",g_control_list.p_list[i].name);
            }                   
            break;
        }
    } 
    return;                                                                           
}   

/*! 
*  \brief  读取RTC时间，注意返回的是BCD码
*  \param year 年（BCD）
*  \param month 月（BCD）
*  \param week 星期（BCD）
*  \param day 日（BCD）
*  \param hour 时（BCD）
*  \param minute 分（BCD）
*  \param second 秒（BCD）
*/
static void NotifyReadRTC(uint8 year,uint8 month,uint8 week,uint8 day,uint8 hour,uint8 minute,uint8 second)
{
    for(uint8_t i=0; i<g_control_list.list_num; i++)
    {
        if(RTC_T == g_control_list.p_list[i].control_type)
        {
            if(g_control_list.p_list[i].pf_control_cb)
            {
                g_cur_time.year = year;
                g_cur_time.month = month;
                g_cur_time.week = week;
                g_cur_time.day = day;
                g_cur_time.hour =hour;
                g_cur_time.minute = minute;
                g_cur_time.second = second;
                // DACHAI_DEBUG_OUT("%s,T",g_control_list.p_list[i].name);
                four_bytes_t four_bytes;
                four_bytes.p = &g_cur_time;
                g_control_list.p_list[i].pf_control_cb(g_control_list.p_list[i].name, four_bytes); 
                // DACHAI_DEBUG_OUT("%s,t",g_control_list.p_list[i].name);
            }                   
            break;
        }
    } 
    return;   

}

/*! 
*  \brief  握手通知
*/
static void NOTIFYHandShake()
{
   //TODO: 添加用户代码
}

/*! 
*  \brief  画面切换通知
*  \details  当前画面改变时(或调用GetScreen)，执行此函数
*  \param screen_id 当前画面ID
*/
static void NotifyScreen(uint16 screen_id)
{
    //TODO: 添加用户代码   
}

/*! 
*  \brief  触摸坐标事件响应
*  \param press 1按下触摸屏，3松开触摸屏
*  \param x x坐标
*  \param y y坐标
*/
static void NotifyTouchXY(uint8 press,uint16 x,uint16 y)
{ 
    //TODO: 添加用户代码
}

                                                                            
/*!                                                                              
*  \brief  进度条控件通知                                                       
*  \details  调用GetControlValue时，执行此函数                                  
*  \param screen_id 画面ID                                                      
*  \param control_id 控件ID                                                     
*  \param value 值                                                              
*/                                                                              
static void NotifyProgress(uint16 screen_id, uint16 control_id, uint32 value)           
{  
    //TODO: 添加用户代码  
}                                                                                

/*!                                                                              
*  \brief  滑动条控件通知                                                       
*  \details  当滑动条改变(或调用GetControlValue)时，执行此函数                  
*  \param screen_id 画面ID                                                      
*  \param control_id 控件ID                                                     
*  \param value 值                                                              
*/                                                                              
static void NotifySlider(uint16 screen_id, uint16 control_id, uint32 value)             
{                                                             
    //TODO: 添加用户代码
}

/*! 
*  \brief  仪表控件通知
*  \details  调用GetControlValue时，执行此函数
*  \param screen_id 画面ID
*  \param control_id 控件ID
*  \param value 值
*/
static void NotifyMeter(uint16 screen_id, uint16 control_id, uint32 value)
{
    //TODO: 添加用户代码
}

/*! 
*  \brief  菜单控件通知
*  \details  当菜单项按下或松开时，执行此函数
*  \param screen_id 画面ID
*  \param control_id 控件ID
*  \param item 菜单项索引
*  \param state 按钮状态：0松开，1按下
*/
static void NotifyMenu(uint16 screen_id, uint16 control_id, uint8 item, uint8 state)
{
    //TODO: 添加用户代码
}

/*! 
*  \brief  选择控件通知
*  \details  当选择控件变化时，执行此函数
*  \param screen_id 画面ID
*  \param control_id 控件ID
*  \param item 当前选项
*/
static void NotifySelector(uint16 screen_id, uint16 control_id, uint8  item)
{
    //TODO: 添加用户代码
}

/*! 
*  \brief  定时器超时通知处理
*  \param screen_id 画面ID
*  \param control_id 控件ID
*/
static void NotifyTimer(uint16 screen_id, uint16 control_id)
{
    //TODO: 添加用户代码
}

/*! 
*  \brief  读取用户FLASH状态返回
*  \param status 0失败，1成功
*  \param _data 返回数据
*  \param length 数据长度
*/
static void NotifyReadFlash(uint8 status,uint8 *_data,uint16 length)
{
    //TODO: 添加用户代码
}

/*! 
*  \brief  写用户FLASH状态返回
*  \param status 0失败，1成功
*/
static void NotifyWriteFlash(uint8 status)
{
    //TODO: 添加用户代码
}

/*! 
*  \brief  消息处理流程
*  \param msg 待处理消息
*  \param size 消息长度
*/
static void ProcessMessage( PCTRL_MSG msg, uint16 size )
{
    uint8 cmd_type = msg->cmd_type;                                                  //指令类型
    uint8 ctrl_msg = msg->ctrl_msg;                                                  //消息的类型
    uint8 control_type = msg->control_type;                                          //控件类型
    uint16 screen_id = PTR2U16(&msg->screen_id);                                     //画面ID
    uint16 control_id = PTR2U16(&msg->control_id);                                   //控件ID
    uint32 value = PTR2U32(msg->param);                                              //数值


    switch(cmd_type)
    {  
    case NOTIFY_TOUCH_PRESS:                                                        //触摸屏按下
    case NOTIFY_TOUCH_RELEASE:                                                      //触摸屏松开
        NotifyTouchXY(cmd_buffer[1],PTR2U16(cmd_buffer+2),PTR2U16(cmd_buffer+4)); 
        break;                                                                    
    case NOTIFY_WRITE_FLASH_OK:                                                     //写FLASH成功
        NotifyWriteFlash(1);                                                      
        break;                                                                    
    case NOTIFY_WRITE_FLASH_FAILD:                                                  //写FLASH失败
        NotifyWriteFlash(0);                                                      
        break;                                                                    
    case NOTIFY_READ_FLASH_OK:                                                      //读取FLASH成功
        NotifyReadFlash(1,cmd_buffer+2,size-6);                                     //去除帧头帧尾
        break;                                                                    
    case NOTIFY_READ_FLASH_FAILD:                                                   //读取FLASH失败
        NotifyReadFlash(0,0,0);                                                   
        break;                                                                    
    case NOTIFY_READ_RTC:                                                           //读取RTC时间
        NotifyReadRTC(cmd_buffer[2],cmd_buffer[3],cmd_buffer[4],cmd_buffer[5],cmd_buffer[6],cmd_buffer[7],cmd_buffer[8]);
        break;
    case NOTIFY_CONTROL:
        {
            if(ctrl_msg==MSG_GET_CURRENT_SCREEN)                                    //画面ID变化通知
            {
                NotifyScreen(screen_id);                                            //画面切换调动的函数
            }
            else
            {
                switch(control_type)
                {
                case kCtrlButton:                                                   //按钮控件
                    NotifyButton(screen_id,control_id,msg->param[1]);                  
                    break;                                                             
                case kCtrlText:                                                     //文本控件
                    NotifyText(screen_id,control_id,msg->param);                       
                    break;                                                             
                case kCtrlProgress:                                                 //进度条控件
                    NotifyProgress(screen_id,control_id,value);                        
                    break;                                                             
                case kCtrlSlider:                                                   //滑动条控件
                    NotifySlider(screen_id,control_id,value);                          
                    break;                                                             
                case kCtrlMeter:                                                    //仪表控件
                    NotifyMeter(screen_id,control_id,value);                           
                    break;                                                             
                case kCtrlMenu:                                                     //菜单控件
                    NotifyMenu(screen_id,control_id,msg->param[0],msg->param[1]);      
                    break;                                                              
                case kCtrlSelector:                                                 //选择控件
                    NotifySelector(screen_id,control_id,msg->param[0]);                
                    break;                                                              
                case kCtrlRTC:                                                      //倒计时控件
                    NotifyTimer(screen_id,control_id);
                    break;
                default:
                    break;
                }
            } 
            break;  
        } 
    case NOTIFY_HandShake:                                                          //握手通知                                                     
        NOTIFYHandShake();
        break;
    default:
        break;
    }
}

static serial_screen_status_t dachai_init(const serial_screen_config_t *const config)
{
    usart_att_t usart_att = 
    {
        .baudrate = config->baud_rate,
        .p_uart_io_cfg = config->p_uart_io_cfg,
        .pf_idle_callback = dachai_idle_isr,
        .recv_buf_add = dachai_recv_buf,
        .recv_buf_size = DACHAI_RECV_BUF_SIZE,            
    };
    uart_driver_input_args_t uart_driver_input_args =
    {
        .p_usart_att = &usart_att,
    };

    usart_status_t ret_u = driver_usart_inst(&driver_usart_dachai,  &uart_driver_input_args);

    g_control_list.p_list = config->p_list;
    g_control_list.list_num = config->list_num;

    send_char_sema = xSemaphoreCreateBinary();
    recv_cpl_counting_sema = xSemaphoreCreateCounting(10, 0);
    xSemaphoreGive(send_char_sema);
    xTaskCreate( process_msg_dachai, "process_msg_dachai", 1024*4, NULL, configMAX_PRIORITIES - 2, &dachai_process_thread);
    return SERICAL_SCREEN_OK;
}

static serial_screen_status_t dachai_deinit(void)
{
    vSemaphoreDelete(send_char_sema);
    vSemaphoreDelete(recv_cpl_counting_sema);  
    vTaskDelete(dachai_process_thread);  
    return SERICAL_SCREEN_OK;
}

static serial_screen_status_t dachai_setvalue_hybird(control_t *const self, four_bytes_t value)
{
    if (!self)
        return SERICAL_SCREEN_ERR_PARAM_INVALID;  

    data_type_t data_type = self->data_type;
    if(TEXT == self->control_type)
    {
        switch(data_type)
        {
            case S32:
                setvalue(self, value.i);
                break;
            case FLOAT:
                setvalue_float(self, value.f);
                break;
            case STRING:
                setvalue_string(self, value.string);
                break; 
            default:
                break;   
        }
    }
    else if(BUTTON == self->control_type)
    {
        set_button(self, value.i);
    }    
    else
    {
        return SERICAL_SCREEN_ERR_PARAM_INVALID;
    }
    for(uint8_t i=0; i<g_control_list.list_num; i++)
    {        
        if(self == &g_control_list.p_list[i])
        {
            if(g_control_list.p_list[i].pf_control_cb)
            {
                g_control_list.p_list[i].pf_control_cb(g_control_list.p_list[i].name, value);
            }                    
            break;
        }
    }        
    return SERICAL_SCREEN_OK;  
}

static serial_screen_status_t dachai_notify_get_value(control_t *const self)
{
    if (!self)
        return SERICAL_SCREEN_ERR_PARAM_INVALID; 
    if(RTC_T == self->control_type)
        ReadRTC();
    else    
        GetControlValue(self->screen_id, self->control_id);
    return SERICAL_SCREEN_OK;
}

static serial_screen_status_t dachai_record_set(control_t *const self, uint8_t warning_id, uint32_t time_stamp)
{
    if (!self)
        return SERICAL_SCREEN_ERR_PARAM_INVALID; 
    if(0 == (self->count & (1<<warning_id)))
    {
        Record_SetEvent(self->screen_id, self->control_id, warning_id, NULL);
        self->count |= 1<<warning_id;   
        DACHAI_DEBUG_OUT("WARN_SET%d",warning_id); 
        return SERICAL_SCREEN_OK;
    }    
    // DACHAI_DEBUG_OUT("warn_set%d",warning_id);
    return SERICAL_SCREEN_ERR_REPEAT_OPERATE;
}

static serial_screen_status_t dachai_record_reset(control_t *const self, uint8_t warning_id, uint32_t time_stamp)
{
    if (!self)
        return SERICAL_SCREEN_ERR_PARAM_INVALID; 
    if(0 != (self->count & (1<<warning_id)))
    {
        Record_ResetEvent(self->screen_id, self->control_id, warning_id, NULL);
        self->count &= ~(1<<warning_id);    
        DACHAI_DEBUG_OUT("WARN_RESET%d",warning_id);
        return SERICAL_SCREEN_OK;
    } 
    // DACHAI_DEBUG_OUT("warn_reset%d",warning_id);
    return SERICAL_SCREEN_ERR_REPEAT_OPERATE;
}

static serial_screen_status_t dachai_set_screen(control_t *const self)
{
    if (!self)
        return SERICAL_SCREEN_ERR_PARAM_INVALID; 
    if(INTERFACE_T == self->control_type)
        SetScreen(self->screen_id);
    return SERICAL_SCREEN_OK;      
}

/**
 * @brief  Driver operation structure for DEI1016
 */
static serial_screen_driver_handler_t dachai_driver_handler = {
    .init = dachai_init,
    .deinit = dachai_deinit,
    .setvalue_hybird = dachai_setvalue_hybird,
    .notify_get_value = dachai_notify_get_value,
    .record_set = dachai_record_set,
    .record_reset = dachai_record_reset,
    .set_screen = dachai_set_screen    
};

/**
 * @brief  Register dachai driver to Middle layer
 * @retval serial_screen_status_t: Register status code
 */
serial_screen_status_t dachai_register(void) {
    serial_screen_adaptor_register_driver(SERIAL_SCREEN_IF_DACHAI, &dachai_driver_handler);
    return SERICAL_SCREEN_OK;
}

#if USE_DACHAI
/**
 * @brief  Auto register dachai driver at startup
 */
// INIT_COMPONENT_EXPORT(dachai_register);
#endif



