#pragma once

#include <stddef.h>
#include <stdint.h>
#include "esp_err.h"

/*
 * Take the SD card from the trail camera and give it back.
 *
 * Sequence: trail camera power off -> pause -> SD power
 * from the Eye and connecting the SPI lines with an analogue switch -> mount FAT.
 * Return in reverse order. On any error, power is restored to the trail camera:
 * the house must not be left without an Eye because of our failure.
 *
 * Honestly: whether a specific cheap trail camera survives such card sharing
 * can only be tested on the camera itself, 100 cycles in a row.
 */

#define TRAP_SD_MAX_FILES 64

typedef struct {
    char path[160];
    char name[48];
    uint32_t size;
    uint8_t kind;  /* 0 = photo, 1 = video, 2 = other */
} trap_file_t;

esp_err_t trap_sd_take_over(void);
void trap_sd_give_back(void);

/* List of card files, sorted oldest to newest. */
int trap_sd_list_files(trap_file_t *files, int max_files);
