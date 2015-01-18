#ifndef HUNG_H
#define HUNG_H

// functions

BitBoard HungGen(board_t *board, attack_t *attack, int side);
int HungCount(board_t *board, attack_t *attack, int side);

#endif
