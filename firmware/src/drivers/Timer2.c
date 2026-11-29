#include <REGX52.H>
#include "Timer2.h"
#include "Buzzer.h"
#include "App_Terminal.h"

volatile bit g_Flag20ms = 0;
volatile bit g_Flag200ms = 0;
volatile bit g_Flag1s = 0;
volatile bit g_P0BusLock = 0;

static unsigned char s_Cnt100us = 0;   /* counts to 10  -> 1ms   */
static unsigned char s_Cnt1ms = 0;     /* counts to 10  -> 10ms  */
static unsigned char s_Cnt20ms = 0;    /* counts to 2   -> 20ms  */
static unsigned char s_Cnt200ms = 0;   /* counts to 20  -> 200ms */
static unsigned char s_Cnt1s = 0;      /* counts to 100 -> 1s    */

/*
 * Timer2_Init: 16-bit auto-reload mode, reload value 0xFFA4 (~99.83us @
 * 11.0592MHz), 92 machine cycles. Frozen per HARDWARE_AND_INTERFACE_SPEC.
 */
void Timer2_Init(void)
{
    T2CON = 0x00;
    RCAP2H = 0xFF;
    RCAP2L = 0xA4;
    TH2 = 0xFF;
    TL2 = 0xA4;
    ET2 = 1;
    PT2 = 0;
    TR2 = 1;
    EA = 1;
}

/*
 * Timer2_Routine: 100us system tick engine. First statement MUST clear TF2
 * (8052 Timer2 hardware does not auto-clear it). Dispatches a 3-layer
 * cascade: 100us (buzzer), 1ms (P0 bus scan, only when unlocked), 10ms
 * (precise countdown + motor), plus 20ms/200ms/1s scheduler flags.
 */
void Timer2_Routine(void) interrupt 5
{
    TF2 = 0;

    Buzzer_TickISR();

    s_Cnt100us++;
    if (s_Cnt100us >= 10)
    {
        s_Cnt100us = 0;

        if (!g_P0BusLock)
        {
            DisplayBus_ScanTick1ms();
        }

        s_Cnt1ms++;
        if (s_Cnt1ms >= 10)
        {
            s_Cnt1ms = 0;

            App_Tick10ms();

            s_Cnt20ms++;
            if (s_Cnt20ms >= 2)
            {
                s_Cnt20ms = 0;
                g_Flag20ms = 1;
            }

            s_Cnt200ms++;
            if (s_Cnt200ms >= 20)
            {
                s_Cnt200ms = 0;
                g_Flag200ms = 1;
            }

            s_Cnt1s++;
            if (s_Cnt1s >= 100)
            {
                s_Cnt1s = 0;
                g_Flag1s = 1;
            }
        }
    }
}
