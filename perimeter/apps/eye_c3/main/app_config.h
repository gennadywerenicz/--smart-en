#pragma once

/*
 * Eye on an ESP32-C3 + the cheapest trail camera.
 *
 * The author's algorithm: PIR triggers -> the C3 immediately sends an alarm to the Brain ->
 * waits until PIR activity has completely stopped, while the trail camera meanwhile
 * writes photos and video -> cuts the trail camera's power -> leisurely transfers
 * all new files from the SD to the Brain in chunks -> restores power -> sleeps.
 *
 * The C3 has few pins; the map is honest:
 *  - deep-sleep wakeup: only GPIO0..5, hence PIR=3, tamper=4;
 *  - GPIO2,8,9 are strapping pins. GPIO8 is given to the card CS: at rest CS is high,
 *    which is exactly what a strapping pin needs at startup. GPIO9 is BOOT,
 *    which is also the pairing button after startup. GPIO2 is not touched;
 *  - GPIO18/19 are USB, do not touch them. GPIO20/21 are UART0, given to the LED and the bus switch.
 */
#define EYE_PIR_GPIO        GPIO_NUM_3
#define EYE_TAMPER_GPIO     GPIO_NUM_4
#define EYE_BIND_GPIO       GPIO_NUM_9
#define EYE_LED_GPIO        GPIO_NUM_20

#define EYE_TRAP_POWER_GPIO GPIO_NUM_5   /* 1 = trail camera on */
#define EYE_SD_POWER_GPIO   GPIO_NUM_1   /* 1 = SD is powered by the Eye */
#define EYE_SD_BUS_EN_GPIO  GPIO_NUM_21  /* 1 = SD SPI lines are connected to the Eye */

#define EYE_SD_SCK_GPIO     GPIO_NUM_6
#define EYE_SD_MOSI_GPIO    GPIO_NUM_7
#define EYE_SD_MISO_GPIO    GPIO_NUM_10
#define EYE_SD_CS_GPIO      GPIO_NUM_8

#define EYE_BATTERY_ADC_CHANNEL ADC_CHANNEL_0  /* GPIO0, 1:2 divider */

/* PIR silence after which we consider the activity over.
 * The trail camera must finish writing the video: set this with margin for your model. */
#define EYE_PIR_QUIET_MS       15000
/* Activity wait limit: a thief must not keep the Eye awake forever. */
#define EYE_PIR_MAX_WAIT_MS    (10 * 60 * 1000)
#define EYE_TRAP_WRITE_WAIT_MS 3000
#define EYE_HEARTBEAT_S        (6 * 3600)
#define EYE_FILE_WINDOW        16
#define EYE_FILE_MAX_ROUNDS    5
/* Size limit for one file to transfer. Video larger than this stays
 * on the card: over ESP-NOW it would take hours and eat the batteries. */
#define EYE_FILE_MAX_SIZE      (16 * 1024 * 1024)
