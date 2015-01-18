#include <string.h>

#include "search.h"
#include "util.h"
#include "searchdata.h"
#include "board.h"
#include "history.h"

void SearchDataInit(searchdata_t *searchdata){
    SearchDataInitSafe(searchdata, History);
}

void SearchDataInitSafe(searchdata_t *searchdata, history_t *history){
    memset(searchdata,0,sizeof(searchdata_t));
    searchdata->history=history;
    HistoryInit(history);
}

void SearchDataSave(searchdata_t *searchdata, int ply, searchdatasave_t *s){
    s->Hashmv=searchdata->Hashmv[ply];
    s->reduction=searchdata->reduction[ply];
    s->nodetype=searchdata->nodetype[ply];
    s->singular=searchdata->singular[ply];
}

void SearchDataRestore(searchdata_t *searchdata, int ply, searchdatasave_t *s){
    searchdata->Hashmv[ply]=s->Hashmv;
    searchdata->reduction[ply]=s->reduction;
    searchdata->nodetype[ply]=s->nodetype;
    searchdata->singular[ply]=s->singular;
}

int SearchDataValidateNodetype(int ply, uint8_t* nodetype){
    int i;
    int last_node=PV;
    int current_node;
    for(i=0;i<=ply-1;i++){
	current_node=nodetype[i];
	if(i==0){
	    if(current_node!=PV){
		return false;
	    }
	}
	switch(last_node){
	case CUT:
	    if(current_node!=ALL){
		return false;
	    }
	    break;
	case ALL:
	    if(current_node!=CUT){
		return false;
	    }
	    break;
	case PV:
	    if(current_node!=CUT && current_node!=PV){
		return false;
	    }
	    break;
	default:
	    return false;
	}
	last_node=current_node;
    }
    return true;
}
