/* GNU Chess 5.0 - book.h - book symbolic definitions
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

// book.h

#ifndef BOOK_H
#define BOOK_H

// includes

#include "stdio.h"
#include "GCint.h"
#include "board.h"
#include "movelist.h"


/* Book types */

#define BOOK_UNKNOWN     0
#define BOOK_POLYGLOT    2
#define BOOK_INVALID     3

// types

typedef struct {
    int type;
    FILE *pg_file;
    const char *filename;
} book_t;


// variables

extern book_t Book[1];

// functions

void  BookInit(book_t *book);
void BookSetFile(book_t *book, const char *filename);
void BookQuery (book_t *book,board_t *board,movelist_t *movelist);

#endif 


