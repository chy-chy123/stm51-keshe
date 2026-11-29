#include <INTRINS.H>
#include "MatrixKey.h"
#include "pin_config.h"

static unsigned char s_LastKey = MKEY_NONE;

/*
 * MatrixKey_Scan: pull one column low at a time, read the 4 rows, restore
 * the column high before moving on. Only P1^1/P1^2/P1^3 are ever driven;
 * P1^0 (motor) and a full P1 = ... write are both strictly forbidden.
 */
static unsigned char MatrixKey_Scan(void)
{
    unsigned char key = MKEY_NONE;
    MKEY_C1 = 1; MKEY_C2 = 1; MKEY_C3 = 1;
    MKEY_R1 = 1; MKEY_R2 = 1; MKEY_R3 = 1; MKEY_R4 = 1;

    MKEY_C1 = 0;
    _nop_(); _nop_();
    if (MKEY_R1 == 0) { key = 1; }
    else if (MKEY_R2 == 0) { key = 4; }
    else if (MKEY_R3 == 0) { key = 7; }
    else if (MKEY_R4 == 0) { key = MKEY_STAR; }
    MKEY_C1 = 1;

    if (key == MKEY_NONE)
    {
        MKEY_C2 = 0;
        _nop_(); _nop_();
        if (MKEY_R1 == 0) { key = 2; }
        else if (MKEY_R2 == 0) { key = 5; }
        else if (MKEY_R3 == 0) { key = 8; }
        else if (MKEY_R4 == 0) { key = 0; }
        MKEY_C2 = 1;
    }

    if (key == MKEY_NONE)
    {
        MKEY_C3 = 0;
        _nop_(); _nop_();
        if (MKEY_R1 == 0) { key = 3; }
        else if (MKEY_R2 == 0) { key = 6; }
        else if (MKEY_R3 == 0) { key = 9; }
        else if (MKEY_R4 == 0) { key = MKEY_HASH; }
        MKEY_C3 = 1;
    }

    return key;
}

unsigned char MatrixKey_Tick20ms(void)
{
    unsigned char key = MatrixKey_Scan();
    unsigned char result = MKEY_NONE;

    if (key != MKEY_NONE && s_LastKey == MKEY_NONE)
    {
        result = key;
    }

    s_LastKey = key;
    return result;
}
