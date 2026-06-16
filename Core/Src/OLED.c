#include "OLED_Font.h"
#include "OLED.h"
#include "gpio.h"
#include <string.h>

/*引脚配置*/
#define OLED_W_SCL(x)		HAL_GPIO_WritePin(GPIOB, GPIO_PIN_8, x)
#define OLED_W_SDA(x)		HAL_GPIO_WritePin(GPIOB, GPIO_PIN_9, x)

/*引脚初始化*/
void OLED_I2C_Init(void)
{
	
	 MX_GPIO_Init();

	OLED_W_SCL(1);
	OLED_W_SDA(1);
}

/**
  * @brief  I2C开始
  * @param  无
  * @retval 无
  */
void OLED_I2C_Start(void)
{


	OLED_W_SDA(1);
	OLED_W_SCL(1);
	OLED_W_SDA(0);
	OLED_W_SCL(0);
}

/**
  * @brief  I2C停止
  * @param  无
  * @retval 无
  */
void OLED_I2C_Stop(void)
{
	OLED_W_SDA(0);
	OLED_W_SCL(1);
	OLED_W_SDA(1);
}

/**
  * @brief  I2C发送一个字节
  * @param  Byte 要发送的一个字节
  * @retval 无
  */
void OLED_I2C_SendByte(uint8_t Byte)
{
	uint8_t i;
	for (i = 0; i < 8; i++)
	{
		OLED_W_SDA(!!(Byte & (0x80 >> i)));
		OLED_W_SCL(1);
		OLED_W_SCL(0);
	}
	OLED_W_SCL(1);	//额外的一个时钟，不处理应答信号
	OLED_W_SCL(0);
}

/**
  * @brief  OLED写命令
  * @param  Command 要写入的命令
  * @retval 无
  */
void OLED_WriteCommand(uint8_t Command)
{
	OLED_I2C_Start();
	OLED_I2C_SendByte(0x78);		//从机地址
	OLED_I2C_SendByte(0x00);		//写命令
	OLED_I2C_SendByte(Command); 
	OLED_I2C_Stop();
}

/**
  * @brief  OLED写数据
  * @param  Data 要写入的数据
  * @retval 无
  */
void OLED_WriteData(uint8_t Data)
{
	OLED_I2C_Start();
	OLED_I2C_SendByte(0x78);		//从机地址
	OLED_I2C_SendByte(0x40);		//写数据
	OLED_I2C_SendByte(Data);
	OLED_I2C_Stop();
}

/**
  * @brief  OLED设置光标位置
  * @param  Y 以左上角为原点，向下方向的坐标，范围：0~7
  * @param  X 以左上角为原点，向右方向的坐标，范围：0~127
  * @retval 无
  */
void OLED_SetCursor(uint8_t Y, uint8_t X)
{
	OLED_WriteCommand(0xB0 | Y);					//设置Y位置
	OLED_WriteCommand(0x10 | ((X & 0xF0) >> 4));	//设置X位置高4位
	OLED_WriteCommand(0x00 | (X & 0x0F));			//设置X位置低4位
}

/**
  * @brief  OLED清屏
  * @param  无
  * @retval 无
  */
void OLED_Clear(void)
{  
	uint8_t i, j;
	for (j = 0; j < 8; j++)
	{
		OLED_SetCursor(j, 0);
		for(i = 0; i < 128; i++)
		{
			OLED_WriteData(0x00);
		}
	}
}

// ========== 帧缓冲 & 图形绘制 ==========

uint8_t OLED_Buffer[OLED_PAGES][OLED_WIDTH];

void OLED_DrawPixel(uint8_t x, uint8_t y, uint8_t state)
{
	if (x >= OLED_WIDTH || y >= 64) return;
	uint8_t page = y / 8;
	uint8_t bit  = y % 8;
	if (state)
		OLED_Buffer[page][x] |=  (1 << bit);
	else
		OLED_Buffer[page][x] &= ~(1 << bit);
}

void OLED_ClearBuffer(void)
{
	memset(OLED_Buffer, 0, sizeof(OLED_Buffer));
}

void OLED_Refresh(void)
{
	for (uint8_t page = 0; page < OLED_PAGES; page++)
	{
		OLED_SetCursor(page, 0);
		for (uint8_t col = 0; col < OLED_WIDTH; col++)
			OLED_WriteData(OLED_Buffer[page][col]);
	}
}

void OLED_RefreshArea(uint8_t pageStart, uint8_t pageEnd)
{
	if (pageEnd > OLED_PAGES) pageEnd = OLED_PAGES;
	for (uint8_t page = pageStart; page < pageEnd; page++)
	{
		OLED_SetCursor(page, 0);
		for (uint8_t col = 0; col < OLED_WIDTH; col++)
			OLED_WriteData(OLED_Buffer[page][col]);
	}
}

void OLED_DrawHLine(uint8_t x0, uint8_t x1, uint8_t y, uint8_t state)
{
	if (y >= 64) return;
	if (x0 > x1) { uint8_t t = x0; x0 = x1; x1 = t; }
	if (x0 >= OLED_WIDTH) return;
	if (x1 >= OLED_WIDTH) x1 = OLED_WIDTH - 1;
	uint8_t page = y / 8;
	uint8_t bit  = y % 8;
	for (uint8_t x = x0; x <= x1; x++)
	{
		if (state)
			OLED_Buffer[page][x] |=  (1 << bit);
		else
			OLED_Buffer[page][x] &= ~(1 << bit);
	}
}

void OLED_DrawVLine(uint8_t x, uint8_t y0, uint8_t y1, uint8_t state)
{
	if (x >= OLED_WIDTH) return;
	if (y0 > y1) { uint8_t t = y0; y0 = y1; y1 = t; }
	if (y0 >= 64) return;
	if (y1 >= 64) y1 = 63;
	for (uint8_t y = y0; y <= y1; y++)
		OLED_DrawPixel(x, y, state);
}

void OLED_DashedHLine(uint8_t x0, uint8_t x1, uint8_t y, uint8_t state)
{
	for (uint8_t x = x0; x <= x1; x += 4)
	{
		OLED_DrawPixel(x, y, state);
		OLED_DrawPixel(x + 1, y, state);
	}
}

/**
  * @brief  OLED显示一个字符
  * @param  Line 行位置，范围：1~4
  * @param  Column 列位置，范围：1~16
  * @param  Char 要显示的一个字符，范围：ASCII可见字符
  * @retval 无
  */
void OLED_ShowChar(uint8_t Line, uint8_t Column, char Char)
{      	
	uint8_t i;
	OLED_SetCursor((Line - 1) * 2, (Column - 1) * 8);		//设置光标位置在上半部分
	for (i = 0; i < 8; i++)
	{
		OLED_WriteData(OLED_F8x16[Char - ' '][i]);			//显示上半部分内容
	}
	OLED_SetCursor((Line - 1) * 2 + 1, (Column - 1) * 8);	//设置光标位置在下半部分
	for (i = 0; i < 8; i++)
	{
		OLED_WriteData(OLED_F8x16[Char - ' '][i + 8]);		//显示下半部分内容
	}
}

/**
  * @brief  OLED显示字符串
  * @param  Line 起始行位置，范围：1~4
  * @param  Column 起始列位置，范围：1~16
  * @param  String 要显示的字符串，范围：ASCII可见字符
  * @retval 无
  */
void OLED_ShowString(uint8_t Line, uint8_t Column, char *String)
{
	uint8_t i;
	for (i = 0; String[i] != '\0'; i++)
	{
		OLED_ShowChar(Line, Column + i, String[i]);
	}
}

/* ========== 帧缓冲文本绘制（不直接发硬件，只写 OLED_Buffer） ========== */

/* 前向声明 */
uint32_t OLED_Pow(uint32_t X, uint32_t Y);

/**
  * @brief  向帧缓冲写入一个字符（不刷新硬件）
  * @param  Line 行位置，范围：1~4
  * @param  Column 列位置，范围：1~16
  * @param  Char 要显示的字符
  * @retval 无
  * @note   需配合 OLED_Refresh / OLED_RefreshArea 将缓冲刷到硬件
  */
void OLED_ShowCharToBuffer(uint8_t Line, uint8_t Column, char Char)
{
    uint8_t page0 = (Line - 1) * 2;
    uint8_t page1 = page0 + 1;
    uint8_t col   = (Column - 1) * 8;
    uint8_t i;

    // 先清空该字符的 2页×8列 区域，防止残留
    for (i = 0; i < 8; i++)
    {
        OLED_Buffer[page0][col + i] = 0;
        OLED_Buffer[page1][col + i] = 0;
    }

    // 写入上半部分（第0~7字节）
    for (i = 0; i < 8; i++)
        OLED_Buffer[page0][col + i] = OLED_F8x16[Char - ' '][i];

    // 写入下半部分（第8~15字节）
    for (i = 0; i < 8; i++)
        OLED_Buffer[page1][col + i] = OLED_F8x16[Char - ' '][i + 8];
}

/**
  * @brief  向帧缓冲写入字符串
  * @param  Line 起始行位置，范围：1~4
  * @param  Column 起始列位置，范围：1~16
  * @param  String 要显示的字符串
  * @retval 无
  */
void OLED_ShowStringToBuffer(uint8_t Line, uint8_t Column, char *String)
{
    uint8_t i;
    for (i = 0; String[i] != '\0'; i++)
        OLED_ShowCharToBuffer(Line, Column + i, String[i]);
}

/**
  * @brief  向帧缓冲写入数字（十进制，正数）
  * @param  Line 起始行位置，范围：1~4
  * @param  Column 起始列位置，范围：1~16
  * @param  Number 要显示的数字
  * @param  Length 显示位数
  * @retval 无
  */
void OLED_ShowNumToBuffer(uint8_t Line, uint8_t Column, uint32_t Number, uint8_t Length)
{
    uint8_t i;
    for (i = 0; i < Length; i++)
        OLED_ShowCharToBuffer(Line, Column + i,
            Number / OLED_Pow(10, Length - i - 1) % 10 + '0');
}

/**
  * @brief  OLED次方函数
  * @retval 返回值等于X的Y次方
  */
uint32_t OLED_Pow(uint32_t X, uint32_t Y)
{
	uint32_t Result = 1;
	while (Y--)
	{
		Result *= X;
	}
	return Result;
}

/**
  * @brief  OLED显示数字（十进制，正数）
  * @param  Line 起始行位置，范围：1~4
  * @param  Column 起始列位置，范围：1~16
  * @param  Number 要显示的数字，范围：0~4294967295
  * @param  Length 要显示数字的长度，范围：1~10
  * @retval 无
  */
void OLED_ShowNum(uint8_t Line, uint8_t Column, uint32_t Number, uint8_t Length)
{
	uint8_t i;
	for (i = 0; i < Length; i++)							
	{
		OLED_ShowChar(Line, Column + i, Number / OLED_Pow(10, Length - i - 1) % 10 + '0');
	}
}

/**
  * @brief  OLED显示数字（十进制，带符号数）
  * @param  Line 起始行位置，范围：1~4
  * @param  Column 起始列位置，范围：1~16
  * @param  Number 要显示的数字，范围：-2147483648~2147483647
  * @param  Length 要显示数字的长度，范围：1~10
  * @retval 无
  */
void OLED_ShowSignedNum(uint8_t Line, uint8_t Column, int32_t Number, uint8_t Length)
{
	uint8_t i;
	uint32_t Number1;
	if (Number >= 0)
	{
		OLED_ShowChar(Line, Column, '+');
		Number1 = Number;
	}
	else
	{
		OLED_ShowChar(Line, Column, '-');
		Number1 = -Number;
	}
	for (i = 0; i < Length; i++)							
	{
		OLED_ShowChar(Line, Column + i + 1, Number1 / OLED_Pow(10, Length - i - 1) % 10 + '0');
	}
}

/**
  * @brief  OLED显示数字（十六进制，正数）
  * @param  Line 起始行位置，范围：1~4
  * @param  Column 起始列位置，范围：1~16
  * @param  Number 要显示的数字，范围：0~0xFFFFFFFF
  * @param  Length 要显示数字的长度，范围：1~8
  * @retval 无
  */
void OLED_ShowHexNum(uint8_t Line, uint8_t Column, uint32_t Number, uint8_t Length)
{
	uint8_t i, SingleNumber;
	for (i = 0; i < Length; i++)							
	{
		SingleNumber = Number / OLED_Pow(16, Length - i - 1) % 16;
		if (SingleNumber < 10)
		{
			OLED_ShowChar(Line, Column + i, SingleNumber + '0');
		}
		else
		{
			OLED_ShowChar(Line, Column + i, SingleNumber - 10 + 'A');
		}
	}
}

/**
  * @brief  OLED显示数字（二进制，正数）
  * @param  Line 起始行位置，范围：1~4
  * @param  Column 起始列位置，范围：1~16
  * @param  Number 要显示的数字，范围：0~1111 1111 1111 1111
  * @param  Length 要显示数字的长度，范围：1~16
  * @retval 无
  */
void OLED_ShowBinNum(uint8_t Line, uint8_t Column, uint32_t Number, uint8_t Length)
{
	uint8_t i;
	for (i = 0; i < Length; i++)							
	{
		OLED_ShowChar(Line, Column + i, Number / OLED_Pow(2, Length - i - 1) % 2 + '0');
	}
}

/**
  * @brief  OLED初始化
  * @param  无
  * @retval 无
  */
void OLED_Init(void)
{
	uint32_t i, j;
	
	for (i = 0; i < 1000; i++)			//上电延时
	{
		for (j = 0; j < 1000; j++);
	}
	
	OLED_I2C_Init();			//端口初始化
	
	OLED_WriteCommand(0xAE);	//关闭显示
	
	OLED_WriteCommand(0xD5);	//设置显示时钟分频比/振荡器频率
	OLED_WriteCommand(0x80);
	
	OLED_WriteCommand(0xA8);	//设置多路复用率
	OLED_WriteCommand(0x3F);
	
	OLED_WriteCommand(0xD3);	//设置显示偏移
	OLED_WriteCommand(0x00);
	
	OLED_WriteCommand(0x40);	//设置显示开始行
	
	OLED_WriteCommand(0xA1);	//设置左右方向，0xA1正常 0xA0左右反置
	
	OLED_WriteCommand(0xC8);	//设置上下方向，0xC8正常 0xC0上下反置

	OLED_WriteCommand(0xDA);	//设置COM引脚硬件配置
	OLED_WriteCommand(0x12);
	
	OLED_WriteCommand(0x81);	//设置对比度控制
	OLED_WriteCommand(0xCF);

	OLED_WriteCommand(0xD9);	//设置预充电周期
	OLED_WriteCommand(0xF1);

	OLED_WriteCommand(0xDB);	//设置VCOMH取消选择级别
	OLED_WriteCommand(0x30);

	OLED_WriteCommand(0xA4);	//设置整个显示打开/关闭

	OLED_WriteCommand(0xA6);	//设置正常/倒转显示

	OLED_WriteCommand(0x8D);	//设置充电泵
	OLED_WriteCommand(0x14);

	OLED_WriteCommand(0xAF);	//开启显示
		
	OLED_Clear();				//OLED清屏
}
