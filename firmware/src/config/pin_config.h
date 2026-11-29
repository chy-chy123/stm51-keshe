#ifndef __PIN_CONFIG_H__
#define __PIN_CONFIG_H__

#include <REGX52.H>

/* ===================== System clock ===================== */
#define SYS_FOSC            11059200UL

/* ===================== System constants ===================== */
#define PASS_LENGTH          7
#define OVERHEAT_TEMP_X10    320     /* 32.0C overheat trigger threshold */
#define BUZZER_BLAST_TICKS   15000   /* 15000 * 100us = 1.5s LFSR blast noise */

/* ===================== 8x8 LED matrix (74HC595) ===================== */
sbit MATRIX_SER = P3^4;   /* SER  : serial data in  (silk SER:P34) */
sbit MATRIX_RCK = P3^5;   /* RCLK : latch clock     (silk RCLK:P35) */
sbit MATRIX_SCK = P3^6;   /* SRCLK: shift clock     (silk SCLK:P36, J24 jumper to GND) */
#define MATRIX_COL   P0   /* column select, active low, shared P0 bus */

/* ===================== 8-digit dynamic nixie tube (74HC138 + 74HC245) ===================== */
sbit NIXIE_A0 = P2^2;
sbit NIXIE_A1 = P2^3;
sbit NIXIE_A2 = P2^4;
#define NIXIE_SEG    P0   /* segment data, shared P0 bus */

/* ===================== LCD1602 ===================== */
sbit LCD_RS = P2^6;
sbit LCD_RW = P2^5;   /* shares physical pin with BEEP_PIN, protected by g_P0BusLock */
sbit LCD_EN = P2^7;
#define LCD_DATA     P0   /* shared P0 bus */

/* ===================== Safety 3x4 matrix keypad (only 3 columns scanned) ===================== */
sbit MKEY_C1 = P1^3;   /* keys 1,4,7,* */
sbit MKEY_C2 = P1^2;   /* keys 2,5,8,0 */
sbit MKEY_C3 = P1^1;   /* keys 3,6,9,# */
sbit MKEY_R1 = P1^7;
sbit MKEY_R2 = P1^6;
sbit MKEY_R3 = P1^5;
sbit MKEY_R4 = P1^4;
/* P1^0 kept unused/low so matrix keypad scans only the left 3 columns (S1..S15). */
sbit P1_0_SAFE = P1^0;

/* ===================== Passive buzzer (shares physical pin with LCD_RW) ===================== */
sbit BEEP_PIN = P2^5;    /* via ULN2003D, protected by g_P0BusLock */

/* ===================== DS18B20 ===================== */
sbit ONEWIRE_DQ = P3^7;

/* ===================== AT24C02 (I2C EEPROM) ===================== */
sbit I2C_SCL = P2^1;
sbit I2C_SDA = P2^0;

/* ===================== VS1838B IR receiver ===================== */
sbit IR_IN = P3^2;   /* external interrupt INT0 only, never scanned as a GPIO */

/* ===================== Independent keys ===================== */
sbit KEY_K1 = P3^1;
sbit KEY_K2 = P3^0;
sbit KEY_K4 = P3^3;
/* K3 (P3^2) is permanently reserved for IR INT0 and must NEVER be scanned. */

#endif /* __PIN_CONFIG_H__ */
