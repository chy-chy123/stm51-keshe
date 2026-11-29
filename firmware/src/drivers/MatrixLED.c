#include "MatrixLED.h"
#include "pin_config.h"

static unsigned char s_Col = 0;

static void MatrixLED_Send595(unsigned char value)
{
    unsigned char i;

    for (i = 0; i < 8; i++)
    {
        MATRIX_SER = value & 0x80;
        MATRIX_SCK = 0;
        MATRIX_SCK = 1;
        value <<= 1;
    }
    MATRIX_RCK = 0;
    MATRIX_RCK = 1;
}

void MatrixLED_Clear(void)
{
    unsigned char i;

    for (i = 0; i < 8; i++)
    {
        Matrix_Buf[i] = 0x00;
    }
    MatrixLED_Send595(0x00);
    P0 = 0xFF;
}

/*
 * MatrixLED_ScanNextColISR: blank P0 first (anti-ghosting) -> shift the
 * column's data into 74HC595 -> pull the one active column low.
 */
void MatrixLED_ScanNextColISR(void)
{
    P0 = 0xFF;
    MatrixLED_Send595(Matrix_Buf[s_Col]);
    P0 = (unsigned char)~(0x80 >> s_Col);

    s_Col++;
    if (s_Col >= 8)
    {
        s_Col = 0;
    }
}
