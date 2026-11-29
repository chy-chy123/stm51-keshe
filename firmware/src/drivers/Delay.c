#include "Delay.h"

/*
 * Delay_ms: busy-wait delay calibrated for 11.0592MHz (i=2; j=199 approx. 1ms
 * per outer iteration, per the project's frozen 11.0592MHz calibration).
 * No float used.
 */
void Delay_ms(unsigned int ms)
{
    unsigned char i, j;

    while (ms--)
    {
        i = 2;
        j = 199;
        do
        {
            while (--j);
        } while (--i);
    }
}
