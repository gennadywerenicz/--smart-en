#ifndef CAN_BUS_H
#define CAN_BUS_H
#include <stdint.h>
#include <stdbool.h>
/* Three FDCAN. Safety mechanism:
 * - start always in bus monitoring (listen-only): the controller
 *   physically does not transmit and does not even acknowledge frames;
 * - transmission is allowed only in DiagMode, and only on one
 *   diagnostic bus, and only with the transceiver EN raised.
 * EN is pulled down by a resistor: reset/hang = transmission dead. */
typedef struct{
    uint32_t t_ms; uint8_t bus; uint32_t id; bool ext;
    uint8_t len; uint8_t data[64];
} can_frame_t;
void Can_InitAll(void);
void Can_Process(void);          /* drain the ring into the log, 10 ms task */
bool Can_SetDiagMode(bool on);   /* true: allow TX on the diagnostic bus */
bool Can_DiagMode(void);
bool Can_SendDiag(uint32_t id,const uint8_t *data,uint8_t len);
uint32_t Can_RxCount(uint8_t bus);
uint32_t Can_Dropped(void);
uint16_t Can_BaudKbps(uint8_t bus);
#endif
