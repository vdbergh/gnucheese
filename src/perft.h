#ifndef PERFT_H
#define PERFT_H

// types

// functions

uint64_t Perft(board_t *board, int d, uint64_t *nodes, int hash);
void     PerftDiv(board_t *board, movelist_t *movelist, int d,int hash);
double   PerftMCUniformOnce(board_t *board, 
			    int full_depth, 
			    int depth, 
			    uint64_t *nodes);

#endif 
