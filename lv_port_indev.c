#include "lvgl.h"
#include "./my_drivers/www_cst820_driver.h"


static void touchpad_read(lv_indev_drv_t * indev_drv, lv_indev_data_t * data)
{
    static Touch_Data_t t;
    
    // ?? 简单粗暴：直接读！不判断 INT 引脚！
    // 硬件 I2C 很快，即使没触摸，读一次也就几百微秒，不会卡顿。
    // 这样能 100% 保证不错过任何触摸信号。
    if(CST820_Read_Touch(&t) && t.is_pressed) 
    {
        data->state = LV_INDEV_STATE_PR; 
        data->point.x = t.x;
        data->point.y = t.y;
        
        // 如果发现方向反了，请在这里修改：
        // data->point.x = t.y;
        // data->point.y = t.x;
        
//        data->point.x = 459 - t.x;
//        data->point.y = 459 - t.y;

        // 边界保护 (防止算成负数)
        if(data->point.x < 0) data->point.x = 0;
        if(data->point.y < 0) data->point.y = 0;
    } 
    else 
    {
        data->state = LV_INDEV_STATE_REL; 
    }
}
// 初始化函数
void lv_port_indev_init(void)
{
    static lv_indev_drv_t indev_drv;

    // 1. 初始化输入驱动
    lv_indev_drv_init(&indev_drv);
    
    // 2. 设置类型为指针 (像鼠标一样)
    indev_drv.type = LV_INDEV_TYPE_POINTER;
    
    // 3. 注册读取回调
    indev_drv.read_cb = touchpad_read;
    
    // 4. 注册！
    lv_indev_drv_register(&indev_drv);
}