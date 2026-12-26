#include <stdlib.h>
#include <time.h>
#ifdef _WIN32
#include <windows.h>
#else
#include <sys/time.h>
#include <unistd.h>
#endif
#include "GCint.h"
#include "random.h"

uint64_t _Random;

/* xoshiro256** by David Blackman and Sebastiano Vigna (public domain),
   seeded with splitmix64. We do not use rand() since on some platforms
   it returns only 15 bits and it may have a very short period. */

static uint64_t state[4];

static uint64_t rotl(uint64_t x, int k){
    return (x<<k) | (x>>(64-k));
}

static uint64_t splitmix64(uint64_t *x){
    uint64_t z=(*x+=0x9E3779B97F4A7C15ULL);
    z=(z^(z>>30))*0xBF58476D1CE4E5B9ULL;
    z=(z^(z>>27))*0x94D049BB133111EBULL;
    return z^(z>>31);
}

/* Mix in the process id and a high resolution clock so that programs
   started at the same time get different seeds. */
static uint64_t RandomSeed(void){
    uint64_t seed=(uint64_t)time(NULL);
#ifdef _WIN32
    LARGE_INTEGER counter;
    QueryPerformanceCounter(&counter);
    seed=splitmix64(&seed)^(uint64_t)counter.QuadPart;
    seed=splitmix64(&seed)^(uint64_t)GetCurrentProcessId();
#else
    struct timeval tv;
    gettimeofday(&tv,NULL);
    seed=splitmix64(&seed)^(uint64_t)tv.tv_usec;
    seed=splitmix64(&seed)^(uint64_t)getpid();
#endif
    return seed;
}

void RandomInit(void){
    int i;
    uint64_t seed=RandomSeed();
    for(i=0;i<4;i++){
	state[i]=splitmix64(&seed);
    }
    _Random=(((uint64_t)rand())<<32) | rand();
}

static uint64_t RandomNext(void){
    uint64_t result=rotl(state[1]*5,7)*9;
    uint64_t t=state[1]<<17;
    state[2]^=state[0];
    state[3]^=state[1];
    state[1]^=state[2];
    state[0]^=state[3];
    state[2]^=t;
    state[3]=rotl(state[3],45);
    return result;
}

/* Uniform in 0,...,n-1 (n>0). To avoid modulo bias we reject the
   first 2^64 mod n values. */
uint64_t RandomUniform(uint64_t n){
    uint64_t r;
    uint64_t threshold=(0-n)%n;
    do{
	r=RandomNext();
    }while(r<threshold);
    return r%n;
}
