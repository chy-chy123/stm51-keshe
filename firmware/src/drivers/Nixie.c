#include "Nixie.h"
#include "pin_config.h"

unsigned char idata Nixie_Buf[8];
static unsigned char s_Pos = 0;

/*
 * Nixie_ScanNextDigitISR: advance one digit of the 8-digit dynamic scan.
 * Sequence: blank P0 first (anti-ghosting) -> select position via 74HC138
 * bit-wise (NEVER P2 = ...) -> output segment byte.
 * Board mapping: position 0 (leftmost, "Location1") -> A2A1A0=111(7);
 * position 7 (rightmost, "Location8") -> A2A1A0=000(0).
 */
void Nixie_ScanNextDigitISR(void)
{
    P0 = 0x00;

    switch (s_Pos)
    {
        case 0: NIXIE_A2 = 1; NIXIE_A1 = 1; NIXIE_A0 = 1; break;
        case 1: NIXIE_A2 = 1; NIXIE_A1 = 1; NIXIE_A0 = 0; break;
        case 2: NIXIE_A2 = 1; NIXIE_A1 = 0; NIXIE_A0 = 1; break;
        case 3: NIXIE_A2 = 1; NIXIE_A1 = 0; NIXIE_A0 = 0; break;
        case 4: NIXIE_A2 = 0; NIXIE_A1 = 1; NIXIE_A0 = 1; break;
        case 5: NIXIE_A2 = 0; NIXIE_A1 = 1; NIXIE_A0 = 0; break;
        case 6: NIXIE_A2 = 0; NIXIE_A1 = 0; NIXIE_A0 = 1; break;
        default: NIXIE_A2 = 0; NIXIE_A1 = 0; NIXIE_A0 = 0; break;
    }

    P0 = Nixie_Buf[s_Pos];

    s_Pos++;
    if (s_Pos >= 8)
    {
        s_Pos = 0;
    }
}
