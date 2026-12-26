/* GNU Chess 5.0 - search.c - tree-search code
   Copyright (c) 1999-2002 Free Software Foundation, Inc.

   GNU Chess is based on the two research programs 
   Cobalt by Chua Kong-Sian and Gazebo by Stuart Cracraft.

   GNU Chess is free software; you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation; either version 2, or (at your option)
   any later version.

   GNU Chess is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
   GNU General Public License for more details.

   You should have received a copy of the GNU General Public License
   along with GNU Chess; see the file COPYING.  If not, write to
   the Free Software Foundation, Inc., 59 Temple Place - Suite 330,
   Boston, MA 02111-1307, USA.

   Contact Info: 
   bug-gnu-chess@gnu.org
   cracraft@ai.mit.edu, cracraft@stanfordalumni.org, cracraft@earthlink.net
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "util.h"
#include "eval.h"
#include "bitboard.h"
#include "move.h"
#include "movelist.h"
#include "option.h"
#include "timer.h"
#include "ttable.h"
#include "search.h"
#include "moveseq.h"
#include "log.h"
#include "square.h"
#include "piece.h"
#include "input.h"
#include "searchparams.h"
#include "searchdata.h"
#include "searchstats.h"
#include "sort.h"
#include "null.h"
#include "cmd.h"
#include "moveseq.h"
#include "quiesce.h"
#include "history.h"
#include "iterate.h"
#include "material.h"
#include "gtb.h"
#include "endgame.h"
#include "swap.h"

#ifndef TIMECHECK
 // 4095
#define TIMECHECK 	0xFFF      
#endif




search_t search;

// stockfish
static inline int LMRReduction(int nodetype, int depth, int movecount){
    ASSERT(depth>=1);
    ASSERT(movecount>=1);
    ASSERT(nodetype==PV || nodetype==CUT || nodetype==ALL);
    return search.LMRReductionMatrix[nodetype][MIN(depth,63)][MIN(movecount,63)];
}



// stockfish
static inline int FutilityMoveCount(int nodetype, int depth){
    return depth<16 ? search.FutilityMoveCountArray[nodetype][depth]:512;
}

static void SearchDumpLine(board_t *board, 
			   searchparams_t *searchparams,
			   searchdata_t *searchdata,
			   searchstats_t *searchstats,
			   int ply,
			   int depth,
			   int alpha,
			   int beta,
			   int best,
			   int best_move,
			   int nodecnt,
			   int reason);


int Search (board_t *board, 
	    searchparams_t *searchparams, 
	    searchdata_t *searchdata, 
	    searchstats_t *searchstats,
	    uint8_t ply, 
	    short depth, 
	    int alpha, 
	    int beta, 
	    short nodetype, 
	    int *best_move,
	    int exclude_move,
	    int donull,
	    moveseq_t *pv_out);

void SearchCheckTime(searchparams_t *searchparams,
		     searchdata_t *searchdata,
		     searchstats_t *searchstats);



void SearchInit(option_list_t *options){
    int depth;
    int movecount;
    int i;

    search.T1=OptionGetInt(options,"T1");
    search.T2=OptionGetInt(options,"T2");
    search.T3=OptionGetInt(options,"T3");
    search.T4=OptionGetInt(options,"T4");
    search.T5=OptionGetInt(options,"T5");

    search.UseNull=OptionGetBool(options,"NullMovePruning");
    search.UseNullVer=OptionGetBool(options,"NullMoveVerification");
    search.UseTT=OptionGetBool(options,"UseTT");
    search.UseMateScores=OptionGetBool(options,"UseMateScores");
    search.UseTTinPV=OptionGetBool(options,"UseTTinPV");
    search.UseMateScoresinPV=OptionGetBool(options,"UseMateScoresinPV");
    search.UseLMR=OptionGetBool(options,"LMR");
    search.AggressiveLMR=OptionGetBool(options,"AggressiveLMR");
    search.UseFut=OptionGetBool(options,"FutilityPruning");
    search.LateMovePruning=OptionGetBool(options,"LateMovePruning");
    search.UseAspiration=OptionGetBool(options,"AspirationSearch");
    search.AspirationWindow=OptionGetInt(options,"AspirationWindow");
    search.UseMateDistancePruning=OptionGetBool(options,"MateDistancePruning");
    search.UseHistory=OptionGetBool(options,"UseHistory");
    search.Razoring=OptionGetBool(options,"Razoring");
    search.DumpTree=OptionGetBool(options,"DumpTree");
    search.ReserveMoves=OptionGetInt(options,"ReserveMoves");
    search.ProjectedMoves=OptionGetInt(options,"ProjectedMoves");
    search.SuddenDeathMoves=OptionGetInt(options,"SuddenDeathMoves");
    search.PonderCredit=OptionGetInt(options,"PonderCredit")/100.0;
    search.FinalCutoff=OptionGetInt(options,"FinalCutoff")/100.0;
    search.PanickTimeFactor=OptionGetInt(options,"PanickTimeFactor");
    search.UseGTB=OptionGetBool(options,"UseGaviotaTableBases");
    search.UseIID=OptionGetBool(options,"IID");
    search.IIDDepth=OptionGetInt(options,"IIDDepth");
    search.IIDMargin=OptionGetInt(options,"IIDMargin");
    search.UseSE=OptionGetBool(options,"SingularExtensions");
    search.SEDepth=OptionGetInt(options,"SEDepth");

    search.RandomizeEval=OptionGetBool(options,"RandomizeEval");

    // hack

    search.SaveTT=search.UseTT;

    /* 
       Originally taken from Stockfish! Adapted for CUT/ALL split.
    */
    double LMRReductionFactor[3];

    LMRReductionFactor[PV]=3.0;
    //    LMRReductionFactor[PV]=((double)search.T1)/1000.0;

    LMRReductionFactor[ALL]=1.3;
    LMRReductionFactor[CUT]=0.9;
    
    for (depth = 1; depth < 64; depth++) {
	for (movecount = 1; movecount < 64; movecount++) {
	    for(i=PV;i<=CUT;i++){
		double    Reduction = log((double)depth) * log((double)movecount) / LMRReductionFactor[i];
		
		search.LMRReductionMatrix[i][depth][movecount]    
		    = (int8_t) (   Reduction >= 1.0 ? floor(Reduction) : 0);
	    }
	}
    }
    double FutilityMoveCountExponent[3];
    FutilityMoveCountExponent[PV]=0.5198; // not used!
    FutilityMoveCountExponent[ALL]=0.5198;
    FutilityMoveCountExponent[CUT]=0.5198;
    if(!search.LateMovePruning){
	for (depth = 0; depth < 16; depth++){
	    for(i=PV;i<=CUT;i++){
		search.FutilityMoveCountArray[i][depth] = 512;
	    }
	}
    }else{
	// Originally taken from Stockfish! Adapted to CUT/ALL split.
	for (depth = 0; depth < 16; depth++){
	    for(i=PV;i<=CUT;i++){
		search.FutilityMoveCountArray[i][depth] = (int)(3.0 + exp(FutilityMoveCountExponent[i]*((double)depth )));
	    }
	}
    }
    int FutMarginsAmpli,FutMarginsBias;
    FutMarginsAmpli=30;
    FutMarginsBias=149;
    search.FutMargins[0]=0;
    for(i=1;i<=4;i++){
	search.FutMargins[i]=FutMarginsBias+i*FutMarginsAmpli;
    }
    search.HistoryGood=2747;
    search.HistoryBad=9917;

    search.AspirationWindow=15;
    search.AspirationGrowth=294;

    search.DeltaMargin=61;
    search.LazyEvalMargin1=300;
    search.LazyEvalMargin2=150;
    search.SeePruneDepth=3;
}

void MoveMakeEx(board_t *board, 
		searchdata_t *searchdata, 
		int ply, 
		int *move, 
		undo_t *undo){
    searchdata->moveseq->gencnt=ply+1;
    MoveMakeS(board,move,undo);
    // Put this after MoveMake to make sure capture information is updated
    searchdata->moveseq->moves[ply]=*move;
}

void MoveUnMakeEx(board_t *board, 
		searchdata_t *searchdata, 
		undo_t *undo){
    searchdata->moveseq->gencnt--;
    MoveUnMakeS(board,undo);
}

static void NullMoveMakeEx(board_t *board, 
			   searchdata_t *searchdata, 
			   int ply, 
			   undo_t *undo){
    searchdata->moveseq->moves[ply]=NULLMOVE;
    searchdata->moveseq->gencnt=ply+1;
    NullMoveMakeS(board,undo);
}

static void NullMoveUnMakeEx(board_t *board, 
			   searchdata_t *searchdata, 
			   undo_t *undo){
    searchdata->moveseq->gencnt--;
    NullMoveUnMakeS(board,undo);
}


void ShowBestMove(board_t *board, searchstats_t *searchstats){
    char LANmv[SANSZ];
    undo_t undo[1];
    MoveToLAN(board,searchstats->RootPVSeq->moves[0],LANmv);
    Output("bestmove %s", LANmv);
    if(searchstats->RootPVSeq->gencnt>=2){
	MoveMakeS(board,&(searchstats->RootPVSeq->moves[0]),undo);
	MoveToLAN(board,searchstats->RootPVSeq->moves[1],LANmv);
	MoveUnMakeS(board,undo);
	Output(" ponder %s\n", LANmv);
    }else{
	Output("\n", LANmv);
    }
}

// Periodic updates.

static void ShowUpdate(searchparams_t *searchparams, 
		       searchdata_t *searchdata,
		       searchstats_t *searchstats)
{
    Output("stat01: %d %d %d %d %d %s\n", 
	   (int)(100*TimerElapsed (searchdata->timer)),
	   searchstats->NodeCnt+searchstats->QuiesCnt,
	   searchdata->RootDepth,
	   searchdata->RootMovesRemaining,
	   searchdata->RootMoves,
	   searchdata->RootMoveCurrent
	   );
}

static void ShowUpdateUci(searchparams_t *searchparams, 
			  searchdata_t *searchdata,
			  searchstats_t *searchstats){
    searchstats->ElapsedTime=TimerElapsed(searchdata->timer);
    if(searchstats->ElapsedTime<1.0){
	Log("info currmove %s currmovenumber %d\n",
	       searchdata->RootMoveCurrentLAN,
	       searchdata->RootMoves-searchdata->RootMovesRemaining
	       );
	return;
    }
    Output("info currmove %s currmovenumber %d\n",
	   searchdata->RootMoveCurrentLAN,
	   searchdata->RootMoves-searchdata->RootMovesRemaining
	   );
}

/* 
 * Look at input during searching.
 * We assume that the availability of input has already been checked.
 *
 */


static void inline SearchParseInput(board_t *board,
			     searchparams_t *searchparams, 
			     searchdata_t *searchdata, 
			     searchstats_t *searchstats){
    char *input_cmd;
    input_cmd=InputLook();
    split_input(input_cmd);
    if(searchparams->protocol==PROTOCOL_UCI){
	if(tokeneq(token[0],"stop") || tokeneq(token[0],"quit")){
	    longjmp(searchdata->rootpointer,1);
	}else if(tokeneq(token[0],"ponderhit")){
	    searchparams->infinite=false;
	    IterateSetTime(searchdata->RootBoard,searchparams,searchdata,searchstats);
	    // ElapsedTime should have been set in the previous call...but never mind
	    searchstats->ElapsedTime = TimerElapsed(searchdata->timer);
	    searchparams->maxtime+=searchstats->ElapsedTime;
	    Log("Increasing maxtime to %f\n",searchparams->maxtime);
	    InputWakeup();
	    SearchCheckTime(searchparams,
			    searchdata,
			    searchstats);
	}else{
	    InputWakeup(); // ignore
	}
	return;
    }
    if(false){
    }else if (searchparams->infinite && 
	      !(tokeneq(token[0],".")) && 
	      !(tokeneq(token[0],"+"))) {
	longjmp(searchdata->rootpointer,1);
    }else if(tokeneq(token[0],"?")||
	     tokeneq(token[0],"force")||
	     tokeneq(token[0],"ping")||
	     tokeneq(token[0],"stop")||
	     tokeneq(token[0],"result")||
	     tokeneq(token[0],"new")||
	     tokeneq(token[0],"quit")){   
	longjmp(searchdata->rootpointer,1);
    }else{ // We also process some command during search
	if(tokeneq(token[0],"post")){
	    cmd_post();
	}else if(tokeneq(token[0],"nopost")){
	    cmd_nopost();
	}else if(tokeneq(token[0],"easy")){
	    cmd_easy();
	}else if(tokeneq(token[0],"hard")){
	    cmd_hard();
	}else if(tokeneq(token[0],"isready")){
	    cmd_isready();
	}else if(tokeneq(token[0],"option")){
	    cmd_option();
	}else if (tokeneq(token[0],".")){ /* periodic updates */
	    ShowUpdate(searchparams,searchdata,searchstats);
	}else if (tokeneq(token[0],"+")){
	    MoveSeqShow(searchdata->RootBoard,searchdata->moveseq);
	}
	/* For unrecognized commands or commands that have been 
	 * processed here we discard the input. 
	 */
	InputWakeup();
    }
}

void SearchCheckTime(searchparams_t *searchparams,
		     searchdata_t *searchdata,
		     searchstats_t *searchstats){
    searchstats->ElapsedTime = TimerElapsed(searchdata->timer);
    /* Hard timeout */
    if(searchstats->ElapsedTime >= searchparams->maxtime){ 
	Log("Hard timeout.\n");
	longjmp(searchdata->rootpointer,1);	
    }
    /* Do not timeout while failing low/high, or while resolving a fail low/high.
     * Or while searching the first move (to discover perhaps a fail low).
     */
    if(searchstats->ElapsedTime >= searchparams->SearchTime  && 
       searchdata->RootScore>searchdata->RootAlpha 
       && !(searchdata->RootState==SCORE_FAIL_LOW || searchdata->RootState==SCORE_FAIL_HIGH)
       ){ 
	Log("Soft timeout 1.\n");
	longjmp(searchdata->rootpointer,1);	
    }
    /* Do not timeout while failing low/high, or while resolving a fail low/high.
     * Do however time out while searching the first move.
     */
    if(searchstats->ElapsedTime >= 4*searchparams->SearchTime/3  && 
       (searchdata->RootScore==-INFIN-1/* hack first move */||
	searchdata->RootScore>searchdata->RootAlpha)
       && !(searchdata->RootState==SCORE_FAIL_LOW || searchdata->RootState==SCORE_FAIL_HIGH)
       ){
	Log("Soft timeout 2.\n");
	longjmp(searchdata->rootpointer,1);	
    }
}




int SearchPVS(board_t *board, 
	      searchparams_t *searchparams, 
	      searchdata_t *searchdata, 
	      searchstats_t *searchstats,
	      uint8_t ply, 
	      short depth, 
	      int alpha, 
	      int beta, 
	      short nodetype, 
	      int *best_move,
	      int donull,
	      moveseq_t *pv)
/* Search at a node with open window which is expected to fail high. */
{
    int score,savebeta;


    savebeta=beta;
    

    /* First search with zero window around beta hoping to 
       get a cutoff. 
    */	

    score = Search (board, 
		    searchparams, 
		    searchdata, 
		    searchstats,
		    ply, 
		    depth, 
		    beta-1, 
		    beta, 
		    //		    CUT, /* nodetype */
		    	    nodetype,
		    best_move,
		    NOMOVE, /* exclude_move */
		    donull,   
		    pv);

    ASSERT(MoveSeqValidate(board,pv));
    //    if(score < beta){
    //	searchstats->PVSFailCnt++;
    //    }
    if (score < beta && searchdata->nodetype[ply-1]==PV) { 
	searchstats->PVSFailCnt++;
	score = Search (board, 
			searchparams, 
			searchdata, 
			searchstats,
			ply, 
			depth, 
			alpha, 
			beta, 
			PV, /* nodetype */
			best_move,
			NOMOVE, /*exclude_move*/
			donull,
			pv);

	ASSERT(search.UseTTinPV|| MATESCORE(score)|| score==DRAWSCORE || score<=alpha || score>=beta || beta<=alpha+1 || pv->gencnt>=depth);
	ASSERT(MoveSeqValidate(board,pv));
	
    }
	ASSERT(search.UseTTinPV|| MATESCORE(score)|| score==DRAWSCORE || score<=alpha || score>=beta || beta<=alpha+1 || pv->gencnt>=depth);
	
	ASSERT(MoveSeqValidate(board,pv));
	
    
    ASSERT(search.UseTTinPV|| MATESCORE(score)|| score==DRAWSCORE || score<=alpha || score>=savebeta || savebeta<=alpha+1 || pv->gencnt>=depth);


    return score;
    
}

void SearchRoot (board_t *board, 
		 searchparams_t *searchparams, 
		 searchdata_t *searchdata,
		 searchstats_t *searchstats,
		 movelist_t *movelist)

/**************************************************************************
 *
 *  This perform searches at ply=0.  For ply>0, it calls the more generic
 *  search() routine. 
 *
 *  This routine returns both a score (searchdata->RootScore) which is reset
 *  at every invokation, and a move (searchstats->RootPV) which is only
 *  set if searchdata->RootScore > searchdata->RootAlpha.
 *
 **************************************************************************/


{
    int score, alpha,beta,savealpha,savebeta,savedepth;
    short depth;
    uint8_t side, xside;
    leaf *p;
    undo_t undo[1];
    moveseq_t pv[1];
    unsigned long nodecnt;
    int movecount=0;
    int best_move;


    beta=searchdata->RootBeta;
    alpha=searchdata->RootAlpha;
    depth=searchdata->RootDepth;

    searchdata->RootScore=-INFIN-1;
    savealpha = alpha;
    savebeta=beta;
    savedepth=depth;

    

    searchstats->NodeCnt++;
    searchdata->DumpId++;
    searchdata->seldepth=0;
    
    side = board->side;
    xside = 1^side;

    searchdata->nodetype[0]=PV;
    if(board->in_check){
	searchstats->ChkExtCnt++;
	depth += 1;
    }
    for (p = movelist->moves; p < movelist->moves+movelist->gencnt; p++) {
	
	MoveListPickSel(movelist,p); 

	nodecnt=searchstats->NodeCnt+searchstats->QuiesCnt;

	if(searchparams->nodes && nodecnt>=searchparams->nodes){
	    	Log("Node limit reached.\n");
		longjmp(searchdata->rootpointer,1);
	}
	
	/* periodic updates */
	MoveToSAN (board, p->move, searchdata->RootMoveCurrent);
	MoveToLAN (board, p->move, searchdata->RootMoveCurrentLAN);
	searchdata->RootMoves=movelist->gencnt;
	searchdata->RootMovesRemaining=movelist->moves+movelist->gencnt-p-1;
	if(searchparams->protocol==PROTOCOL_UCI){
	     ShowUpdateUci(searchparams, 
			   searchdata,
			   searchstats);
	}
	/* end periodic updates */
	
	MoveMakeEx(board,searchdata,0,&p->move,undo);
	movecount++;
	
	/*  If first move, search against full alpha-beta window  */
		
	if (p == movelist->moves){
	    score = -Search (board, 
			     searchparams, 
			     searchdata,
			     searchstats,
			     1, 
			     depth-1, 
			     -beta, 
			     -alpha, 
			     PV, /*  nodetype */
			     &best_move,
			     NOMOVE, /*exclude_move*/
			     true,   /*donull */
			     pv);

	    ASSERT(MoveSeqValidate(board,pv));

	} else { /*  we expect to fail low at other nodes */
	    alpha = MAX (searchdata->RootScore, alpha);  
	    score=-SearchPVS(board, 
			     searchparams, 
			     searchdata, 
			     searchstats,
			     1, 
			     depth-1, 
			     -beta, 
			     -alpha, 
			     CUT, 
			     &best_move,
			     true,    /*donull */
			     pv);

	}
	

	MoveUnMakeEx (board, searchdata, undo);

	/* this is for sorting the movelist at the root */
	p->score = (searchstats->NodeCnt+searchstats->QuiesCnt-nodecnt);  

	if (score > searchdata->RootScore) {
	    /* Since RootScore is initialized as -INFIN-1
	       this branch will be taken at least once
	       (if there is no timeout).
	    */
	    searchdata->RootScore = score;  
	    if (searchdata->RootScore > alpha){  /* new PV */
		
		searchstats->RootPV = p->move;
		MoveSeqPrependMove(searchstats->RootPVSeq,pv,searchstats->RootPV);
		ASSERT(MoveSeqValidate(board,searchstats->RootPVSeq));
		searchstats->RootPVScore=searchdata->RootScore;
		if (searchdata->RootScore >= beta){  /* fail high at root */

		    ShowLine (board, 
			      searchparams, 
			      searchdata, 
			      searchstats,
			      SCORE_FAIL_HIGH);
		    goto done;
		}

		ShowLine (board, 
			  searchparams, 
			  searchdata, 
			  searchstats,
			  SCORE_EXACT);
	    }
	}
	
       
	if(searchparams->listen && InputLook()){
	    SearchParseInput(board,searchparams,searchdata,searchstats);
	}
       
	if(!searchparams->infinite /* && (searchstats->NodeCnt & TIMECHECK)==0 */){
	    SearchCheckTime(searchparams,searchdata,searchstats);
	}
	

    }
    
    
   

    /* We always get here if there is not timeout.
       This happens either by searching all rootmoves,
       or by a having a move with a score above beta.
    */

 done:

    // hack: to put best move in front
    
    {
	int max_score;
	leaf *q=NULL;
	max_score=-INFIN;
	for(p=movelist->moves; p < movelist->moves+movelist->gencnt; p++){
	    if(p->score>max_score){
		max_score=p->score;
	    }
	    if((p->move & MOVEMASK)== (searchstats->RootPV & MOVEMASK)){
		q=p;
	    }
	}
	q->score=max_score+1;
    }
    

    if (searchdata->RootScore <= savealpha){

	/* Fail low at root */
	ShowLine (board, 
		  searchparams, 
		  searchdata, 
		  searchstats,
		  SCORE_FAIL_LOW);

	/*  If none of the moves is good, we still want to try the same first move */
	/*movelist->moves->score = savealpha;*/

	
    }else{   /* searchdata->RootScore>savealpha */

	/* no fail low: update history */
	if(search.UseHistory){
	    HistoryGood(searchdata->history,board,searchstats->RootPV,depth);
	}

        /* this is useful for analysis */
        if (search.SaveTT){
            TTablePut (TTable,board, depth, 0, savealpha, beta, false /* move_connected */, PV, searchdata->RootScore, searchstats->RootPV);
        }

    }
    
    
}




int Extension(board_t *board,
	      searchparams_t *searchparams, 
	      searchdata_t *searchdata, 
	      searchstats_t *searchstats,
	      int nodetype,
	      int ply,
	      int depth,
	      unsigned int move_class,
	      leaf *p,
	      int *dangerous){
    int ext=0;
    *dangerous=false;
    /* This turned out to be too costly */
    /* 
       if(MoveForwardCheck(board,p->move)){
    	*dangerous=true;
    	if(ply+1 <= 2* searchdata->RootDepth){
    	    ext+=1;
    	    searchstats->ChkExtCnt++;
    	}
    }
    */
    if(move_class & CLASSSINGLE){
	*dangerous=true;
	if(ply+1 <= 2* searchdata->RootDepth){
	    ext+=1;
	    searchstats->OneRepCnt++;
	}
    }
    if(move_class & CLASSCONVERSION){
	*dangerous=true;
	if(nodetype==PV){
	    ext=MAX(2,ext);
	}
    }
    if (depth <= 1 && (move_class & (CLASS6RANK | CLASS7RANK))){
	*dangerous=true;
	if(!ext && nodetype==PV){
	}
    }
    if ((move_class & CLASSPROMOTION)){
	searchstats->PawnExtCnt++;
	*dangerous=true;
	if(!ext /*&& nodetype==PV*/){
	    /*ext+=1; */
	}
    }
    if(move_class & CLASSPASSEDPAWN){
	*dangerous = true;
    }
    /*
    if(move_class & CLASSPOSITIVESWAPOFF){
    	*dangerous = true;
	}
    */
    return ext;
}



#define REASON_NORMAL 0
#define REASON_FUT 1
#define REASON_QUIESCE 2
#define REASON_TRANS_EXACT 3
#define REASON_RECOG 4
#define REASON_BAILOUT 5
#define REASON_DRAW_3 6
#define REASON_MATE 7
#define REASON_TRANS_BOUNDS 8
#define REASON_NULL 9
#define REASON_NULL_VER 10
#define REASON_BETA_CUTOFF 11
#define REASON_MATE_DISTANCE_PRUNING 12
#define REASON_DRAW_50 13
#define REASON_NULL_FAIL_LOW 14
#define REASON_STALEMATE 15
#define REASON_RAZORING 16
#define REASON_THREAT_RESEARCH 17
#define REASON_GTB 18
#define REASON_EXCLMOVE_FUT 19
#define REASON_EXCLMOVE_NORMAL 20
#define REASON_EXCLMOVE_NO_LEGAL 21
#define REASON_NULL_STATIC 22

char * ReasonAsci[23]={"nor","fut","qui","tre","rec","bai","re3","mat","trb","nul","nuv","bet","mdp","d50","nfl","stm","raz","thr","gtb","eft","eno","enl","nst"};

int RazorMargins[4]={0,200,250,300};

int Search (board_t *board, 
	    searchparams_t *searchparams, 
	    searchdata_t *searchdata, 
	    searchstats_t *searchstats,
	    uint8_t ply, 
	    short depth, 
	    int alpha, 
	    int beta, 
	    short nodetype, 
	    int *best_move_out,
	    int exclude_move,
	    int donull_in,
	    moveseq_t *pv_out)
/**************************************************************************
 *
 *  The basic algorithm for this search routine came from Anthony 
 *  Marsland.  It is a PVS (Principal Variation Search) algorithm.
 *  The fail-soft alpha-beta technique is also used for improved
 *  pruning.
 *
 **************************************************************************/
{
    int best, score, nullscore, savealpha, savebeta, savedepth, savenodecnt, reason, ttscore;
    int threat_move;
    int side, xside;
    unsigned int move_class;
    int tt_rc, firstmove;
    int fdel, donull;
    leaf *p;
    int pbest_move=NOMOVE;
    int g0, g1;
    int upperbound;
    int movecount=0;
    pickstate_t pickstate[1];
    undo_t undo[1];
    int i;
    int R;
    int ret;
    moveseq_t pv[1];
    int doLMR;
    int savedumpid;
    short savenode;
    int best_move=NOMOVE;
    int dangerous;
    int ext;
    movelist_t moves_played[1];
    int move_connected, move_avoid_threat;
    int local_eval;
    uint8_t ttflag;
    int singular_move;
    uint8_t tt_depth;
    int tt_move;
    searchdatasave_t searchdatasave[1];
    int repeat;
    evaldata_t evaldata[1];
    int null_threat_extension=false;

#ifdef DEBUG
    board_t board_copy[1];
    BoardCopy(board_copy,board);
#endif 
    ASSERT(SearchDataValidateNodetype(ply, searchdata->nodetype));
    ASSERT(alpha<beta);
    ASSERT(nodetype==PV || alpha+1>=beta);
    ASSERT(!board_copy->xin_check);

    if(searchparams->nodes && searchstats->NodeCnt+searchstats->QuiesCnt>=searchparams->nodes){
	Log("Node limit reached.\n");
	longjmp(searchdata->rootpointer,1);
    }    

    if(ply>=searchdata->seldepth){
	searchdata->seldepth=ply;
    }


    *best_move_out=NOMOVE;

    side = board->side;
    xside = 1^side;


    reason=REASON_NORMAL;
    savenode = nodetype;
    
    pv->gencnt=0;
    pv_out->gencnt=0;
    moves_played->gencnt=0;

    savedepth=depth;
    savealpha = alpha;
    savebeta = beta;
    savenodecnt=searchstats->NodeCnt;
    savedumpid=searchdata->DumpId;
    searchstats->NodeCnt++;
    searchdata->DumpId++;

    // Set posdiff/lazydiff to sensible initial values 
    searchdata->posdiff[side]=searchdata->posdiff[xside]=search.LazyEvalMargin1;
    searchdata->lazydiff[side]=searchdata->lazydiff[xside]=search.LazyEvalMargin2;

    searchdata->reduction[ply]=0;
    searchdata->singular[ply]=searchdata->singular[ply-1];

    searchdata->nodetype[ply]=nodetype;
    

    // emergency exit

    if(ply>=MAXPLYDEPTH){
	// evaldata in initialized in Evaluate
	best=board->in_check?alpha:Evaluate(board, 
					    searchdata, 
					    searchstats, 
					    evaldata,
					    savenode,
					    -INFIN,
					    INFIN);
	reason=REASON_BAILOUT;
	goto nomove;
	
    }

    /* 
     * Interior recognizer based on Gaviota Table Bases.
     */

    if(GTB->have_libgtb && search.UseGTB){
	int gtb_probe,flags,parent_nodetype,last_move;

	last_move=searchdata->moveseq->moves[ply-1];
	parent_nodetype=searchdata->nodetype[ply-1];
	flags=EG_NOTRECOGNIZED;
	if((savenode!=PV)
	   && (ply<=(searchdata->RootDepth) / 3 )
	   && ((last_move & (CAPTURE|PROMOTION))||ply==1)){
	    gtb_probe=GTBScore(GTB,
			       board,
			       abs(beta)<GTB_WIN_SCORE-255?GTB_MODE_WDL:0,
			       &flags);
	}else if(parent_nodetype==PV && savenode!=PV){
	    gtb_probe=GTBScore(GTB,
			       board,
			       abs(beta)<GTB_WIN_SCORE-255?GTB_MODE_WDL:0,
			       &flags);
	}else if(savenode==PV && depth<=0){
	    gtb_probe=GTBScore(GTB,board,0,&flags);
	}
	if(flags==EG_EXACTSCORE){
	    if(gtb_probe!=DRAWSCORE){
		best=gtb_probe>0?gtb_probe-ply:gtb_probe+ply;
	    }else{
		best=DRAWSCORE;
	    }
	    reason=REASON_GTB;
	    goto nomove;
	}
    }


    if (EvaluateDraw (board)){
	best=DRAWSCORE;
	reason=REASON_RECOG;
	goto nomove;
    }

    if (board->GameCnt >= board->Game50+3 && (repeat=BoardRepeat(board))) {
	ASSERT(repeat==BoardRepeatEx(board,1000));
	if(repeat>=2){
	    best=DRAWSCORE;
	    reason=REASON_DRAW_3;
	    goto nomove;
	}else if(BoardRepeatEx(board,ply)){
	    best=DRAWSCORE;
	    reason=REASON_DRAW_3;
	    goto nomove;
	}
    }

    if (board->GameCnt >= board->Game50+100) {
	best=DRAWSCORE;
	reason=REASON_DRAW_50;
	goto nomove;
    }


    local_eval=MATERIALX(board,board->side);

    PickStateInit(pickstate);
    

    /* End draw check */


    donull = true;


    if (depth <= 0){
	searchstats->NodeCnt--;
	best=Quiesce (board, searchdata, searchstats, ply, savenode, alpha, beta, 0 /*depth*/, best_move_out,pv_out); 
	reason=REASON_QUIESCE;
	goto nomove;
    }



    /**************************************************************************** 
     *
     *  Probe the transposition table for a score and a move.
     *  If the score is an upperbound, then we can use it to improve the value
     *  of beta.  If a lowerbound, we improve alpha.  If it is an exact score,
     *  if we now get a cut-off due to the new alpha/beta, return the score.
     *
     ***************************************************************************/


    searchdata->Hashmv[ply] = NOMOVE;
    tt_move=NOMOVE;
    upperbound = INFIN;
    tt_rc=0; // make gcc happy
    if (search.UseTT && exclude_move==NOMOVE){ 
	tt_rc = TTableGet (TTable, board,  ply, &tt_depth, &ttflag, &ttscore, &g1);
	score=ttscore;
	if(tt_rc){
	    tt_move=searchdata->Hashmv[ply] = g1 & MOVEMASK;
	    if(ttflag & (TTABLE_EXACTSCORE/*|TTABLE_QUIESCENT*/)){
		local_eval=score;
	    }else if(ttflag & TTABLE_UPPERBOUND){
 	    	if(score<local_eval){
		    local_eval=score;
	    	}
	    }else if((ttflag & TTABLE_LOWERBOUND)){
		if(score>local_eval){
		    local_eval=score;
		}
	    }
	    /*
	    if((ttflag & TTABLE_UPPERBOUND) && (score<=alpha)){
		savenode=ALL;
	    }else if((ttflag & TTABLE_LOWERBOUND) && (score>=beta)){
		savenode=CUT;
		}*/
	}
	int doTT;
	doTT=(search.UseTTinPV 
	     || (search.UseMateScoresinPV && MATESCORE(score))
	      ||  savenode!=PV) ;
	if (tt_rc && (tt_depth>=depth || (search.UseMateScores && MATESCORE(score)))){
	    if(ttflag & TTABLE_EXACTSCORE){
		if(doTT){
		    best=score;
		    pbest_move=*best_move_out=searchdata->Hashmv[ply];
		    TTableRefresh(TTable,board);
		    reason=REASON_TRANS_EXACT;
		    goto hist_update;
		}
	    }else  if((ttflag & TTABLE_UPPERBOUND) &&
		/* We always accept an upperbound from an ALL node. If we are in a CUT node
		   we accept it as well since if we are wrong the node will be 
		   researched eventually. */
		    (
		     !(ttflag & TTABLE_CUT) || (savenode==CUT)
		     )
		      ){
		    if(doTT || score<=alpha){
			beta = MIN (beta, score);
			upperbound = score;
			donull = false;
		    }
	    }else if((ttflag & TTABLE_LOWERBOUND) &&
		     /* We always accept a lowerbound from a CUT node. If we are in an ALL
			we accept it as well since if we are wrong it will become an upperbound
			in the parent (a CUT) node. Thus if we are wrong the node will be
			researched eventually. */
		     (
		      (ttflag & TTABLE_CUT) || (savenode==ALL)
		      )
		     ){
		if(doTT || score>=beta){
		    alpha = MAX (alpha, score);
		}
	    }
	
	
	    if (alpha >= beta){
		best=score;
		TTableRefresh(TTable,board);
		pbest_move=*best_move_out=searchdata->Hashmv[ply];
		reason=REASON_TRANS_BOUNDS;
		if(ply+tt_depth>searchdata->seldepth){
		    searchdata->seldepth=ply+tt_depth;
		}
		goto hist_update;
	    }
	}
    }
    
    
    


    /*****************************************************************************
     *
     *  Perform the null move here.  There are certain cases when null move
     *  is not done.  
     *  1.  When the previous move is a null move.
     *  2.  At the frontier (depth == 1)
     *  3.  At a PV node.
     *  4.  If side to move is in check.
     *  5.  If the material score + pawn value is still below beta.
     *  6.  If we are being mated at next ply.
     *  7.  If hash table indicate the real score is below beta (UPPERBOUND).
     *  8.  If side to move has less than or equal to a bishop in value.
     *  9.  If RootDepth <= 3.  This allows us to find mate-in 2 problems quickly.
     *  10. We are looking for a null threat.
     *
     *****************************************************************************/

    ASSERT(ply>=1);
    g0=searchdata->moveseq->moves[ply-1];
    
    /* Static nullmove pruning */
    if(savenode != PV && 
       depth <= 3 && 
       !MATESCORE(beta) && 
       !board->in_check && 
       //       local_eval > beta+ RazorMargins[depth]&& 
       local_eval>beta+3*evals.ValueP &&
       searchdata->moveseq->moves[ply-1]!=NULLMOVE){
	//	best=local_eval-RazorMargins[depth];
	best=local_eval-3*evals.ValueP;
	
	/* Specify reason */
	/* Statistics */
	*best_move_out=NULLMOVE;
	goto nomove;
    }


    // a la Stockfish!
    R=depth>=5?4:3;
    if(local_eval>beta+2*evals.ValueP){
        R++;
    }
    //    R=3;
    int donenull=false;
    threat_move=NOMOVE;
    move_connected=false;
    null_threat_extension=false;
    if (search.UseNull && exclude_move==NOMOVE && g0 != NULLMOVE  &&  
	depth > 1 && savenode != PV &&  
	!board->in_check && local_eval+evals.ValueP >= beta 
	&& beta > -MATE+(ply+1) && donull && donull_in &&
	board->pmaterial[side] > evals.ValueB){
	donenull=true;
	    NullMoveMakeEx(board,searchdata,ply,undo);
	    nullscore = -Search (board, 
				 searchparams, 
				 searchdata, 
				 searchstats,
				 ply+1, 
				 depth-R, 
				 -beta, 
				 -beta+1, 
				 (savenode == CUT) ? ALL : CUT,  //nodetype
				 ///				 ALL, 
				 //CUT,
				 &best_move,
				 NOMOVE, /* exclude_move */
				 true,   /* donull */
				 pv);
	    ASSERT(MoveSeqValidate(board,pv));
	    if(nullscore<=alpha ){
		threat_move=best_move;
		move_connected=(threat_move!=NOMOVE && MoveConnected(g0,threat_move));
	    }
	    if(nullscore<=alpha && ply>=1 && searchdata->reduction[ply-1]>0 && depth<5){
		if(MATESCORE(nullscore) || move_connected){
		    null_threat_extension=true;
		    searchstats->NullFailLowCnt++;
		}
	    }

	    NullMoveUnMakeEx(board,searchdata,undo);
	    if (savenode!=PV && nullscore >= beta){
		if(depth<6 || !search.UseNullVer){
		    searchstats->NullCutCnt++;
		    best=nullscore /* beta*/;
		    *best_move_out=NULLMOVE;
		    reason=REASON_NULL;
		    goto nomove;
		}else{ /* verification */
		    int nullscore_ver;
		    SearchDataSave(searchdata,ply,searchdatasave);
		    nullscore_ver=Search (board, 
					  searchparams, 
					  searchdata, 
					  searchstats,
					  ply, 
					  depth-5,  
					  beta-1, 
					  beta,
					  savenode,
					  //					  	  nodetype, 
					  //					  CUT,
					  &best_move,
					  NOMOVE, /*exclude_move*/
					  false,  /*donull*/
					  pv);
		    SearchDataRestore(searchdata,ply,searchdatasave);
		    ASSERT(MoveSeqValidate(board,pv));

		    if(nullscore_ver>=beta){
			searchstats->NullCutCnt++;
			*best_move_out=NULLMOVE;
			best=nullscore /* beta */;
			reason=REASON_NULL_VER;
			goto nomove; 
		    }
		}
	    }
	}

    int threshold=beta - RazorMargins[depth];
    if(search.Razoring && savenode != PV && 
       depth <= 3 && 
       !MATESCORE(beta) && 
       !board->in_check && 
       local_eval < threshold && 
       searchdata->moveseq->moves[ply-1]!=NULLMOVE
        ){
    	score=Quiesce (board, searchdata, searchstats, ply, savenode, alpha, beta, 0 /*depth*/, &best_move,pv); 
    	if(score <= alpha /*|| depth==1*/){
    	    best=score;
    	    *best_move_out=best_move;
    	    searchstats->RazrCutCnt++;
	    reason=REASON_RAZORING;
    	    goto nomove;
    	}
    }

    // IID 
    if(search.UseIID && 
       exclude_move==NOMOVE && 
       search.UseTT &&  
       depth>=search.IIDDepth && 
       !board->in_check  && 
       /* IID is only a good idea is there is a chance we fail high.
	  Otherwise we just lose time. */
       local_eval > beta -search.IIDMargin && 
       tt_move==NOMOVE){
	searchstats->IIDCnt++;
	SearchDataSave(searchdata,ply,searchdatasave);
	Search(board,
	       searchparams,
	       searchdata,
	       searchstats,
	       ply,
	       depth/2,
	       alpha,
	       beta,
	       savenode,
	       &best_move,
	       exclude_move, /* exclude_move */
	       donull_in,    /* donull */
	       pv);
	SearchDataRestore(searchdata,ply,searchdatasave);
	// best_move can be a NULLMOVE

	if(best_move==NULLMOVE){
	    best_move=NOMOVE;
	}

	searchdata->Hashmv[ply]=best_move;
	
    }

    // singular extension

    /* 
     * Unfortunately IID and SE create search instability for deep endgames due to trampling on
     * the hash table. The restriction on RootDepth is an attempt to control tt trashing.
     */

    singular_move=false;

    if(search.UseSE && search.UseTT && exclude_move==NOMOVE){
	if(tt_rc 
	   && tt_move!=NOMOVE 
	   && tt_depth>=depth-3 
	   && searchdata->RootDepth<=25 
	   /*&& abs(ttscore)<=1200 */
	   && (ttflag & (TTABLE_LOWERBOUND|TTABLE_EXACTSCORE)) 
	   && depth>=search.SEDepth 
	   &&  searchdata->singular[ply]<=2)
{
	int singularvalue;
	int bound;
	bound=ttscore-32;
	SearchDataSave(searchdata,ply,searchdatasave);
	searchstats->SESearchCnt++;
	singularvalue=Search(board,
			     searchparams,
			     searchdata,
			     searchstats,
			     ply,
			     depth/2,
			     bound-1,
			     bound,
			     savenode,
			     &best_move,
			     tt_move,
			     donull_in,
			     pv);
	SearchDataRestore(searchdata,ply,searchdatasave);
	if(singularvalue<bound){
	    searchstats->SEExtCnt++;
	    singular_move=true;
	}
	}
    }
    
    firstmove = true;
    best = -INFIN;

    while(true){
	if(board->in_check){
	    ret=PhasePick1(board,searchdata,pickstate,&p,ply,depth);
	}else{
	    ret=PhasePick(board,searchdata,pickstate,&p,ply,depth);
	}
	if(!ret){
	    break;
	}
	/* for debugging */
#ifdef DEBUG
	int swap;
	swap=SwapOff(board,p->move);
#endif 


	if((p->move&MOVEMASK)==(exclude_move&MOVEMASK)){
	    continue;
	}
	
	move_class=MoveClassifier(board,pickstate,p);
	move_avoid_threat=threat_move && MoveAvoidThreat(board,threat_move,p->move);

	ASSERT(move_class==MoveClassifierAlt(board,p));
	
	// TODO Take ep into account
	/*	fdel=evals.Value[board->cboard[TOSQ(p->move)]];*/
	fdel=MoveGain(board,p->move);


	ext=Extension(board,
		      searchparams,
		      searchdata,
		      searchstats,
		      nodetype,
		      ply,
		      depth,
		      move_class,
		      p,
		      &dangerous);


	/* At one time  the material condition fixed
	   2k5/8/Pp1K4/8/7B/8/P7/8 w - - 0 1 bm a4; id "Fine 149 draw";
	   This is not true anymore.
	*/
	/* The condition movecount>=1 has the side effect that
	   at least one legal move will be tried, unless there is none.
	   So stalemate detection is correct.
	*/
	
	/* This should theoretically have an effect, but it doesn't...
	   dangerous=(dangerous || ((p->move & MOVEMASK)==(searchdata->Hashmv[ply] & MOVEMASK)));
	*/

	if(savenode!=PV 
	   && movecount>=1
	   && !board->in_check
	   && search.UseFut 
	   && !move_avoid_threat 
	   && Material[board->material_index].recog!=MATERIAL_KBPK
	   && best>=-MATE+256
	   ){
	    if(depth<=4 && 
	       local_eval+fdel+search.FutMargins[depth] <= alpha  && 
	       !dangerous  &&
	       !MoveForwardCheck(board,p->move)
	       ){
		searchstats->FutlCutCnt++;
		best=MAX(best,local_eval+fdel+search.FutMargins[depth]);
		continue;
	    }else if(searchdata->moveseq->moves[ply-1]!=NULLMOVE && 
		     (movecount+1)>=FutilityMoveCount(savenode,depth) && 
		     ((pickstate->phase==PICKREST)|| (pickstate->phase==PICKBADCAPT)) &&
		     !dangerous  &&
		     !MoveForwardCheck(board,p->move)
		     ){
		searchstats->LMPCnt++;
		continue;
		/* See pruning (Joona Kiiski) */
	    }else if(
		     depth<=search.SeePruneDepth &&
		     (pickstate->phase==PICKBADCAPT || 
		      (pickstate->phase==PICKREST &&
		       SwapOffSignEx(board,p->move,0,false)<0))){
		searchstats->SEEPruneCnt++;
		continue;
	    }
	}
	//	if(depth<=3 && MoveFork(board,p->move) && SwapOff(board,p->move)<0){
	//	    searchstats->count[0]++;
	//	    BoardShow(board);
	//	    printf("movecount=%d move_avoid_threat=%d move=%s\n",movecount,move_avoid_threat,AlgbrMove(board,p->move));
	//	}

	MoveMakeEx (board, searchdata, ply,  &p->move, undo);

	if(board->xin_check){
	    MoveUnMakeEx (board, searchdata, undo);
	    continue;
	}
	/* Moves of negative SEE have already been pruned below SeePruneDepth */
	ASSERT(swap==fdel+SwapOffEx(board,p->move,true));
	if(board->in_check && pickstate->phase!=PICKBADCAPT &&
	   (depth<=search.SeePruneDepth || 
	    pickstate->phase==PICKCAPT ||
	    SwapOffSignEx(board,p->move,-fdel,true)>=-fdel)){
	    searchstats->ChkExtCnt++;
	    ext=1;
	}

	if (savenode != PV){
	    nodetype = (savenode == CUT) ? ALL : CUT;
	}else if(firstmove){
	    nodetype = PV;
	}else{
	    nodetype = CUT;
	}
	if((p->move & MOVEMASK)==(searchdata->Hashmv[ply] & MOVEMASK) && singular_move){
	    searchdata->singular[ply]=searchdata->singular[ply-1]+1;
	    ext=1;
	    dangerous=true;
	}else{
	    /********************************************************
	     * Null threat extension by Lucas Braesch
	     * So far it does not work but we leave it 
	     * here for further reference.
	     *
	     * TODO: Move this into Extension().
	     *******************************************************/
	    if(null_threat_extension && move_avoid_threat && ext==0){
		searchstats->NullThreatExtension++;
		ext+=1;
	    }
	}
	if(dangerous){
	    searchstats->DangerousNodeCnt++;
	}

	movecount++;
	moves_played->moves[moves_played->gencnt++].move=p->move;


	if (firstmove){
	    firstmove = false;
	    ASSERT(search.UseTT || (alpha==savealpha));
	    score = -Search (board, 
			     searchparams, 
			     searchdata, 
			     searchstats,
			     ply+1, 
			     depth-1+ext, 
	
		     -beta, 
			     -alpha, 
			     nodetype, 
			     &best_move,
			     NOMOVE, /* exclude_move */
			     donull_in,
			     pv);

	    ASSERT(MoveSeqValidate(board,pv));
	} else {  /* Zero window search for rest of moves */


	    alpha = MAX (best, alpha);                /* fail-soft condition */
	    doLMR=search.UseLMR &&  !dangerous && !(move_class&CLASSCAPTURE) && !move_avoid_threat;
	    /* First try to dismiss this node at reduced depth
	     */
	    searchdata->reduction[ply]=LMRReduction(savenode,depth,movecount);
	    doLMR=doLMR && (searchdata->reduction[ply]>=1);
	    //	    if(doLMR && savenode==CUT){
	    //		searchdata->reduction[ply]+=1;
	    //	    }
	    if(doLMR){
		searchstats->LMRRedCnt++;
		score = -Search (board, 
				    searchparams, 
				    searchdata, 
				    searchstats,
				    ply+1, 
				    depth-1-searchdata->reduction[ply], 
				    -alpha-1, 
				    -alpha, 
				    //				    CUT, /* nodetype */
				    nodetype,
				    &best_move,
				 NOMOVE,    // exclude move
				    donull_in,
				    pv);
	    }
	    if(!doLMR || (doLMR && score > alpha)){
		/* If we raise alpha do ordinary PVS search
		 */
		searchdata->reduction[ply]=0;
		if(doLMR){
		    searchstats->LMRRedCnt--;
		    searchstats->LMRFailHighCnt++;
		}
		score=-SearchPVS(board, 
				 searchparams, 
				 searchdata, 
				 searchstats,
				 ply+1, 
				 depth-1+ext, 
				 -beta, 
				 -alpha, 
				 /* if doLMR then the move failed high
				    so we expect to fail low 
				    in the child */
				 //				 doLMR?ALL:nodetype, 
				 nodetype,
				 &best_move,
				 donull_in,
				 pv);

		ASSERT(search.UseTTinPV|| MATESCORE(score)|| score==DRAWSCORE || score<=alpha || score>=beta || beta<=alpha+1 || pv->gencnt>=depth-1);
	    }
	    
	}
	
	MoveUnMakeEx(board,searchdata,undo);
	if (score > best){
	    ASSERT(score<=alpha || searchdata->reduction[ply]==0);
	    best = score;
	    pbest_move = p->move;
	    if(score<=alpha && ply==1){
		/* To have a ponder move even if we fail high at root */
		pv_out->moves[0]=p->move;
		pv_out->gencnt=1;
	    }
	    if (best >= beta){
		searchstats->BetaCutCnt++;
		searchstats->BetaCutMoveCnt+=movecount;
		reason=REASON_BETA_CUTOFF;
		goto done;
	    }
	    if(best>alpha){
		MoveSeqPrependMove(pv_out,pv,p->move);
		ASSERT(search.UseTTinPV|| MATESCORE(best)|| best==DRAWSCORE || best<=savealpha || best>=beta || beta<=savealpha+1 || pv_out->gencnt>=savedepth);
	    }
	}

	if(searchparams->listen && InputLook()){
	    SearchParseInput(board,searchparams,searchdata,searchstats);
	}
	
	if(!searchparams->infinite && (searchstats->NodeCnt & TIMECHECK)==0){
	    SearchCheckTime(searchparams,searchdata,searchstats);
	}

	/* Mate distance pruning. With the current search this 
	   is not very important. 
	*/
	if (search.UseMateDistancePruning && (MATE+1 == best+(ply+1))){
	    reason=REASON_MATE_DISTANCE_PRUNING;
	    goto done;
	}
    }

#ifdef DEBUG
    // for assertion below
    ret=BoardState(board_copy);
#endif 

    if(movecount==0){
	if(exclude_move!=NOMOVE){
	    best=savealpha;
	    reason=REASON_EXCLMOVE_NO_LEGAL;
	    goto nomove;
	}else{
	    if(board->in_check){
		best=-MATE+(ply+1)-2;
		ASSERT((side==white && ret==BOARD_BLACK_WINS)||(side==black && ret==BOARD_WHITE_WINS));
		reason=REASON_MATE;
		goto nomove;
	    }else{
		/* See above comment on futility pruning */
		best=DRAWSCORE;
		reason=REASON_STALEMATE;
		goto nomove;
	    }
	}
    }

    /*****************************************************************************
     *
     *  Out of main search loop.
     *
     *****************************************************************************/
 done:

    /* clean this up! */
    if(exclude_move!=NOMOVE){
	reason=REASON_EXCLMOVE_NORMAL;
	goto nomove;
    }

    /*    if(savenode==CUT){
	if(best>savealpha){
	    searchstats->count[0]++;
	}else{
	    searchstats->count[1]++;
	}
	}*/

    /*  Save a cutoff move inside the transposition table or else preserve the hash move  */


    if (search.UseTT){
	TTablePut (TTable, 
		   board, 
		   depth, 
		   ply, 
		   savealpha, 
		   beta, 
		   move_connected,
		   savenode,
		   best, 
		   (best>savealpha)?pbest_move:searchdata->Hashmv[ply]); 
    }


    /*  Don't store captures as killers as they are tried before killers */


    if (!(pbest_move & (CAPTURE | PROMOTION)) && best > savealpha){
	if (searchdata->killer1[ply] == 0){
	    searchdata->killer1[ply] = pbest_move & MOVEMASK;
	    ASSERT(board->cboard[TOSQ(searchdata->killer1[ply])]==0 || (searchdata->killer1[ply] & CASTLING));
	} else if ((pbest_move & MOVEMASK) != searchdata->killer1[ply]){
	    searchdata->killer2[ply] = pbest_move & MOVEMASK;
	    ASSERT(board->cboard[TOSQ(searchdata->killer2[ply])]==0 || (searchdata->killer2[ply] & CASTLING)) ;
	}
    }

    ASSERT(MoveIsPseudoLegal(board,pbest_move));
    *best_move_out=pbest_move;


 hist_update:
    /*  Update history  */
    if (best > savealpha && search.UseHistory){
	HistoryGood(searchdata->history,board,pbest_move,depth);
    }



 nomove:
    
    ASSERT(search.UseTTinPV|| MATESCORE(best)|| best==DRAWSCORE || best<=savealpha || best>=beta || beta<=savealpha+1 || pv_out->gencnt>=savedepth);
    //    ASSERT(best>=-MATE-1);  // this can legitemately fail
    ASSERT(best<=MATE+1);

    if(search.DumpTree){
	SearchDumpLine(board,searchparams,searchdata,searchstats,ply,savedepth,savealpha,savebeta,best,*best_move_out, savedumpid,reason);
    }

    
    return (best);
}

void SearchDumpLine(board_t *board, 
		    searchparams_t *searchparams,
		    searchdata_t *searchdata,
		    searchstats_t *searchstats,
		    int ply,
		    int depth,
		    int alpha,
		    int beta,
		    int best,
		    int best_move_out,
		    int dumpid,
		    int reason){
    char pv[MAXPLYDEPTH*(SANSZ+1)+1];
    char LANmv[SANSZ];    MoveToLAN(board,best_move_out,LANmv);
    MoveSeqToSAN(searchdata->RootBoard,searchdata->moveseq,pv);
    LogString(LogDump,"%8d (%8d) ["U64_FORMAT"] p:%2d d:%2d a:%4d b:%4d s:%5d [%3s]     %s (%s)    \n",
	      dumpid, 
	      searchdata->DumpId-dumpid,
	      board->HashKey,
	      ply,
	      depth,	      
	      alpha,
	      beta,
	      best,
	      ReasonAsci[reason],
	      pv,
	      LANmv);
}
		    

void ShowLineUci(board_t *board, 
	    searchparams_t *searchparams, 
	    searchdata_t *searchdata, 
	    searchstats_t *searchstats,
	    int c){
    char pv[MAXPLYDEPTH*(SANSZ+1)+1];
    char LANmv[SANSZ];
    char cp[20];
    int nodecnt;
    int nps;
    int score;
    // TODO: Hashful.
    ASSERT(MoveSeqValidate(board,searchstats->RootPVSeq));
    nodecnt=searchstats->NodeCnt+searchstats->QuiesCnt;
    searchstats->ElapsedTime=TimerElapsed(searchdata->timer);
    nps=((int)nodecnt/searchstats->ElapsedTime);
    score=(c==SCORE_PV)?searchstats->RootPVScore:searchdata->RootScore;
    if(!MATESCORE(score)){
	snprintf(cp,sizeof(cp),"cp %d",score);
    }else if(score>=0){
	ASSERT(score%2==1);
	snprintf(cp,sizeof(cp),"mate %d",(MATE-score)/2+1);
    }else if(score<=0){
	ASSERT(score%2==0);
	snprintf(cp,sizeof(cp),"mate -%d",(MATE-(-score))/2+1);
    }
    cp[sizeof(cp)-1]='\0';
    if(c==SCORE_FAIL_LOW){
	MoveToLAN(board,searchstats->RootPVSeq->moves[0],LANmv);
	// Under WIN32 it is critically important to use a 64 bit wide format
	// for a 64 bit quantity.
	Output("info depth %d seldepth %d time %d nodes %d nps %d tbhits "S64_FORMAT" score %s upperbound pv %s\n",
	       searchdata->RootDepth, 
	       searchdata->seldepth,
	       (int)(1000*searchstats->ElapsedTime),
	       nodecnt,
	       nps,
	       GTB->tbhits,
	       cp,
	       LANmv);
    }else if(c==SCORE_FAIL_HIGH){
	MoveToLAN(board,searchstats->RootPVSeq->moves[0],pv);
	Output("info depth %d seldepth %d time %d nodes %d nps %d tbhits "S64_FORMAT" score %s lowerbound pv %s\n",
	       searchdata->RootDepth, 
	       searchdata->seldepth,
	       (int)(1000*searchstats->ElapsedTime),
	       nodecnt,
	       nps,
	       GTB->tbhits,
	       cp,
	       pv);
    }else{
	MoveSeqToLAN(board,searchstats->RootPVSeq,pv);
	Output("info depth %d seldepth %d time %d nodes %d nps %d tbhits "S64_FORMAT" score %s pv %s\n",
	       searchdata->RootDepth, 
	       searchdata->seldepth,
	       (int)(1000*searchstats->ElapsedTime),
	       nodecnt,
	       nps,
	       GTB->tbhits,
	       cp,
	       pv);
    }
	   
		 
}


void ShowLine (board_t *board, 
	       searchparams_t *searchparams, 
	       searchdata_t *searchdata, 
	       searchstats_t *searchstats,
	       int c)
/*****************************************************************************
 *
 *  Print out the latest PV found during the search.
 *
 *****************************************************************************/
{
    int score, post_score;
    char SANmv[SANSZ];
    char pv[MAXPLYDEPTH*(SANSZ+1)+1];
    char *move2;


    if(searchparams->protocol==PROTOCOL_UCI){
	ShowLineUci(board, 
		    searchparams, 
		    searchdata, 
		    searchstats,
		    c);
	return;
    }

    if (!searchparams->post){
	return;
    }

    searchstats->ElapsedTime = TimerElapsed(searchdata->timer);
    MoveToSAN (board, searchstats->RootPV, SANmv);

    if(c==SCORE_PV){
	score=(int)searchstats->RootPVScore;
    }else{
	score=(int)searchdata->RootScore;
    }

    post_score=score;
    if(searchparams->ponder) post_score=-post_score;

        Output ("%d %d %d %d ", 
    	    searchdata->RootDepth, 
    	    post_score, 
    	    (int)(100*searchstats->ElapsedTime), 
    	    searchstats->NodeCnt+searchstats->QuiesCnt);
	 

    if (c == SCORE_FAIL_LOW){
	if(searchparams->ponder){
	    Output (" (%s?)\n", SANmv);
	}else{
	    Output (" %s?\n", SANmv);
	}
	
	return;
    } else if (c == SCORE_FAIL_HIGH){

	if(searchparams->ponder){
	    Output (" (%s!)\n", SANmv);
	}else{
	    Output (" %s!\n", SANmv);
	}
	return;
    }

    if(searchparams->ponder){
	Output (" (%s)", SANmv);
    }else{
	Output(" %s", SANmv);
    }
    


    MoveSeqToSAN(board,searchstats->RootPVSeq,pv);
    move2=strchr(pv,' ');
    if(move2){
	Output("%s",move2);
    }

    Output ("\n");
}

