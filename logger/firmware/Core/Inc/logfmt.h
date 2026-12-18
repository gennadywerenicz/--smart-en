#ifndef LOGFMT_H
#define LOGFMT_H
#include <stdint.h>
#include <stdbool.h>
/* One unified log format for all sources.
 * Line: t_ms,TYPE,fields...*CRC16\r\n
 * CRC16-CCITT (polynomial 0x1021) is computed over the whole line up to '*'.
 * A real CRC, not XOR: catches transpositions and burst errors.
 * The laptop program discards and counts corrupted lines. */
uint16_t Log_Crc16(const char *s, uint32_t len);
/* Build a line with CRC into the buffer, return the length. fmt is without \r\n and without *CRC */
int Log_Format(char *out, uint32_t out_size, const char *fmt, ...);
/* Send a ready line to USB CDC (and to SD, if enabled) */
void Log_Emit(const char *line, int len);
void Log_Event(const char *fmt, ...); /* service event with a timestamp */
#endif
