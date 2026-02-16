#include "../UI_Core/ui_manager.h"
#include <stdio.h>

static lv_obj_t *g_scr = NULL;

// ==========================================
// 动画回调：移动光带的 X 坐标
// ==========================================
static void anim_x_cb(void * var, int32_t v)
{
    lv_obj_set_x((lv_obj_t *)var, v);
}

// ==========================================
// 核心组件：量子扫描按钮 (Quantum Scan Button)
// ==========================================
static void create_quantum_btn(lv_obj_t *parent, const char *text, uint32_t color_hex, int y_pos)
{
    // 1. 按钮主体
    lv_obj_t *btn = lv_btn_create(parent);
    lv_obj_set_size(btn, 240, 70);
    lv_obj_align(btn, LV_ALIGN_CENTER, 0, y_pos);
    
    // 样式：深色玻璃底 + 霓虹边框
    lv_obj_set_style_bg_color(btn, lv_color_hex(0x101010), 0);
    lv_obj_set_style_bg_opa(btn, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(btn, lv_color_hex(color_hex), 0);
    lv_obj_set_style_border_width(btn, 2, 0);
    lv_obj_set_style_radius(btn, 12, 0);
    lv_obj_set_style_shadow_color(btn, lv_color_hex(color_hex), 0);
    lv_obj_set_style_shadow_width(btn, 20, 0);
    lv_obj_set_style_shadow_opa(btn, LV_OPA_30, 0); // 淡淡的发光

    // 关键！开启溢出隐藏，这样光带跑出按钮范围时会被切掉
    lv_obj_clear_flag(btn, LV_OBJ_FLAG_OVERFLOW_VISIBLE);

    // 2. 内部装饰：网格线 (Grid Lines) - 增加“科技内构感”
    // 这里简单用几个细线 Label 模拟，比画图省资源
    for(int i=1; i<4; i++) {
        lv_obj_t *line = lv_obj_create(btn);
        lv_obj_set_size(line, 240, 1); // 横线
        lv_obj_align(line, LV_ALIGN_TOP_MID, 0, i * 17);
        lv_obj_set_style_bg_color(line, lv_color_hex(color_hex), 0);
        lv_obj_set_style_bg_opa(line, LV_OPA_20, 0); // 很淡
        lv_obj_set_style_border_width(line, 0, 0);
    }

    // 3. 核心特效：扫描光带 (Scanner Beam)
    lv_obj_t *beam = lv_obj_create(btn);
    lv_obj_set_size(beam, 40, 100); // 宽度40，高度比按钮高
    lv_obj_align(beam, LV_ALIGN_LEFT_MID, -50, 0); // 初始位置在左边外面
    
    // 光带样式：渐变透明
    lv_obj_set_style_bg_color(beam, lv_color_hex(color_hex), 0);
    lv_obj_set_style_bg_grad_color(beam, lv_color_hex(color_hex), 0);
    lv_obj_set_style_bg_grad_dir(beam, LV_GRAD_DIR_HOR, 0);
    // 关键：中间不透明，两边透明 -> 模拟光束
    // LVGL 8 的渐变稍微有点局限，我们这里简单设为半透明
    lv_obj_set_style_bg_opa(beam, LV_OPA_0, 0); // 这种写法可能看不见
    // 改用：纯色但只有 30% 透明度
    lv_obj_set_style_bg_opa(beam, LV_OPA_40, 0); 
    lv_obj_set_style_border_width(beam, 0, 0);
    
    // 让光带倾斜一点点更帅？(需要旋转支持，先不做，直着扫也帅)

    // 4. 文字 (放在最上层)
    lv_obj_t *label = lv_label_create(btn);
    lv_label_set_text(label, text);
    lv_obj_set_style_text_font(label, &lv_font_montserrat_20, 0);
    lv_obj_set_style_text_color(label, lv_color_white(), 0);
    lv_obj_center(label);

    // 5. 动画：让光带反复横跳
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, beam);
    lv_anim_set_values(&a, -60, 300); // 从左外跑到右外
    lv_anim_set_time(&a, 2000);       // 2秒一次
    lv_anim_set_playback_time(&a, 0); // 单向扫描，像雷达
    lv_anim_set_repeat_count(&a, LV_ANIM_REPEAT_INFINITE);
    lv_anim_set_exec_cb(&a, anim_x_cb);
    // 稍微错开不同按钮的相位，更有呼吸感
    lv_anim_set_delay(&a, y_pos > 0 ? 500 : 0); 
    lv_anim_start(&a);
    
    // 按下事件：点击时光带瞬间变亮
    // (这里可以加个事件回调，简单起见先略过)
}

// ==========================================
// 页面逻辑
// ==========================================
static void event_back(lv_event_t *e) {
    UI_Manager_GoBack();
}

static void Init(void *params)
{
    g_scr = lv_obj_create(NULL);
    // 深邃宇宙蓝背景
    lv_obj_set_style_bg_color(g_scr, lv_color_hex(0x050508), 0);

    // 标题
    lv_obj_t *t = lv_label_create(g_scr);
    lv_label_set_text(t, "QUANTUM LAB");
    lv_obj_set_style_text_font(t, &lv_font_montserrat_20, 0);
    lv_obj_set_style_text_color(t, lv_color_hex(0x00FFFF), 0);
    lv_obj_set_style_text_letter_space(t, 5, 0); // 字间距拉大，高级感
    lv_obj_align(t, LV_ALIGN_TOP_MID, 0, 40);

    // 创建两个不同颜色的扫描按钮
    create_quantum_btn(g_scr, "SYSTEM SCAN", 0x00FFFF, -60); // 青色
    create_quantum_btn(g_scr, "ENGAGE WARP", 0xFF0055, 60);  // 红色

    // 底部提示
    lv_obj_t *tip = lv_label_create(g_scr);
    lv_label_set_text(tip, "Status: STANDBY");
    lv_obj_set_style_text_color(tip, lv_color_hex(0x444444), 0);
    lv_obj_align(tip, LV_ALIGN_BOTTOM_MID, 0, -80);

    // 返回键 (做小一点，放在左下角)
    lv_obj_t *btn_back = lv_btn_create(g_scr);
    lv_obj_set_size(btn_back, 50, 50);
    lv_obj_set_style_radius(btn_back, 10, 0);
    lv_obj_set_style_bg_color(btn_back, lv_color_hex(0x222222), 0);
    lv_obj_align(btn_back, LV_ALIGN_BOTTOM_LEFT, 30, -30);
    lv_obj_t *lbl = lv_label_create(btn_back);
    lv_label_set_text(lbl, LV_SYMBOL_LEFT);
    lv_obj_center(lbl);
    lv_obj_add_event_cb(btn_back, event_back, LV_EVENT_CLICKED, NULL);
}

static void Enter(void) { lv_scr_load(g_scr); }
static void Exit(void) { if(g_scr) lv_obj_del(g_scr); g_scr = NULL; }

const UI_Page_t Page_Anim_Test = {
    .name = "Anim_Test",
    .init = Init,
    .enter = Enter,
    .exit = Exit
};