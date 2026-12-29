#pragma once
#include <stdint.h>
typedef struct {
    uint8_t cellHeight;
    uint16_t nSheets, sheetFmt, sheetWidth, sheetHeight;
    uint32_t sheetSize;
    uint8_t *sheetData;
} TGLP_s;
typedef struct { uint32_t signature; struct { TGLP_s *tglp; } finf; } CFNT_s;
void fontFixPointers(CFNT_s *font);
CFNT_s *fontGetSystemFont(void);
