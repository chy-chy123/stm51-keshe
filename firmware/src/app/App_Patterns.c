#include "App_Patterns.h"
#include "MatrixLED.h"

/* Common-cathode 7-seg table, active-high segments, driven via 74HC245. */
unsigned char code SEG_TABLE[10] = {
    0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F
};

/* Column 0 -> column 7 (left -> right), bit7 = top row, bit0 = bottom row. */
/* 1. Beating heart: big <-> small */
static unsigned char code s_Heart0[8]    = {0x70,0xF8,0xFC,0x7E,0x7E,0xFC,0xF8,0x70};
static unsigned char code s_Heart1[8]    = {0x00,0x30,0x78,0x3C,0x3C,0x78,0x30,0x00};

/* 2. Classic static smiley face (1 frame) */
static unsigned char code s_Smile0[8]    = {0x3C,0x42,0xA9,0x85,0x85,0xA9,0x42,0x3C};

/* 3. Spinning windmill */
static unsigned char code s_Windmill0[8] = {0x38,0x18,0x19,0xFF,0xFF,0x98,0x18,0x1C};
static unsigned char code s_Windmill1[8] = {0x81,0xC3,0x66,0x3C,0x3C,0x66,0xC3,0x81};

/* 4. Walking pixel dino */
static unsigned char code s_Dino0[8]     = {0x0C,0x06,0x0F,0x1E,0xFE,0xBC,0xE8,0xE0};
static unsigned char code s_Dino1[8]     = {0x0C,0x06,0x0E,0x1E,0xFF,0xBC,0xE8,0xE0};

/* 5. Defused victory checkmark */
static unsigned char code s_Defused0[8]  = {0x0C,0x06,0x03,0x06,0x0C,0x18,0x30,0x60};

/* 6. C4 expanding blast: 5-frame center-to-outer 4-way expansion */
static unsigned char code s_Boom0[8]     = {0x00,0x00,0x00,0x18,0x18,0x00,0x00,0x00};
static unsigned char code s_Boom1[8]     = {0x00,0x00,0x18,0x3C,0x3C,0x18,0x00,0x00};
static unsigned char code s_Boom2[8]     = {0x00,0x3C,0x42,0x5A,0x5A,0x42,0x3C,0x00};
static unsigned char code s_Boom3[8]     = {0x81,0xDB,0x24,0x42,0x42,0x24,0xDB,0x81};
static unsigned char code s_Boom4[8]     = {0x81,0x24,0x42,0x00,0x00,0x42,0x24,0x81};

static unsigned char code s_FrameCount[PATTERN_COUNT] = {2, 1, 2, 2, 1, 5};

static unsigned char code s_NameHeart[]    = "HEART   ";
static unsigned char code s_NameSmile[]    = "SMILE   ";
static unsigned char code s_NameWindmill[] = "WINDMILL";
static unsigned char code s_NameDino[]     = "DINO    ";
static unsigned char code s_NameDefused[]  = "DEFUSED ";
static unsigned char code s_NameBoom[]     = "C4 BOOM ";

unsigned char AppPatterns_GetFrameCount(unsigned char idx)
{
    if (idx >= PATTERN_COUNT)
    {
        return 1;
    }
    return s_FrameCount[idx];
}

void AppPatterns_LoadToMatrix(unsigned char idx, unsigned char frame)
{
    unsigned char i;
    unsigned char code *src;

    switch (idx)
    {
        case PATTERN_HEART:    src = (frame == 0) ? s_Heart0 : s_Heart1; break;
        case PATTERN_SMILE:    src = s_Smile0; break;
        case PATTERN_WINDMILL: src = (frame == 0) ? s_Windmill0 : s_Windmill1; break;
        case PATTERN_DINO:     src = (frame == 0) ? s_Dino0 : s_Dino1; break;
        case PATTERN_DEFUSED:  src = s_Defused0; break;
        case PATTERN_BOOM:
            switch (frame)
            {
                case 0:  src = s_Boom0; break;
                case 1:  src = s_Boom1; break;
                case 2:  src = s_Boom2; break;
                case 3:  src = s_Boom3; break;
                default: src = s_Boom4; break;
            }
            break;
        default:
            src = s_Heart0;
            break;
    }

    for (i = 0; i < 8; i++)
    {
        Matrix_Buf[i] = src[i];
    }
}

unsigned char code *AppPatterns_GetName(unsigned char idx)
{
    switch (idx)
    {
        case PATTERN_HEART:    return s_NameHeart;
        case PATTERN_SMILE:    return s_NameSmile;
        case PATTERN_WINDMILL: return s_NameWindmill;
        case PATTERN_DINO:     return s_NameDino;
        case PATTERN_DEFUSED:  return s_NameDefused;
        case PATTERN_BOOM:     return s_NameBoom;
        default:               return s_NameHeart;
    }
}
