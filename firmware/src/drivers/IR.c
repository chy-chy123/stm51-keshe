#include "IR.h"
#include "pin_config.h"

/*
 * NEC decode via Timer0 (16-bit timer mode, no timer interrupt, used only
 * as a free-running microsecond counter) + INT0 falling-edge capture.
 * Thresholds are the frozen 11.0592MHz values from
 * HARDWARE_AND_INTERFACE_SPEC.md: Start 12442, Repeat 10368, Bit0 1032,
 * Bit1 2074 (all +/-500 machine-cycle ticks).
 */
static unsigned char s_State = 0;
static unsigned char s_pData = 0;
static unsigned char idata s_Buf[4];
static unsigned char s_Command = 0xFF;
static bit s_NewFlag = 0;

static void Timer0_Reset(void)
{
    TR0 = 0;
    TH0 = 0;
    TL0 = 0;
    TR0 = 1;
}

void IR_Init(void)
{
    TMOD &= 0xF0;
    TMOD |= 0x01;
    TH0 = 0;
    TL0 = 0;
    TF0 = 0;
    ET0 = 0;
    TR0 = 0;

    IT0 = 1;
    IE0 = 0;
    EX0 = 1;
    PX0 = 1;
    EA = 1;

    s_State = 0;
    s_pData = 0;
}

void IR_Isr(void) interrupt 0
{
    unsigned int cnt;

    if (s_State == 0)
    {
        Timer0_Reset();
        s_State = 1;
        return;
    }

    cnt = ((unsigned int)TH0 << 8) | TL0;
    Timer0_Reset();

    if (s_State == 1)
    {
        if (cnt > (12442 - 500) && cnt < (12442 + 500))
        {
            unsigned char i;
            s_State = 2;
            s_pData = 0;
            for (i = 0; i < 4; i++)
            {
                s_Buf[i] = 0;
            }
        }
        else if (cnt > (10368 - 500) && cnt < (10368 + 500))
        {
            TR0 = 0;
            s_State = 0;
        }
        else
        {
            TR0 = 0;
            s_State = 0;
            s_pData = 0;
        }
        return;
    }

    /* s_State == 2: receiving 32 NEC data bits */
    if (cnt > (1032 - 500) && cnt < (1032 + 500))
    {
        s_pData++;
    }
    else if (cnt > (2074 - 500) && cnt < (2074 + 500))
    {
        s_Buf[s_pData >> 3] |= (unsigned char)(1u << (s_pData & 0x07));
        s_pData++;
    }
    else
    {
        TR0 = 0;
        s_State = 0;
        s_pData = 0;
        return;
    }

    if (s_pData >= 32)
    {
        TR0 = 0;
        s_State = 0;

        if ((unsigned char)s_Buf[0] == (unsigned char)(~s_Buf[1]) &&
            (unsigned char)s_Buf[2] == (unsigned char)(~s_Buf[3]))
        {
            s_Command = s_Buf[2];
            s_NewFlag = 1;
        }
        s_pData = 0;
    }
}

unsigned char IR_GetCommand(void)
{
    if (s_NewFlag)
    {
        s_NewFlag = 0;
        return s_Command;
    }
    return 0xFF;
}
