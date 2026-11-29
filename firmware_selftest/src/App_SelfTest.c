#include "App_SelfTest.h"
#include "App_Terminal.h"
#include "pin_config.h"
#include "Timer2.h"
#include "LCD1602.h"
#include "Nixie.h"
#include "MatrixLED.h"
#include "MatrixKey.h"
#include "Key.h"
#include "IR.h"
#include "Buzzer.h"
#include "DS18B20.h"
#include "AT24C02.h"
#include "App_Patterns.h"

#define TEST_LCD_NIXIE   0
#define TEST_MATRIX      1
#define TEST_KEY_IR      2
#define TEST_BUZZER      3
#define TEST_SENS_EE     4
#define TEST_MODE_COUNT  5

#define EE_TEST_ADDR     0x20

static unsigned char s_TestMode = TEST_LCD_NIXIE;
static unsigned char s_MatrixStep = 0;
static unsigned char s_BeepStep = 0;
static bit s_TempOk = 0;
static int s_TempX10 = 0;
static bit s_EeOk = 0;

static unsigned char idata s_FmtBuf[8];

static void ClearNixie(void)
{
    unsigned char i;
    for (i = 0; i < 8; i++)
    {
        Nixie_Buf[i] = SEG_BLANK;
    }
}

static unsigned char HexDigit(unsigned char v)
{
    v &= 0x0F;
    return (v < 10) ? (unsigned char)('0' + v) : (unsigned char)('A' + (v - 10));
}

static void LoadMatrixTestPattern(unsigned char step)
{
    unsigned char i;

    switch (step)
    {
        case 0:
            for (i = 0; i < 8; i++) { Matrix_Buf[i] = 0xFF; }
            LCD_ShowString(2, 1, "PAT:ALL ON 8x8  ");
            break;
        case 1:
            AppPatterns_LoadToMatrix(PATTERN_HEART, 0);
            LCD_ShowString(2, 1, "PAT:HEART       ");
            break;
        case 2:
            AppPatterns_LoadToMatrix(PATTERN_SMILE, 0);
            LCD_ShowString(2, 1, "PAT:SMILE       ");
            break;
        case 3:
            AppPatterns_LoadToMatrix(PATTERN_DEFUSED, 0);
            LCD_ShowString(2, 1, "PAT:DEFUSED OK  ");
            break;
        default:
            AppPatterns_LoadToMatrix(PATTERN_BOOM, 3);
            LCD_ShowString(2, 1, "PAT:BLAST WAVE  ");
            break;
    }
}

static void FormatTemp(int tempX10)
{
    unsigned int a;
    unsigned char idx = 0;

    if (!s_TempOk)
    {
        s_FmtBuf[0] = '-'; s_FmtBuf[1] = '-'; s_FmtBuf[2] = '.'; s_FmtBuf[3] = '-'; s_FmtBuf[4] = '\0';
        return;
    }
    if (tempX10 < 0)
    {
        s_FmtBuf[idx++] = '-';
        a = (unsigned int)(-tempX10);
    }
    else
    {
        a = (unsigned int)tempX10;
    }
    s_FmtBuf[idx++] = (unsigned char)((a / 100) % 10) + '0';
    s_FmtBuf[idx++] = (unsigned char)((a / 10) % 10) + '0';
    s_FmtBuf[idx++] = '.';
    s_FmtBuf[idx++] = (unsigned char)(a % 10) + '0';
    s_FmtBuf[idx] = '\0';
}

static void EnterTestMode(unsigned char mode)
{
    unsigned char i;

    s_TestMode = mode;
    Buzzer_Play(BEEP_MODE_OFF, 0);

    switch (mode)
    {
        case TEST_LCD_NIXIE:
            g_BusMatrixMode = 0;
            MatrixLED_Clear();
            for (i = 0; i < 8; i++)
            {
                Nixie_Buf[i] = SEG_TABLE[i];
            }
            LCD_ShowString(1, 1, "[T1] LCD+NIXIE  ");
            LCD_ShowString(2, 1, "0123456789ABCDEF");
            break;

        case TEST_MATRIX:
            g_BusMatrixMode = 1;
            ClearNixie();
            s_MatrixStep = 0;
            LCD_ShowString(1, 1, "[T2] MATRIX 8x8 ");
            LoadMatrixTestPattern(s_MatrixStep);
            break;

        case TEST_KEY_IR:
            g_BusMatrixMode = 0;
            MatrixLED_Clear();
            ClearNixie();
            LCD_ShowString(1, 1, "[T3] KEY & IR   ");
            LCD_ShowString(2, 1, "MK:--  IR:--    ");
            break;

        case TEST_BUZZER:
            g_BusMatrixMode = 0;
            MatrixLED_Clear();
            ClearNixie();
            s_BeepStep = 0;
            LCD_ShowString(1, 1, "[T4] BUZZER TEST");
            LCD_ShowString(2, 1, "PRESS K2: TONES ");
            break;

        case TEST_SENS_EE:
            g_BusMatrixMode = 0;
            MatrixLED_Clear();
            ClearNixie();
            {
                unsigned char oldVal = AT24C02_ReadByte(EE_TEST_ADDR);
                unsigned char readBack;
                AT24C02_WriteByte(EE_TEST_ADDR, 0x5A);
                readBack = AT24C02_ReadByte(EE_TEST_ADDR);
                s_EeOk = (readBack == 0x5A);
                AT24C02_WriteByte(EE_TEST_ADDR, oldVal);
            }
            LCD_ShowString(1, 1, "[T5] TEMP & EE  ");
            LCD_ShowString(2, 1, "T:     EE:      ");
            FormatTemp(s_TempX10);
            LCD_ShowString(2, 3, s_FmtBuf);
            LCD_ShowString(2, 11, s_EeOk ? "OK " : "ERR");
            break;

        default:
            break;
    }
}

void AppSelfTest_Init(void)
{
    P1_0_SAFE = 0;
    MatrixLED_Clear();
    ClearNixie();
    LCD_Init();
    IR_Init();
    DS18B20_ConvertT();

    EnterTestMode(TEST_LCD_NIXIE);
    Timer2_Init();
}

void AppSelfTest_Loop(void)
{
    unsigned char mkey;
    unsigned char kevent;
    unsigned char ircmd;

    if (g_Flag1s)
    {
        int t;
        g_Flag1s = 0;
        if (DS18B20_ReadTempX10(&t))
        {
            s_TempX10 = t;
            s_TempOk = 1;
        }
        DS18B20_ConvertT();

        if (s_TestMode == TEST_SENS_EE)
        {
            FormatTemp(s_TempX10);
            LCD_ShowString(2, 3, s_FmtBuf);
        }
    }

    if (g_Flag20ms)
    {
        g_Flag20ms = 0;
        mkey = MatrixKey_Tick20ms();
        Key_Tick20ms();
        kevent = Key_GetEvent();

        if (kevent == KEY_1_SHORT)
        {
            unsigned char next = (unsigned char)(s_TestMode + 1);
            if (next >= TEST_MODE_COUNT) { next = 0; }
            EnterTestMode(next);
        }
        else if (s_TestMode == TEST_MATRIX && kevent == KEY_2_SHORT)
        {
            s_MatrixStep++;
            if (s_MatrixStep >= 5) { s_MatrixStep = 0; }
            LoadMatrixTestPattern(s_MatrixStep);
        }
        else if (s_TestMode == TEST_BUZZER && kevent == KEY_2_SHORT)
        {
            s_BeepStep++;
            if (s_BeepStep >= 4) { s_BeepStep = 0; }
            switch (s_BeepStep)
            {
                case 0: Buzzer_BeepShort(2, 500); LCD_ShowString(2, 1, "BEEP:SHORT 2.5K "); break;
                case 1: Buzzer_PlayHeartbeat(5000, 300); LCD_ShowString(2, 1, "BEEP:HEARTBEAT  "); break;
                case 2: Buzzer_Play(BEEP_MODE_VICTORY, 0); LCD_ShowString(2, 1, "BEEP:VICTORY    "); break;
                default: Buzzer_Play(BEEP_MODE_BLAST, 0); LCD_ShowString(2, 1, "BEEP:LFSR BLAST "); break;
            }
        }

        if (s_TestMode == TEST_KEY_IR && mkey != MKEY_NONE)
        {
            unsigned char ch = (mkey == MKEY_STAR) ? '*' : ((mkey == MKEY_HASH) ? '#' : (unsigned char)('0' + mkey));
            Buzzer_BeepShort(2, 250);
            LCD_ShowChar(2, 4, ch);
            LCD_ShowChar(2, 5, ' ');
            ClearNixie();
            if (mkey <= 9) { Nixie_Buf[7] = SEG_TABLE[mkey]; }
            else { Nixie_Buf[7] = SEG_MINUS; }
        }
    }

    ircmd = IR_GetCommand();
    if (ircmd != 0xFF && s_TestMode == TEST_KEY_IR)
    {
        Buzzer_BeepShort(2, 250);
        LCD_ShowChar(2, 11, HexDigit(ircmd >> 4));
        LCD_ShowChar(2, 12, HexDigit(ircmd));
    }
}

void DisplayBus_ScanTick1ms(void)
{
    if (s_TestMode == TEST_MATRIX)
    {
        MatrixLED_ScanNextColISR();
    }
    else
    {
        Nixie_ScanNextDigitISR();
    }
}

void App_Tick10ms(void)
{
}
