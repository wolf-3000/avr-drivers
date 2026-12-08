#ifndef PID_H
#define PID_H

#include <stdint.h>

int16_t pidUpdate(float error);
void pidReset(void);

#endif /*PID_H*/