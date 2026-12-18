#pragma once

/*
 * Eye: ESP32-S3 with PSRAM + OV2640/OV5640 camera.
 *
 * The trail camera as a separate device is gone: somebody else's trail camera physically
 * cannot write into our S3's PSRAM. So the camera is our own, and the JPEG
 * lands directly in a frame buffer in PSRAM. No SD card,
 * no bus switching and no stealing files from somebody else's firmware.
 *
 * Camera pins are the common ESP32-S3-CAM board layout
 * (Freenove and clones). Check against your board's schematic and fix them here.
 *
 * Wakeup pins must be RTC GPIOs (0..21 on the S3).
 * The PIR and tamper are both active high: ext1 can wake
 * on several pins only in one polarity.
 */
#define EYE_PIR_GPIO        GPIO_NUM_1
#define EYE_TAMPER_GPIO     GPIO_NUM_2
#define EYE_BIND_GPIO       GPIO_NUM_21
#define EYE_LED_GPIO        GPIO_NUM_47
#define EYE_IR_LED_GPIO     GPIO_NUM_48  /* IR illumination via a MOSFET, if fitted */

/* Camera: parallel DVP interface + SCCB (the sensor's I2C-like bus). */
#define EYE_CAM_XCLK_GPIO   GPIO_NUM_15
#define EYE_CAM_SIOD_GPIO   GPIO_NUM_4
#define EYE_CAM_SIOC_GPIO   GPIO_NUM_5
#define EYE_CAM_Y9_GPIO     GPIO_NUM_16
#define EYE_CAM_Y8_GPIO     GPIO_NUM_17
#define EYE_CAM_Y7_GPIO     GPIO_NUM_18
#define EYE_CAM_Y6_GPIO     GPIO_NUM_12
#define EYE_CAM_Y5_GPIO     GPIO_NUM_10
#define EYE_CAM_Y4_GPIO     GPIO_NUM_8
#define EYE_CAM_Y3_GPIO     GPIO_NUM_9
#define EYE_CAM_Y2_GPIO     GPIO_NUM_11
#define EYE_CAM_VSYNC_GPIO  GPIO_NUM_6
#define EYE_CAM_HREF_GPIO   GPIO_NUM_7
#define EYE_CAM_PCLK_GPIO   GPIO_NUM_13
#define EYE_CAM_PWDN_GPIO   GPIO_NUM_NC
#define EYE_CAM_RESET_GPIO  GPIO_NUM_NC

#define EYE_BATTERY_ADC_CHANNEL ADC_CHANNEL_2  /* GPIO3, 1:2 divider */

#define EYE_HEARTBEAT_S        (6 * 3600)
#define EYE_PHOTO_WINDOW       16    /* chunks between NACK waits */
#define EYE_PHOTO_MAX_ROUNDS   3
#define EYE_CAMERA_WARMUP_FRAMES 3   /* first frames after start - exposure garbage */
