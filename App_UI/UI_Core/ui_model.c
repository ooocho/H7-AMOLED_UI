#include "ui_model.h"
#include <string.h>

static System_Model_t g_model;

void UI_Model_Init(void)
{
    memset(&g_model, 0, sizeof(g_model));
    g_model.batt_pct = 100; // 默认满电
}

const System_Model_t *UI_Model_Get(void)
{
    // 直接返回指针，效率最高
    return &g_model;
}

// --- Setter 实现 ---

void UI_Model_Update_Batt(int mv, int pct)
{
    g_model.batt_voltage_mv = mv;
    g_model.batt_pct = pct;
}

void UI_Model_Update_Temp(int temp)
{
    g_model.sys_temp_c = temp;
}

void UI_Model_Set_WiFi(bool connected)
{
    g_model.wifi_connected = connected;
}

// --- 示波器数据泵 ---
// 这个函数通常在 DMA 完成中断里调用，必须极快！
void UI_Model_Push_Waveform(uint16_t *data, uint32_t len)
{
    // 简单的环形写入
    for(uint32_t i = 0; i < len; i++) {
        uint32_t idx = g_model.wave_head % WAVEFORM_BUF_SIZE;
        g_model.wave_ch1[idx] = data[i];
        g_model.wave_head++;
    }
    
    // 顺便算个 Vpp (简单模拟)
    // 实际项目中，计算工作量大时，应该扔给后台任务，不要在中断里算
}