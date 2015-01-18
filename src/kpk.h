#ifndef KPK_H
#define KPK_H

// includes

#include "board.h"

// functions

int ScoreKPK (board_t *board, uint32_t *flags);
int KPK_raw(int wk,int bk,int wp, int side);

#endif
