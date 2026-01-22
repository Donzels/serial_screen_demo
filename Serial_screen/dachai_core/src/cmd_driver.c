/******************************************************************************

版权所有：华为电气科技股份有限公司 
版本号：  1.00  
文件名：  .c 
生成日期：2025.07.01
作者：    LJH
功能说明：
修改记录： 
******************************************************************************/

/*------------------------------- 头文件 --------------------------------------
*/
#include "FreeRTOS.h"
#include "task.h"

#include "cmd_driver.h"
#include "cmd_process.h"
#include "cmd_queue.h"
#include "hmi_driver.h"

#include <assert.h>

#include "egdp_dev_ch392.h"
#include "Eeprom_Task.h"

/*------------------------------- 宏定义/常量-----------------------------------
*/

#define TEMPARE_TEXT_CONTRL_ID          0x02
#define HUMIDITY_TEXT_CONTRL_ID         0x03
#define TEMPARE_GRAPH_CONTRL_ID         0x04
#define HUMIDITY_GRAPH_CONTRL_ID        0x05

#define GRAPH_USE_CHANNEL_NUMBER        0x00            //曲线使用的通道号

#define SET_SCREEN_ENABLE_DEV_CONTRL_ID         6       //配置界面设备使能的控件ID
#define SET_SCREEN_AUTO_CONTRL_ID               8       //配置界面设备自动模式的控件ID

#define NORMAL_SET_SCREEN_START_CONTRL_ID       7       //通用配置界面所控制的起始控件ID
#define NORMAL_SET_SCREEN_USE_MAX_CONTRL_ID     44      //通用配置界面所使用了最大控件ID
#define NORMAL_SET_SCREEN_RELA_NUM_BUTTON_ID    26
#define SMOKE_SET_SCREEN_USE_MAX_CONTRL_ID      9
#define LIGHT_SET_SCREEN_USE_MAX_CONTRL_ID      17
#define AIR_SET_SCREEN_USE_MAX_CONTRL_ID        57      //空调配置界面使用最大控件ID

#define NORMAL_SET_SCREEN_AUTO_CONTRL_ID        9       //通用配置界面自动模式控制的起始控件ID
#define NORMAL_SET_SCRENN_AUTO_MAX_CONTRL       23      //通用配置界面自动模式控制的结束控件ID
#define LIGHT_SET_SCREEN_AUTO_MAX_CONTRL        17
#define AIR_SET_SCREEN_AUTO_CONTRL_ID           22      //空调配置界面自动模式控制的起始控件ID
#define AIR_SET_SCREEN_AUTO_MAX_CONTRL          36      //空调配置界面自动模式控制的结束控件ID

#define NETWORK_ITEM_CONTROL_ID                 23      //网络图标控件ID
#define HISTROY_ALARM_RECORD_CONTROL_ID         2       //历史告警记录控件ID

/*------------------------------ 枚举定义 -------------------------------------
*/

/*----------------------------- 结构体定义 ------------------------------------
*/

/*----------------------------- 联合体定义 ------------------------------------
*/

/*---------------------------- 全局变量定义 -----------------------------------
*/

// const uint32_t INT_MAX = (2147483647);
// const int32_t INT_MIN = (-2147483648);
/*------------------------------ 函数声明 -------------------------------------
*/
/*------------------------------ 外部函数 -------------------------------------
*/

extern net_param yt8522_tcp;



uint8_t Hw_Check_Fill_Zero(uint8_t fill_value)
{
    uint8_t fill_zero = 0;
    uint32_t temp_value = fill_value;
    for(uint8_t index = 0; index < 10; index++)
    {
        temp_value = temp_value / 10;
        if(!temp_value)
        {
            fill_zero = index + 1;
            break;
        }
    }
    return fill_zero;
}
/******************************************************************************
函数名称： int32_t Hw_Atoi(uint8_t *str)
函数版本： 1.00
作者    ： LJH
创建日期：2025.07.01
功能说明： 将ASCII码的字符串转换成数值
输入参数： str ASCII字符串
输出参数： NONE
返回值  ： 转换后的数值
其它说明：
******************************************************************************/
int32_t Hw_Atoi(uint8_t *str)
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
        if (sign == 1 && result > INT_MAX) return INT_MAX;
        if (sign == -1 && -result < INT_MIN) return INT_MIN;
        str++;
    }
    return (int)(sign * result);
}

// 将单个 ASCII 字符转换为十六进制数值（0-15）
// 输入：字符 c（如 '0'-'9', 'A'-'F', 'a'-'f'）
// 输出：对应的十六进制数值（无效字符返回 0）
uint8_t ascii_to_hex(uint8_t c) {
    if (c >= '0' && c <= '9') {          // 数字字符
        return c - '0';
    } else if (c >= 'A' && c <= 'F') {   // 大写字母 A-F
        return c - 'A' + 10;
    } else if (c >= 'a' && c <= 'f') {   // 小写字母 a-f
        return c - 'a' + 10;
    } else {
        printf("警告：无效的十六进制字符 '%c'", c);  // 处理无效输入
        return 0;
    }
}

uint8_t Hw_Buffer_Atoh(uint8_t *in_data, uint32_t in_length, uint8_t *out_data, uint32_t *out_length)
{
    uint32_t i = 0, j = 0;
    uint8_t temp_value = 0;
    while(i < in_length)
    {
        temp_value = ascii_to_hex(in_data[i++]);
        out_data[j] = temp_value << 4;
        temp_value = ascii_to_hex(in_data[i++]);
        out_data[j] |= temp_value & 0x0F;
        j++;
    }
    *out_length = j;
    return 0;
}

/******************************************************************************
函数名称：uint8_t Hw_Itoa(int32_t value, uint8_t* buffer, int32_t base) 
函数版本： 1.00
作者    ： LJH
创建日期：2025.07.01
功能说明： 数字转ASCII码
输入参数： value 需要转换的值;  base 需要转换值是什么进制的值(2 8 10 16进制)
输出参数： buffer 转换成ASCII码后的值
返回值  ： 0为成功
其它说明：
******************************************************************************/
uint8_t Hw_Itoa(int32_t value, uint8_t* buffer, int32_t base) 
{
    // 1. 校验参数
    if (buffer == NULL || base < 2 || base > 36) return NULL;

    // 2. 处理0和负数
    if (value == 0) {
        buffer[0] = '0';
        buffer[1] = '\0';
        return 0;
    }
    int32_t sign = (value < 0) ? -1 : 1;
    uint32_t abs_val = (sign == -1) ? -value : value;  // 转为无符号数

    // 3. 逐位转换（逆序）
    int32_t i = 0;
    const int8_t digits[] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ";
    do {
        buffer[i++] = digits[abs_val % base];
        abs_val /= base;
    } while (abs_val > 0);

    // 4. 添加符号和反转字符串
    if (sign == -1) buffer[i++] = '-';
    buffer[i] = '\0';
    for (int32_t j = 0, k = i - 1; j < k; j++, k--) {
        int8_t temp = buffer[j];
        buffer[j] = buffer[k];
        buffer[k] = temp;
    }
    // return buffer;
    return 0;
}

uint8_t Hw_Temhum_Itoa(uint8_t value, uint8_t *buffer)
{
    // 1. 校验参数
    if (buffer == NULL) return NULL;

    // 2. 处理0和负数
    if (value == 0) {
        buffer[0] = '0';
        buffer[1] = '\0';
        return 0;
    }
    uint8_t temp_value = 0;
    temp_value = value >> 4;
    buffer[0] = temp_value + '0';
    temp_value = value & 0x0F;
    buffer[1] = temp_value + '0';
    buffer[2] = '\0';
    return 0; 
}

/******************************************************************************
函数名称： void Normal_Screen_Init_Function(uint8_t screen_id, uint8_t dev_number, s_dev_info *normal_dev_info)
函数版本： 1.00
作者    ： LJH
创建日期：2025.07.01
功能说明： 通用界面初始化显示设备数量
输入参数： screen_id 界面ID dev_number 显示的设备数量
输出参数： NONE
返回值  ： NONE
其它说明：
******************************************************************************/
void Normal_Screen_Init_Function(uint8_t screen_id, uint8_t dev_number, s_dev_info *normal_dev_info)
{
    u16 contrl_id = 2;
    uint8_t index = 0;
    e_contrl_enable contrl_enable;
    e_visible_enable visible = e_enable_visible;
    e_button_status button_status;

    SetScreenUpdateEnable(0);   //停止更新屏幕
    /*根据设备总数隐藏掉不需要的设备控件*/
    for(index = dev_number; index < NORMAL_DEVICE_NUMBER; index++)
    {
        SetControlVisiable(screen_id, (contrl_id + 0) + (index * 4), visible);
        //  vTaskDelay(10);
        SetControlVisiable(screen_id, (contrl_id + 1) + (index * 4), visible);
        // vTaskDelay(10);
        SetControlVisiable(screen_id, (contrl_id + 2) + (index * 4), visible);
        //  vTaskDelay(10);
        SetControlVisiable(screen_id, (contrl_id + 3) + (index * 4), visible);
        vTaskDelay(10);
    }

    if(dev_number)
    {
        /*根据界面ID和设备信息显示设备的状态信息*/
        contrl_id = 2;
        index = 0;
        while(index < dev_number)
        {
            if(e_device_disable == normal_dev_info[index].dev_enable)
            {
                AnimationPlayFrame(screen_id, (contrl_id + 0) + (index * 4), e_device_status_disable);
            }
            else if(e_device_enable == normal_dev_info[index].dev_enable)
            {
                AnimationPlayFrame(screen_id, (contrl_id + 0) + (index * 4), normal_dev_info[index].dev_status);    //显示设备在线状态
            }
            if(e_device_open == normal_dev_info[index].dev_open)
            {
                button_status = e_button_down;
            }
            else
            {
                button_status = e_button_up;
            }
            SetButtonValue(screen_id, (contrl_id + 2) + (index * 4), button_status);  //设置设备控制开关状态
            if((e_device_disable == normal_dev_info[index].dev_enable) \
            || (e_device_status_online != normal_dev_info[index].dev_status) \
            || (e_device_run_auto_mode == normal_dev_info[index].dev_run_mode))
            {
                contrl_enable = e_disable_contrl;
            }
            else
            {
                contrl_enable = e_enable_contrl;
            }
            SetControlEnable(screen_id, (contrl_id + 2) + (index * 4), contrl_enable);//根据设备状态来决定控件是否使能
            // SetTextInt32(screen_id, (contrl_id + 1) + (index * 4), normal_dev_info[index].dev_id, 0, 2);
            vTaskDelay(10);
            index++;
        }
    }
    SetScreenUpdateEnable(1);   //立即更新屏幕
    vTaskDelay(100);
}

/******************************************************************************
函数名称： void Air_Screen_Init_Function(uint8_t screen_id, uint8_t dev_number, s_air_info *air_dev_info)
函数版本： 1.00
作者    ： LJH
创建日期：2025.07.01
功能说明： 空调界面初始化显示设备数量
输入参数： screen_id 界面ID dev_number 显示的设备数量
输出参数： NONE
返回值  ： NONE
其它说明：
******************************************************************************/
void Air_Screen_Init_Function(uint8_t screen_id, uint8_t dev_number, s_air_info *air_dev_info)
{
    u16 contrl_id = 2;
    uint8_t index = 0;
    e_contrl_enable contrl_enable;
    e_visible_enable visible = e_enable_visible;
    e_button_status button_status;
    
    SetScreenUpdateEnable(0);   //停止更新屏幕
    /*根据设备总数隐藏掉不需要的设备控件*/
    for(index = dev_number; index < NORMAL_DEVICE_NUMBER; index++)
    {
        SetControlVisiable(screen_id, (contrl_id + 0) + (index * 4), visible);
        //  vTaskDelay(10);
        SetControlVisiable(screen_id, (contrl_id + 1) + (index * 4), visible);
        // vTaskDelay(10);
        SetControlVisiable(screen_id, (contrl_id + 2) + (index * 4), visible);
        //  vTaskDelay(10);
        SetControlVisiable(screen_id, (contrl_id + 3) + (index * 4), visible);
        vTaskDelay(10);
    }

    if(dev_number)
    {
        /*根据界面ID和设备信息显示设备的状态信息*/
        contrl_id = 2;
        index = 0;
        while(index < dev_number)
        {
            if(e_device_disable == air_dev_info[index].dev_info.dev_enable)
            {
                AnimationPlayFrame(screen_id, (contrl_id + 0) + (index * 4), e_device_status_disable);
            }
            else if(e_device_enable == air_dev_info[index].dev_info.dev_enable)
            {
                AnimationPlayFrame(screen_id, (contrl_id + 0) + (index * 4), air_dev_info[index].dev_info.dev_status);    //显示设备在线状态
            }
            if(e_device_open == air_dev_info[index].dev_info.dev_open)
            {
                button_status = e_button_down;
            }
            else
            {
                button_status = e_button_up;
            }
            SetButtonValue(screen_id, (contrl_id + 2) + (index * 4), button_status);  //设置设备控制开关状态
            if((e_device_disable == air_dev_info[index].dev_info.dev_enable) \
            || (e_device_status_online != air_dev_info[index].dev_info.dev_status) \
            || (e_device_run_auto_mode == air_dev_info[index].dev_info.dev_run_mode))
            {
                contrl_enable = e_disable_contrl;
            }
            else
            {
                contrl_enable = e_enable_contrl;
            }
            SetControlEnable(screen_id, (contrl_id + 2) + (index * 4), contrl_enable);//根据设备状态来决定控件是否使能
            // SetTextInt32(screen_id, (contrl_id + 1) + (index * 4), air_dev_info[index].dev_info.dev_id, 0, 2);
            vTaskDelay(10);
            index++;
        }
    }
    SetScreenUpdateEnable(1);   //立即更新屏幕
    vTaskDelay(100);
}

/******************************************************************************
函数名称： void Smoke_Screen_Init_Function(uint8_t screen_id, uint8_t dev_number, s_smoke_info *smoke_dev_info)
函数版本： 1.00
作者    ： LJH
创建日期：2025.07.01
功能说明： 烟雾界面初始化显示设备数量
输入参数： screen_id 界面ID dev_number 显示的设备数量
输出参数： NONE
返回值  ： NONE
其它说明：
******************************************************************************/
void Smoke_Screen_Init_Function(uint8_t screen_id, uint8_t dev_number, s_smoke_info *smoke_dev_info)
{
    u16 contrl_id = 2;
    uint8_t index = 0;
    e_visible_enable visible = e_enable_visible;
    SetScreenUpdateEnable(0);   //停止更新屏幕
    /*根据设备总数隐藏掉不需要的设备控件*/
    for(index = dev_number; index < NORMAL_DEVICE_NUMBER; index++)
    {
        SetControlVisiable(screen_id, (contrl_id + 0) + (index * 4), visible);
        //  vTaskDelay(10);
        SetControlVisiable(screen_id, (contrl_id + 1) + (index * 4), visible);
        // vTaskDelay(10);
        SetControlVisiable(screen_id, (contrl_id + 2) + (index * 4), visible);
        //  vTaskDelay(10);
        SetControlVisiable(screen_id, (contrl_id + 3) + (index * 4), visible);
        vTaskDelay(10);
    }
    if(dev_number)
    {
        contrl_id = 2;
        index = 0;
        while(index < dev_number)
        {
            if(e_device_disable == smoke_dev_info[index].dev_enable)
            {
                AnimationPlayFrame(screen_id, (contrl_id + 2) + (index * 4), e_device_status_disable);
            }
            else if(e_device_enable == smoke_dev_info[index].dev_enable)
            {
                AnimationPlayFrame(screen_id, (contrl_id + 2) + (index * 4), smoke_dev_info[index].dev_status);    //显示设备在线状态
            }
            // SetTextInt32(screen_id, (contrl_id + 1) + (index * 4), smoke_dev_info[index].dev_id, 0, 2);
            index++;
        }
    }    
    SetScreenUpdateEnable(1);   //立即更新屏幕
    vTaskDelay(100);
}

/******************************************************************************
函数名称： void TemHum_Screen_Init_Function(u16 screen_id, uint8_t dev_number, s_temp_humi_info *th_dev_info)
函数版本： 1.00
作者    ： LJH
创建日期：2025.07.01
功能说明： 温湿度界面初始化显示温湿度设备数量
输入参数： screen_id 界面ID dev_number 温湿度设备数量
输出参数： NONE
返回值  ： NONE
其它说明：
******************************************************************************/
void TemHum_Screen_Init_Function(u16 screen_id, uint8_t dev_number, s_temp_humi_info *th_dev_info)
{
    uint8_t contrl_id = 6;
    uint8_t index = 0;
    e_contrl_enable contrl_enable;
    e_visible_enable visible = e_enable_visible;
    uint8_t *p_string = NULL;

    SetScreenUpdateEnable(0);   //停止更新屏幕
    for(index = dev_number; index < TEMHUM_DEVICE_NUMBER; index++)
    {
        SetControlVisiable(screen_id, (contrl_id + 0) + (index * 4), visible);
        //  vTaskDelay(10);
        SetControlVisiable(screen_id, (contrl_id + 1) + (index * 4), visible);
        // vTaskDelay(10);
        SetControlVisiable(screen_id, (contrl_id + 2) + (index * 4), visible);
        //  vTaskDelay(10);
        SetControlVisiable(screen_id, (contrl_id + 3) + (index * 4), visible);
        vTaskDelay(10);
    }

    if(dev_number)
    {
        SetButtonValue(screen_id, 0x06, e_button_down); //数量大于1时，初始化将温湿度设备1选中按下
        TemHum_Text_Value_Show(screen_id, 0x00, th_dev_info);  //初始化时显示第一个设备的温湿度值
        TemHum_History_Graph_Value_Show(screen_id, 0x00);
        vTaskDelay(10);
        contrl_id = 6;
        index = 0;
        while(index < dev_number)
        {
            if(e_device_disable == th_dev_info[index].dev_enable)
            {
                p_string = "禁用";
            }
            else if(e_device_enable == th_dev_info[index].dev_enable)
            {
                switch (th_dev_info[index].dev_status)
                {
                case e_device_status_online:
                    p_string = "在线";
                    break;
                case e_device_status_offline:
                    p_string = "离线";
                    break;
                case e_device_status_error:
                    p_string = "异常";
                    break;
                case e_device_status_disable:
                    p_string = "禁用";
                    break;
                
                default:
                    break;
                }
            }
            SetTextValue(screen_id, (contrl_id + 3) + (index * 4), (uint8_t*)p_string);
            if((e_device_disable == th_dev_info[index].dev_enable) || (e_device_status_online != th_dev_info[index].dev_status))
            {
                contrl_enable = e_disable_contrl;
            }
            else
            {
                contrl_enable = e_enable_contrl;
            }
            SetControlEnable(screen_id, (contrl_id + 0) + (index * 4), contrl_enable);
            // SetTextInt32(screen_id, (contrl_id + 2) + (index * 4), th_dev_info[index].dev_id, 0, 2);
            vTaskDelay(10);
            index++;
        }
    }
    SetScreenUpdateEnable(1);   //立即更新屏幕
    vTaskDelay(100);
}


/******************************************************************************
函数名称： void TemHum_Text_Value_Show(u16 screen_id, uint8_t th_dev_id, s_temp_humi_info *th_dev_info)
函数版本： 1.00
作者    ： LJH
创建日期：2025.07.01
功能说明： 在温湿度界面的温湿度文本控件中显示对应设备温湿度值
输入参数： screen_id 界面ID； th_dev_id 温湿度设备序号(0-5)； th_dev_info 温湿度设备信息结构体
输出参数： NONE
返回值  ： NONE
其它说明：
******************************************************************************/
void TemHum_Text_Value_Show(u16 screen_id, uint8_t th_dev_id, s_temp_humi_info *th_dev_info)
{
    uint8_t buffer1[8] = { 0 };
    uint8_t buffer2[8] = { 0 };
    uint8_t i = 0, j = 0;

    Hw_Itoa(th_dev_info[th_dev_id].temp_value_h, buffer1, 10);
    j = GetStringLen((uint8_t*)buffer1);
    buffer1[j++] = 0x2E;  //'.'
    // Hw_Itoa(th_dev_info[th_dev_id].temp_value_l, &buffer1[j], 10);
    Hw_Temhum_Itoa(th_dev_info[th_dev_id].temp_value_l, &buffer1[j]);
    
    Hw_Itoa(th_dev_info[th_dev_id].humi_value_h, buffer2, 10);
    i = GetStringLen((uint8_t*)buffer2);
    buffer2[i++] = 0x2E;  //'.'
    // Hw_Itoa(th_dev_info[th_dev_id].humi_value_l, &buffer2[i], 10);
    Hw_Temhum_Itoa(th_dev_info[th_dev_id].humi_value_l, &buffer2[i]);

    BatchBegin(screen_id);
    BatchSetText(TEMPARE_TEXT_CONTRL_ID, buffer1);
    BatchSetText(HUMIDITY_TEXT_CONTRL_ID, buffer2);
    BatchEnd();
}


/******************************************************************************
函数名称： void TemHum_History_Graph_Value_Show(u16 screen_id, uint8_t th_dev_id)
函数版本： 1.00
作者    ： LJH
创建日期：2025.07.01
功能说明： 在温湿度界面的温湿度曲线控件中绘画出对应设备温湿度值曲线图
输入参数： screen_id 界面ID； th_dev_id 温湿度设备序号(0-5)
输出参数： NONE
返回值  ： NONE
其它说明： 温度曲线控件ID为04，通道为0；湿度曲线控件ID为05，通道为0；
          设备离线后，对应时段获取到的温湿度值为0，初始值为0xFF。
******************************************************************************/
void TemHum_History_Graph_Value_Show(u16 screen_id, uint8_t th_dev_id)
{
    uint8_t temp_buffer[TEMHUM_HISTORY_MAX_NUM] = { 0 };
    uint8_t index = 0;

    GraphChannelDataClear(screen_id, TEMPARE_GRAPH_CONTRL_ID, GRAPH_USE_CHANNEL_NUMBER);    //清除曲线通道值
    GraphChannelDataClear(screen_id, HUMIDITY_GRAPH_CONTRL_ID, GRAPH_USE_CHANNEL_NUMBER);
//    TemHum_Get_History_Data(e_tempare_type, th_dev_id, temp_buffer, sizeof(temp_buffer));
    for(index = 0; index < sizeof(temp_buffer); index++)
    {
        if(0xFF == temp_buffer[index])
        {
            break;
        }
    }
    GraphChannelDataAdd(screen_id, TEMPARE_GRAPH_CONTRL_ID, GRAPH_USE_CHANNEL_NUMBER, temp_buffer, index);

    memset(temp_buffer, 0x00, sizeof(temp_buffer));
//    TemHum_Get_History_Data(e_humidity_type, th_dev_id, temp_buffer, sizeof(temp_buffer));
    for(index = 0; index < sizeof(temp_buffer); index++)
    {
        if(0xFF == temp_buffer[index])
        {
            break;
        }
    }
    GraphChannelDataAdd(screen_id, HUMIDITY_GRAPH_CONTRL_ID, GRAPH_USE_CHANNEL_NUMBER, temp_buffer, index);
}


/******************************************************************************
函数名称： void Normal_Screen_Device_Infomation_Show(u16 screen_id, uint8_t cur_dev_number, s_dev_info *normal_dev_info)
函数版本： 1.00
作者    ： LJH
创建日期：2025.07.01
功能说明： 通用的界面设备信息显示函数
输入参数： screen_id 界面ID； cur_dev_number 当前设备总数(0-11)； normal_dev_info 设备信息结构体
输出参数： NONE
返回值  ： NONE
其它说明： 
******************************************************************************/
void Normal_Screen_Device_Infomation_Show(u16 screen_id, uint8_t cur_dev_number, s_dev_info *normal_dev_info)
{
    uint8_t contrl_id = 2;
    uint8_t index = 0;
    e_contrl_enable contrl_enable;
    e_button_status button_status;

    SetScreenUpdateEnable(0);   //停止更新屏幕
    /*根据界面ID和设备信息显示设备的状态信息*/
    contrl_id = 2;
    while(index < cur_dev_number)
    {
        if(e_device_disable == normal_dev_info[index].dev_enable)
        {
            AnimationPlayFrame(screen_id, (contrl_id + 0) + (index * 4), e_device_status_disable);
        }
        else if(e_device_enable == normal_dev_info[index].dev_enable)
        {
            AnimationPlayFrame(screen_id, (contrl_id + 0) + (index * 4), normal_dev_info[index].dev_status);    //显示设备在线状态
        }
        if(e_device_open == normal_dev_info[index].dev_open)
        {
            button_status = e_button_down;
        }
        else
        {
            button_status = e_button_up;
        }
        SetButtonValue(screen_id, (contrl_id + 2) + (index * 4), button_status);  //设置设备控制开关状态
        if((e_device_disable == normal_dev_info[index].dev_enable) \
        || (e_device_status_online != normal_dev_info[index].dev_status) \
        || (e_device_run_auto_mode == normal_dev_info[index].dev_run_mode))
        {
            contrl_enable = e_disable_contrl;
        }
        else
        {
            contrl_enable = e_enable_contrl;
        }
        SetControlEnable(screen_id, (contrl_id + 2) + (index * 4), contrl_enable);
        vTaskDelay(10);
        index++;
    }
    SetScreenUpdateEnable(1);   //立即更新屏幕
}

/******************************************************************************
函数名称： void Air_Screen_Device_Infomation_Show(u16 screen_id, uint8_t cur_dev_number, s_air_info *air_dev_info)
函数版本： 1.00
作者    ： LJH
创建日期：2025.07.01
功能说明： 空调的界面设备信息显示函数
输入参数： screen_id 界面ID； cur_dev_number 当前设备总数(0-11)； air_dev_info 设备信息结构体
输出参数： NONE
返回值  ： NONE
其它说明： 
******************************************************************************/
void Air_Screen_Device_Infomation_Show(u16 screen_id, uint8_t cur_dev_number, s_air_info *air_dev_info)
{
    uint8_t contrl_id = 2;
    uint8_t index = 0;
    e_contrl_enable contrl_enable;
    e_button_status button_status;

    SetScreenUpdateEnable(0);   //停止更新屏幕
    /*根据界面ID和设备信息显示设备的状态信息*/
    contrl_id = 2;
    while(index < cur_dev_number)
    {
        if(e_device_disable == air_dev_info[index].dev_info.dev_enable)
        {
            AnimationPlayFrame(screen_id, (contrl_id + 0) + (index * 4), e_device_status_disable);
        }
        else if(e_device_enable == air_dev_info[index].dev_info.dev_enable)
        {
            AnimationPlayFrame(screen_id, (contrl_id + 0) + (index * 4), air_dev_info[index].dev_info.dev_status);    //显示设备在线状态
        }
        if(e_device_open == air_dev_info[index].dev_info.dev_open)
        {
            button_status = e_button_down;
        }
        else
        {
            button_status = e_button_up;
        }
        SetButtonValue(screen_id, (contrl_id + 2) + (index * 4), button_status);  //设置设备控制开关状态
        if((e_device_disable == air_dev_info[index].dev_info.dev_enable) \
        || (e_device_status_online != air_dev_info[index].dev_info.dev_status) \
        || (e_device_run_auto_mode == air_dev_info[index].dev_info.dev_run_mode))
        {
            contrl_enable = e_disable_contrl;
        }
        else
        {
            contrl_enable = e_enable_contrl;
        }
        SetControlEnable(screen_id, (contrl_id + 2) + (index * 4), contrl_enable);
        vTaskDelay(10);
        index++;
    }
    SetScreenUpdateEnable(1);   //立即更新屏幕
}

/******************************************************************************
函数名称： void Smoke_Screen_Device_Infomation_Show(u16 screen_id, uint8_t cur_dev_number, s_smoke_info *smoke_dev_info)
函数版本： 1.00
作者    ： LJH
创建日期：2025.07.01
功能说明： 烟雾传感器界面的设备信息显示函数
输入参数： screen_id 界面ID； cur_dev_number 当前设备总数(0-11)； smoke_dev_info 设备信息结构体
输出参数： NONE
返回值  ： NONE
其它说明： 
******************************************************************************/
void Smoke_Screen_Device_Infomation_Show(u16 screen_id, uint8_t cur_dev_number, s_smoke_info *smoke_dev_info)
{
    uint8_t contrl_id = 2;
    uint8_t index = 0;

    SetScreenUpdateEnable(0);   //停止更新屏幕
    contrl_id = 2;
    while(index < cur_dev_number)
    {
        if(e_device_disable == smoke_dev_info[index].dev_enable)
        {
            AnimationPlayFrame(screen_id, (contrl_id + 2) + (index * 4), e_device_status_disable);
        }
        else if(e_device_enable == smoke_dev_info[index].dev_enable)
        {
            AnimationPlayFrame(screen_id, (contrl_id + 2) + (index * 4), smoke_dev_info[index].dev_status);    //显示设备在线状态
        }
        index++;
    }
    SetScreenUpdateEnable(1);   //立即更新屏幕
}

/******************************************************************************
函数名称： void TemHum_Screen_Device_Infomation_Show(u16 screen_id, uint8_t cur_dev_id, uint8_t dev_number, s_temp_humi_info *th_dev_info)
函数版本： 1.00
作者    ： LJH
创建日期：2025.07.01
功能说明： 温湿度界面显示温湿度设备信息
输入参数： screen_id 界面ID cur_dev_id 当前选中的设备ID(0-5) dev_number 温湿度设备数量 th_dev_info 温湿度设备信息结构体
输出参数： NONE
返回值  ： NONE
其它说明：
******************************************************************************/
void TemHum_Screen_Device_Infomation_Show(u16 screen_id, uint8_t cur_dev_id, uint8_t dev_number, s_temp_humi_info *th_dev_info)
{
    uint8_t contrl_id = 2;
    uint8_t index = 0;
    uint8_t *p_string = NULL;
    e_contrl_enable contrl_enable = e_disable_contrl;

    SetScreenUpdateEnable(0);   //停止更新屏幕
    TemHum_Text_Value_Show(screen_id, cur_dev_id, th_dev_info);  //显示当前设备的温湿度值
    TemHum_History_Graph_Value_Show(screen_id, cur_dev_id);     //显示当前设备的温湿度历史曲线图
    contrl_id = 6;
    while(index < dev_number)
    {
        if(e_device_disable == th_dev_info[index].dev_enable)
        {
            p_string = "禁用";
        }
        else if(e_device_enable == th_dev_info[index].dev_enable)
        {
            switch (th_dev_info[index].dev_status)
            {
            case e_device_status_online:
                p_string = "在线";
                break;
            case e_device_status_offline:
                p_string = "离线";
                break;
            case e_device_status_error:
                p_string = "异常";
                break;
            case e_device_status_disable:
                p_string = "禁用";
                break;
            
            default:
                break;
            }
        }
        SetTextValue(screen_id, (contrl_id + 3) + (index * 4), (uint8_t*)p_string);
        if((e_device_disable == th_dev_info[index].dev_enable) || (e_device_status_online != th_dev_info[index].dev_status))
        {
            contrl_enable = e_disable_contrl;
        }
        else
        {
            contrl_enable = e_enable_contrl;
        }
        SetControlEnable(screen_id, (contrl_id + 0) + (index * 4), contrl_enable);
        vTaskDelay(10);
        index++;
    }
    SetScreenUpdateEnable(1);   //立即更新屏幕
}

/******************************************************************************
函数名称： void Normal_Set_Screen_Config_Info_Show(u16 screen_id, uint8_t cur_dev_id, s_dev_info *normal_dev_info)
函数版本： 1.00
作者    ： LJH
创建日期：2025.07.01
功能说明： 通用设备配置界面各项参数显示函数
输入参数： screen_id 界面ID； cur_dev_id 当前设备ID(0-11)； normal_dev_info 设备信息结构体
输出参数： NONE
返回值  ： NONE
其它说明： 支持加热配置界面、风机配置界面、除湿配置界面、照明配置界面
******************************************************************************/
void Normal_Set_Screen_Config_Info_Show(u16 screen_id, uint8_t cur_dev_id, s_dev_info *normal_dev_info)
{
    uint8_t index = 0;
    uint8_t fill_zero = 2;
    e_visible_enable visible;

    SetTextInt32(screen_id, 10, normal_dev_info[cur_dev_id].open_time.hours, 0, fill_zero);
    SetTextInt32(screen_id, 11, normal_dev_info[cur_dev_id].open_time.minutes, 0, fill_zero);
    SetTextInt32(screen_id, 12, normal_dev_info[cur_dev_id].open_time.sec, 0, fill_zero);
     vTaskDelay(10);
    SetTextInt32(screen_id, 13, normal_dev_info[cur_dev_id].close_time.hours, 0, fill_zero);
    SetTextInt32(screen_id, 14, normal_dev_info[cur_dev_id].close_time.minutes, 0, fill_zero);
    SetTextInt32(screen_id, 15, normal_dev_info[cur_dev_id].close_time.sec, 0, fill_zero);
    fill_zero = Hw_Check_Fill_Zero(normal_dev_info[cur_dev_id].mb_id);
    SetTextInt32(screen_id, 4,  normal_dev_info[cur_dev_id].mb_id, 0, fill_zero);
    fill_zero = Hw_Check_Fill_Zero(normal_dev_info[cur_dev_id].dev_id);
    SetTextInt32(screen_id, 45, normal_dev_info[cur_dev_id].dev_id, 0, fill_zero);

    if(e_screen_light_set == screen_id)
    {
        return ;    //照明配置界面到此就结束了
    }
     vTaskDelay(10);
    fill_zero = Hw_Check_Fill_Zero(normal_dev_info[cur_dev_id].lower_threshold_value);
    SetTextInt32(screen_id, 19, normal_dev_info[cur_dev_id].lower_threshold_value, 0, fill_zero);   //下限阈值
    fill_zero = Hw_Check_Fill_Zero(normal_dev_info[cur_dev_id].upper_limit_threshold);
    SetTextInt32(screen_id, 22, normal_dev_info[cur_dev_id].upper_limit_threshold, 0, fill_zero);   //上限阈值
    fill_zero = Hw_Check_Fill_Zero(normal_dev_info[cur_dev_id].relation_num);
    SetTextInt32(screen_id, 25, normal_dev_info[cur_dev_id].relation_num, 0, fill_zero);
    vTaskDelay(10);
    //先设值再决定是否隐藏控件
    for(index = 0; index < normal_dev_info[cur_dev_id].relation_num; index++)
    {
        fill_zero = Hw_Check_Fill_Zero(normal_dev_info[cur_dev_id].relation_id[index]);
        SetTextInt32(screen_id, 28 + (index * 3), normal_dev_info[cur_dev_id].relation_id[index], 0, fill_zero);
    }
    if(e_device_enable == normal_dev_info[cur_dev_id].dev_enable)
    {//设备使能
        for(index = 18; index <= 23; index++)
        {
            if(0 == normal_dev_info[cur_dev_id].relation_num)
            {
                visible = e_enable_visible;
            }
            else
            {
                visible = e_disable_visible;
            }
            SetControlVisiable(screen_id, index, visible);
        }
        vTaskDelay(10);
        for(index = 0; index < RELATION_DEV_MAX_NUM; index++)
        {
            if(index < normal_dev_info[cur_dev_id].relation_num)
            {
                visible = e_disable_visible;
            }
            else
            {
                visible = e_enable_visible;
            }
            SetControlVisiable(screen_id, 27 + (index * 3), visible);
            SetControlVisiable(screen_id, 28 + (index * 3), visible);
            SetControlVisiable(screen_id, 29 + (index * 3), visible);
            vTaskDelay(10);
        }
    }
}

/******************************************************************************
函数名称： void Normal_Screen_Device_Setting_Show(u16 screen_id, uint8_t cur_dev_id, s_dev_info *normal_dev_info)
函数版本： 1.00
作者    ： LJH
创建日期：2025.07.01
功能说明： 通用的设备配置界面显示函数
输入参数： screen_id 界面ID； cur_dev_id 当前设备ID(0-11)； normal_dev_info 设备信息结构体
输出参数： NONE
返回值  ： NONE
其它说明： 支持加热配置界面、风机配置界面、除湿配置界面、照明配置界面
******************************************************************************/
void Normal_Screen_Device_Setting_Show(u16 screen_id, uint8_t cur_dev_id, s_dev_info *normal_dev_info)
{
    uint8_t contrl_start_id = NORMAL_SET_SCREEN_START_CONTRL_ID;
    uint8_t max_contrl_num = 0;
    e_visible_enable visible = e_enable_visible;
    e_contrl_enable contrl_enable;
    e_button_status button_status;

    SetScreenUpdateEnable(0);   //停止更新屏幕    
    if(e_screen_light_set == screen_id)
    {
        max_contrl_num = LIGHT_SET_SCREEN_USE_MAX_CONTRL_ID;
    }
    else
    {
        max_contrl_num = NORMAL_SET_SCREEN_USE_MAX_CONTRL_ID;
    }
    if((e_device_disable == normal_dev_info[cur_dev_id].dev_enable))
    {
        //禁用设备了
        visible = e_enable_visible;
        button_status = e_button_up;   //弹起
    }
    else
    {
        //正常启用了
        visible = e_disable_visible;
        button_status = e_button_down;   //按下
    }
    SetButtonValue(screen_id, SET_SCREEN_ENABLE_DEV_CONTRL_ID, button_status);
    contrl_start_id = NORMAL_SET_SCREEN_START_CONTRL_ID;
    for(; contrl_start_id <= max_contrl_num; contrl_start_id++)
    {
        SetControlVisiable(screen_id, contrl_start_id, visible);
        vTaskDelay(10);
    }

    if((e_device_run_auto_mode == normal_dev_info[cur_dev_id].dev_run_mode))
    {
        contrl_enable = e_enable_contrl;
        button_status = e_button_down;   //按下
    }
    else if(e_device_run_manual_mode == normal_dev_info[cur_dev_id].dev_run_mode)
    {
        contrl_enable = e_disable_contrl;
        button_status = e_button_up;   //弹起
    }
    SetButtonValue(screen_id, SET_SCREEN_AUTO_CONTRL_ID, button_status);
    contrl_start_id = NORMAL_SET_SCREEN_AUTO_CONTRL_ID;
    if(e_screen_light_set == screen_id)
    {
        max_contrl_num = LIGHT_SET_SCREEN_AUTO_MAX_CONTRL;
    }
    else
    {
        max_contrl_num = NORMAL_SET_SCRENN_AUTO_MAX_CONTRL;
    }
    for(; contrl_start_id <= max_contrl_num; contrl_start_id++)
    {
        SetControlEnable(screen_id, contrl_start_id, contrl_enable);
        vTaskDelay(10);
    }
    Normal_Set_Screen_Config_Info_Show(screen_id, cur_dev_id, normal_dev_info);
    SetScreenUpdateEnable(1);   //立即更新屏幕
}

/******************************************************************************
函数名称： void Air_Set_Screen_Config_Info_Show(u16 screen_id, uint8_t cur_dev_id, s_air_info *air_dev_info)
函数版本： 1.00
作者    ： LJH
创建日期：2025.07.01
功能说明： 空调设备配置界面各项参数显示函数
输入参数： screen_id 界面ID； cur_dev_id 当前设备ID(0-11)； air_dev_info 设备信息结构体
输出参数： NONE
返回值  ： NONE
其它说明： 支持空调配置界面
******************************************************************************/
void Air_Set_Screen_Config_Info_Show(u16 screen_id, uint8_t cur_dev_id, s_air_info *air_dev_info)
{
    uint8_t *p_string = NULL;
    uint8_t index = 0, fill_zero = 0;
    e_visible_enable visible = e_enable_visible;

    switch (air_dev_info[cur_dev_id].air_mode)
    {
    case e_air_mode_refriger:
        p_string = "制冷";
        break;
    case e_air_mode_heating:
        p_string = "制热";
        break;
    case e_air_mode_air_supply:
        p_string = "送风";
        break;
    case e_air_mode_dehumidifica:
        p_string = "除湿";
        break;
    case e_air_mode_auto:
        p_string = "自动";
        break;
    
    default:
        break;
    }
    SetTextValue(screen_id, 10, p_string);

    switch (air_dev_info[cur_dev_id].fan_level)
    {
    case e_air_fan_level_none:
        p_string = "无风";
        break;
    case e_air_fan_level_low:
        p_string = "低风";
        break;
    case e_air_fan_level_normal:
        p_string = "中风";
        break;
    case e_air_fan_level_hight:
        p_string = "高风";
        break;
    
    default:
        break;
    }
    SetTextValue(screen_id, 15, p_string);
    vTaskDelay(10);
    fill_zero = Hw_Check_Fill_Zero(air_dev_info[cur_dev_id].air_run_tem);
    SetTextInt32(screen_id, 20, air_dev_info[cur_dev_id].air_run_tem, 0, fill_zero);
    fill_zero = Hw_Check_Fill_Zero(air_dev_info[cur_dev_id].dev_info.upper_limit_threshold);
    SetTextInt32(screen_id, 23, air_dev_info[cur_dev_id].dev_info.upper_limit_threshold, 0, fill_zero);
    fill_zero = Hw_Check_Fill_Zero(air_dev_info[cur_dev_id].dev_info.lower_threshold_value);
    SetTextInt32(screen_id, 26, air_dev_info[cur_dev_id].dev_info.lower_threshold_value, 0, fill_zero);
    fill_zero = Hw_Check_Fill_Zero(air_dev_info[cur_dev_id].dev_info.mb_id);
    SetTextInt32(screen_id, 4,  air_dev_info[cur_dev_id].dev_info.mb_id, 0, fill_zero);
    fill_zero = Hw_Check_Fill_Zero(air_dev_info[cur_dev_id].dev_info.dev_id);
    SetTextInt32(screen_id, 58, air_dev_info[cur_dev_id].dev_info.dev_id, 0, fill_zero);
    vTaskDelay(10);
    fill_zero = 2;
    SetTextInt32(screen_id, 29, air_dev_info[cur_dev_id].dev_info.open_time.hours, 0, fill_zero);
    SetTextInt32(screen_id, 30, air_dev_info[cur_dev_id].dev_info.open_time.minutes, 0, fill_zero);
    SetTextInt32(screen_id, 31, air_dev_info[cur_dev_id].dev_info.open_time.sec, 0, fill_zero);
    vTaskDelay(10);
    SetTextInt32(screen_id, 32, air_dev_info[cur_dev_id].dev_info.close_time.hours, 0, fill_zero);
    SetTextInt32(screen_id, 33, air_dev_info[cur_dev_id].dev_info.close_time.minutes, 0, fill_zero);
    SetTextInt32(screen_id, 34, air_dev_info[cur_dev_id].dev_info.close_time.sec, 0, fill_zero);
    vTaskDelay(10);
    fill_zero = Hw_Check_Fill_Zero(air_dev_info[cur_dev_id].dev_info.relation_num);
    SetTextInt32(screen_id, 38, air_dev_info[cur_dev_id].dev_info.relation_num, 0, fill_zero);

    for(index = 0; index < air_dev_info[cur_dev_id].dev_info.relation_num; index++)
    {
        fill_zero = Hw_Check_Fill_Zero(air_dev_info[cur_dev_id].dev_info.relation_id[index]);
        SetTextInt32(screen_id, 41 + (index * 3), air_dev_info[cur_dev_id].dev_info.relation_id[index], 0, fill_zero);
    }
    vTaskDelay(10);
    if(e_device_enable == air_dev_info[cur_dev_id].dev_info.dev_enable)
    {
        for(index = 22; index <= 27; index++)
        {
            if(0 == air_dev_info[cur_dev_id].dev_info.relation_num)
            {
                visible = e_enable_visible;
            }
            else
            {
                visible = e_disable_visible;
            }
            SetControlVisiable(screen_id, index, visible);
        }
        vTaskDelay(10);
        for(index = 0; index < RELATION_DEV_MAX_NUM; index++)
        {
            if(index < air_dev_info[cur_dev_id].dev_info.relation_num)
            {
                visible = e_disable_visible;
            }
            else
            {
                visible = e_enable_visible;
            }
            SetControlVisiable(screen_id, 40 + (index * 3), visible);
            SetControlVisiable(screen_id, 41 + (index * 3), visible);
            SetControlVisiable(screen_id, 42 + (index * 3), visible);
            vTaskDelay(10);
        }
    }
}

/******************************************************************************
函数名称： void Air_Screen_Device_Setting_Show(u16 screen_id, uint8_t cur_dev_id, s_air_info *air_dev_info)
函数版本： 1.00
作者    ： LJH
创建日期：2025.07.01
功能说明： 空调设备配置界面显示函数
输入参数： screen_id 界面ID； cur_dev_id 当前设备ID(0-11)； air_dev_info 设备信息结构体
输出参数： NONE
返回值  ： NONE
其它说明： 支持空调配置界面
******************************************************************************/
void Air_Screen_Device_Setting_Show(u16 screen_id, uint8_t cur_dev_id, s_air_info *air_dev_info)
{
    uint8_t contrl_start_id = 0;
    uint8_t max_contrl_num = 0;    
    e_visible_enable visible = e_enable_visible;
    e_contrl_enable contrl_enable;
    e_button_status button_status;
    SetScreenUpdateEnable(0);   //停止更新屏幕    
    if(e_device_disable == air_dev_info[cur_dev_id].dev_info.dev_enable)
    {
        visible = e_enable_visible;
        button_status = e_button_up;   //弹起
    }
    else
    {
        visible = e_disable_visible;
        button_status = e_button_down;   //按下
    }
    SetButtonValue(screen_id, SET_SCREEN_ENABLE_DEV_CONTRL_ID, button_status);
    contrl_start_id = NORMAL_SET_SCREEN_START_CONTRL_ID;
    max_contrl_num = AIR_SET_SCREEN_USE_MAX_CONTRL_ID; 
    for(; contrl_start_id <= max_contrl_num; contrl_start_id++)
    {
        SetControlVisiable(screen_id, contrl_start_id, visible);
        vTaskDelay(2);
    }

    if(e_device_run_auto_mode == air_dev_info[cur_dev_id].dev_info.dev_run_mode)
    {
        contrl_enable = e_enable_contrl;
        button_status = e_button_down;   //按下
    }
    else if(e_device_run_manual_mode == air_dev_info[cur_dev_id].dev_info.dev_run_mode)
    {
        contrl_enable = e_disable_contrl;
        button_status = e_button_up;   //弹起
    }
    SetButtonValue(screen_id, SET_SCREEN_AUTO_CONTRL_ID, button_status);
    contrl_start_id = AIR_SET_SCREEN_AUTO_CONTRL_ID;
    max_contrl_num = AIR_SET_SCREEN_AUTO_MAX_CONTRL;
    for(; contrl_start_id <= max_contrl_num; contrl_start_id++)
    {
        SetControlEnable(screen_id, contrl_start_id, contrl_enable);
        vTaskDelay(2);
    }
    Air_Set_Screen_Config_Info_Show(screen_id, cur_dev_id, air_dev_info);
    SetScreenUpdateEnable(1);   //立即更新屏幕
}

/******************************************************************************
函数名称： void Smoke_Screen_Device_Setting_Show(u16 screen_id, uint8_t cur_dev_id, s_smoke_info *smoke_dev_info)
函数版本： 1.00
作者    ： LJH
创建日期：2025.07.01
功能说明： 烟雾传感器设备配置界面显示函数
输入参数： screen_id 界面ID； cur_dev_id 当前设备ID(0-11)； smoke_dev_info 设备信息结构体
输出参数： NONE
返回值  ： NONE
其它说明： 支持烟雾配置界面
******************************************************************************/
void Smoke_Screen_Device_Setting_Show(u16 screen_id, uint8_t cur_dev_id, s_smoke_info *smoke_dev_info)
{
    uint8_t fill_zero = 2;
    uint8_t contrl_start_id = NORMAL_SET_SCREEN_START_CONTRL_ID;
    uint8_t max_contrl_num = SMOKE_SET_SCREEN_USE_MAX_CONTRL_ID;
    e_visible_enable visible = e_enable_visible;
    e_button_status button_status;
    SetScreenUpdateEnable(0);   //停止更新屏幕
    if(e_device_disable == smoke_dev_info[cur_dev_id].dev_enable)
    {
        visible = e_enable_visible;
        button_status = e_button_up;   //弹起
    }
    else
    {
        visible = e_disable_visible;
        button_status = e_button_down;   //按下
    }
    SetButtonValue(screen_id, SET_SCREEN_ENABLE_DEV_CONTRL_ID, button_status);
    fill_zero = Hw_Check_Fill_Zero(smoke_dev_info[cur_dev_id].mb_id);
    SetTextInt32(screen_id, 4,  smoke_dev_info[cur_dev_id].mb_id, 0, fill_zero);
    fill_zero = Hw_Check_Fill_Zero(smoke_dev_info[cur_dev_id].dev_id);
    SetTextInt32(screen_id, 10, smoke_dev_info[cur_dev_id].dev_id, 0, fill_zero);
    
    for(; contrl_start_id <= max_contrl_num; contrl_start_id++)
    {
        SetControlVisiable(screen_id, contrl_start_id, visible);
        vTaskDelay(10);
    }
    if(e_device_enable == smoke_dev_info[cur_dev_id].dev_enable)
    {
        fill_zero = Hw_Check_Fill_Zero(smoke_dev_info[cur_dev_id].alarm_value);
        SetTextInt32(screen_id, 0x08, smoke_dev_info[cur_dev_id].alarm_value, 0, fill_zero);
    }
    SetScreenUpdateEnable(1);   //立即更新屏幕
}

/******************************************************************************
函数名称： void TemHum_Screen_Device_SettingShow(u16 screen_id, uint8_t cur_dev_id, s_temp_humi_info *th_dev_info)
函数版本： 1.00
作者    ： LJH
创建日期：2025.07.01
功能说明： 温湿度设备配置界面配置信息显示
输入参数： screen_id 界面ID cur_dev_id 温湿度设备id； th_dev_info 温湿度设备信息结构体
输出参数： NONE
返回值  ： NONE
其它说明：
******************************************************************************/
void TemHum_Screen_Device_SettingShow(u16 screen_id, uint8_t cur_dev_id, s_temp_humi_info *th_dev_info)
{
    uint8_t fill_zero = 0;
    e_visible_enable visible;
    e_button_status button_status;
    if(e_device_disable == th_dev_info[cur_dev_id].dev_enable)
    {
        visible = e_enable_visible;
        button_status = e_button_up;
    }
    else
    {
        visible = e_disable_visible;
        button_status = e_button_down;
    }
    SetScreenUpdateEnable(0);   //停止更新屏幕
    SetButtonValue(screen_id, 6, button_status);
    fill_zero = Hw_Check_Fill_Zero(th_dev_info[cur_dev_id].mb_id);
    SetTextInt32(screen_id, 4,  th_dev_info[cur_dev_id].mb_id, 0, fill_zero);
    fill_zero = Hw_Check_Fill_Zero(th_dev_info[cur_dev_id].dev_id);
    SetTextInt32(screen_id, 19, th_dev_info[cur_dev_id].dev_id, 0, fill_zero);
    fill_zero = Hw_Check_Fill_Zero(th_dev_info[cur_dev_id].temp_upper_limit_threshold);
    SetTextInt32(screen_id, 8, th_dev_info[cur_dev_id].temp_upper_limit_threshold, 0, fill_zero);
    fill_zero = Hw_Check_Fill_Zero(th_dev_info[cur_dev_id].temp_lower_threshold_value);
    SetTextInt32(screen_id, 11, th_dev_info[cur_dev_id].temp_lower_threshold_value, 0, fill_zero);
    fill_zero = Hw_Check_Fill_Zero(th_dev_info[cur_dev_id].humi_upper_limit_threshold);
    SetTextInt32(screen_id, 14, th_dev_info[cur_dev_id].humi_upper_limit_threshold, 0, fill_zero);
    fill_zero = Hw_Check_Fill_Zero(th_dev_info[cur_dev_id].humi_lower_threshold_value);
    SetTextInt32(screen_id, 17, th_dev_info[cur_dev_id].humi_lower_threshold_value, 0, fill_zero);
    vTaskDelay(10);
    for(uint8_t i = 0; i <= (18 - 7); i++)
    {
        SetControlVisiable(screen_id, 7 + i, visible);
    }
    SetScreenUpdateEnable(1);   //立即更新屏幕
}

/******************************************************************************
函数名称： void Dev_Infomation_Screen_Show(u16 screen_id)
函数版本： 1.00
作者    ： LJH
创建日期：2025.07.01
功能说明： 设备信息界面显示函数
输入参数： screen_id 界面ID；
输出参数： NONE
返回值  ： NONE
其它说明： 
******************************************************************************/
void Dev_Infomation_Screen_Show(u16 screen_id)
{
    uint8_t buffer1[16] = { 0 };
    uint8_t buffer2[16] = { 0 };
    uint8_t buffer3[8] = { 0 };
    uint8_t buffer4[8] = { 0 };
    uint8_t i = 0, fill_zero = 0;
    uint32_t serail_baud = 0;

    Hw_Itoa(yt8522_tcp.des_ip[0], buffer1, 10);
    i = GetStringLen((uint8_t*)buffer1);
    buffer1[i++] = 0x2E;  //'.'
    Hw_Itoa(yt8522_tcp.des_ip[1], &buffer1[i], 10);
    i = GetStringLen((uint8_t*)buffer1);
    buffer1[i++] = 0x2E;  //'.'
    Hw_Itoa(yt8522_tcp.des_ip[2], &buffer1[i], 10);
    i = GetStringLen((uint8_t*)buffer1);
    buffer1[i++] = 0x2E;  //'.'
    Hw_Itoa(yt8522_tcp.des_ip[3], &buffer1[i], 10);

    
    Hw_Itoa(yt8522_tcp.local_ip[0], buffer2, 10);
    i = GetStringLen((uint8_t*)buffer2);
    buffer2[i++] = 0x2E;  //'.'
    Hw_Itoa(yt8522_tcp.local_ip[1], &buffer2[i], 10);
    i = GetStringLen((uint8_t*)buffer2);
    buffer2[i++] = 0x2E;  //'.'
    Hw_Itoa(yt8522_tcp.local_ip[2], &buffer2[i], 10);
    i = GetStringLen((uint8_t*)buffer2);
    buffer2[i++] = 0x2E;  //'.'
    Hw_Itoa(yt8522_tcp.local_ip[3], &buffer2[i], 10);

    i = 0;
    buffer3[i++] = 0x56;    //'V'
    buffer3[i++] = (SOFT_VER / 100) + '0';
    buffer3[i++] = 0x2E;    //'.'
    buffer3[i++] = ((SOFT_VER / 10) % 10) + '0';
    buffer3[i++] = 0x2E;    //'.'
    buffer3[i++] = (SOFT_VER % 10) + '0';
    
    i = 0;
    buffer4[i++] = 0x56;    //'V'
    buffer4[i++] = (HARD_VER / 100) + '0';
    buffer4[i++] = 0x2E;    //'.'
    buffer4[i++] = ((HARD_VER / 10) % 10) + '0';
    buffer4[i++] = 0x2E;    //'.'
    buffer4[i++] = (HARD_VER % 10) + '0';

    SetScreenUpdateEnable(0);   //停止更新屏幕
    BatchBegin(screen_id);
    BatchSetText(5, (uint8_t*)buffer1);      //目标IP
    BatchSetText(9, (uint8_t*)buffer2);      //自身IP
    BatchSetText(13, buffer3);          //软件版本号
    BatchSetText(15, buffer4);          //硬件版本号
    BatchEnd();

    fill_zero = Hw_Check_Fill_Zero(yt8522_tcp.des_port);
    SetTextInt32(screen_id, 7, yt8522_tcp.des_port, 0, fill_zero); //目标端口号
    fill_zero = Hw_Check_Fill_Zero(yt8522_tcp.local_port);
    SetTextInt32(screen_id, 11, yt8522_tcp.local_port, 0, fill_zero);//自身端口号
//    serail_baud = Get_VisualTFT_Usart_Baudrate(1);;
//    fill_zero = Hw_Check_Fill_Zero(serail_baud);
//    SetTextInt32(screen_id, 17, serail_baud, 0, fill_zero);//通道一波特率
//    serail_baud = Get_VisualTFT_Usart_Baudrate(2);;
//    fill_zero = Hw_Check_Fill_Zero(serail_baud);
//    SetTextInt32(screen_id, 19, serail_baud, 0, fill_zero);//通道二波特率
//    serail_baud = Get_VisualTFT_Usart_Baudrate(3);;
//    fill_zero = Hw_Check_Fill_Zero(serail_baud);
//    SetTextInt32(screen_id, 21, serail_baud, 0, fill_zero);//通道三波特率
//    serail_baud = Get_VisualTFT_Usart_Baudrate(0);
//    fill_zero = Hw_Check_Fill_Zero(serail_baud);
//    SetTextInt32(screen_id, 23, serail_baud, 0, fill_zero);//串口屏波特率
    
    SetScreenUpdateEnable(1);   //立即更新屏幕
}

/******************************************************************************
函数名称： void Network_Item_Status_Show(e_internet_status net_status)
函数版本： 1.00
作者    ： LJH
创建日期：2025.07.01
功能说明： 设备网络图标显示函数
输入参数： net_status 当前网络状态
输出参数： NONE
返回值  ： NONE
其它说明： 图标中帧号0为离线状态，帧号1为在线状态
******************************************************************************/
void Network_Item_Status_Show(e_internet_status net_status)
{
    AnimationPlayFrame(e_screen_master1, NETWORK_ITEM_CONTROL_ID, net_status);
    AnimationPlayFrame(e_screen_master2, NETWORK_ITEM_CONTROL_ID, net_status);
}

/******************************************************************************
函数名称： void Histroy_Alarm_Record_Set_Event(e_record_alarm_id alarm_value)
函数版本： 1.00
作者    ： LJH
创建日期：2025.07.01
功能说明： 对记录控件触发一个告警
输入参数： alarm_value 触发的告警值
输出参数： NONE
返回值  ： NONE
其它说明： 
******************************************************************************/
void Histroy_Alarm_Record_Set_Event(e_record_alarm_id alarm_value)
{
    Record_SetEvent(e_screen_alarm_history, HISTROY_ALARM_RECORD_CONTROL_ID, alarm_value, 0);
}

/******************************************************************************
函数名称： void Histroy_Alarm_Record_Reset_Event(e_record_alarm_id alarm_value)
函数版本： 1.00
作者    ： LJH
创建日期：2025.07.01
功能说明： 对记录控件解除一个告警
输入参数： alarm_value 告警值
输出参数： NONE
返回值  ： NONE
其它说明： 
******************************************************************************/
void Histroy_Alarm_Record_Reset_Event(e_record_alarm_id alarm_value)
{
    Record_ResetEvent(e_screen_alarm_history, HISTROY_ALARM_RECORD_CONTROL_ID, alarm_value, 0);
}
