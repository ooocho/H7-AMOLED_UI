#include "ui_manager.h"
#include <stdio.h>

// ==========================================
// 私有变量
// ==========================================
static const UI_Page_t *g_current_page = NULL;

// 页面栈定义
static const UI_Page_t *g_page_stack[UI_MAX_HISTORY_DEPTH];
static int g_stack_top = 0; // 指向栈顶的下一个空位 (0 表示空)

// ==========================================
// 内部函数：真正的切换动作
// ==========================================
static void _Internal_SwitchPage(const UI_Page_t *target_page, void *param)
{
    if (target_page == NULL) return;
    if (g_current_page == target_page) return;

    const UI_Page_t *old_page = g_current_page;

    // 1. 新页面上班
    printf(">> [UI] Switch: %s -> %s\r\n", 
           old_page ? old_page->name : "NULL", 
           target_page->name);

    if (target_page->init) {
        target_page->init(param);
    }
    if (target_page->enter) {
        target_page->enter();
    }

    // 2. 旧页面退休 (销毁，省 RAM)
    if (old_page != NULL) {
        if (old_page->exit) {
            old_page->exit();
        }
    }

    // 3. 更新指针
    g_current_page = target_page;
}

// ==========================================
// 栈操作辅助
// ==========================================
static void _Stack_Push(const UI_Page_t *page)
{
    if (page == NULL) return;
    
    if (g_stack_top < UI_MAX_HISTORY_DEPTH) {
        g_page_stack[g_stack_top] = page;
        g_stack_top++;
        printf(">> [UI Stack] Push '%s'. Depth: %d\r\n", page->name, g_stack_top);
    } else {
        printf(">> [UI Stack] Full! Overwriting not allowed.\r\n");
        // 策略：栈满了可以选择 1.不压栈 2.移动数据挤掉最底下的。
        // 这里简单处理：不压栈，保护栈顶。
    }
}

static const UI_Page_t *_Stack_Pop(void)
{
    if (g_stack_top > 0) {
        g_stack_top--; // 回退一格
        const UI_Page_t *page = g_page_stack[g_stack_top];
        printf(">> [UI Stack] Pop '%s'. Depth: %d\r\n", page->name, g_stack_top);
        return page;
    }
    return NULL;
}

// ==========================================
// 公开 API 实现
// ==========================================

void UI_Manager_Init(void)
{
    g_current_page = NULL;
    g_stack_top = 0;
    printf(">> [UI Manager] Initialized with Stack Support.\r\n");
}

// 1. 普通跳转：记录历史
void UI_Manager_SwitchTo(const UI_Page_t *target_page, void *param)
{
    // 如果当前有页面，先把它压入历史栈
    if (g_current_page != NULL) {
        _Stack_Push(g_current_page);
    }
    
    // 执行切换
    _Internal_SwitchPage(target_page, param);
}

// 2. 替换跳转：不记录历史 (比如 Splash -> Home，回不去 Splash)
void UI_Manager_ReplaceWith(const UI_Page_t *target_page, void *param)
{
    // 不压栈，直接换
    _Internal_SwitchPage(target_page, param);
}

// 3. 返回上一页
void UI_Manager_GoBack(void)
{
    // 看看栈里有没有人
    if (g_stack_top > 0) {
        // 取出上一页的身份证
        const UI_Page_t *prev_page = _Stack_Pop();
        
        // 带着它复活 (注意：这里直接调 Internal，不能调 SwitchTo，否则又压栈了死循环！)
        // 注意：GoBack 时，param 通常传 NULL，或者我们需要在栈里同时也保存 param？
        // 简化版：复活时不带参数，或者页面自行处理默认参数。
        _Internal_SwitchPage(prev_page, NULL); 
    } else {
        printf(">> [UI Stack] Empty! Cannot Go Back.\r\n");
    }
}

const UI_Page_t *UI_Manager_GetCurrent(void)
{
    return g_current_page;
}