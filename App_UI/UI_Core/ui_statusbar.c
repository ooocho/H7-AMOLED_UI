#include "ui_statusbar.h"
#include <stdio.h>

// ==========================================
// 私有对象与状态
// ==========================================
static lv_obj_t *g_bar_cont = NULL;
static lv_obj_t *g_label_time = NULL;
static lv_obj_t *g_label_info = NULL; // 右侧信息聚合
static lv_anim_t g_anim_bar;
static bool g_is_shown = false;

// 状态栏高度 (稍微高一点点，视觉更稳)
#define BAR_HEIGHT  36 

// ==========================================
// 动画回调：控制 Y 轴坐标
// ==========================================
static void anim_y_cb(void * var, int32_t v)
{
    lv_obj_set_y((lv_obj_t*)var, v);
}

// ==========================================
// 初始化
// ==========================================
void UI_StatusBar_Init(void)
{
    // 1. 挂载到 Top Layer (保证在所有页面之上)
    g_bar_cont = lv_obj_create(lv_layer_top());
    
    // 2. 关键位置：初始化在屏幕外面！(Y = -BAR_HEIGHT)
    // 这样一开始是看不见的
    lv_obj_set_size(g_bar_cont, LV_PCT(100), BAR_HEIGHT);
    lv_obj_align(g_bar_cont, LV_ALIGN_TOP_MID, 0, -BAR_HEIGHT);
    
    // 3. 样式精装修 (告别纯白框！)
    lv_obj_set_style_bg_color(g_bar_cont, lv_color_hex(0x101010), 0); // 接近纯黑
    lv_obj_set_style_bg_opa(g_bar_cont, LV_OPA_90, 0); // 90% 不透明，防干扰
    lv_obj_set_style_radius(g_bar_cont, 0, 0);         // 直角
    lv_obj_set_style_border_width(g_bar_cont, 0, 0);   // 去掉默认灰边框
    
    // 4. 底部发光线 (Cyberpunk 灵魂)
    lv_obj_set_style_border_width(g_bar_cont, 2, 0);
    lv_obj_set_style_border_side(g_bar_cont, LV_BORDER_SIDE_BOTTOM, 0);
    lv_obj_set_style_border_color(g_bar_cont, lv_color_hex(0x00FFFF), 0); // 青色底边
    
    // 5. 禁止滚动
    lv_obj_clear_flag(g_bar_cont, LV_OBJ_FLAG_SCROLLABLE);

    // --- 内容填充 ---
    
    // [左侧] 时间
    g_label_time = lv_label_create(g_bar_cont);
    lv_label_set_text(g_label_time, "12:00");
    lv_obj_set_style_text_font(g_label_time, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(g_label_time, lv_color_white(), 0);
    lv_obj_align(g_label_time, LV_ALIGN_LEFT_MID, 10, 0);

    // [右侧] 信息聚合 (温度 / 电量 / WiFi)
    g_label_info = lv_label_create(g_bar_cont);
    lv_label_set_text(g_label_info, LV_SYMBOL_WIFI " " LV_SYMBOL_BATTERY_FULL " 100%");
    lv_obj_set_style_text_font(g_label_info, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(g_label_info, lv_color_hex(0x00E5FF), 0); // 赛博青文字
    lv_obj_align(g_label_info, LV_ALIGN_RIGHT_MID, -10, 0);

    // --- 动画引擎配置 ---
    lv_anim_init(&g_anim_bar);
    lv_anim_set_var(&g_anim_bar, g_bar_cont);
    lv_anim_set_exec_cb(&g_anim_bar, anim_y_cb);
    lv_anim_set_time(&g_anim_bar, 400); // 400ms，稍微慢一点点显得更有重量感
    
    // [关键] 丝滑曲线：Ease Out Cubic (快出慢停，像液压杆一样)
    lv_anim_set_path_cb(&g_anim_bar, lv_anim_path_ease_out); 

    printf(">> [UI] StatusBar Initialized (Hidden in Ceiling).\r\n");
}

// ==========================================
// 核心控制：下拉/收起
// ==========================================
void UI_StatusBar_Show(bool show)
{
    if (show == g_is_shown) return;
    g_is_shown = show;

    if (show) {
        // ?? 下潜：从 -36 降落到 0
        lv_anim_set_values(&g_anim_bar, -BAR_HEIGHT, 0);
        printf(">> [StatusBar] Dropping Down...\r\n");
    } else {
        // ?? 升空：从 0 回收到 -36
        lv_anim_set_values(&g_anim_bar, 0, -BAR_HEIGHT);
        printf(">> [StatusBar] Retracting...\r\n");
    }
    
    // 启动引擎！
    lv_anim_start(&g_anim_bar);
}

// 切换开关 (给 Navbar 的按钮用)
void UI_StatusBar_Toggle(void)
{
    UI_StatusBar_Show(!g_is_shown);
}

// ==========================================
// 数据刷新 (保持不变)
// ==========================================
void UI_StatusBar_Update(int temp_c, int battery_pct, bool wifi_connected, int fps, int mem_used)
{
    static char buf[64]; // 开个大点的数组
    if (!g_label_info) return;

    // 1. 强制 Label 宽度自适应 (防止被切掉)
    lv_obj_set_width(g_label_info, LV_SIZE_CONTENT);

    // 2. 准备图标
    const char *wifi_icon = wifi_connected ? LV_SYMBOL_WIFI : "";
    const char *bat_icon = (battery_pct < 20) ? LV_SYMBOL_BATTERY_EMPTY : LV_SYMBOL_BATTERY_FULL;
    
    // 3. 颜色逻辑
    if (battery_pct < 20) {
        lv_obj_set_style_text_color(g_label_info, lv_color_hex(0xFF4040), 0); 
    } else {
        lv_obj_set_style_text_color(g_label_info, lv_color_hex(0x00E5FF), 0); 
    }

    // 4. [关键优化] 使用固定宽度的格式化，防止数字跳动
    // %3d 表示强制占用3个字符宽度，不够补空格
    // 这样 " 60" 和 "200" 占用的位置一样宽，不会左右乱晃
    
    snprintf(buf, sizeof(buf), "%3dFPS %d%%  %s  %d°C  %s %d%%", 
                          fps, 
                          mem_used,
                          wifi_icon, 
                          temp_c, 
                          bat_icon, 
                          battery_pct);
    lv_label_set_text(g_label_info, buf);
                          
    // 5. 强制更新布局 (告诉 LVGL "如果你变宽了，赶紧往左边挪挪，别切断了")
    lv_obj_update_layout(g_bar_cont);
}


void UI_StatusBar_SetTime(const char *time_str)
{
    if (g_label_time) lv_label_set_text(g_label_time, time_str);
}