#ifndef ONEWIRE_H
#define ONEWIRE_H
#include <stdbool.h>
/* DS18B20, non-blocking state machine: CONVERT, 750 ms wait
 * in the background, then read. The main loop never stalls. Sensor ROM addresses
 * are filled in after the first run (see docs); until then,
 * Skip ROM reading works with one sensor on the bus. */
void OneWire_Init(void);
void OneWire_Process(void);
bool OneWire_Get(int idx,float *temp_c);
#endif
