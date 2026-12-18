#ifndef USB_CDC_H
#define USB_CDC_H
#include <stdint.h>
#include <stdbool.h>
/* Log to the laptop over USB CDC (virtual COM port).
 * PA11/PA12 are USB_DM/DP; a separate USB connector is needed on the board,
 * the Nucleo connector is taken by ST-LINK. Laptop commands: DIAG ON/OFF,
 * OBD <pid hex>, DID <id hex> <did hex>, DTC <id hex>, STATUS. */
void UsbCdc_Init(void);
void UsbCdc_Write(const uint8_t *data,uint32_t len);
bool UsbCdc_ReadLine(char *out,uint32_t size);
#endif
