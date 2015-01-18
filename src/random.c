#include <stdlib.h>
#include "GCint.h"

uint64_t _Random;

void RandomInit(void){
    _Random=(((uint64_t)rand())<<32) | rand();
}
