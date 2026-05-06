#ifndef __AD9954_H
#define __AD9954_H	 
#include "main.h" // 替换原有的 sys.h

// --- 硬件SPI模式下的引脚宏定义 ---
// 注意：SCLK、SDIO、SDO 已交由硬件 SPI 接管，彻底删除它们的宏定义！

// 片选及其他控制引脚
#define AD9954_CS(n)        HAL_GPIO_WritePin(GPIOA, GPIO_PIN_3, (n) ? GPIO_PIN_SET : GPIO_PIN_RESET)	
#define AD9954_OSK(n)       HAL_GPIO_WritePin(GPIOC, GPIO_PIN_0, (n) ? GPIO_PIN_SET : GPIO_PIN_RESET)
#define PS1(n)              HAL_GPIO_WritePin(GPIOA, GPIO_PIN_2, (n) ? GPIO_PIN_SET : GPIO_PIN_RESET)
#define PS0(n)              HAL_GPIO_WritePin(GPIOB, GPIO_PIN_10, (n) ? GPIO_PIN_SET : GPIO_PIN_RESET)
#define AD9954_IOSY(n)      HAL_GPIO_WritePin(GPIOB, GPIO_PIN_1, (n) ? GPIO_PIN_SET : GPIO_PIN_RESET)
#define AD9954_PWR(n)       HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, (n) ? GPIO_PIN_SET : GPIO_PIN_RESET)

#define AD9954_RES(n)       HAL_GPIO_WritePin(GPIOC, GPIO_PIN_4, (n) ? GPIO_PIN_SET : GPIO_PIN_RESET)
#define IOUPDATE(n)         HAL_GPIO_WritePin(GPIOC, GPIO_PIN_5, (n) ? GPIO_PIN_SET : GPIO_PIN_RESET)

// ... 保持下方的寄存器宏定义和函数声明不变 ...


#define CFR1	0X00	//控制功能寄存器1
#define CFR2	0X01	//控制功能寄存器2
#define ASF	0X02	//振幅比例因子寄存器
#define ARR	0X03	//振幅斜坡速率寄存器

#define FTW0	0X04	//频率调谐字寄存器0
#define POW0	0X05	//相位偏移字寄存器
#define FTW1	0X06	//频率调谐字寄存器1

#define NLSCW	0X07	//下降扫描控制字寄存器
#define PLSCW	0X08	//上升扫描控制字寄存器

#define RSCW0	0X07	//
#define RSCW1	0X08	//
#define RSCW2	0X09	//
#define RSCW3	0X0A	//RAM段控制字寄存器
#define RAM	0X0B	//读取指令写入RAM签名寄存器数据

#define No_Dwell	0x04	//No_Dwell不停留，输出扫频到终止频率回到起始频率。
#define Dwell	0x00	//Dwell停留，输出扫频到终止频率后保持在终止频率。



void AD9954_RESET(void);		//复位AD9954
void UPDATE(void);					//产生一个更新信号，更新AD9954内部寄存器

void AD9954_Send_Byte(uint8_t dat);//向AD9954发送一个字节的内容
uint8_t AD9954_Read_Byte(void);			//读AD9954一个字节的内容
void AD9954_Write_nByte(uint8_t RegAddr,uint8_t *Data,uint8_t Len);//向AD9954指定的寄存器写数据
uint32_t AD9954_Read_nByte(uint8_t ReadAddr,uint8_t Len);					//读AD9954寄存器数据
uint32_t Get_FTW(double Real_fH);	//频率数据转换


void AD9954_Init(void);//初始化AD9954的管脚和内部寄存器的配置，
void AD9954_Set_Fre(double fre);//设置AD9954输出频率，点频
void AD9954_Set_Amp(uint16_t Ampli);//写幅度
void AD9954_Set_Phase(uint16_t Phase);//写相位

void AD9954_SetFSK(double f1,double f2,double f3,double f4,uint16_t Ampli);//AD9954的FSK参数设置
void AD9954_SetPSK(uint16_t Phase1,uint16_t Phase2,uint16_t Phase3,uint16_t Phase4,double fre,uint16_t Ampli);//AD9954的PSK参数设置
void AD9954_Set_LinearSweep(double Freq_Low,double Freq_High,double  UpStepFreq, uint8_t UpStepTime,double	DownStepFreq, uint8_t DownStepTime,uint8_t mode);//扫频参数设置

		

#endif





