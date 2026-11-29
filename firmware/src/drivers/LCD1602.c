#include <INTRINS.H>
#include "LCD1602.h"
#include "pin_config.h"
#include "Delay.h"
#include "Timer2.h"

volatile bit g_BusMatrixMode = 0;

/*
 * LCD_Write: single bus-locked primitive shared by command/data writes.
 * Ensures clean EN rising edge, >= 6us enable pulse, ~100us execution tail
 * for slow compatible HD44780/SPLC780D controllers, and bus-clean P0 release.
 */
static void LCD_Write(bit rs, unsigned char value)
{
    unsigned char i;

    g_P0BusLock = 1;
    if (g_BusMatrixMode)
    {
        /* Blank all 8 matrix rows (74HC595 -> 0x00) before driving P0 so
         * unresisted matrix LEDs cannot back-feed P0 and pull low bits high. */
        MATRIX_SER = 0;
        for (i = 0; i < 8; i++)
        {
            MATRIX_SCK = 0;
            MATRIX_SCK = 1;
        }
        MATRIX_RCK = 0;
        MATRIX_RCK = 1;
    }
    LCD_EN = 0;
    LCD_RS = rs;
    LCD_RW = 0;
    LCD_DATA = value;
    _nop_();
    _nop_();
    LCD_EN = 1;
    _nop_();
    _nop_();
    _nop_();
    _nop_();
    _nop_();
    _nop_();
    LCD_EN = 0;
    i = 45;
    while (--i);
    P0 = g_BusMatrixMode ? 0xFF : 0x00;
    g_P0BusLock = 0;
}

static void LCD_SetCursor(unsigned char line, unsigned char column)
{
    if (line == 1)
    {
        LCD_Write(0, 0x80 + (column - 1));
    }
    else
    {
        LCD_Write(0, 0x80 + 0x40 + (column - 1));
    }
}

void LCD_Init(void)
{
    LCD_EN = 0;
    LCD_RW = 0;
    Delay_ms(50);

    LCD_Write(0, 0x38);
    Delay_ms(5);
    LCD_Write(0, 0x38);
    Delay_ms(2);
    LCD_Write(0, 0x38);
    Delay_ms(2);

    LCD_Write(0, 0x0C);
    Delay_ms(1);
    LCD_Write(0, 0x06);
    Delay_ms(1);
    LCD_Write(0, 0x01);
    Delay_ms(5);
}

void LCD_ShowChar(unsigned char line, unsigned char column, unsigned char value)
{
    LCD_SetCursor(line, column);
    LCD_Write(1, value);
}

void LCD_ShowString(unsigned char line, unsigned char column, unsigned char *string)
{
    unsigned char i = 0;

    LCD_SetCursor(line, column);
    while (string[i] != '\0')
    {
        LCD_Write(1, string[i]);
        i++;
    }
}

void LCD_ShowNum(unsigned char line, unsigned char column, unsigned int num, unsigned char length)
{
    unsigned char i;
    unsigned int divisor;
    unsigned char digit;

    LCD_SetCursor(line, column);

    for (i = length; i > 0; i--)
    {
        unsigned char k;
        divisor = 1;
        for (k = 0; k < (i - 1); k++)
        {
            divisor *= 10;
        }
        digit = (unsigned char)((num / divisor) % 10);
        LCD_Write(1, digit + '0');
    }
}
