#ifndef PST_H
#define PST_H

// includes

#include "GCint.h"

// macros

#define P(piece,color,square_64,stage) (Pst[(piece)][(color)][(square_64)][(stage)])

// types

// variables

extern int Pst[8][2][64][2];

// functions

void PSTInit(option_list_t *option);
void PSTShow(int piece, int color, int stage);
#endif
