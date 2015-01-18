#ifndef PIN_H
#define PIN_H
// includes

#include "attack.h"
#include "board.h"
#include "bitboard.h"

// functions

int PinnedOnKing (board_t *board, int sq, int side);
BitBoard PinsFind (board_t *board, attack_t *attack);

#endif
