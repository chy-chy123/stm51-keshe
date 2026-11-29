#ifndef __LCD1602_H__
#define __LCD1602_H__

/* 0: Nixie active (release P0=0x00), 1: Matrix active (release P0=0xFF) */
extern volatile bit g_BusMatrixMode;

void LCD_Init(void);
void LCD_ShowChar(unsigned char line, unsigned char column, unsigned char value);
void LCD_ShowString(unsigned char line, unsigned char column, unsigned char *string);
void LCD_ShowNum(unsigned char line, unsigned char column, unsigned int num, unsigned char length);

#endif
