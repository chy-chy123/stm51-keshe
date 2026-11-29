#ifndef __TIMER2_H__
#define __TIMER2_H__

/* Scheduler flags produced by Timer2 100us tick engine. Foreground code must
 * clear each flag itself right after consuming it. */
extern volatile bit g_Flag20ms;
extern volatile bit g_Flag200ms;
extern volatile bit g_Flag1s;

/* Global P0 tri-state bus mutex: LCD1602 / Nixie / MatrixLED all share P0.
 * Any code driving P0 (or the Nixie/Matrix select lines) from Timer2 ISR
 * context must check (!g_P0BusLock) first. */
extern volatile bit g_P0BusLock;

void Timer2_Init(void);

#endif
