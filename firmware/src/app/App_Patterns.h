#ifndef __APP_PATTERNS_H__
#define __APP_PATTERNS_H__

#define PATTERN_HEART      0
#define PATTERN_SMILE      1
#define PATTERN_WINDMILL   2
#define PATTERN_DINO       3
#define PATTERN_DEFUSED    4
#define PATTERN_BOOM       5
#define PATTERN_COUNT      6

#define SEG_BLANK   0x00
#define SEG_MINUS   0x40
#define SEG_E       0x79
#define SEG_R       0x50
#define SEG_DOT     0x80

extern unsigned char code SEG_TABLE[10];

unsigned char AppPatterns_GetFrameCount(unsigned char idx);
void AppPatterns_LoadToMatrix(unsigned char idx, unsigned char frame);
unsigned char code *AppPatterns_GetName(unsigned char idx);

#endif
