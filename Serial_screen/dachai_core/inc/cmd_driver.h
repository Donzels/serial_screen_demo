/******************************************************************************

版权所有：华为电气科技股份有限公司 
版本号：  1.00  
文件名：  .h 
生成日期：2025.07.01
作者：    LJH
功能说明：
修改记录： 
******************************************************************************/

#ifndef __CMD_DRIVER_H__
#define __CMD_DRIVER_H__

/*------------------------------- 头文件 --------------------------------------
*/
#include "VisualTFT_Task.h"
#include "Lwip_Task.h"

#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <limits.h>

/*------------------------------- 宏定义/常量-----------------------------------
*/

/*------------------------------ 枚举定义 -------------------------------------
*/
typedef enum
{
    e_button_up = 0,        //按键弹起
    e_button_down,          //按键按下
}e_button_status;

typedef enum
{
    e_disable_contrl = 0,//禁能控件
    e_enable_contrl,     //使能控件
}e_contrl_enable;

typedef enum
{
    e_enable_visible = 0,   //隐藏控件
    e_disable_visible,      //隐藏控件解除
}e_visible_enable;


/*----------------------------- 结构体定义 ------------------------------------
*/

/*----------------------------- 联合体定义 ------------------------------------
*/

/*---------------------------- 全局变量定义 -----------------------------------
*/

/*------------------------------ 函数声明 -------------------------------------
*/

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
int32_t Hw_Atoi(uint8_t *str);

uint8_t Hw_Buffer_Atoh(uint8_t *in_data, uint32_t in_length, uint8_t *out_data, uint32_t *out_length);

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
uint8_t Hw_Itoa(int32_t value, uint8_t* buffer, int32_t base);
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
void Normal_Screen_Init_Function(uint8_t screen_id, uint8_t dev_number, s_dev_info *normal_dev_info);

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
void Air_Screen_Init_Function(uint8_t screen_id, uint8_t dev_number, s_air_info *air_dev_info);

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
void Smoke_Screen_Init_Function(uint8_t screen_id, uint8_t dev_number, s_smoke_info *smoke_dev_info);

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
void TemHum_Screen_Init_Function(u16 screen_id, uint8_t dev_number, s_temp_humi_info *th_dev_info);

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
void TemHum_Text_Value_Show(u16 screen_id, uint8_t th_dev_id, s_temp_humi_info *th_dev_info);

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
******************************************************************************/
void TemHum_History_Graph_Value_Show(u16 screen_id, uint8_t th_dev_id);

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
void Normal_Screen_Device_Infomation_Show(u16 screen_id, uint8_t cur_dev_number, s_dev_info *normal_dev_info);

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
void Air_Screen_Device_Infomation_Show(u16 screen_id, uint8_t cur_dev_number, s_air_info *air_dev_info);

/******************************************************************************
函数名称： void Smoke_Screen_Device_Infomation_Show(u16 screen_id, uint8_t cur_dev_number, s_smoke_info *smoke_dev_info)
函数版本： 1.00
作者    ： LJH
创建日期：2025.07.01
功能说明： 通用的界面设备信息显示函数
输入参数： screen_id 界面ID； cur_dev_number 当前设备总数(0-11)； smoke_dev_info 设备信息结构体
输出参数： NONE
返回值  ： NONE
其它说明： 
******************************************************************************/
void Smoke_Screen_Device_Infomation_Show(u16 screen_id, uint8_t cur_dev_number, s_smoke_info *smoke_dev_info);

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
void TemHum_Screen_Device_Infomation_Show(u16 screen_id, uint8_t cur_dev_id, uint8_t dev_number, s_temp_humi_info *th_dev_info);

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
void Normal_Screen_Device_Setting_Show(u16 screen_id, uint8_t cur_dev_id, s_dev_info *normal_dev_info);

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
void Air_Screen_Device_Setting_Show(u16 screen_id, uint8_t cur_dev_id, s_air_info *air_dev_info);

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
void Smoke_Screen_Device_Setting_Show(u16 screen_id, uint8_t cur_dev_id, s_smoke_info *smoke_dev_info);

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
void TemHum_Screen_Device_SettingShow(u16 screen_id, uint8_t cur_dev_id, s_temp_humi_info *th_dev_info);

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
void Dev_Infomation_Screen_Show(u16 screen_id);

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
void Network_Item_Status_Show(e_internet_status net_status);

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
void Histroy_Alarm_Record_Set_Event(e_record_alarm_id alarm_value);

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
void Histroy_Alarm_Record_Reset_Event(e_record_alarm_id alarm_value);

#endif
