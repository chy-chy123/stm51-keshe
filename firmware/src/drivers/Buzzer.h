#ifndef __BUZZER_H__
#define __BUZZER_H__

#define BEEP_MODE_OFF         0
#define BEEP_MODE_TONE        1
#define BEEP_MODE_VICTORY     2
#define BEEP_MODE_BLAST       3
#define BEEP_MODE_HEARTBEAT   4

/* halfPeriodTicks: 100us units, only used by BEEP_MODE_TONE. */
void Buzzer_Play(unsigned char mode, unsigned char halfPeriodTicks);

/* Periodic short click: pulseTicks high every periodTicks (both in 100us
 * units). Used for the ARMED countdown heartbeat accel. */
void Buzzer_PlayHeartbeat(unsigned int periodTicks, unsigned int pulseTicks);
void Buzzer_BeepShort(unsigned char halfPeriodTicks, unsigned int durationTicks);

/* Call every 100us from Timer2. */
void Buzzer_TickISR(void);

#endif
