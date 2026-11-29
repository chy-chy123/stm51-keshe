#ifndef __APP_TERMINAL_H__
#define __APP_TERMINAL_H__

void AppTerminal_Init(void);
void AppTerminal_Loop(void);

/* Called from Timer2 ISR context only - must stay lightweight (no LCD
 * writes, no blocking delays). */
void DisplayBus_ScanTick1ms(void);
void App_Tick10ms(void);

#endif
