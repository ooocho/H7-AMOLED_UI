#include "lvgl.h"
#include "amoled.h"
#include "headfile.h"

/* ====================================================================
 * 1. 配置 Ping-Pong 双缓冲 (核心战术)
 * ==================================================================== */
// 缓冲区高度设为 46 行 (屏幕的 1/10)
#define DRAW_BUF_HEIGHT 46
#define DRAW_BUF_SIZE   (460 * DRAW_BUF_HEIGHT)

// 将缓冲区指定到 SRAM1 (0x30000000 起始)
static lv_color_t buf_1[DRAW_BUF_SIZE] __attribute__((section(".ARM.__at_0x30000000")));
static lv_color_t buf_2[DRAW_BUF_SIZE] __attribute__((section(".ARM.__at_0x3000B000")));
// 暂存 LVGL 的驱动句柄
static lv_disp_drv_t * g_disp_drv_pending = NULL;

/* ====================================================================
 * ###. 像素对齐漂移：解决边角花边
 * ==================================================================== */
static void disp_rounder(lv_disp_drv_t * disp_drv, lv_area_t * area)
{
    // 1. 强制 X1 为偶数 (向下取偶)
    // 例如：如果 x1=11 (奇)，变成 10
    area->x1 &= ~1;

    // 2. 强制 X2 为奇数 (向上取奇)
    // 这样 Width = (x2 - x1 + 1) 就一定是偶数了！
    // 例如：如果 x2=11 (奇)，变成 11 (不变); 如果 x2=10 (偶), 变成 11
    area->x2 |= 1;
    
    // (可选) 如果你的屏幕对 Y 也有要求，也可以处理 Y，通常 AMOLED 只要 X 对齐就行
}

/* ====================================================================
 * 2. 外部接口：MDMA 完成中断调用此函数
 * ==================================================================== */
// 这个函数会被 mdma.c 里的中断回调调用
void LVGL_Flush_Done(void)
{
    if(g_disp_drv_pending != NULL)
    {
        // 告诉 LVGL "这块 buffer 发完了，切到下一块继续画吧"
        lv_disp_flush_ready(g_disp_drv_pending);
        g_disp_drv_pending = NULL;
    }
}

/* ====================================================================
 * 3. 刷新函数 (异步模式)
 * ==================================================================== */
static void disp_flush(lv_disp_drv_t * disp_drv, const lv_area_t * area, lv_color_t * color_p)
{
    // 1. Cache 清理 (必须！)
    SCB_CleanDCache_by_Addr((uint32_t*)color_p, DRAW_BUF_SIZE * 2);

    // 2. 保存句柄
    g_disp_drv_pending = disp_drv;

    // 3. 启动传输 (调用 amoled.c)
    // 这个函数会启动 DMA 然后立即返回，CPU 不会卡在这里
    AMOLED_Flush_Window(area->x1, area->y1, area->x2, area->y2, (uint8_t*)color_p);
    
    // ? 绝对不要在这里调用 ready！
    // 等待 MDMA 中断通知
}

extern void LV_Perf_Monitor_Cb(lv_disp_drv_t *drv, uint32_t time, uint32_t px);

/* ====================================================================
 * 4. 初始化
 * ==================================================================== */
void lv_port_disp_init(void)
{
    static lv_disp_drv_t disp_drv;      
    static lv_disp_draw_buf_t draw_buf; 

    // 初始化双缓冲
    lv_disp_draw_buf_init(&draw_buf, buf_1, buf_2, DRAW_BUF_SIZE);

    lv_disp_drv_init(&disp_drv);
    
    disp_drv.hor_res = 460;
    disp_drv.ver_res = 460;
    disp_drv.flush_cb = disp_flush;
    disp_drv.draw_buf = &draw_buf;
    
    // 局部刷新模式，Full Refresh 必须关掉
    disp_drv.full_refresh = 0; 
    disp_drv.rounder_cb = disp_rounder;
    disp_drv.monitor_cb = LV_Perf_Monitor_Cb;
    
    lv_disp_drv_register(&disp_drv);
}