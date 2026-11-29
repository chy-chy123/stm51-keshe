#include "AT24C02.h"
#include "pin_config.h"
#include "Delay.h"

#define AT24C02_ADDRESS   0xA0

static void I2C_Start(void)
{
    I2C_SDA = 1;
    I2C_SCL = 1;
    I2C_SDA = 0;
    I2C_SCL = 0;
}

static void I2C_Stop(void)
{
    I2C_SDA = 0;
    I2C_SCL = 1;
    I2C_SDA = 1;
}

static void I2C_SendByte(unsigned char b)
{
    unsigned char i;

    for (i = 0; i < 8; i++)
    {
        I2C_SDA = b & 0x80;
        I2C_SCL = 1;
        I2C_SCL = 0;
        b <<= 1;
    }
}

static unsigned char I2C_ReceiveByte(void)
{
    unsigned char i;
    unsigned char b = 0;

    I2C_SDA = 1;
    for (i = 0; i < 8; i++)
    {
        b <<= 1;
        I2C_SCL = 1;
        if (I2C_SDA)
        {
            b |= 0x01;
        }
        I2C_SCL = 0;
    }
    return b;
}

static void I2C_SendAck(bit ackBit)
{
    I2C_SDA = ackBit;
    I2C_SCL = 1;
    I2C_SCL = 0;
}

static bit I2C_ReceiveAck(void)
{
    bit ackBit;

    I2C_SDA = 1;
    I2C_SCL = 1;
    ackBit = I2C_SDA;
    I2C_SCL = 0;
    return ackBit;
}

void AT24C02_WriteByte(unsigned char wordAddress, unsigned char value)
{
    I2C_Start();
    I2C_SendByte(AT24C02_ADDRESS);
    I2C_ReceiveAck();
    I2C_SendByte(wordAddress);
    I2C_ReceiveAck();
    I2C_SendByte(value);
    I2C_ReceiveAck();
    I2C_Stop();
    Delay_ms(5);
}

unsigned char AT24C02_ReadByte(unsigned char wordAddress)
{
    unsigned char value;

    I2C_Start();
    I2C_SendByte(AT24C02_ADDRESS);
    I2C_ReceiveAck();
    I2C_SendByte(wordAddress);
    I2C_ReceiveAck();

    I2C_Start();
    I2C_SendByte(AT24C02_ADDRESS | 0x01);
    I2C_ReceiveAck();
    value = I2C_ReceiveByte();
    I2C_SendAck(1);
    I2C_Stop();

    return value;
}
