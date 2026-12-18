#ifndef GPIO_H
#define GPIO_H
#include "stm32g4xx_hal.h"
/* ============================================================
 * All pins in one place. The map is checked for conflicts on
 * STM32G474RE / Nucleo-64:
 * - PA11/PA12 are given to USB, so FDCAN1 is NOT on them (a common mistake),
 *   but on PB8/PB9. PB8 is also BOOT0: at start-up it must not
 *   be high from the transceiver, otherwise it goes into the bootloader;
 *   transceiver RX is high at idle - check the BOOT0 jumper on the Nucleo
 *   and fit an inverter/pull-down if needed, see docs.
 * - PA5 is the Nucleo on-board LED (LD2); do NOT put SPI on it.
 * - PB3/PB4 are JTAG (SWO/JTRST); SWD on PA13/PA14 is retained.
 * - PC13 is the Nucleo button, PC4/PC5 are USART1 (RS485).
 * ============================================================ */
/* FDCAN1: powertrain/diagnostic bus */
#define CAN1_RX_PORT GPIOB
#define CAN1_RX_PIN  GPIO_PIN_8
#define CAN1_TX_PORT GPIOB
#define CAN1_TX_PIN  GPIO_PIN_9
#define CAN1_EN_PORT GPIOC   /* transceiver EN/STB, pull-down = TX disabled */
#define CAN1_EN_PIN  GPIO_PIN_6
/* FDCAN2: body bus */
#define CAN2_RX_PORT GPIOB
#define CAN2_RX_PIN  GPIO_PIN_12
#define CAN2_TX_PORT GPIOB
#define CAN2_TX_PIN  GPIO_PIN_13
#define CAN2_EN_PORT GPIOC
#define CAN2_EN_PIN  GPIO_PIN_7
/* FDCAN3: charging bus */
#define CAN3_RX_PORT GPIOB
#define CAN3_RX_PIN  GPIO_PIN_4
#define CAN3_TX_PORT GPIOB
#define CAN3_TX_PIN  GPIO_PIN_3
#define CAN3_EN_PORT GPIOC
#define CAN3_EN_PIN  GPIO_PIN_8
/* ADC */
#define ADC_HALL_PIN   GPIO_PIN_0  /* PA0 ADC1_IN1 */
#define ADC_V12_PIN    GPIO_PIN_1  /* PA1 ADC1_IN2 */
/* Bench, phases: currents PB0/PB1/PC0, voltages PC1/PC2/PC3.
 * Verify the exact ADC channel numbers against the datasheet of your revision
 * in CubeMX before routing the bench board. */
#define ADC_IA_PIN GPIO_PIN_0  /* PB0 */
#define ADC_IB_PIN GPIO_PIN_1  /* PB1 */
#define ADC_IC_PIN GPIO_PIN_0  /* PC0 */
#define ADC_UA_PIN GPIO_PIN_1  /* PC1 */
#define ADC_UB_PIN GPIO_PIN_2  /* PC2 */
#define ADC_UC_PIN GPIO_PIN_3  /* PC3 */
/* I2C2 ADXL345 */
#define I2C_SCL_PORT GPIOA
#define I2C_SCL_PIN  GPIO_PIN_9
#define I2C_SDA_PORT GPIOA
#define I2C_SDA_PIN  GPIO_PIN_8
/* 1-Wire DS18B20 */
#define ONEWIRE_PORT GPIOB
#define ONEWIRE_PIN  GPIO_PIN_2
/* RS485: USART1 PC4/PC5, direction PB10 */
#define RS485_DE_PORT GPIOB
#define RS485_DE_PIN  GPIO_PIN_10
/* SD option: SPI3 PC10/PC11/PC12, CS PB7 (do not touch PA5) */
#define SD_CS_PORT GPIOB
#define SD_CS_PIN  GPIO_PIN_7
/* Nucleo button and LED */
#define BTN_PORT GPIOC
#define BTN_PIN  GPIO_PIN_13
#define LED_PORT GPIOA
#define LED_PIN  GPIO_PIN_5
#endif
