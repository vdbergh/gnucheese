#ifndef TIMER_H
#define TIMER_H

// includes

#include <sys/time.h>

// types

typedef struct timeval timer__t;  // timer_t exists


// functions

void TimerStart(timer__t *timer);
double TimerElapsed (timer__t *timer);

#endif
