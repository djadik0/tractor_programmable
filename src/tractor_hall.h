#ifndef TRACTOR_HALL_H
#define TRACTOR_HALL_H

#include <stdbool.h>

/* One active-low digital Hall sensor used to pause the motor test. */
void TractorHall_Init(void);
bool TractorHall_IsActive(void);

#endif
