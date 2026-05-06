#include "main.h"

// 寄存器地址映射
#define DEM_CR      *(__IO uint32_t *)0xE000EDFC // 调试异常和监视器控制寄存器
#define DWT_CR      *(__IO uint32_t *)0xE0001000 // DWT控制寄存器
#define DWT_CYCCNT  *(__IO uint32_t *)0xE0001004 // DWT周期计数寄存器

// 记录系统时钟频率对应的微秒计数值
static uint32_t CPU_FREQ_MHz = 0; 

/**
 * @brief  初始化 DWT 延迟功能
 * @note   必须在 main 函数初始化时钟后调用一次
 */
void DWT_Delay_Init(void)
{
    // 1. 获取当前系统时钟 (例如 168000000) 并计算出 1微秒 需要多少个时钟周期 (168)
    CPU_FREQ_MHz = HAL_RCC_GetHCLKFreq() / 1000000;
    
    // 2. 开启 Core Debug 模块的 Trace 功能 (使能 CYCCNT 计数需要先使能 Trace)
    DEM_CR |= (1 << 24); 
    
    // 3. 清零周期计数器
    DWT_CYCCNT = 0;      
    
    // 4. 开启 DWT 周期计数器
    DWT_CR |= (1 << 0);  
}

/**
 * @brief  微秒级硬件延时
 * @param  us: 延时的微秒数
 */
void delay_us(uint32_t us)
{
    uint32_t start_tick = DWT_CYCCNT;              // 记录进入时的计数值
    uint32_t delay_ticks = us * CPU_FREQ_MHz;      // 计算需要等待的总周期数

    // 循环等待，直到当前计数值与初始值的差值达到设定的周期数
    // 利用无符号数减法的特性，完美解决了 CYCCNT 溢出清零的问题
    while ((DWT_CYCCNT - start_tick) < delay_ticks)
    {
        // 空循环等待
    };
		
}
