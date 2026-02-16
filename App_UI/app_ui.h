#ifndef __APP_UI_H
#define __APP_UI_H

// 对外只暴露这两个接口，Main 函数瞬间清爽！

// 1. 系统启动
// 职责：初始化 LVGL 内核、挂载驱动、启动第一个页面
void App_UI_Init(void);

// 2. 主循环调度
// 职责：处理 LVGL 定时器 (lv_timer_handler) 和 全局硬件事件
void App_UI_Loop(void);

#endif /* __APP_UI_H */