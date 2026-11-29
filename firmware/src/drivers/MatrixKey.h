#ifndef __MATRIXKEY_H__
#define __MATRIXKEY_H__

#define MKEY_NONE   0xFF
#define MKEY_STAR   10
#define MKEY_HASH   11

/* Non-blocking, bit-only, falling-edge debounced scan. Call every 20ms.
 * Returns the key value once per press (MKEY_NONE otherwise).
 * SAFETY: never writes P1 as a whole byte, never touches P1^0 (motor). */
unsigned char MatrixKey_Tick20ms(void);

#endif
