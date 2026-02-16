#include "amoled.h"
#include <stdio.h>

extern QSPI_HandleTypeDef hqspi;
extern MDMA_HandleTypeDef hmdma_quadspi;
// 显示窗口偏移
#define CO5300_X_OFFSET  10
#define CO5300_Y_OFFSET  0   

// 辅助：写命令
void CO5300_WriteCmd(uint8_t cmd)
{
    QSPI_CommandTypeDef sCommand = {0};
    sCommand.Instruction = cmd;
    sCommand.InstructionMode = QSPI_INSTRUCTION_1_LINE; // 假设是 1线 CMD
    sCommand.AddressMode = QSPI_ADDRESS_NONE;
    sCommand.DataMode = QSPI_DATA_NONE;
    sCommand.SIOOMode = QSPI_SIOO_INST_EVERY_CMD;
    HAL_QSPI_Command(&hqspi, &sCommand, 100);
}

// 辅助：写数据 (Polling)
void CO5300_WriteData(uint8_t *data, uint32_t len)
{
    QSPI_CommandTypeDef sCommand = {0};
    sCommand.Instruction = 0x32; // 或 0x02，视初始化而定
    sCommand.InstructionMode = QSPI_INSTRUCTION_1_LINE;
    sCommand.AddressMode = QSPI_ADDRESS_NONE; // 如果是纯数据
    sCommand.DataMode = QSPI_DATA_1_LINE;
    sCommand.NbData = len;
    HAL_QSPI_Command(&hqspi, &sCommand, 100);
    HAL_QSPI_Transmit(&hqspi, data, 100);
}

// 1. 设置窗口 (2A/2B)
static void CO5300_SetWindow(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2)
{
    uint8_t p[4];

    // 1. 加上偏移量！
    uint16_t real_x1 = x1 + CO5300_X_OFFSET;
    uint16_t real_x2 = x2 + CO5300_X_OFFSET;
    
    uint16_t real_y1 = y1 + CO5300_Y_OFFSET;
    uint16_t real_y2 = y2 + CO5300_Y_OFFSET;

    // 2. 发送列地址 (2A)
    p[0] = real_x1 >> 8; p[1] = real_x1;
    p[2] = real_x2 >> 8; p[3] = real_x2;
    CO5300_WriteData_Standard(0x2A, p, 4); 

    // 3. 发送行地址 (2B)
    p[0] = real_y1 >> 8; p[1] = real_y1;
    p[2] = real_y2 >> 8; p[3] = real_y2;
    CO5300_WriteData_Standard(0x2B, p, 4);
}

// 2. 局部刷新 (MDMA 异步 + 强壮版)
void AMOLED_Flush_Window(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint8_t *data)
{
    // A. 必须等待上一次 QSPI 物理传输结束
    // 同时也起到了防止“追尾”的作用
    while((hqspi.Instance->SR & QUADSPI_SR_BUSY) != 0);

    // B. 设窗口 (2A/2B 指令)
    CO5300_SetWindow(x1, y1, x2, y2);

    // C. 算长度
    uint32_t width = x2 - x1 + 1;
    uint32_t height = y2 - y1 + 1;
    uint32_t len = width * height * 2;

    // ============================================
    // ??? 补丁 1: 显式清除 TC 标志 (防止 HAL 库误判)
    // ============================================
    __HAL_QSPI_CLEAR_FLAG(&hqspi, QSPI_FLAG_TC);

    // D. 发送写内存指令
    QSPI_CommandTypeDef sCommand = {0};
    sCommand.Instruction      = 0x32; 
    sCommand.InstructionMode  = QSPI_INSTRUCTION_1_LINE;
    sCommand.Address          = 0x002C00;
    sCommand.AddressMode      = QSPI_ADDRESS_1_LINE;
    sCommand.AddressSize      = QSPI_ADDRESS_24_BITS;
    sCommand.DataMode         = QSPI_DATA_4_LINES;
    sCommand.NbData           = len;
    sCommand.DummyCycles      = 0;
    sCommand.SIOOMode         = QSPI_SIOO_INST_EVERY_CMD;

    // ============================================
    // ??? 补丁 2: 致命错误拦截
    // ============================================
    if (HAL_QSPI_Command(&hqspi, &sCommand, 100) != HAL_OK) 
    {
        // 发生错误必须报警，否则 LVGL 会永久卡死！
        printf(">> [FATAL] QSPI Command Failed! State: 0x%X\r\n", hqspi.State);
        while(1); // 可以在这里闪灯，方便调试
    }

    // E. 启动 MDMA (中断模式)
    // ??? 补丁 3: 移除 HAL_MDMA_Init (&hmdma_quadspi); 
    // 只要初始化过一次，只要句柄没乱，不需要每次都 Init，这会浪费几十微秒并增加风险。
    
    // 只需要重置传输长度和地址 (Start_IT 内部会自动处理，但我们可以复位一下 Offset)
    hmdma_quadspi.Init.SourceBlockAddressOffset = 0; 
    
    // 启动！
    // 注意：Start_IT 会检查 hmdma->State 是否为 READY。
    // 如果上一帧的中断回调正确执行了，这里一定是 READY。
    if (HAL_MDMA_Start_IT(&hmdma_quadspi, (uint32_t)data, (uint32_t)&hqspi.Instance->DR, len, 1) != HAL_OK)
    {
        printf(">> [FATAL] MDMA Start Failed! State: 0x%X\r\n", hmdma_quadspi.State);
        while(1);
    }

    // F. 开启 QSPI DMA 请求 (扳机)
    SET_BIT(hqspi.Instance->CR, QUADSPI_CR_DMAEN);
}

// 初始化
void AMOLED_Init(void)
{
    BSP_QSPI_Init_Native();
    CO5300_Reset();
    
    printf(">> [AMOLED] Init (Window Mode)...\r\n");

    // ... 你的初始化序列 ...
    CO5300_WriteData_Standard(0xFE, (uint8_t[]){0x00}, 1);
    CO5300_WriteData_Standard(0xC4, (uint8_t[]){0x80}, 1);
    CO5300_WriteData_Standard(0x3A, (uint8_t[]){0x55}, 1);
    CO5300_WriteData_Standard(0x44, (uint8_t[]){0x01, 0xC2}, 2); // TE Line
    CO5300_WriteData_Standard(0x35, (uint8_t[]){0x00}, 1);        // TE ON
//    CO5300_WriteData_Standard(0x36, (uint8_t[]){0x08}, 1);
    CO5300_WriteData_Standard(0x53, (uint8_t[]){0x20}, 1);
    CO5300_WriteData_Standard(0x51, (uint8_t[]){0xFF}, 1);
    CO5300_WriteData_Standard(0x63, (uint8_t[]){0xFF}, 1);
    CO5300_WriteData_Standard(0x11, NULL, 0);
    HAL_Delay(120);
    CO5300_WriteData_Standard(0x29, NULL, 0);
    HAL_Delay(50);
    
    // 这里不再调用 AMOLED_Fill(0)，因为没有 g_FrameBuffer 了
    // 屏幕可能是花屏状态，不过 LVGL 启动只需几十毫秒就会覆盖它
    printf(">> [AMOLED] Done.\r\n");
}