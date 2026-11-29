#include "Key.h"
#include "pin_config.h"

#define KEY4_HOLD_1S_TICKS 50
#define KEY4_HOLD_3S_TICKS 150

static bit s_K1Last = 1;
static bit s_K2Last = 1;
static bit s_K4Last = 1;
static unsigned char s_K4HoldCnt = 0;
static bit s_K4Hold1Fired = 0;
static bit s_K4Hold3Fired = 0;
static unsigned char s_Event = KEY_EVENT_NONE;

void Key_Tick20ms(void)
{
    bit k1Now = KEY_K1;
    bit k2Now = KEY_K2;
    bit k4Now;

    s_Event = KEY_EVENT_NONE;

    if (k1Now == 1 && s_K1Last == 0)
    {
        s_Event = KEY_1_SHORT;
    }
    s_K1Last = k1Now;

    if (k2Now == 1 && s_K2Last == 0)
    {
        if (s_Event == KEY_EVENT_NONE)
        {
            s_Event = KEY_2_SHORT;
        }
    }
    s_K2Last = k2Now;

    k4Now = KEY_K4;
    if (k4Now == 0)
    {
        if (s_K4HoldCnt < 0xFF)
        {
            s_K4HoldCnt++;
        }
        if (!s_K4Hold1Fired && s_K4HoldCnt >= KEY4_HOLD_1S_TICKS)
        {
            s_K4Hold1Fired = 1;
            if (s_Event == KEY_EVENT_NONE) s_Event = KEY_4_HOLD_1S;
        }
        if (!s_K4Hold3Fired && s_K4HoldCnt >= KEY4_HOLD_3S_TICKS)
        {
            s_K4Hold3Fired = 1;
            if (s_Event == KEY_EVENT_NONE) s_Event = KEY_4_HOLD_3S;
        }
    }
    else
    {
        if (s_K4Last == 0 && !s_K4Hold1Fired && s_K4HoldCnt > 0)
        {
            if (s_Event == KEY_EVENT_NONE)
            {
                s_Event = KEY_4_SHORT;
            }
        }
        s_K4HoldCnt = 0;
        s_K4Hold1Fired = 0;
        s_K4Hold3Fired = 0;
    }
    s_K4Last = k4Now;
}

unsigned char Key_GetEvent(void)
{
    return s_Event;
}

bit Key_IsK4Held(void)
{
    return (KEY_K4 == 0);
}

unsigned char Key_GetK4HoldTicks(void)
{
    return s_K4HoldCnt;
}
