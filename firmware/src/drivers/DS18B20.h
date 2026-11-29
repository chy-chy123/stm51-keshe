#ifndef __DS18B20_H__
#define __DS18B20_H__

void DS18B20_ConvertT(void);
/* Returns 1 on success with *pTempX10 set (temperature x10, no float),
 * returns 0 if no presence pulse was detected. */
bit DS18B20_ReadTempX10(int *pTempX10);

#endif
