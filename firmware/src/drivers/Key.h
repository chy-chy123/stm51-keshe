#ifndef __KEY_H__
#define __KEY_H__

#define KEY_EVENT_NONE   0
#define KEY_1_SHORT      1
#define KEY_2_SHORT      2
#define KEY_4_SHORT      3
#define KEY_4_HOLD_1S    4
#define KEY_4_HOLD_3S    5
#define KEY_4_LONG       KEY_4_HOLD_1S

/* Call every 20ms. K3 (P3^2) is permanently reserved for IR and is NEVER
 * read here. */
void Key_Tick20ms(void);
unsigned char Key_GetEvent(void);

/* Real-time K4 state for the ARMED 3s-hold-to-defuse progress bar. */
bit Key_IsK4Held(void);
unsigned char Key_GetK4HoldTicks(void); /* 20ms units, 0..150 (3s), capped at 255 */

#endif
