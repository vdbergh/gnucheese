/* GNU Chess 5.0 - test.c - testing code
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
#include <sys/time.h>

#include "util.h"
#include "epd.h"
#include "movelist.h"
#include "searchdata.h"
#include "searchstats.h"
#include "genmove.h"
#include "eval.h"
#include "search.h"

void TestMoveGenSpeed (void)
/**************************************************************************
 *
 *   This routine benchmarks the speed of the bitmap move generation.
 *   The test case is BK.epd, the 24 positions from the Brat-Kopec test
 *   suite.
 *
 **************************************************************************/
{
   unsigned long i;
   struct timeval t1, t2;
   double et;
   short side, xside;
   movelist_t movelist[1];
   epd_iter_t epd_iter[1];
   epd_t epd[1];
   long unsigned int GenCnt=0;
   et = 0;
   EPDIterInit(epd_iter);
   EPDIterStart(epd_iter,"wac.epd");
   while (EPDIterNext(epd_iter,epd))
   {
      gettimeofday (&t1, NULL);
      side = epd->board->side;
      xside = 1^side;
      for (i = 0; i < 2000000; i++)
      {
	 GenMoves (epd->board,movelist);
	 GenCnt+=movelist->gencnt;
      }
      gettimeofday (&t2, NULL);
      et += (t2.tv_sec - t1.tv_sec) + (t2.tv_usec - t1.tv_usec) / 1e6;
      Output ("Time = %f\n", et);
   }
   Output ("No. of moves generated = %lu\n", GenCnt);
   Output ("Time taken = %f secs\n", et);
   if (et > 0)
      Output ("Rate = %f moves/sec.\n", GenCnt / et);
}



void TestNonCaptureGenSpeed (void)
/**************************************************************************
 *
 *   This routine benchmarks the speed of the bitmap move generation
 *   for non capturing moves.
 *   The test case is BK.epd, the 24 positions from the Brat-Kopec test
 *   suite.
 *
 **************************************************************************/
{
   unsigned long i;
   struct timeval t1, t2;
   double et;
   movelist_t movelist[1];
   epd_iter_t epd_iter[1];
   epd_t epd[1];
   long unsigned int GenCnt=0;
   
   et = 0;
   EPDIterInit(epd_iter);
   EPDIterStart(epd_iter,"wac.epd");

   while (EPDIterNext(epd_iter,epd))
   {
      gettimeofday (&t1, NULL);
      for (i = 0; i < 100000; i++)
      {
         GenPseudoNonCaptures (epd->board,movelist);
	 GenCnt+=movelist->gencnt;
      }
      gettimeofday (&t2, NULL);
      et += (t2.tv_sec - t1.tv_sec) + (t2.tv_usec - t1.tv_usec) / 1e6;
      Output ("Time = %f\n", et);
   }
   Output ("No. of moves generated = %lu\n", GenCnt);
   Output ("Time taken = %f\n", et);
   if (et > 0)
      Output ("Rate = %f\n", GenCnt / et);  
}


void TestCaptureGenSpeed (void)
/**************************************************************************
 *
 *   This routine benchmarks the speed of the bitmap move generation
 *   for captures.
 *   The test case is BK.epd, the 24 positions from the Brat-Kopec test
 *   suite.
 *
 **************************************************************************/
{
   unsigned long i;
   struct timeval t1, t2;
   double et;
   movelist_t movelist[1];
   epd_iter_t epd_iter[1];
   epd_t epd[1];
   long unsigned int GenCnt=0;
   EPDIterInit(epd_iter);
   EPDIterStart(epd_iter,"wac.epd");

   et = 0;
   while (EPDIterNext(epd_iter,epd))
   {
      gettimeofday (&t1, NULL);
      for (i = 0; i < 200000; i++)
      {
	         GenPseudoCaptures (epd->board,movelist);
		 GenCnt+=movelist->gencnt;
      }
      gettimeofday (&t2, NULL);
      et += (t2.tv_sec - t1.tv_sec) + (t2.tv_usec - t1.tv_usec) / 1e6;
      Output ("Time = %f\n", et);
   }
   Output ("No. of moves generated = %lu\n", GenCnt);
   Output ("Time taken = %f\n", et);
   if (et > 0)
      Output ("Rate = %f\n", GenCnt / et);  
}


void TestMoveList (void)
/****************************************************************************
 *  
 *  This routine reads in a *.epd file (EPD notation) and prints the legal
 *  moves for that position.  
 *
 ****************************************************************************/
{
  movelist_t movelist[1];
  long unsigned int GenCnt=0;
  epd_iter_t epd_iter[1];
  epd_t epd[1];
  EPDIterInit(epd_iter);
  EPDIterStart(epd_iter,"wac.epd");

  while (EPDIterNext(epd_iter,epd)) {
    BoardShow (epd->board); 
    GenMoves (epd->board,movelist);
    MoveListShow (epd->board,movelist); 
    GenCnt+=movelist->gencnt;
    Output ("No. of moves generated = %lu\n\n", GenCnt);
  }
}


void TestNonCaptureList (void)
/****************************************************************************
 *  
 *  This routine reads in a *.epd file (EPD notation) and prints the 
 *  non-capturing moves for that position.  
 *
 ****************************************************************************/
{
  movelist_t movelist[1];
  epd_iter_t epd_iter[1];
  epd_t epd[1];
  unsigned long GenCnt=0;
  EPDIterInit(epd_iter);
  EPDIterStart(epd_iter,"wac.epd");
  while (EPDIterNext(epd_iter,epd)) {
      BoardShow (epd->board); 
      GenPseudoNonCaptures (epd->board,movelist);
      MoveListFilter (epd->board,movelist);
      GenCnt+=movelist->gencnt;
      MoveListShow (epd->board,movelist); 
      Output ("No. of moves generated = %lu\n\n", GenCnt);
   }
}


void TestCaptureList (void)
/****************************************************************************
 *  
 *  This routine reads in a *.epd file (EPD notation) and prints the capture
 *  moves for that position.  
 *
 ****************************************************************************/
{
  movelist_t movelist[1];
  epd_iter_t epd_iter[1];
  epd_t epd[1];
  unsigned long GenCnt=0;
  EPDIterInit(epd_iter);
  EPDIterStart(epd_iter,"wac.epd");
  while (EPDIterNext(epd_iter,epd))
   {
      BoardShow (epd->board); 
      GenPseudoCaptures (epd->board,movelist);
      MoveListFilter (epd->board,movelist);
      MoveListShow (epd->board,movelist); 
      GenCnt+=movelist->gencnt;
      Output ("No. of moves generated = %lu\n\n", GenCnt);
   }
}


#define NEVALS 30000

void TestEvalSpeed (void)
/***************************************************************************
 *
 *  This routine reads in the BK.epd and test the speed of the 
 *  evaluation routines.
 *
 ***************************************************************************/
{
   unsigned long i;
   struct timeval t1, t2;
   double et;
   searchdata_t searchdata[1];
   searchstats_t searchstats[1];
   evaldata_t evaldata[1];
   epd_iter_t epd_iter[1];
   epd_t epd[1];
   et = 0;
   EPDIterInit(epd_iter);
   EPDIterStart(epd_iter,"wac.epd");
   SearchStatsInit(searchstats);
   while (EPDIterNext(epd_iter,epd))  
   {
     SearchDataInit(searchdata);
      gettimeofday (&t1, NULL);
      for (i = 0; i < NEVALS; i++)
      {
	(void) Evaluate (epd->board, 
			 searchdata, 
			 searchstats,
			 evaldata,
			 PV,
			 -INFIN, 
			 INFIN);
      }
      gettimeofday (&t2, NULL);
      et += (t2.tv_sec - t1.tv_sec) + (t2.tv_usec - t1.tv_usec)/1e6;
      Output ("Time = %f\n", et);
   }
   Output ("No. of positions evaluated = %lu\n", searchstats->EvalCnt);
   Output ("Time taken = %f\n", et);
   if (et > 0)
      Output ("Rate = %f\n", searchstats->EvalCnt / et);  
}



void TestEval (void)
/**************************************************************************
 *
 *  To test the evaluation routines,  read from the BK.epd test file.
 *  Print out the score.  This can be improved by being more verbose
 *  and printing out salient features of the board, e.g. King safety,
 *  double bishops, rook on seventh rank, weak pawns, doubled pawns,
 *  bad bishops, passwd pawns, etc etc.
 *
 ***************************************************************************/
{
   int score;
   searchdata_t searchdata[1];
   searchstats_t searchstats[1];
   evaldata_t evaldata[1];
   epd_iter_t epd_iter[1];
   epd_t epd[1];
   EPDIterInit(epd_iter);
   EPDIterStart(epd_iter,"wac.epd");
   while (EPDIterNext(epd_iter,epd))
   {
      BoardShow (epd->board);
      SearchDataInit(searchdata);
      SearchStatsInit(searchstats);
      score = Evaluate (epd->board,
			searchdata, 
			searchstats,
			evaldata,
			PV,
			-INFIN, 
			INFIN);
      Output (epd->board->side == white ? "W : " : "B : ");
      Output ("score = %d\n\n", score);
   }
}

