#ifndef DIAG_H
#define DIAG_H
#include <stdint.h>
#include <stdbool.h>
/* Diagnostics behind the gateway: ISO-TP (ISO 15765-2) + basic
 * OBD-II (modes 01/03/09) and UDS (0x10,0x22,0x19,0x3E).
 * Works only with the CAN diagnostic mode enabled.
 * No writes to control units, no frame spoofing: read-only. */
void Diag_Init(void);
void Diag_Process(void);
void Diag_OnCanFrame(uint8_t bus,uint32_t id,const uint8_t *data,uint8_t len);
bool Diag_RequestObdPid(uint8_t pid);
bool Diag_RequestUdsDid(uint32_t req_id,uint16_t did);
bool Diag_ReadDtc(uint32_t req_id);
#endif
