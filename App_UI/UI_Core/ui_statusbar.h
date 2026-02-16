#ifndef UI_STATUSBAR_H
#define UI_STATUSBAR_H

#include "lvgl.h"

// 初始化状态栏 (在 App_UI_Init 调用)
void UI_StatusBar_Init(void);

// 更新接口 (可以在 App_UI_Loop 或 定时器里调用)
// 比如：UI_StatusBar_Update(25, 80, true); // 25℃, 80%电量, WiFi连接
void UI_StatusBar_Update(int temp_c, int battery_pct, bool wifi_connected, int fps, int mem_used);

// 设置时间字符串 (格式如 "12:30")
void UI_StatusBar_SetTime(const char *time_str);

// [新增] 召唤/隐藏状态栏
void UI_StatusBar_Show(bool show);
// [新增] 切换状态
void UI_StatusBar_Toggle(void);



#endif // UI_STATUSBAR_H