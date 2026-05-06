/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "adc.h"
#include "dac.h"
#include "dma.h"
#include "spi.h"
#include "tim.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "AD9954.h"
#include "bsp_delay.h"
#include "arm_math.h"
#include "stdio.h"
#include "string.h"
#include "stdint.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
#define F1_GPIO_PORT GPIOE
#define F1_PIN GPIO_PIN_9
#define F2_GPIO_PORT GPIOE
#define F2_PIN GPIO_PIN_10
#define F3_GPIO_PORT GPIOE
#define F3_PIN GPIO_PIN_11
/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
// // 全局变量声明（优化内存对齐 + volatile防优化）
volatile uint16_t adc_buffer[2][1024] __attribute__((aligned(4))); // // 双缓冲1024点，2MSPS
volatile uint8_t buffer_index = 0;
volatile uint8_t dma1_complete_flag = 0;
volatile uint8_t dma2_complete_flag = 0;
volatile uint32_t sweep_start_tick = 0;   // 精确时间戳控制切换时间
uint8_t RxBuff;
float start_freq = 1000.0f;      // 起始频率 (Hz)，默认1kHz，10Hz分辨率
float stop_freq = 100000.0f;     // 终止频率 (Hz)，默认100kHz
float freq_step = 1000.0f;       // 步长 (Hz)，10Hz~1kHz
uint8_t filter_type = 0;         // 0未知 1全通 2高通 3低通 4带通
float gain_db[200];              // 最多200点曲线
float cutoff_frequency = 0.0f;   // 精确截止频率
uint8_t setting_mode = 0;        // 0正常 1设置起始 2设置终止 3设置步长
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */
void Filter_Ctrl_Set(uint8_t mode);
float Measure_RMS_Amplitude(uint8_t ch);
uint8_t Identify_Filter_Optimized(void);
void Perform_Advanced_Sweep(void);
void Handle_Setting_Keys(void);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_DMA_Init();
  MX_ADC1_Init();
  MX_ADC2_Init();
  MX_DAC_Init();
  MX_TIM2_Init();
  MX_TIM6_Init();
  MX_SPI1_Init();
  MX_USART2_UART_Init();
  /* USER CODE BEGIN 2 */
  DWT_Delay_Init();	
AD9954_Init();
// 初始化三个引脚控制滤波器
	AD9954_Set_Amp(16383);
    Filter_Ctrl_Set(0);  // 初始待测状态
	HAL_ADC_Start_DMA(&hadc1, (uint32_t*)adc_buffer[0], 1024);//输出
	HAL_ADC_Start_DMA(&hadc2, (uint32_t*)adc_buffer[1], 1024);//输入
    HAL_TIM_Base_Start(&htim2);
	
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
	     HAL_UART_Receive_IT(&huart2,&RxBuff,1);
	Handle_Setting_Keys();

        if(RxBuff==1) {
            HAL_Delay(50);
            filter_type = Identify_Filter_Optimized();
            const char* names[5] = {"UNKNOWN", "FULL", "HPF", "LPF", "BPF"};
				printf("t2.txt=\"%s\"\xff\xff\xff",names[filter_type]);
            if(filter_type >= 1 && filter_type <= 4) {
                Perform_Advanced_Sweep();
            }
            HAL_Delay(1000);
		}
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
  */
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = 4;
  RCC_OscInitStruct.PLL.PLLN = 168;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = 4;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV4;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV2;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_5) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

// 三个引脚控制滤波器函数（用户指定）
void Filter_Ctrl_Set(uint8_t mode) {  // mode 0~4 对应四种滤波器
    switch(mode) {
        case 1:  // 全通
            HAL_GPIO_WritePin(F1_GPIO_PORT, F1_PIN, GPIO_PIN_RESET);
            HAL_GPIO_WritePin(F2_GPIO_PORT, F2_PIN, GPIO_PIN_RESET);
            HAL_GPIO_WritePin(F3_GPIO_PORT, F3_PIN, GPIO_PIN_RESET);
            break;
        case 2:  // 高通
            HAL_GPIO_WritePin(F1_GPIO_PORT, F1_PIN, GPIO_PIN_SET);
            HAL_GPIO_WritePin(F2_GPIO_PORT, F2_PIN, GPIO_PIN_RESET);
            HAL_GPIO_WritePin(F3_GPIO_PORT, F3_PIN, GPIO_PIN_RESET);
            break;
        case 3:  // 低通
            HAL_GPIO_WritePin(F1_GPIO_PORT, F1_PIN, GPIO_PIN_RESET);
            HAL_GPIO_WritePin(F2_GPIO_PORT, F2_PIN, GPIO_PIN_SET);
            HAL_GPIO_WritePin(F3_GPIO_PORT, F3_PIN, GPIO_PIN_RESET);
            break;
        case 4:  // 带通
            HAL_GPIO_WritePin(F1_GPIO_PORT, F1_PIN, GPIO_PIN_SET);
            HAL_GPIO_WritePin(F2_GPIO_PORT, F2_PIN, GPIO_PIN_SET);
            HAL_GPIO_WritePin(F3_GPIO_PORT, F3_PIN, GPIO_PIN_RESET);
            break;
        default:  // 待测/关闭
            HAL_GPIO_WritePin(F1_GPIO_PORT, F1_PIN, GPIO_PIN_RESET);
            HAL_GPIO_WritePin(F2_GPIO_PORT, F2_PIN, GPIO_PIN_RESET);
            HAL_GPIO_WritePin(F3_GPIO_PORT, F3_PIN, GPIO_PIN_SET);
            break;
    }
    HAL_Delay(10);  // 控制稳定时间
}
// ADC DMA + 汉宁窗RMS（优化）
void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef *hadc) {
	if(hadc->Instance==ADC1){
    dma1_complete_flag = 1;}
	else if(hadc->Instance==ADC2){
	dma1_complete_flag = 1;}	
}
float Measure_RMS_Amplitude(uint8_t index) {
    dma1_complete_flag = 0;
    dma2_complete_flag = 0;
//    while(!dma1_complete_flag) { __NOP(); }
    float sum_sq = 0.0f, sum = 0.0f;
    uint16_t samples = 0;
    for(uint16_t i = 0; i < 1024; i ++) {
        float v = (adc_buffer[index][i] * 3.3f) / 4096.0f;
        float window = 0.5f * (1.0f - cosf(2.0f * PI * samples / 512.0f));
        sum += v * window;
        sum_sq += v * v * window * window;
        samples++;
    }
    float mean = sum / samples;
    float rms = sqrtf((sum_sq / samples) - mean * mean);
    return rms * 1.414f * 2.0f;
}
// 严格精细识别（10频点 + 斜率投票 + 自适应阈值 + 三个引脚预控制）
uint8_t Identify_Filter_Optimized(void) {
    // 先用三个引脚轮询控制四种滤波器进行测试
    for(uint8_t test_mode = 1; test_mode <= 4; test_mode++) {
        Filter_Ctrl_Set(test_mode);
        float test_freq[10] = {10,100,500,1000,3000,5000,8000,20000,50000,80000};
        float gain[10] = {0};
        float max_g = -100.0f;
        for(uint8_t i = 0; i < 10; i++) {
            sweep_start_tick = HAL_GetTick();			
            AD9954_Set_Fre(test_freq[i]);
            float vin = Measure_RMS_Amplitude(1);
            float vout = Measure_RMS_Amplitude(0);
            gain[i] = (vin > 0.005f) ? 20.0f * log10f(vout / vin) : -100.0f;
            if(gain[i] > max_g) max_g = gain[i];
        }
        // 斜率投票
        float low_slope = (gain[2] - gain[0]) / (500 - 10);//增益变化率
        float high_slope = (gain[9] - gain[5]) / (80000 - 5000);
        uint8_t votes[5] = {0};
        if(fabs(gain[0] - gain[9]) < 1.5f && fabs(gain[4] - gain[5]) < 1.5f) votes[1] += 3;//带阻
        if(low_slope < -0.5f && high_slope > 0.5f) votes[2] += 3;//高通
        if(low_slope > 0.5f && high_slope < -0.5f) votes[3] += 3;//低通
        if(gain[0] < max_g-10 && gain[9] < max_g-10 && gain[4] > max_g-3) votes[4] += 3;//带通
        uint8_t max_vote = 0, best = 0;
        for(uint8_t t = 1; t < 5; t++) if(votes[t] > max_vote) { max_vote = votes[t]; best = t; }
        if(max_vote >= 3) {
            Filter_Ctrl_Set(best);  // 锁定最佳模式
            return best;
        }
    }
    Filter_Ctrl_Set(0);  // 恢复待测
    return 0;
}
// 发挥部分完整扫频 + 曲线 + 截止频率
void Perform_Advanced_Sweep(void) {
    uint32_t start_tick = HAL_GetTick();
    uint16_t points = (uint16_t)((stop_freq - start_freq) / freq_step) + 1;
    if(points > 200) points = 200;
//AD9954_Set_LinearSweep(1000.0, 100000.0, 1000.0, 250, 1000.0, 250, No_Dwell);
    for(uint16_t i = 0; i < points; i++) {
        float f = start_freq + i * freq_step;
        sweep_start_tick = HAL_GetTick();		
        AD9954_Set_Fre(f);
        float vin = Measure_RMS_Amplitude(1);
        float vout = Measure_RMS_Amplitude(0);
        gain_db[i] = (vin > 0.005f) ? 20.0f * log10f(vout / vin) : -100.0f;
//        uint16_t x = (uint16_t)(i * 235.0f / (points - 1));
        int16_t y = (int16_t)(269 - (gain_db[i] + 40) * 3);        
//            uint16_t prev_x = (uint16_t)((i-1) * 320.0f / (points - 1));
//            int16_t prev_y = (int16_t)(200 - (gain_db[i-1] + 40) * 3);
            printf("add 3,0,%d\xff\xff\xff",y); 
    }

    // 二分法精确截止频率
    cutoff_frequency = 0.0f;
    float left = start_freq, right = stop_freq;
    for(uint8_t iter = 0; iter < 20; iter++) {
        float mid = (left + right) * 0.5f;
        sweep_start_tick = HAL_GetTick();
       AD9954_Set_Fre(mid);
        float g = 20.0f * log10f(Measure_RMS_Amplitude(0) / Measure_RMS_Amplitude(1) + 1e-6f);
        if(filter_type == 3 || filter_type == 2) {
            if(g > -3.0f) left = mid; else right = mid;
        } else if(filter_type == 4) {
            cutoff_frequency = (start_freq + stop_freq) * 0.5f; break;
        }
    }
    cutoff_frequency = (left + right) * 0.5f;
    printf("t6.txt=\"%.1f\"\xff\xff\xff",cutoff_frequency);
//    LCD_ShowString(10, 240, "测量耗时: %d ms", (int)(HAL_GetTick() - start_tick));

    HAL_GPIO_WritePin(GPIOE, GPIO_PIN_8, GPIO_PIN_SET);
    HAL_Delay(200);
    HAL_GPIO_WritePin(GPIOE, GPIO_PIN_8, GPIO_PIN_RESET);
//    printf("发挥部分完成！三个引脚已控制滤波器，曲线&截止频率精确显示\r\n");
}
// 按键设置状态机（发挥部分）
void Handle_Setting_Keys(void) {
//    static uint32_t last_press = 0;
//    if(HAL_GetTick() - last_press < 150) return;
	float delta = (RxBuff==5) ? 10.0f : 100.0f;
	printf("t11.txt=\"%.1f\"\xff\xff\xff",delta);
    if(RxBuff==2) {
		if(delta==10.0f){RxBuff=5;}
		else {RxBuff=0;}
        setting_mode = (setting_mode + 1) % 4;
//        const char* mode_str[4] = {"normal", "set_startF", "set_endF", "set_STEP"};
		if(setting_mode==1)
		{printf("t8.txt=\"%s\"\xff\xff\xff","set_startF");}
		else if(setting_mode==2){printf("t8.txt=\"%s\"\xff\xff\xff","set_endF");}
		else if(setting_mode==3){printf("t8.txt=\"%s\"\xff\xff\xff","set_STEP");}
		else {printf("t8.txt=\"%s\"\xff\xff\xff","normal");}
//        last_press = HAL_GetTick();
    }
    
	
    if(RxBuff==3) {
		if(delta==10.0f){RxBuff=5;}
		else {RxBuff=0;}
        if(setting_mode == 1) {start_freq = fminf(start_freq + delta, stop_freq - 10);
				printf("t4.txt=\"%.1f\"\xff\xff\xff",start_freq);	}
        else if(setting_mode == 2) {stop_freq = fminf(stop_freq + delta, 100000.0f);
				printf("t4.txt=\"%.1f\"\xff\xff\xff",stop_freq);	}		
        else if(setting_mode == 3) {freq_step = fminf(freq_step + delta, 1000.0f);
				printf("t4.txt=\"%.1f\"\xff\xff\xff",freq_step);	}
//        last_press = HAL_GetTick();
    }
    if(RxBuff==4) {  // 假设PA6为KEY_DOWN
		if(delta==10.0f){RxBuff=5;}
		else {RxBuff=0;}
        if(setting_mode == 1) {start_freq = fmaxf(start_freq - delta, 10.0f);
				printf("t4.txt=\"%.1f\"\xff\xff\xff",start_freq);   }
        else if(setting_mode == 2) {stop_freq = fmaxf(stop_freq - delta, start_freq + 10);
				printf("t4.txt=\"%.1f\"\xff\xff\xff",stop_freq);    }
        else if(setting_mode == 3) {freq_step = fmaxf(freq_step - delta, 10.0f);
				printf("t4.txt=\"%.1f\"\xff\xff\xff",freq_step);	}
//        last_press = HAL_GetTick();
    }
//    LCD_ShowString(180, 30, "F:%.0f~%.0f STEP:%.0f", start_freq, stop_freq, freq_step);
}
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
	if(huart->Instance==USART2)//判断发生接收中断的串口
	{
		HAL_UART_Transmit(&huart2,&RxBuff,sizeof(RxBuff),HAL_MAX_DELAY);		
		HAL_UART_Receive_IT(&huart2,&RxBuff,1);
	}
}
int fputc(int ch,FILE*f)
{
	HAL_UART_Transmit(&huart2,(uint8_t*)&ch,1,HAL_MAX_DELAY);
	return ch;
}
//int fgetc(FILE *f)
//{
//  uint8_t ch = 0;
//  HAL_UART_Receive(&huart2, &ch, 1, HAL_MAX_DELAY);
//  return ch;
//}
/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
