#pragma once
#include <stdint.h>
typedef struct { uint32_t signature; } CFNT_s;
void fontFixPointers(CFNT_s *font);
CFNT_s *fontGetSystemFont(void);
