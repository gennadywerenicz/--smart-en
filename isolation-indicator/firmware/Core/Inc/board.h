#ifndef BOARD_H
#define BOARD_H
#include <stdint.h>
#include <stdbool.h>
/* STM32G031K8T6 hardware on registers, no HAL: less code, nothing to break,
 * builds with a single arm-none-eabi-gcc, no ST libraries. */
void board_init(void);                 /* HSI16 clock, GPIO, ADC, USART2, IWDG, SysTick 1 ms */
uint32_t board_millis(void);
bool board_adc_read(uint8_t channel, uint16_t *raw); /* channels 0,1; false on timeout */
bool board_adc_selftest(void);         /* internal VREFINT within reasonable limits */
void board_led(uint8_t pin, bool on);
void board_buzzer(bool on);
void board_uart_write(const char *s);
void board_watchdog_feed(void);
#endif
