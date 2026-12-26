#ifndef RANDOM_H
#define RANDOM_H

// variables

extern uint64_t _Random;


// macros

#define RANDOMMAGIC ULL(0x0101010101010101)
#define RANDOM(hash) ((( (hash) ^ _Random) * RANDOMMAGIC)>>56)

// functions

void RandomInit(void);
uint64_t RandomUniform(uint64_t n);

#endif
