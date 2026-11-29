#include "App_Config.h"
#include "AT24C02.h"

#define APP_CONFIG_MAGIC      0xC4
#define APP_CONFIG_BASE_ADDR  0x00

AppConfig_t idata g_AppConfig;

static unsigned char AppConfig_CalcChecksum(void)
{
    unsigned char i;
    unsigned char sum = g_AppConfig.Magic;

    for (i = 0; i < PASS_LENGTH; i++)
    {
        sum += g_AppConfig.Pass[i];
    }
    sum += g_AppConfig.PresetSec;
    sum += g_AppConfig.OverheatEn;

    return sum;
}

static void AppConfig_SetDefault(void)
{
    static unsigned char code s_DefaultPass[PASS_LENGTH] = {'7','3','5','5','6','0','8'};
    unsigned char i;

    g_AppConfig.Magic = APP_CONFIG_MAGIC;
    for (i = 0; i < PASS_LENGTH; i++)
    {
        g_AppConfig.Pass[i] = s_DefaultPass[i];
    }
    g_AppConfig.PresetSec = 15;
    g_AppConfig.OverheatEn = 0;
    g_AppConfig.Checksum = AppConfig_CalcChecksum();
}

void AppConfig_Load(void)
{
    unsigned char i;
    unsigned char addr = APP_CONFIG_BASE_ADDR;

    g_AppConfig.Magic = AT24C02_ReadByte(addr++);
    for (i = 0; i < PASS_LENGTH; i++)
    {
        g_AppConfig.Pass[i] = AT24C02_ReadByte(addr++);
    }
    g_AppConfig.PresetSec = AT24C02_ReadByte(addr++);
    g_AppConfig.OverheatEn = AT24C02_ReadByte(addr++);
    g_AppConfig.Checksum = AT24C02_ReadByte(addr++);

    if (g_AppConfig.Magic != APP_CONFIG_MAGIC || g_AppConfig.Checksum != AppConfig_CalcChecksum())
    {
        AppConfig_SetDefault();
        AppConfig_Save();
    }
}

void AppConfig_Save(void)
{
    unsigned char i;
    unsigned char addr = APP_CONFIG_BASE_ADDR;

    g_AppConfig.Checksum = AppConfig_CalcChecksum();

    AT24C02_WriteByte(addr++, g_AppConfig.Magic);
    for (i = 0; i < PASS_LENGTH; i++)
    {
        AT24C02_WriteByte(addr++, g_AppConfig.Pass[i]);
    }
    AT24C02_WriteByte(addr++, g_AppConfig.PresetSec);
    AT24C02_WriteByte(addr++, g_AppConfig.OverheatEn);
    AT24C02_WriteByte(addr++, g_AppConfig.Checksum);
}
