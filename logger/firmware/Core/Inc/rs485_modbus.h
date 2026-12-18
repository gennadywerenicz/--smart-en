#ifndef RS485_MODBUS_H
#define RS485_MODBUS_H
#include <stdbool.h>
/* RS485 + Modbus RTU master. Isolated transceiver,
 * 120 ohm terminator switchable by a jumper on the board.
 * Polling from the list in rs485_modbus.c; replies go to the common log.
 * Passive listening: received third-party frames also go to the log. */
void Rs485_Init(void);
void Rs485_Process(void);
#endif
