#ifndef QUIESCE_H
#define QUIESCE_H

int Quiesce (board_t *board, 
	     searchdata_t *searchdata, 
	     searchstats_t *searchstats, 
	     uint8_t ply, 
	     int nodetype,
	     int alpha, 
	     int beta,
	     int depth,
	     int *best_move_out,
	     moveseq_t *pv_out);

#endif
