#include "Buzzer.h"
#include "pin_config.h"
#include "Timer2.h"

#define BLAST_TOTAL_TICKS   15000  /* keep in sync with BUZZER_BLAST_TICKS */

static unsigned char code s_VictoryHalfPeriod[3] = {10, 8, 6};
static unsigned int code s_VictoryDurationTicks[3] = {2000, 2000, 3000};

static unsigned char s_Mode = BEEP_MODE_OFF;
static unsigned int s_ShortRemain = 0;
static unsigned char s_ToneHalfPeriod = 10;

/*
 * Every extended Buzzer mode's working state - including the TONE/VICTORY
 * toggle counter - is unioned here: exactly one Buzzer mode ever plays at
 * a time, so none of this storage needs to be distinct. This keeps the
 * driver's module statics to the union's own max size (6 bytes) plus
 * s_Mode/s_ToneHalfPeriod, instead of ~12+ bytes if each mode kept separate
 * fields - important headroom against the 128-byte DATA budget.
 */
typedef struct { unsigned int toneCnt; } ToneState_t;
typedef struct { unsigned char noteIdx; unsigned int toneCnt; unsigned int elapsed; } VictoryState_t;
typedef struct { unsigned int lfsr; unsigned int elapsed; unsigned int subCnt; } BlastState_t;
typedef struct { unsigned int period; unsigned int pulse; unsigned int cnt; } HeartbeatState_t;

typedef union
{
    ToneState_t tone;
    VictoryState_t victory;
    BlastState_t blast;
    HeartbeatState_t heartbeat;
} BuzzerExtra_u;

static BuzzerExtra_u idata s_Extra;

void Buzzer_Play(unsigned char mode, unsigned char halfPeriodTicks)
{
    s_ShortRemain = 0;
    s_Mode = mode;

    if (mode == BEEP_MODE_TONE)
    {
        s_ToneHalfPeriod = halfPeriodTicks;
        s_Extra.tone.toneCnt = 0;
    }
    else if (mode == BEEP_MODE_VICTORY)
    {
        s_Extra.victory.noteIdx = 0;
        s_Extra.victory.toneCnt = 0;
        s_Extra.victory.elapsed = 0;
    }
    else if (mode == BEEP_MODE_BLAST)
    {
        s_Extra.blast.lfsr = 0xACE1;
        s_Extra.blast.elapsed = 0;
        s_Extra.blast.subCnt = 0;
    }
}

void Buzzer_PlayHeartbeat(unsigned int periodTicks, unsigned int pulseTicks)
{
    s_ShortRemain = 0;
    s_Mode = BEEP_MODE_HEARTBEAT;
    s_Extra.heartbeat.period = periodTicks;
    s_Extra.heartbeat.pulse = pulseTicks;
    s_Extra.heartbeat.cnt = 0;
}

void Buzzer_BeepShort(unsigned char halfPeriodTicks, unsigned int durationTicks)
{
    s_ToneHalfPeriod = halfPeriodTicks;
    s_Extra.tone.toneCnt = 0;
    s_ShortRemain = durationTicks;
    s_Mode = BEEP_MODE_TONE;
}

void Buzzer_TickISR(void)
{
    if (s_Mode == BEEP_MODE_TONE && s_ShortRemain > 0)
    {
        s_ShortRemain--;
        if (s_ShortRemain == 0) { s_Mode = BEEP_MODE_OFF; }
    }
    switch (s_Mode)
    {
        case BEEP_MODE_OFF:
            if (!g_P0BusLock)
            {
                BEEP_PIN = 0;
            }
            break;

        case BEEP_MODE_TONE:
            s_Extra.tone.toneCnt++;
            if (s_Extra.tone.toneCnt >= s_ToneHalfPeriod)
            {
                s_Extra.tone.toneCnt = 0;
                if (!g_P0BusLock)
                {
                    BEEP_PIN = !BEEP_PIN;
                }
            }
            break;

        case BEEP_MODE_VICTORY:
            if (s_Extra.victory.noteIdx < 3)
            {
                s_Extra.victory.toneCnt++;
                if (s_Extra.victory.toneCnt >= s_VictoryHalfPeriod[s_Extra.victory.noteIdx])
                {
                    s_Extra.victory.toneCnt = 0;
                    if (!g_P0BusLock)
                    {
                        BEEP_PIN = !BEEP_PIN;
                    }
                }
                s_Extra.victory.elapsed++;
                if (s_Extra.victory.elapsed >= s_VictoryDurationTicks[s_Extra.victory.noteIdx])
                {
                    s_Extra.victory.elapsed = 0;
                    s_Extra.victory.noteIdx++;
                    if (s_Extra.victory.noteIdx >= 3)
                    {
                        s_Mode = BEEP_MODE_OFF;
                    }
                }
            }
            else
            {
                s_Mode = BEEP_MODE_OFF;
            }
            break;

        case BEEP_MODE_BLAST:
            if (s_Extra.blast.elapsed < BLAST_TOTAL_TICKS)
            {
                if (s_Extra.blast.subCnt == 0)
                {
                    unsigned char bit0 = (unsigned char)(s_Extra.blast.lfsr & 1);
                    s_Extra.blast.lfsr >>= 1;
                    if (bit0)
                    {
                        s_Extra.blast.lfsr ^= 0xB400;
                    }
                    s_Extra.blast.subCnt = 1 + (unsigned char)(s_Extra.blast.elapsed >> 11) + (unsigned char)(s_Extra.blast.lfsr & 0x07);
                    if (!g_P0BusLock)
                    {
                        BEEP_PIN = s_Extra.blast.lfsr & 1;
                    }
                }
                else
                {
                    s_Extra.blast.subCnt--;
                }
                s_Extra.blast.elapsed++;
            }
            else
            {
                s_Mode = BEEP_MODE_OFF;
            }
            break;

        case BEEP_MODE_HEARTBEAT:
            if (!g_P0BusLock)
            {
                if (s_Extra.heartbeat.cnt < s_Extra.heartbeat.pulse)
                {
                    if ((s_Extra.heartbeat.cnt & 1) == 0) BEEP_PIN = !BEEP_PIN;
                }
                else BEEP_PIN = 0;
            }
            s_Extra.heartbeat.cnt++;
            if (s_Extra.heartbeat.cnt >= s_Extra.heartbeat.period)
            {
                s_Extra.heartbeat.cnt = 0;
            }
            break;

        default:
            break;
    }
}
