#ifndef __AMOLED_H
#define __AMOLED_H

#ifdef __cplusplus
extern "C" {
#endif

// ?? 确保路径正确，要能找到我们刚才改过的 qspi.h
#include "./SYSTEM/qspi/qspi.h"
#include "./My_Graph/www_graph.h" // 如果你有图形库就开，没有先注释掉
#include "./BSP/LED/led.h"
// ================= 屏幕参数 =================
#define AMOLED_W 460
#define AMOLED_H 460

// ================= 常用颜色 (RGB565) =================
#define WHITE         0xFFFF
#define BLACK         0x0000
#define BLUE          0x001F  
#define GREEN         0x07E0
#define RED           0xF800
#define YELLOW        0xFFE0

#define MAGENTA       0xF81F

// ================= 显存管理 =================
// 显存指针 (指向 AXI SRAM 0x24000000 区域)
//extern uint16_t *g_FrameBuffer;
//extern uint16_t g_FrameBuffer[];
// ================= 业务函数 =================
void AMOLED_Init(void);
void AMOLED_Fill(uint16_t color);

// ================= 同步/底层函数 =================
void AMOLED_Wait_TE(void);       // 等待撕裂信号
void AMOLED_Wait_Transfer(void); // 等待 MDMA 搬运结束
void AMOLED_Flush(void);         // 核心：刷屏函数

void AMOLED_DrawPixel_RAM(uint16_t x, uint16_t y, uint16_t color);
void AMOLED_FillRect_RAM(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color);
void AMOLED_Flush_Window(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint8_t *data);

// ================= 图形库接口 =================
// 如果你有自定义的结构体 WWW_Driver_t，确保这里能找到定义
 WWW_Driver_t* Get_AMOLED_Driver(void); 

#ifdef __cplusplus
}
#endif

#endif /* __AMOLED_H */