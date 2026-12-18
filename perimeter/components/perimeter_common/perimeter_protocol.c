#include "perimeter_protocol.h"

#include <string.h>

uint16_t perimeter_crc16(const uint8_t *data, size_t len)
{
    /* CRC-16/CCITT-FALSE: polynomial 0x1021, initial value 0xFFFF. */
    uint16_t crc = 0xFFFF;
    for (size_t i = 0; i < len; i++) {
        crc ^= (uint16_t)data[i] << 8;
        for (int bit = 0; bit < 8; bit++) {
            crc = (crc & 0x8000) ? (uint16_t)((crc << 1) ^ 0x1021)
                                 : (uint16_t)(crc << 1);
        }
    }
    return crc;
}

uint32_t perimeter_crc32(const uint8_t *data, size_t len)
{
    /* The usual CRC32 (as in ZIP/PNG), computed bit by bit:
     * a photo of hundreds of kilobytes on an S3 survives this, and the code stays transparent. */
    uint32_t crc = 0xFFFFFFFF;
    for (size_t i = 0; i < len; i++) {
        crc ^= data[i];
        for (int bit = 0; bit < 8; bit++) {
            crc = (crc & 1) ? (crc >> 1) ^ 0xEDB88320 : crc >> 1;
        }
    }
    return crc ^ 0xFFFFFFFF;
}

size_t perimeter_packet_build(perimeter_packet_t *out,
                             uint8_t type, uint8_t src_id, uint8_t dst_id,
                             uint16_t seq,
                             const void *payload, uint16_t payload_len)
{
    if (out == NULL || payload_len > PERIMETER_MAX_PAYLOAD) {
        return 0;
    }
    memset(out, 0, sizeof(*out));
    out->magic[0] = PERIMETER_MAGIC_0;
    out->magic[1] = PERIMETER_MAGIC_1;
    out->version = PERIMETER_PROTOCOL_VER;
    out->type = type;
    out->src_id = src_id;
    out->dst_id = dst_id;
    out->seq = seq;
    out->payload_len = payload_len;
    if (payload_len > 0 && payload != NULL) {
        memcpy(out->payload, payload, payload_len);
    }
    size_t total = PERIMETER_HEADER_SIZE + payload_len;
    out->crc16 = 0;
    out->crc16 = perimeter_crc16((const uint8_t *)out, total);
    return total;
}

bool perimeter_packet_valid(const uint8_t *data, size_t len)
{
    if (data == NULL || len < PERIMETER_HEADER_SIZE ||
        len > PERIMETER_MAX_PACKET) {
        return false;
    }
    const perimeter_packet_t *pkt = (const perimeter_packet_t *)data;
    if (pkt->magic[0] != PERIMETER_MAGIC_0 ||
        pkt->magic[1] != PERIMETER_MAGIC_1 ||
        pkt->version != PERIMETER_PROTOCOL_VER) {
        return false;
    }
    if (pkt->payload_len > PERIMETER_MAX_PAYLOAD ||
        PERIMETER_HEADER_SIZE + pkt->payload_len != len) {
        return false;
    }
    /* Compute the CRC over a copy of the header with the crc16 field zeroed. */
    perimeter_packet_t copy;
    memcpy(&copy, data, len);
    uint16_t expected = copy.crc16;
    copy.crc16 = 0;
    return perimeter_crc16((const uint8_t *)&copy, len) == expected;
}

const char *perimeter_device_type_name(uint8_t device_type)
{
    switch (device_type) {
    case PERIMETER_DEV_EYE:     return "Eye";
    case PERIMETER_DEV_GATES:   return "Gates";
    case PERIMETER_DEV_PUMP:    return "Pump";
    case PERIMETER_DEV_HEATER:  return "Heater";
    case PERIMETER_DEV_LIGHT:   return "Light";
    case PERIMETER_DEV_SENSORS: return "Sensors";
    default:                   return "Unknown unit";
    }
}
