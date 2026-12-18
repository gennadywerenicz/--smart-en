#pragma once

/*
 * The PERIMETER protocol on top of ESP-NOW.
 *
 * Why not a bare struct, as in the original example:
 *  - magic and version filter out foreign/old packets;
 *  - payload_len and the length check stop reads past the buffer;
 *  - seq lets us tell a repeat from a new event;
 *  - CRC16 catches packet corruption;
 *  - the sender is identified by the ESP-NOW MAC address, not by the nodeId field,
 *    which anyone can forge.
 *
 * Packet size is limited to 250 bytes: that is the ESP-NOW v1 limit,
 * which works on all ESP32/ESP32-C3/ESP32-S3.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define PERIMETER_MAGIC_0        'P'
#define PERIMETER_MAGIC_1        'R'
#define PERIMETER_PROTOCOL_VER   2
#define PERIMETER_MAX_PACKET     250
#define PERIMETER_MAX_PAYLOAD    200
#define PERIMETER_PHOTO_CHUNK    192
#define PERIMETER_MAX_NODES      32
#define PERIMETER_BRAIN_ID       0
#define PERIMETER_BROADCAST_ID   0xFF

typedef enum {
    PERIMETER_MSG_DISCOVERY   = 10,  /* a new unit is looking for the Brain (only in the pairing window) */
    PERIMETER_MSG_PAIR_ACK    = 13,  /* the Brain assigned an ID and a channel */
    PERIMETER_MSG_TRIGGER     = 1,   /* the Eye PIR triggered */
    PERIMETER_MSG_TAMPER      = 2,   /* the Eye was opened */
    PERIMETER_MSG_HEARTBEAT   = 3,   /* the unit is alive */
    PERIMETER_MSG_STATUS      = 11,  /* Node inputs/outputs changed */
    PERIMETER_MSG_COMMAND     = 12,  /* Brain -> Node: outputs */
    PERIMETER_MSG_ACK         = 20,  /* event/command acknowledgement */
    PERIMETER_MSG_PHOTO_BEGIN = 4,
    PERIMETER_MSG_PHOTO_CHUNK = 5,
    PERIMETER_MSG_PHOTO_END   = 6,
    PERIMETER_MSG_PHOTO_NACK  = 7,   /* Brain -> Eye: list of lost chunks */
    PERIMETER_MSG_PHOTO_DONE  = 8,   /* the Brain received the whole photo */
    PERIMETER_MSG_FILE_BEGIN  = 30,  /* C3 Eye -> Brain: a file from the trail camera SD */
    PERIMETER_MSG_FILE_CHUNK  = 31,
    PERIMETER_MSG_FILE_END    = 32,
    PERIMETER_MSG_FILE_NACK   = 33,  /* Brain -> Eye: lost file chunks */
    PERIMETER_MSG_FILE_DONE   = 34,  /* the Brain received the file, CRC matched */
} perimeter_msg_type_t;

typedef enum {
    PERIMETER_DEV_EYE     = 0,
    PERIMETER_DEV_GATES   = 1,
    PERIMETER_DEV_PUMP    = 2,
    PERIMETER_DEV_HEATER  = 3,
    PERIMETER_DEV_LIGHT   = 4,
    PERIMETER_DEV_SENSORS = 5,
} perimeter_device_type_t;

/* Header of every packet. packed: the same layout on C3 and S3. */
typedef struct __attribute__((packed)) {
    uint8_t  magic[2];
    uint8_t  version;
    uint8_t  type;
    uint8_t  src_id;
    uint8_t  dst_id;
    uint16_t seq;
    uint16_t payload_len;
    uint16_t crc16;       /* computed with crc16 = 0 */
    uint8_t  payload[PERIMETER_MAX_PAYLOAD];
} perimeter_packet_t;

#define PERIMETER_HEADER_SIZE 12

typedef struct __attribute__((packed)) {
    uint8_t device_type;
    uint8_t fw_major;
    uint8_t fw_minor;
    uint8_t capabilities;
} perimeter_discovery_t;

typedef struct __attribute__((packed)) {
    uint8_t assigned_id;
    uint8_t channel;      /* the Wi-Fi/ESP-NOW channel the Brain lives on */
} perimeter_pair_ack_t;

typedef struct __attribute__((packed)) {
    uint16_t battery_mv;  /* 0 = not measured */
    uint8_t  inputs;
    uint8_t  outputs;
    uint32_t uptime_s;
} perimeter_status_t;

typedef struct __attribute__((packed)) {
    uint8_t  output_mask;
    uint32_t pulse_ms;    /* 0 = hold, >0 = switch off after this time */
} perimeter_command_t;

typedef struct __attribute__((packed)) {
    uint16_t acked_seq;
    uint8_t  result;      /* 0 = OK */
} perimeter_ack_t;

typedef struct __attribute__((packed)) {
    uint16_t photo_id;
    uint32_t total_size;
    uint16_t total_chunks;
    uint16_t chunk_size;
    uint32_t crc32;       /* CRC32 of the whole JPEG */
} perimeter_photo_begin_t;

typedef struct __attribute__((packed)) {
    uint16_t photo_id;
    uint16_t chunk_index;
    uint8_t  data[PERIMETER_PHOTO_CHUNK];
} perimeter_photo_chunk_t;

typedef struct __attribute__((packed)) {
    uint16_t photo_id;
    uint16_t received_chunks;
    uint16_t total_chunks;
} perimeter_photo_end_t;

/* List of lost chunks: at most 32 indexes per packet. */
#define PERIMETER_NACK_MAX 32
typedef struct __attribute__((packed)) {
    uint16_t photo_id;
    uint16_t missing_count;                    /* how many are lost in total */
    uint16_t missing[PERIMETER_NACK_MAX];       /* the first of them */
} perimeter_photo_nack_t;

/* Build a packet into out. Returns the full packet length, or 0 on error. */
size_t perimeter_packet_build(perimeter_packet_t *out,
                             uint8_t type, uint8_t src_id, uint8_t dst_id,
                             uint16_t seq,
                             const void *payload, uint16_t payload_len);

/* Validate a received packet: length, magic, version, CRC.
 * true = the packet can be trusted as far as radio can be trusted at all. */
bool perimeter_packet_valid(const uint8_t *data, size_t len);

uint16_t perimeter_crc16(const uint8_t *data, size_t len);
uint32_t perimeter_crc32(const uint8_t *data, size_t len);

const char *perimeter_device_type_name(uint8_t device_type);

/* File transfer from the trail camera SD (C3 Eye).
 * Video can be megabytes, so chunk indexes are 32-bit,
 * and the Brain streams the file into FAT without holding it all in memory. */
#define PERIMETER_FILE_NAME_MAX 48
typedef struct __attribute__((packed)) {
    uint16_t file_id;
    uint32_t total_size;
    uint32_t total_chunks;
    uint16_t chunk_size;
    uint32_t crc32;
    uint8_t  kind;        /* 0 = photo, 1 = video, 2 = other */
    char     name[PERIMETER_FILE_NAME_MAX];
} perimeter_file_begin_t;

typedef struct __attribute__((packed)) {
    uint16_t file_id;
    uint32_t chunk_index;
    uint8_t  data[PERIMETER_PHOTO_CHUNK];
} perimeter_file_chunk_t;

typedef struct __attribute__((packed)) {
    uint16_t file_id;
    uint32_t total_chunks;
} perimeter_file_end_t;

#define PERIMETER_FILE_NACK_MAX 16
typedef struct __attribute__((packed)) {
    uint16_t file_id;
    uint32_t missing_count;
    uint32_t missing[PERIMETER_FILE_NACK_MAX];
} perimeter_file_nack_t;
