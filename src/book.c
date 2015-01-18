/* GNU Chess 5.0 - book.c - book code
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
     lukas@debian.org
*/

// includes

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include <time.h>

#include "util.h"
#include "pgn.h"
#include "book.h"
#include "move.h"
#include "pgn.h"
#include "genmove.h"
#include "polyglot.h"
#include "option.h"
#include "square.h"
#include "log.h"
#include "pgheader.h"



typedef unsigned char buf_t[2+2+2+8+4];


book_t Book[1];


void BookInit(book_t *book){
    book->type=BOOK_UNKNOWN;
    book->pg_file=NULL;
    book->filename=NULL;
}

void BookClear(book_t *book){
  if(book->pg_file){
      fclose(book->pg_file);
  }
  BookInit(book);
}


void BookSetFile(book_t *book, const char *filename){
  BookClear(book);
  my_string_set(&book->filename,filename);
}


/*
 * Return values are defined in book.h
 * NOTE: This function now returns BOOK_SUCCESS on
 * success, which is 0. So all the possible callers
 * should adjust to this. (At present it is only called
 * in iterate.c.) It used to return 1 on success before.
 */


void BookQuery(book_t *book, board_t *board, movelist_t *movelist){

    int i,j,mcnt;
    leaf pref[MAXMOVES];

    movelist->gencnt=0;

    if(book->type==BOOK_INVALID){
	return;
    }

    if(book->type==BOOK_POLYGLOT){
	PolyglotBookQuery(book, board, movelist);
	return;
    }

    if(book->type==BOOK_UNKNOWN){
	if(PolyglotBookValidate(book)){
	    Log("Using a polyglot book...\n");
	    book->type=BOOK_POLYGLOT;
	    PolyglotBookQuery(book, board, movelist);
	    return;
	}else{
	    book->type=BOOK_INVALID;
	    OutputConsole("Unable to find a polyglot book...\n");
	    return;
	}

    }

}
