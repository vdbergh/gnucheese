#ifndef ITERATE_H
#define ITERATE_H

#include "board.h"
#include "searchparams.h"
#include "searchstats.h"
#include "searchdata.h"

void Iterate (board_t *board, 
	      searchparams_t *searchparams, 
	      searchstats_t *searchstats);

void IterateSetTime(board_t *board,
		    searchparams_t *searchparams, 
		    searchdata_t *searchdata,
		    searchstats_t *searchstats);
#endif
