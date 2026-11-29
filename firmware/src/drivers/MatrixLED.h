#ifndef __MATRIXLED_H__
#define __MATRIXLED_H__

/*
 * Display buffers are shared: the 7-seg Nixie display and the 8x8 LED
 * matrix are never active in the same system state (the state machine
 * routes each state to exactly one of them), so the matrix driver reuses
 * Nixie_Buf's storage under the alias Matrix_Buf. This saves 8 bytes of
 * the tight 128-byte on-chip DATA budget versus keeping two separate
 * 8-byte buffers.
 */
#include "Nixie.h"
#define Matrix_Buf Nixie_Buf

void MatrixLED_Clear(void);
void MatrixLED_ScanNextColISR(void);

#endif
