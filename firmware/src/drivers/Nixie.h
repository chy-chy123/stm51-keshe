#ifndef __NIXIE_H__
#define __NIXIE_H__

/* Raw 7-segment byte for each of the 8 digit positions (position 0 =
 * leftmost). Filled by the App layer, cycled by the 1ms scan ISR. */
extern unsigned char idata Nixie_Buf[8];

void Nixie_ScanNextDigitISR(void);

#endif
