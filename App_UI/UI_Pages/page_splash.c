#include "../UI_Core/ui_manager.h"
#include <stdio.h>
#include <stdlib.h> 
#include <math.h>

// =================================================================================
// 1. 配置
// =================================================================================
#define STAR_CNT     120    // [黑魔法] 去掉阴影后，数量可以加到 120！
#define SCREEN_W     460
#define SCREEN_H     460
#define CENTER_X     (SCREEN_W / 2)
#define CENTER_Y     (SCREEN_H / 2)
#define MAX_DIST     380.0f 

typedef struct {
    float vx;
    float vy;
    float dist;
    float speed;
    uint8_t base_size;
    lv_color_t color;
} Star_t;

extern const UI_Page_t Page_Launcher;

// =================================================================================
// 2. 全局变量
// =================================================================================
static lv_obj_t * g_scr = NULL;
static lv_obj_t * g_core_cont = NULL;
static lv_obj_t * g_label_title = NULL;
static lv_obj_t * g_label_author = NULL; // [修改] 你的署名对象
static lv_obj_t * g_label_prompt = NULL;

static lv_obj_t * g_star_objs[STAR_CNT];
static Star_t g_star_data[STAR_CNT];

static lv_timer_t * g_splash_timer = NULL;
static int g_ticks = 0;
static bool g_is_jumping = false;

// =================================================================================
// 3. 辅助函数
// =================================================================================
static lv_color_t random_cyber_color(void) {
    int type = rand() % 5;
    // 增加更多高亮色，弥补没有阴影的视觉损失
    switch(type) {
        case 0: return lv_color_hex(0x00FFFF); // 青
        case 1: return lv_color_hex(0xFF00FF); // 紫
        case 2: return lv_color_hex(0x00FF00); // 绿
        case 3: return lv_color_hex(0xFFFF00); // 黄
        default: return lv_color_white();      // 白
    }
}

static void reset_star(int i) {
    float angle = (float)(rand() % 360) * 3.14159f / 180.0f;
    g_star_data[i].vx = cosf(angle);
    g_star_data[i].vy = sinf(angle);
    g_star_data[i].dist = (float)(rand() % 80); 
    g_star_data[i].speed = 3.0f + (float)(rand() % 100) / 18.0f;
    g_star_data[i].base_size = 1 + rand() % 3;
    
    if(g_star_objs[i]) {
        lv_obj_set_style_bg_color(g_star_objs[i], random_cyber_color(), 0);
    }
}

// =================================================================================
// 4. 动画逻辑
// =================================================================================
static void _timer_cb(lv_timer_t * timer)
{
    g_ticks++;

    // --- 1. 星星运动 (无阴影极速版) ---
    for(int i=0; i<STAR_CNT; i++) {
        if(!g_star_objs[i]) continue;

        float acceleration = (g_star_data[i].dist / 100.0f) + 0.6f;
        if(g_is_jumping) acceleration *= 7.0f; // 跳转加速更猛
        
        g_star_data[i].dist += g_star_data[i].speed * acceleration;

        // 向量乘法坐标
        int x = CENTER_X + (int)(g_star_data[i].vx * g_star_data[i].dist);
        int y = CENTER_Y + (int)(g_star_data[i].vy * g_star_data[i].dist);

        if(g_star_data[i].dist > MAX_DIST) {
            if(!g_is_jumping) {
                reset_star(i);
                lv_obj_add_flag(g_star_objs[i], LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_add_flag(g_star_objs[i], LV_OBJ_FLAG_HIDDEN);
            }
        } else {
            lv_obj_clear_flag(g_star_objs[i], LV_OBJ_FLAG_HIDDEN);
            lv_obj_set_pos(g_star_objs[i], x, y);

            float scale = g_star_data[i].dist / (MAX_DIST * 0.8f);
            
            // 尺寸变化
            int size = (int)(g_star_data[i].base_size * (1.0f + scale * 3.5f));
            lv_obj_set_size(g_star_objs[i], size, size);
            
            // 透明度变化
            int opa = (int)(scale * 255);
            if(opa > 255) opa = 255;
            lv_obj_set_style_bg_opa(g_star_objs[i], opa, 0);
        }
    }

    // --- 2. Logo 悬浮 ---
    if(g_core_cont && !g_is_jumping) {
        lv_obj_set_style_translate_y(g_core_cont, (int)(sinf(g_ticks * 0.05f) * 6), 0);
        
        // 只保留核心的阴影呼吸，这是视觉焦点，值得消耗性能
        int shadow_w = 20 + abs((int)(sinf(g_ticks * 0.04f) * 20));
        lv_obj_set_style_shadow_width(g_core_cont, shadow_w, 0);
    }

    // --- 3. 提示文字 ---
    if(g_label_prompt && !g_is_jumping) {
        if(g_ticks > 90) { 
            int opa = abs((int)(sinf(g_ticks * 0.1f) * 255));
            lv_obj_set_style_text_opa(g_label_prompt, opa, 0);
        }
    }

    // --- 4. 跳转 ---
    if(g_is_jumping) {
        lv_obj_set_style_opa(g_core_cont, 0, 0);
        lv_obj_set_style_text_opa(g_label_prompt, 0, 0);
        if(g_ticks % 18 == 0) {
             if(g_splash_timer) { lv_timer_del(g_splash_timer); g_splash_timer = NULL; }
             UI_Manager_SwitchTo(&Page_Launcher, NULL);
        }
    }
}

static void _screen_click_event(lv_event_t * e)
{
    if(g_is_jumping || g_ticks < 30) return;
    g_is_jumping = true;
    printf(">> Warp Engaged!\r\n");
}

// =================================================================================
// 5. 初始化
// =================================================================================
static void Init(void *params)
{
    g_ticks = 0;
    g_is_jumping = false;

    g_scr = lv_obj_create(NULL);
    lv_obj_set_style_bg_color(g_scr, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(g_scr, LV_OPA_COVER, 0);
    lv_obj_clear_flag(g_scr, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(g_scr, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(g_scr, _screen_click_event, LV_EVENT_CLICKED, NULL);

    // 1. 星星池 (黑魔法：去掉阴影，纯色块)
    for(int i=0; i<STAR_CNT; i++) {
        g_star_objs[i] = lv_obj_create(g_scr);
        lv_obj_set_style_radius(g_star_objs[i], LV_RADIUS_CIRCLE, 0); // 圆形
        lv_obj_set_style_border_width(g_star_objs[i], 0, 0);
        // [性能关键] 只有星星不加 shadow，FPS 提升巨大！
        lv_obj_set_style_shadow_width(g_star_objs[i], 0, 0); 
        
        lv_obj_set_pos(g_star_objs[i], CENTER_X, CENTER_Y);
        lv_obj_set_size(g_star_objs[i], 1, 1);
        lv_obj_add_flag(g_star_objs[i], LV_OBJ_FLAG_HIDDEN);
        lv_obj_clear_flag(g_star_objs[i], LV_OBJ_FLAG_CLICKABLE); // 穿透
        
        reset_star(i);
    }

    // 2. 核心 Logo 容器
    g_core_cont = lv_obj_create(g_scr);
    lv_obj_set_size(g_core_cont, 300, 140); // 调整比例
    lv_obj_center(g_core_cont);
    lv_obj_set_style_bg_opa(g_core_cont, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(g_core_cont, 2, 0); // 加个细边框更有科技感
    lv_obj_set_style_border_color(g_core_cont, lv_color_hex(0x444444), 0);
    lv_obj_set_style_radius(g_core_cont, 10, 0);
    lv_obj_clear_flag(g_core_cont, LV_OBJ_FLAG_CLICKABLE);

    // [保留] 核心容器的辉光 (FPS 消耗大户，但只有一个，H7 扛得住)
    lv_obj_set_style_shadow_color(g_core_cont, lv_color_hex(0x00FFFF), 0);
    lv_obj_set_style_shadow_width(g_core_cont, 30, 0);
    lv_obj_set_style_shadow_spread(g_core_cont, 2, 0);

    // Title
    g_label_title = lv_label_create(g_core_cont);
    lv_label_set_text(g_label_title, "WoLink");
    lv_obj_set_style_text_font(g_label_title, &lv_font_montserrat_48, 0);
    lv_obj_set_style_text_color(g_label_title, lv_color_white(), 0);
    lv_obj_align(g_label_title, LV_ALIGN_CENTER, 0, -20); // 向上

    // [新增] 你的大名！放在框内下方
    g_label_author = lv_label_create(g_core_cont);
    lv_label_set_text(g_label_author, "DESIGNED BY WUTING");
    lv_obj_set_style_text_font(g_label_author, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(g_label_author, lv_color_hex(0x00FF00), 0); // 黑客绿，显眼
    lv_obj_set_style_text_letter_space(g_label_author, 2, 0);
    lv_obj_align(g_label_author, LV_ALIGN_CENTER, 0, 30); // 向下

    // 3. 底部提示
    g_label_prompt = lv_label_create(g_scr);
    lv_label_set_text(g_label_prompt, "- PRESS TO START -");
    lv_obj_set_style_text_font(g_label_prompt, &lv_font_montserrat_16, 0);
    lv_obj_set_style_text_color(g_label_prompt, lv_color_white(), 0);
    lv_obj_set_style_text_opa(g_label_prompt, 0, 0);
    lv_obj_align(g_label_prompt, LV_ALIGN_BOTTOM_MID, 0, -50);
    lv_obj_clear_flag(g_label_prompt, LV_OBJ_FLAG_CLICKABLE);

    // 4. 启动定时器 (15ms = 66FPS 极限挑战)
    g_splash_timer = lv_timer_create(_timer_cb, 15, NULL);
}

static void Enter(void) { if (g_scr) lv_scr_load(g_scr); }
static void Exit(void) 
{ 
    if(g_splash_timer) { lv_timer_del(g_splash_timer); g_splash_timer = NULL; }
    if(g_scr) { lv_obj_del(g_scr); g_scr = NULL; }
    g_core_cont = NULL;
    for(int i=0; i<STAR_CNT; i++) g_star_objs[i] = NULL;
}

const UI_Page_t Page_Splash = {
    .name = "Splash",
    .init = Init,
    .enter = Enter,
    .exit = Exit
};