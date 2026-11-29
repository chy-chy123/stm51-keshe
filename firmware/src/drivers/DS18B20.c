#include "DS18B20.h"
#include "pin_config.h"

#define DS18B20_SKIP_ROM            0xCC
#define DS18B20_CONVERT_T           0x44
#define DS18B20_READ_SCRATCHPAD     0xBE

/*
 * One-wire bit-bang timing recalibrated for 11.0592MHz (machine cycle
 * 1.085069us, ~2 cycles per "while(--i);" loop iteration, so N ticks ~=
 * N * 2.17us). Target windows: reset-low ~500us, presence-wait ~70us,
 * write/read slot ~10us, slot-tail-wait ~50us.
 * Each DS18B20 bit-level critical section briefly clears EA and restores
 * it immediately after, per the frozen hardware redline.
 */
#define OW_RESET_LOW_LOOP     235   /* ~510us */
#define OW_PRESENCE_LOOP       32   /* ~70us  */
#define OW_SLOT_START_LOOP      5   /* ~11us  */
#define OW_SLOT_TAIL_LOOP      25   /* ~54us  */

static bit OneWire_Init(void)
{
    unsigned char i;
    bit noPresence;

    ONEWIRE_DQ = 1;

    EA = 0;
    ONEWIRE_DQ = 0;
    i = OW_RESET_LOW_LOOP; while (--i);
    ONEWIRE_DQ = 1;
    i = OW_PRESENCE_LOOP; while (--i);
    noPresence = ONEWIRE_DQ;
    EA = 1;

    i = OW_RESET_LOW_LOOP; while (--i);

    return noPresence;
}

static void OneWire_SendBit(bit b)
{
    unsigned char i;

    EA = 0;
    ONEWIRE_DQ = 0;
    i = OW_SLOT_START_LOOP; while (--i);
    ONEWIRE_DQ = b;
    i = OW_SLOT_TAIL_LOOP; while (--i);
    ONEWIRE_DQ = 1;
    EA = 1;
}

static bit OneWire_ReceiveBit(void)
{
    unsigned char i;
    bit b;

    EA = 0;
    ONEWIRE_DQ = 0;
    i = 2; while (--i);
    ONEWIRE_DQ = 1;
    i = 3; while (--i);
    b = ONEWIRE_DQ;
    EA = 1;

    i = OW_SLOT_TAIL_LOOP; while (--i);
    return b;
}

static void OneWire_SendByte(unsigned char val)
{
    unsigned char i;
    for (i = 0; i < 8; i++)
    {
        OneWire_SendBit(val & 0x01);
        val >>= 1;
    }
}

static unsigned char OneWire_ReceiveByte(void)
{
    unsigned char i;
    unsigned char val = 0;

    for (i = 0; i < 8; i++)
    {
        val >>= 1;
        if (OneWire_ReceiveBit())
        {
            val |= 0x80;
        }
    }
    return val;
}

void DS18B20_ConvertT(void)
{
    OneWire_Init();
    OneWire_SendByte(DS18B20_SKIP_ROM);
    OneWire_SendByte(DS18B20_CONVERT_T);
}

bit DS18B20_ReadTempX10(int *pTempX10)
{
    unsigned char tLsb, tMsb;
    int raw;

    if (OneWire_Init())   /* 1 = no presence pulse -> absent */
    {
        return 0;
    }

    OneWire_SendByte(DS18B20_SKIP_ROM);
    OneWire_SendByte(DS18B20_READ_SCRATCHPAD);
    tLsb = OneWire_ReceiveByte();
    tMsb = OneWire_ReceiveByte();

    raw = (int)(((unsigned int)tMsb << 8) | tLsb);

    /* 12-bit default resolution: 0.0625C/LSB -> TempX10 = raw*10/16,
     * integer-only math, no float. */
    *pTempX10 = (raw * 10) / 16;
    return 1;
}
