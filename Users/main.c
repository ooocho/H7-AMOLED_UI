#include <stdio.h>
#include <math.h>
#include "headfile.h"
#include "ui_app.h"

extern void lv_port_disp_init(void);
extern void lv_port_indev_init(void);
extern QSPI_HandleTypeDef hqspi; // 引用 QSPI 句柄用于判忙

/* main.c */
void MPU_Config(void)
{
    MPU_Region_InitTypeDef MPU_InitStruct = {0};
    HAL_MPU_Disable();

    // ============================================
    // 1. 配置 AXI SRAM (显存 0x24000000)
    // ============================================
    MPU_InitStruct.Enable           = MPU_REGION_ENABLE;
    MPU_InitStruct.Number           = MPU_REGION_NUMBER0;
    MPU_InitStruct.BaseAddress      = 0x24000000;
    MPU_InitStruct.Size             = MPU_REGION_SIZE_512KB;
    MPU_InitStruct.SubRegionDisable = 0x0;
    
    MPU_InitStruct.TypeExtField     = MPU_TEX_LEVEL0; // 或者 LEVEL1 配合下面
    MPU_InitStruct.AccessPermission = MPU_REGION_FULL_ACCESS;
    MPU_InitStruct.IsShareable      = MPU_ACCESS_SHAREABLE; // 如果涉及多核或DMA一致性，可设为 SHAREABLE
    MPU_InitStruct.IsCacheable      = MPU_ACCESS_CACHEABLE; // <--- 开启！
    MPU_InitStruct.IsBufferable     = MPU_ACCESS_BUFFERABLE;// <--- 开启！
    
    HAL_MPU_ConfigRegion(&MPU_InitStruct);

    // ============================================
    // 2. 配置 SRAM1 (LVGL 缓冲区 0x30000000)
    // ============================================
    MPU_InitStruct.Number           = MPU_REGION_NUMBER1;
    MPU_InitStruct.BaseAddress      = 0x30000000;
    MPU_InitStruct.Size             = MPU_REGION_SIZE_128KB;
    // 其他属性继承上面的配置 (Normal Memory, No Cache)
    
    HAL_MPU_ConfigRegion(&MPU_InitStruct);

    HAL_MPU_Enable(MPU_PRIVILEGED_DEFAULT);
}

int main(void)
{
    uint32_t last_flush_time = 0;
    // 1. 系统底层初始化
    //MPU_Config();
    __HAL_RCC_D2SRAM1_CLK_ENABLE();    
    sys_cache_enable();     // 开启 I-Cache 和 D-Cache
    HAL_Init();
    sys_stm32_clock_init_HSE_400M(); 
    delay_init(400);
    USART1_Init(115200);
    LED_Init();
    IIC2_Init();
    printf("\r\n>> [System] H743 Started @ 400MHz\r\n");
    AMOLED_Init(); 
    CST820_Init();
    printf(">> [H7 Boot] Hardware Ready. Handing over to App_UI.\r\n");
    

    App_UI_Init();

    while (1)
    {
        
        App_UI_Loop();

    }
}

