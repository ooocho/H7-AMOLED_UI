#ifndef UI_MANAGER_H
#define UI_MANAGER_H

#include "lvgl.h"

// ==========================================
// 1. 配置区域
// ==========================================
#define UI_MAX_HISTORY_DEPTH  10  // 咱们给它 10 层后悔药

// ==========================================
// 2. 类型定义
// ==========================================
// 页面生命周期接口
typedef struct {
    const char *name;             // 页面名字 (用于调试)
    void (*init)(void *params);   // 初始化 (申请内存, 创建 LVGL 对象)
    void (*enter)(void);          // 进场 (加载屏幕, 播放动画)
    void (*exit)(void);           // 退场 (销毁对象, 释放内存)
} UI_Page_t;

// ==========================================
// 3. API 接口
// ==========================================
void UI_Manager_Init(void);

// [核心] 跳转到新页面 (会自动入栈当前页)
void UI_Manager_SwitchTo(const UI_Page_t *target_page, void *param);

// [核心] 替换当前页面 (不会入栈，例如：开机动画 -> 主页)
void UI_Manager_ReplaceWith(const UI_Page_t *target_page, void *param);

// [核心] 返回上一页
void UI_Manager_GoBack(void);

// 获取当前页面指针
const UI_Page_t *UI_Manager_GetCurrent(void);

#endif // UI_MANAGER_H