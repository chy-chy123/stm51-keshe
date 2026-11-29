#ifndef __APP_CONFIG_H__
#define __APP_CONFIG_H__

#include "pin_config.h"

typedef struct
{
    unsigned char Magic;
    unsigned char Pass[PASS_LENGTH];
    unsigned char PresetSec;
    unsigned char OverheatEn;
    unsigned char Checksum;
} AppConfig_t;

extern AppConfig_t idata g_AppConfig;

void AppConfig_Load(void);
void AppConfig_Save(void);

#endif
