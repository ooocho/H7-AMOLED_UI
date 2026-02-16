#ifndef UI_MODEL_H
#define UI_MODEL_H

#include <stdint.h>
#include <stdbool.h>
#include "./SYSTEM/sys/sys.h"

// ==========================================
// 1. 系统数据结构 (The "State")
// ==========================================
typedef struct {
    // --- 基础状态 ---
    int      sys_temp_c;      // CPU 温度
    int      batt_voltage_mv; // 电池电压 (毫伏)
    int      batt_pct;        // 电池百分比 (0-100)
    bool     wifi_connected;  // WiFi 连接状态
    
    // --- 示波器核心数据 ---
    // 假设我们需要显示 460 个点，缓冲区开大一点方便处理
    #define WAVEFORM_BUF_SIZE  1024 
    uint16_t wave_ch1[WAVEFORM_BUF_SIZE]; 
    uint32_t wave_head;       // 写入头指针 (只增不减，用取模)
    
    // --- 统计数据 ---
    float    ch1_vpp;         // 峰峰值
    float    ch1_freq;        // 频率
} System_Model_t;

// ==========================================
// 2. API 接口
// ==========================================

// 初始化
void UI_Model_Init(void);

// [读接口] UI 专用 (Getter)
// 返回指针，UI 只能读不能改 (const)
const System_Model_t *UI_Model_Get(void);

// [写接口] 硬件层专用 (Setter)
// 线程安全的更新函数
void UI_Model_Update_Batt(int mv, int pct);
void UI_Model_Update_Temp(int temp);
void UI_Model_Set_WiFi(bool connected);

// [核心] 示波器数据注入 (极速模式)
// 将 DMA 采集到的一组 ADC 数据推入 Model
void UI_Model_Push_Waveform(uint16_t *data, uint32_t len);

#endif // UI_MODEL_H