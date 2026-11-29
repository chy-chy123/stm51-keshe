#include "pin_config.h"
#include "App_Terminal.h"
#include "Timer2.h"
#include "LCD1602.h"
#include "Nixie.h"
#include "MatrixLED.h"
#include "MatrixKey.h"
#include "Key.h"
#include "IR.h"
#include "Buzzer.h"
#include "DS18B20.h"
#include "App_Config.h"
#include "App_Patterns.h"

/* ===================== System states ===================== */
#define STATE_STANDBY     0
#define STATE_ARMED       1
#define STATE_DEFUSED     2
#define STATE_DETONATED   3
#define STATE_GALLERY     4
#define STATE_SET_PASS    5
#define STATE_LOCKED      6

#define K4_HOLD_FULL_TICKS   150   /* 150 * 20ms = 3s, keep in sync with Key.c */

static unsigned char s_State;
static unsigned char idata s_InputBuf[PASS_LENGTH];
static unsigned char s_InputLen;
static unsigned char s_WrongCount;

static unsigned int s_LeftCentisec;        /* ARMED countdown, 0.01s units */
static unsigned char s_BeepTier;           /* current heartbeat tier, 0xFF=none yet */
static bit s_PendingDetonate;              /* set by App_Tick10ms ISR */
static unsigned char s_DefuseSegment;      /* 0..4 drawn progress segments, 0xFF=none yet */

static unsigned char s_LockedSec;
static unsigned char s_GalleryIdx;
static unsigned char s_GalleryFrame;
static int s_LastTempX10;
static bit s_TempValid = 0;

static int s_LastShownTempX10 = 0x7FFF;
static unsigned char s_LastShownValid = 0xFF;
static unsigned char s_LastShownPreset = 0xFF;
static unsigned char s_LastShownHot = 0xFF;
static unsigned char s_WrongNoticeSec = 0;

static unsigned char s_DetonateEmpTicks = 0; /* 200ms units, 15 = 3s EMP glitch */
static unsigned char s_EmpScanCnt = 0;
static unsigned int s_EmpLfsr = 0x5A3C;

static unsigned char idata s_TextBuf[6];       /* max formatted string is "-55.0" / "40.00" + NUL */

/* ===================== Forward declarations ===================== */
static void EnterState(unsigned char newState);
static void RefreshInputEcho(void);
static void HandleDigitKey(unsigned char digit);
static void HandleStarKey(void);
static void HandleHashKey(void);
static bit CheckPassMatch(void);
static void GallerySetFrame(void);
static void GalleryAdvanceFrame(void);
static void GalleryNextImage(void);
static void GalleryPrevImage(void);
static void StandbyInvalidateCache(void);
static void StandbyRefreshDynamic(void);
static void GalleryRefreshDynamic(void);
static void DrawDetonatedLcd(void);
static unsigned char IrCommandToDigit(unsigned char cmd);
static unsigned char *FormatTempX10(int tempX10);
static void ShowTemperature(unsigned char line, unsigned char col);
static unsigned char *FormatCentisec(unsigned int centisec);
static void NixieShow_Clear(void);
static void NixieShow_RightDigits(unsigned char *digits, unsigned char count, unsigned char dotAfterIndex);
static void NixieShow_LockedErr(unsigned char sec);
static void NixieShow_ArmedCountdown(unsigned int centisec);

/* ===================== Nixie helpers ===================== */
static void NixieShow_Clear(void)
{
    unsigned char i;
    for (i = 0; i < 8; i++)
    {
        Nixie_Buf[i] = SEG_BLANK;
    }
}

static void NixieShow_RightDigits(unsigned char *digits, unsigned char count, unsigned char dotAfterIndex)
{
    unsigned char i;
    unsigned char pos;

    NixieShow_Clear();
    if (count > 8)
    {
        count = 8;
    }

    for (i = 0; i < count; i++)
    {
        pos = (unsigned char)(8 - count + i);
        Nixie_Buf[pos] = SEG_TABLE[digits[i]];
        if (i == dotAfterIndex)
        {
            Nixie_Buf[pos] |= SEG_DOT;
        }
    }
}

static void NixieShow_LockedErr(unsigned char sec)
{
    NixieShow_Clear();
    Nixie_Buf[0] = SEG_E;
    Nixie_Buf[1] = SEG_R;
    Nixie_Buf[2] = SEG_R;
    Nixie_Buf[6] = SEG_TABLE[sec / 10];
    Nixie_Buf[7] = SEG_TABLE[sec % 10];
}

/*
 * NixieShow_ArmedCountdown: writes directly into Nixie_Buf without a local
 * array or a call shared with mainline code, keeping ISR overlay clean.
 */
static void NixieShow_ArmedCountdown(unsigned int centisec)
{
    unsigned int sec = centisec / 100;
    unsigned int centi = centisec % 100;

    Nixie_Buf[0] = SEG_BLANK;
    Nixie_Buf[1] = SEG_BLANK;
    Nixie_Buf[2] = SEG_BLANK;
    Nixie_Buf[3] = SEG_BLANK;
    Nixie_Buf[4] = SEG_TABLE[(sec / 10) % 10];
    Nixie_Buf[5] = SEG_TABLE[sec % 10] | SEG_DOT;
    Nixie_Buf[6] = SEG_TABLE[(centi / 10) % 10];
    Nixie_Buf[7] = SEG_TABLE[centi % 10];
}

/* ===================== ASCII formatting (no float) ===================== */
static unsigned char *FormatTempX10(int tempX10)
{
    unsigned int absVal;
    unsigned char idx = 0;

    if (!s_TempValid)
    {
        s_TextBuf[0] = '-';
        s_TextBuf[1] = '-';
        s_TextBuf[2] = '.';
        s_TextBuf[3] = '-';
        s_TextBuf[4] = '\0';
        return s_TextBuf;
    }

    if (tempX10 < 0)
    {
        s_TextBuf[idx++] = '-';
        absVal = (unsigned int)(-tempX10);
    }
    else
    {
        absVal = (unsigned int)tempX10;
    }

    s_TextBuf[idx++] = (unsigned char)((absVal / 100) % 10) + '0';
    s_TextBuf[idx++] = (unsigned char)((absVal / 10) % 10) + '0';
    s_TextBuf[idx++] = '.';
    s_TextBuf[idx++] = (unsigned char)(absVal % 10) + '0';
    s_TextBuf[idx] = '\0';

    return s_TextBuf;
}

static void ShowTemperature(unsigned char line, unsigned char col)
{
    LCD_ShowString(line, col, FormatTempX10(s_LastTempX10));
}

static unsigned char *FormatCentisec(unsigned int centisec)
{
    unsigned int sec = centisec / 100;
    unsigned int centi = centisec % 100;

    s_TextBuf[0] = (unsigned char)((sec / 10) % 10) + '0';
    s_TextBuf[1] = (unsigned char)(sec % 10) + '0';
    s_TextBuf[2] = '.';
    s_TextBuf[3] = (unsigned char)((centi / 10) % 10) + '0';
    s_TextBuf[4] = (unsigned char)(centi % 10) + '0';
    s_TextBuf[5] = '\0';

    return s_TextBuf;
}

/* ===================== Password input handling ===================== */
static void RestoreStandbyLine2(void)
{
    s_WrongNoticeSec = 0;
    LCD_ShowString(2, 1, "TIME:  s  H:    ");
    s_LastShownPreset = 0xFF;
    s_LastShownHot = 0xFF;
    StandbyRefreshDynamic();
}

static void RefreshInputEcho(void)
{
    if (s_State == STATE_ARMED)
    {
        if (s_InputLen == 0)
        {
            LCD_ShowString(2, 1, "DEFUSE:[    ]   ");
            s_DefuseSegment = 0xFF;
        }
        else
        {
            unsigned char idata line[16];
            unsigned char i;
            line[0] = 'C'; line[1] = 'O'; line[2] = 'D'; line[3] = 'E'; line[4] = ':';
            for (i = 0; i < 7; i++)
            {
                line[5 + i] = (i < s_InputLen) ? (unsigned char)(s_InputBuf[i] + '0') : '_';
            }
            line[12] = ' '; line[13] = ' '; line[14] = ' '; line[15] = '\0';
            LCD_ShowString(2, 1, line);
        }
        return;
    }

    if (s_InputLen == 0)
    {
        unsigned char i;
        for (i = 0; i < 8; i++)
        {
            Nixie_Buf[i] = SEG_MINUS;
        }
    }
    else
    {
        NixieShow_RightDigits(s_InputBuf, s_InputLen, 0xFF);
    }

    if (s_State == STATE_SET_PASS)
    {
        unsigned char idata lineBuf[8];
        unsigned char i;
        for (i = 0; i < 7; i++)
        {
            lineBuf[i] = (i < s_InputLen) ? (unsigned char)(s_InputBuf[i] + '0') : ' ';
        }
        lineBuf[7] = '\0';
        LCD_ShowString(2, 1, lineBuf);
    }
}

static void HandleDigitKey(unsigned char digit)
{
    if (s_State != STATE_ARMED)
    {
        Buzzer_BeepShort(2, 250);
    }
    if (s_State == STATE_STANDBY && s_WrongNoticeSec > 0)
    {
        RestoreStandbyLine2();
    }

    if (s_InputLen < PASS_LENGTH)
    {
        s_InputBuf[s_InputLen] = digit;
        s_InputLen++;
        RefreshInputEcho();

        if (s_InputLen >= PASS_LENGTH)
        {
            HandleHashKey();
        }
    }
}

static void HandleStarKey(void)
{
    if (s_State == STATE_SET_PASS)
    {
        EnterState(STATE_STANDBY);
        return;
    }
    if (s_State == STATE_STANDBY && s_WrongNoticeSec > 0)
    {
        RestoreStandbyLine2();
    }
    if (s_State != STATE_ARMED)
    {
        Buzzer_BeepShort(3, 250);
    }
    s_InputLen = 0;
    RefreshInputEcho();
}

static bit CheckPassMatch(void)
{
    unsigned char i;

    if (s_InputLen != PASS_LENGTH)
    {
        return 0;
    }
    for (i = 0; i < PASS_LENGTH; i++)
    {
        if ((unsigned char)(s_InputBuf[i] + '0') != g_AppConfig.Pass[i])
        {
            return 0;
        }
    }
    return 1;
}

static void HandleHashKey(void)
{
    if (s_State == STATE_SET_PASS)
    {
        if (s_InputLen == PASS_LENGTH)
        {
            unsigned char i;
            for (i = 0; i < PASS_LENGTH; i++)
            {
                g_AppConfig.Pass[i] = (unsigned char)(s_InputBuf[i] + '0');
            }
            AppConfig_Save();
            Buzzer_BeepShort(2, 600);
            EnterState(STATE_STANDBY);
        }
        return;
    }

    if (s_State == STATE_STANDBY)
    {
        if (CheckPassMatch())
        {
            s_WrongCount = 0;
            EnterState(STATE_ARMED);
        }
        else
        {
            s_WrongCount++;
            Buzzer_BeepShort(8, 1500);
            s_InputLen = 0;
            RefreshInputEcho();
            if (s_WrongCount >= 3)
            {
                EnterState(STATE_LOCKED);
            }
            else
            {
                s_WrongNoticeSec = 2;
                LCD_ShowString(2, 1, (s_WrongCount == 1) ? "WRONG PASS (1/3)" : "WRONG PASS (2/3)");
            }
        }
        return;
    }

    if (s_State == STATE_ARMED)
    {
        if (CheckPassMatch())
        {
            EnterState(STATE_DEFUSED);
        }
        else
        {
            s_InputLen = 0;
            RefreshInputEcho();
        }
    }
}

/* ===================== Gallery helpers ===================== */
static void GallerySetFrame(void)
{
    AppPatterns_LoadToMatrix(s_GalleryIdx, s_GalleryFrame);
    LCD_ShowChar(1, 13, (unsigned char)(s_GalleryIdx + 1 + '0'));
    LCD_ShowString(2, 1, AppPatterns_GetName(s_GalleryIdx));
}

static void GalleryAdvanceFrame(void)
{
    unsigned char frameCount = AppPatterns_GetFrameCount(s_GalleryIdx);

    s_GalleryFrame++;
    if (s_GalleryFrame >= frameCount)
    {
        s_GalleryFrame = 0;
    }
    AppPatterns_LoadToMatrix(s_GalleryIdx, s_GalleryFrame);
}

static void GalleryNextImage(void)
{
    s_GalleryIdx++;
    if (s_GalleryIdx >= PATTERN_COUNT)
    {
        s_GalleryIdx = 0;
    }
    s_GalleryFrame = 0;
    GallerySetFrame();
}

static void GalleryPrevImage(void)
{
    if (s_GalleryIdx == 0)
    {
        s_GalleryIdx = PATTERN_COUNT - 1;
    }
    else
    {
        s_GalleryIdx--;
    }
    s_GalleryFrame = 0;
    GallerySetFrame();
}

static void StandbyInvalidateCache(void)
{
    s_LastShownTempX10 = 0x7FFF;
    s_LastShownValid = 0xFF;
    s_LastShownPreset = 0xFF;
    s_LastShownHot = 0xFF;
}

static void StandbyRefreshDynamic(void)
{
    unsigned char validNow = s_TempValid ? 1 : 0;

    if (s_LastShownValid != validNow || s_LastShownTempX10 != s_LastTempX10)
    {
        ShowTemperature(1, 13);
        s_LastShownValid = validNow;
        s_LastShownTempX10 = s_LastTempX10;
    }
    if (s_WrongNoticeSec == 0)
    {
        if (s_LastShownPreset != g_AppConfig.PresetSec)
        {
            LCD_ShowNum(2, 6, g_AppConfig.PresetSec, 2);
            s_LastShownPreset = g_AppConfig.PresetSec;
        }
        if (s_LastShownHot != g_AppConfig.OverheatEn)
        {
            LCD_ShowString(2, 13, g_AppConfig.OverheatEn ? "ON " : "OFF");
            s_LastShownHot = g_AppConfig.OverheatEn;
        }
    }
}

static void GalleryRefreshDynamic(void)
{
    unsigned char validNow = s_TempValid ? 1 : 0;

    if (s_LastShownValid != validNow || s_LastShownTempX10 != s_LastTempX10)
    {
        ShowTemperature(2, 12);
        s_LastShownValid = validNow;
        s_LastShownTempX10 = s_LastTempX10;
    }
}

static void DrawDetonatedLcd(void)
{
    LCD_ShowString(1, 1, "!! BOOM !!      ");
    LCD_ShowString(2, 1, "DETONATED T:");
    LCD_ShowString(2, 13, FormatTempX10(s_LastTempX10));
}

static unsigned char IrCommandToDigit(unsigned char cmd)
{
    switch (cmd)
    {
        case IR_0: return 0;
        case IR_1: return 1;
        case IR_2: return 2;
        case IR_3: return 3;
        case IR_4: return 4;
        case IR_5: return 5;
        case IR_6: return 6;
        case IR_7: return 7;
        case IR_8: return 8;
        case IR_9: return 9;
        default:   return 0xFF;
    }
}

/* ===================== State transitions ===================== */
static void EnterState(unsigned char newState)
{
    s_State = newState;

    switch (newState)
    {
        case STATE_STANDBY:
            g_BusMatrixMode = 0;
            MatrixLED_Clear();
            s_InputLen = 0;
            s_LockedSec = 0;
            s_WrongNoticeSec = 0;
            Buzzer_Play(BEEP_MODE_OFF, 0);
            LCD_ShowString(1, 1, "C4 READY  T:    ");
            LCD_ShowString(2, 1, "TIME:  s  H:    ");
            StandbyInvalidateCache();
            RefreshInputEcho();
            StandbyRefreshDynamic();
            break;

        case STATE_ARMED:
            g_BusMatrixMode = 0;
            MatrixLED_Clear();
            s_InputLen = 0;
            s_WrongNoticeSec = 0;
            s_LeftCentisec = (unsigned int)g_AppConfig.PresetSec * 100;
            s_BeepTier = 0xFF;
            s_DefuseSegment = 0xFF;
            s_PendingDetonate = 0;
            NixieShow_Clear();
            Nixie_Buf[4] = SEG_TABLE[g_AppConfig.PresetSec / 10];
            Nixie_Buf[5] = SEG_TABLE[g_AppConfig.PresetSec % 10] | SEG_DOT;
            Nixie_Buf[6] = SEG_TABLE[0];
            Nixie_Buf[7] = SEG_TABLE[0];
            Buzzer_PlayHeartbeat(10000, 300);
            LCD_ShowString(1, 1, "ARMED! PLANTED  ");
            LCD_ShowString(2, 1, "DEFUSE:[    ]   ");
            break;

        case STATE_DEFUSED:
            g_BusMatrixMode = 1;
            NixieShow_Clear();
            AppPatterns_LoadToMatrix(PATTERN_DEFUSED, 0);
            Buzzer_Play(BEEP_MODE_VICTORY, 0);
            LCD_ShowString(1, 1, "BOMB DEFUSED!   ");
            LCD_ShowString(2, 1, "LEFT:");
            LCD_ShowString(2, 6, FormatCentisec(s_LeftCentisec));
            LCD_ShowString(2, 11, "s [OK]  ");
            break;

        case STATE_DETONATED:
            g_BusMatrixMode = 1;
            NixieShow_Clear();
            s_GalleryFrame = 0;
            s_DetonateEmpTicks = 0;
            Buzzer_Play(BEEP_MODE_OFF, 0);
            AppPatterns_LoadToMatrix(PATTERN_BOOM, 0);
            DrawDetonatedLcd();
            s_DetonateEmpTicks = 15;
            s_EmpScanCnt = 0;
            s_EmpLfsr = 0x5A3C;
            Buzzer_Play(BEEP_MODE_BLAST, 0);
            break;

        case STATE_GALLERY:
            g_BusMatrixMode = 1;
            NixieShow_Clear();
            s_GalleryFrame = 0;
            s_LastShownValid = 0xFF;
            s_LastShownTempX10 = 0x7FFF;
            LCD_ShowString(1, 1, "MATRIX ART [1/6]");
            LCD_ShowString(2, 9, " T:    ");
            GallerySetFrame();
            GalleryRefreshDynamic();
            break;

        case STATE_SET_PASS:
            g_BusMatrixMode = 0;
            MatrixLED_Clear();
            s_InputLen = 0;
            s_WrongNoticeSec = 0;
            LCD_ShowString(1, 1, "SET NEW PASS:   ");
            LCD_ShowString(2, 1, "          [OK:#]");
            RefreshInputEcho();
            break;

        case STATE_LOCKED:
            g_BusMatrixMode = 0;
            MatrixLED_Clear();
            s_LockedSec = 5;
            s_WrongNoticeSec = 0;
            NixieShow_LockedErr(s_LockedSec);
            LCD_ShowString(1, 1, "ACCESS DENIED!  ");
            LCD_ShowString(2, 1, "LOCKED FOR   s  ");
            LCD_ShowNum(2, 12, s_LockedSec, 2);
            Buzzer_PlayHeartbeat(5000, 1500);
            break;

        default:
            break;
    }
}

/* ===================== Public API ===================== */
void AppTerminal_Init(void)
{
    s_State = STATE_STANDBY;
    s_InputLen = 0;
    s_WrongCount = 0;
    s_LeftCentisec = 0;
    s_BeepTier = 0xFF;
    s_PendingDetonate = 0;
    s_DefuseSegment = 0xFF;
    s_LockedSec = 0;
    s_GalleryIdx = 0;
    s_GalleryFrame = 0;
    s_LastTempX10 = 0;
    s_TempValid = 0;

    P1_0_SAFE = 0;
    MatrixLED_Clear();
    NixieShow_Clear();
    LCD_Init();
    IR_Init();

    AppConfig_Load();
    DS18B20_ConvertT();

    EnterState(STATE_STANDBY);

    Timer2_Init();
}

void AppTerminal_Loop(void)
{
    unsigned char mkey;
    unsigned char kevent;
    unsigned char ircmd;

    if (g_Flag1s)
    {
        g_Flag1s = 0;

        {
            int temp;
            if (DS18B20_ReadTempX10(&temp))
            {
                s_LastTempX10 = temp;
                s_TempValid = 1;
            }
        }
        DS18B20_ConvertT();

        if (s_State == STATE_STANDBY)
        {
            if (s_WrongNoticeSec > 0)
            {
                s_WrongNoticeSec--;
                if (s_WrongNoticeSec == 0)
                {
                    RestoreStandbyLine2();
                }
            }
            StandbyRefreshDynamic();

            if (s_TempValid && g_AppConfig.OverheatEn && s_LastTempX10 >= OVERHEAT_TEMP_X10)
            {
                EnterState(STATE_ARMED);
            }
        }
        else if (s_State == STATE_GALLERY)
        {
            GalleryRefreshDynamic();
        }
        else if (s_State == STATE_LOCKED)
        {
            if (s_LockedSec > 0)
            {
                s_LockedSec--;
                NixieShow_LockedErr(s_LockedSec);
                LCD_ShowNum(2, 12, s_LockedSec, 2);
                if (s_LockedSec == 0)
                {
                    s_WrongCount = 0;
                    EnterState(STATE_STANDBY);
                }
            }
        }
    }

    if (g_Flag200ms)
    {
        g_Flag200ms = 0;

        if (s_State == STATE_GALLERY)
        {
            GalleryAdvanceFrame();
        }
        else if (s_State == STATE_DETONATED)
        {
            unsigned char fc = AppPatterns_GetFrameCount(PATTERN_BOOM);
            s_GalleryFrame++;
            if (s_GalleryFrame >= fc)
            {
                s_GalleryFrame = 0;
            }
            AppPatterns_LoadToMatrix(PATTERN_BOOM, s_GalleryFrame);
            if (s_DetonateEmpTicks > 0)
            {
                s_DetonateEmpTicks--;
            }
        }
    }

    if (g_Flag20ms)
    {
        g_Flag20ms = 0;

        mkey = MatrixKey_Tick20ms();
        Key_Tick20ms();
        kevent = Key_GetEvent();

        if ((s_State == STATE_DEFUSED || s_State == STATE_DETONATED) &&
            (mkey == MKEY_STAR || mkey == MKEY_HASH || kevent == KEY_1_SHORT || kevent == KEY_4_SHORT))
        {
            EnterState(STATE_STANDBY);
        }
        else if (mkey != MKEY_NONE &&
            (s_State == STATE_STANDBY || s_State == STATE_ARMED || s_State == STATE_SET_PASS))
        {
            if (mkey == MKEY_STAR)
            {
                HandleStarKey();
            }
            else if (mkey == MKEY_HASH)
            {
                HandleHashKey();
            }
            else
            {
                HandleDigitKey(mkey);
            }
        }
        else if (mkey != MKEY_NONE && s_State == STATE_GALLERY)
        {
            if (mkey == MKEY_STAR || mkey == MKEY_HASH)
            {
                GalleryNextImage();
            }
        }

        switch (kevent)
        {
            case KEY_1_SHORT:
                if (s_State == STATE_STANDBY)
                {
                    EnterState(STATE_GALLERY);
                }
                else if (s_State == STATE_GALLERY)
                {
                    EnterState(STATE_STANDBY);
                }
                break;

            case KEY_2_SHORT:
                if (s_State == STATE_GALLERY)
                {
                    GalleryNextImage();
                }
                else if (s_State == STATE_STANDBY)
                {
                    g_AppConfig.PresetSec = (g_AppConfig.PresetSec == 15) ? 40 : 15;
                    if (s_WrongNoticeSec > 0) RestoreStandbyLine2();
                    else StandbyRefreshDynamic();
                }
                break;

            case KEY_4_SHORT:
                if (s_State == STATE_STANDBY)
                {
                    g_AppConfig.OverheatEn = (unsigned char)(!g_AppConfig.OverheatEn);
                    if (s_WrongNoticeSec > 0) RestoreStandbyLine2();
                    else StandbyRefreshDynamic();
                }
                break;

            case KEY_4_HOLD_3S:
                if (s_State == STATE_ARMED)
                {
                    EnterState(STATE_DEFUSED);
                }
                break;

            case KEY_4_HOLD_1S:
                if (s_State == STATE_STANDBY)
                {
                    EnterState(STATE_SET_PASS);
                }
                break;

            default:
                break;
        }

        if (s_State == STATE_ARMED)
        {
            if (Key_IsK4Held())
            {
                unsigned char holdTicks = Key_GetK4HoldTicks();
                unsigned char seg = (unsigned char)(((unsigned int)holdTicks * 4) / K4_HOLD_FULL_TICKS);
                if (seg > 4)
                {
                    seg = 4;
                }
                if (seg != s_DefuseSegment)
                {
                    unsigned char bar[5];
                    unsigned char i;
                    s_DefuseSegment = seg;
                    for (i = 0; i < 4; i++)
                    {
                        bar[i] = (i < seg) ? '=' : ' ';
                    }
                    bar[4] = '\0';
                    LCD_ShowString(2, 9, bar);
                }
            }
            else if (s_DefuseSegment != 0 && s_DefuseSegment != 0xFF)
            {
                RefreshInputEcho();
            }
        }
    }

    ircmd = IR_GetCommand();
    if (ircmd != 0xFF)
    {
        unsigned char digit = IrCommandToDigit(ircmd);

        if ((s_State == STATE_DEFUSED || s_State == STATE_DETONATED) &&
            (ircmd == IR_POWER || ircmd == IR_MODE || ircmd == IR_RPT || ircmd == IR_START_STOP))
        {
            EnterState(STATE_STANDBY);
        }
        else if (digit != 0xFF &&
            (s_State == STATE_STANDBY || s_State == STATE_ARMED || s_State == STATE_SET_PASS))
        {
            HandleDigitKey(digit);
        }
        else if (ircmd == IR_START_STOP || ircmd == IR_USD)
        {
            HandleHashKey();
        }
        else if (ircmd == IR_RPT)
        {
            HandleStarKey();
        }
        else if (ircmd == IR_MODE)
        {
            if (s_State == STATE_STANDBY)
            {
                EnterState(STATE_GALLERY);
            }
            else if (s_State == STATE_GALLERY)
            {
                EnterState(STATE_STANDBY);
            }
        }
        else if (ircmd == IR_NEXT)
        {
            if (s_State == STATE_GALLERY)
            {
                GalleryNextImage();
            }
            else if (s_State == STATE_STANDBY)
            {
                g_AppConfig.PresetSec = (g_AppConfig.PresetSec == 15) ? 40 : 15;
                StandbyRefreshDynamic();
            }
        }
        else if (ircmd == IR_PREVIOUS)
        {
            if (s_State == STATE_GALLERY)
            {
                GalleryPrevImage();
            }
            else if (s_State == STATE_STANDBY)
            {
                g_AppConfig.PresetSec = (g_AppConfig.PresetSec == 15) ? 40 : 15;
                StandbyRefreshDynamic();
            }
        }
        else if (ircmd == IR_EQ)
        {
            if (s_State == STATE_STANDBY)
            {
                EnterState(STATE_SET_PASS);
            }
            else if (s_State == STATE_SET_PASS)
            {
                EnterState(STATE_STANDBY);
            }
        }
        else if (ircmd == IR_MUTE)
        {
            if (s_State == STATE_STANDBY)
            {
                g_AppConfig.OverheatEn = (unsigned char)(!g_AppConfig.OverheatEn);
                StandbyRefreshDynamic();
            }
        }
        else if (ircmd == IR_POWER)
        {
            EnterState(STATE_STANDBY);
        }
    }

    if (s_PendingDetonate)
    {
        s_PendingDetonate = 0;
        EnterState(STATE_DETONATED);
    }
}

/* ===================== Timer2 ISR-context hooks (lightweight only) ===================== */
void DisplayBus_ScanTick1ms(void)
{
    switch (s_State)
    {
        case STATE_STANDBY:
        case STATE_ARMED:
        case STATE_SET_PASS:
        case STATE_LOCKED:
            Nixie_ScanNextDigitISR();
            break;

        case STATE_DEFUSED:
        case STATE_GALLERY:
            MatrixLED_ScanNextColISR();
            break;

        case STATE_DETONATED:
            if (s_DetonateEmpTicks > 0 && (s_EmpScanCnt & 0x07) == 0)
            {
                unsigned char b0 = (unsigned char)(s_EmpLfsr & 1);
                s_EmpLfsr >>= 1;
                if (b0) s_EmpLfsr ^= 0xB400;
                P0 = 0x00;
                NIXIE_A0 = (s_EmpLfsr & 1);
                NIXIE_A1 = (s_EmpLfsr & 2) ? 1 : 0;
                NIXIE_A2 = (s_EmpLfsr & 4) ? 1 : 0;
                P0 = (unsigned char)(s_EmpLfsr >> 8);
            }
            else
            {
                MatrixLED_ScanNextColISR();
            }
            s_EmpScanCnt++;
            break;

        default:
            break;
    }
}

void App_Tick10ms(void)
{
    unsigned char tier;

    if (s_State != STATE_ARMED)
    {
        return;
    }

    if (s_LeftCentisec > 0)
    {
        s_LeftCentisec--;
        NixieShow_ArmedCountdown(s_LeftCentisec);

        if (s_LeftCentisec > 1000)
        {
            tier = 0;
        }
        else if (s_LeftCentisec > 500)
        {
            tier = 1;
        }
        else if (s_LeftCentisec > 200)
        {
            tier = 2;
        }
        else
        {
            tier = 3;
        }

        if (tier != s_BeepTier)
        {
            s_BeepTier = tier;
            switch (tier)
            {
                case 0: Buzzer_PlayHeartbeat(10000, 300); break;
                case 1: Buzzer_PlayHeartbeat(5000, 300); break;
                case 2: Buzzer_PlayHeartbeat(2000, 300); break;
                default: Buzzer_PlayHeartbeat(1000, 300); break;
            }
        }

        if (s_LeftCentisec == 0)
        {
            s_PendingDetonate = 1;
        }
    }
}
