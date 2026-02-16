#ifndef __HEADFILE_H
#define __HEADFILE_H

/*********************本文件用于头文件统一管理*********************/

#include "./SYSTEM/sys/sys.h"
#include "./SYSTEM/usart/usart.h"
#include "./SYSTEM/delay/delay.h"
#include "./SYSTEM/spi/spi.h"
#include "./SYSTEM/iic/iic.h"
#include "./SYSTEM/tim/tim.h"
#include "./SYSTEM/qspi/qspi.h"
#include "./SYSTEM/mdma/mdma.h"
#include "./SYSTEM/dma2d/bsp_dma2d.h"

#include "./SYSTEM/test/test.h"


#include "./my_drivers/wdg.h"
#include "./my_drivers/tim.h"
//#include "./my_drivers/uart.h"
#include "./my_drivers/o_pwm.h"     //pwm输出函数
#include "./my_drivers/o_cap.h"     //cap输入捕获捕获函数

#include "./my_drivers/www_touch.h"
#include "./my_drivers/www_st7789_driver.h"
#include "./my_drivers/www_cst816t_driver.h"
#include "./my_drivers/www_sh8601z_driver.h"
#include "./my_drivers/www_cst820_driver.h"
#include "./my_drivers/soft_iic.h"
#include "./amoled.h"


#include "./My_Graph/www_graph.h"

#include "./LCD_1in69/DEV_Config.h"
#include "./LCD_1in69/GUI_Paint.h"
#include "./LCD_1in69/LCD_1in69.h"

#include "./BSP/LED/led.h"

#include "lvgl.h"

#include "./App_UI/app_ui.h"

#endif
