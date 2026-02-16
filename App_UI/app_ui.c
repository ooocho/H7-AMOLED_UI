#include "app_ui.h"
#include "UI_Core/ui_manager.h"
#include "UI_Core/ui_statusbar.h" // <--- 引入头文件
#include "UI_Core/ui_model.h" // <--- 引入 Model

// ?? 唯一允许引用硬件层的地方！
#include "headfile.h" 

extern void lv_port_disp_init(void);
extern void lv_port_indev_init(void);

// ==========================================
// 引用页面 (后续每增加一个页面，都在这里 extern)
// ==========================================
extern const UI_Page_t Page_Launcher; // 咱们的蜂窝主页
extern const UI_Page_t Page_Splash;


extern void UI_System_Gesture_Init(void);
extern void UI_NavBar_Init(void);
// extern const UI_Page_t Page_Oscilloscope; // 示波器 (未来)



// ==========================================
// [新增] 手搓 FPS 统计
// ==========================================
static int g_real_fps = 0;

void LV_Perf_Monitor_Cb(lv_disp_drv_t *drv, uint32_t time, uint32_t px)
{
    (void)time; 
    (void)px;
    
    static uint32_t frame_cnt = 0;
    static uint32_t last_ms = 0;
    
    // 逻辑修正：这里简单统计调用次数作为帧数
    // 在绝大多数高效绘图下，一帧 = 一次 monitor回调
    frame_cnt++;
    
    uint32_t now = lv_tick_get();
    if (lv_tick_elaps(last_ms) >= 1000) {
        // 更新全局变量
        g_real_fps = frame_cnt;
        frame_cnt = 0;
        last_ms = now;
        
        // [调试] 打印一下，看看后台是不是真的算出了 200
        // printf(">> FPS Debug: %d\r\n", g_real_fps); 
    }
}



// ==========================================
// 1. 初始化
// ==========================================
void App_UI_Init(void)
{
    lv_init();
    lv_port_disp_init();
    lv_port_indev_init();
    
    UI_Manager_Init();
    UI_StatusBar_Init(); 
    UI_Model_Init();
    // UI_NavBar_Init();
    
    // [修改] 暂时先跳过 Splash，直接进 Launcher 测试主界面能否显示
    UI_Manager_SwitchTo(&Page_Splash, NULL); 
    //UI_Manager_SwitchTo(&Page_Launcher, NULL);
    
    printf(">> [App_UI] System Started.\r\n");
}

// ==========================================
// 2. 主循环
// ==========================================
// 模拟数据更新用的静态变量
static uint32_t last_update_tick = 0;
static int sim_bat = 100;

// ... App_UI_Loop ...
void App_UI_Loop(void)
{
    lv_timer_handler();
    
    static uint32_t last_update = 0;
    if (lv_tick_elaps(last_update) > 500) {
        last_update = lv_tick_get();

        // 内存监视 (需要 LV_USE_MEM_MONITOR 1 才能用内置的，如果为0，我们暂时传0)
        // 或者用 STM32 的 mallinfo (如果用了 C 库堆)
        // 这里简单传 0 避免报错，或者你自己写个内存统计
        int mem_used = 0; 

        // [修改] 使用我们手搓的 g_real_fps
        UI_StatusBar_Update(42, 95, true, g_real_fps, mem_used);
        
        UI_StatusBar_SetTime("12:30");
    }
}