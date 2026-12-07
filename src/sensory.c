#include "sensory.h"

#define SENSORY_KNOWN_FLAGS ((uint16_t)0x00FFu)

static void write_u16_le(uint8_t *out, uint16_t value)
{
    out[0] = (uint8_t)(value & 0xFFu);
    out[1] = (uint8_t)((value >> 8) & 0xFFu);
}

static void write_u32_le(uint8_t *out, uint32_t value)
{
    out[0] = (uint8_t)(value & 0xFFu);
    out[1] = (uint8_t)((value >> 8) & 0xFFu);
    out[2] = (uint8_t)((value >> 16) & 0xFFu);
    out[3] = (uint8_t)((value >> 24) & 0xFFu);
}

static uint16_t read_u16_le(const uint8_t *in)
{
    return (uint16_t)((uint16_t)in[0] | ((uint16_t)in[1] << 8));
}

static uint32_t read_u32_le(const uint8_t *in)
{
    return (uint32_t)in[0]
        | ((uint32_t)in[1] << 8)
        | ((uint32_t)in[2] << 16)
        | ((uint32_t)in[3] << 24);
}

/* Avoid implementation-defined conversion of out-of-range uint16_t to int16_t. */
static int16_t decode_i16_le(const uint8_t *in)
{
    const uint16_t raw = read_u16_le(in);
    const int32_t value = (raw <= 32767u)
        ? (int32_t)raw
        : ((int32_t)raw - 65536L);
    return (int16_t)value;
}

SensoryStatus sensory_event_validate(const SensoryEvent *event)
{
    if (event == NULL) {
        return SENSORY_E_NULL;
    }

    if (event->operation < SENSORY_OP_BEGIN ||
        event->operation > SENSORY_OP_END ||
        event->class_id == 0u ||
        event->source_id == 0u ||
        event->event_id == 0u ||
        (event->flags & (uint16_t)~SENSORY_KNOWN_FLAGS) != 0u ||
        event->intensity_q15 > SENSORY_Q15_MAX ||
        event->confidence_q15 > SENSORY_Q15_MAX) {
        return SENSORY_E_INVALID;
    }

    if ((event->flags & SENSORY_FLAG_DIRECTION_VALID) != 0u) {
        if (event->azimuth_cdeg < -18000 ||
            event->azimuth_cdeg > 17999 ||
            event->elevation_cdeg < -9000 ||
            event->elevation_cdeg > 9000) {
            return SENSORY_E_INVALID;
        }
    } else if (event->azimuth_cdeg != 0 || event->elevation_cdeg != 0) {
        return SENSORY_E_INVALID;
    }

    if ((event->flags & SENSORY_FLAG_DISTANCE_VALID) == 0u &&
        event->distance_cm != 0u) {
        return SENSORY_E_INVALID;
    }

    if ((event->flags & SENSORY_FLAG_VELOCITY_VALID) == 0u &&
        (event->radial_velocity_cm_s != 0 ||
         event->tangential_velocity_cm_s != 0)) {
        return SENSORY_E_INVALID;
    }

    if ((event->flags & SENSORY_FLAG_CADENCE_VALID) == 0u &&
        event->cadence_q8_8 != 0u) {
        return SENSORY_E_INVALID;
    }

    if ((event->flags & SENSORY_FLAG_CONFIDENCE_VALID) == 0u &&
        event->confidence_q15 != 0u) {
        return SENSORY_E_INVALID;
    }

    return SENSORY_OK;
}

SensoryStatus sensory_event_encode(
    const SensoryEvent *event,
    uint8_t output[SENSORY_WIRE_SIZE])
{
    SensoryStatus status;

    if (event == NULL || output == NULL) {
        return SENSORY_E_NULL;
    }

    status = sensory_event_validate(event);
    if (status != SENSORY_OK) {
        return status;
    }

    output[0] = (uint8_t)SENSORY_PROTOCOL_VERSION;
    output[1] = event->operation;
    write_u16_le(&output[2], event->class_id);
    write_u16_le(&output[4], event->source_id);
    write_u16_le(&output[6], event->flags);
    write_u32_le(&output[8], event->event_id);
    write_u32_le(&output[12], event->timestamp_ms);
    write_u16_le(&output[16], (uint16_t)event->azimuth_cdeg);
    write_u16_le(&output[18], (uint16_t)event->elevation_cdeg);
    write_u16_le(&output[20], event->distance_cm);
    write_u16_le(&output[22], event->intensity_q15);
    write_u16_le(&output[24], (uint16_t)event->radial_velocity_cm_s);
    write_u16_le(&output[26], (uint16_t)event->tangential_velocity_cm_s);
    write_u16_le(&output[28], event->cadence_q8_8);
    write_u16_le(&output[30], event->confidence_q15);

    return SENSORY_OK;
}

SensoryStatus sensory_event_decode(
    const uint8_t *input,
    size_t input_size,
    SensoryEvent *event)
{
    SensoryEvent decoded;

    if (input == NULL || event == NULL) {
        return SENSORY_E_NULL;
    }

    if (input_size != SENSORY_WIRE_SIZE) {
        return SENSORY_E_SIZE;
    }

    if (input[0] != SENSORY_PROTOCOL_VERSION) {
        return SENSORY_E_VERSION;
    }

    decoded.operation = input[1];
    decoded.class_id = read_u16_le(&input[2]);
    decoded.source_id = read_u16_le(&input[4]);
    decoded.flags = read_u16_le(&input[6]);
    decoded.event_id = read_u32_le(&input[8]);
    decoded.timestamp_ms = read_u32_le(&input[12]);
    decoded.azimuth_cdeg = decode_i16_le(&input[16]);
    decoded.elevation_cdeg = decode_i16_le(&input[18]);
    decoded.distance_cm = read_u16_le(&input[20]);
    decoded.intensity_q15 = read_u16_le(&input[22]);
    decoded.radial_velocity_cm_s = decode_i16_le(&input[24]);
    decoded.tangential_velocity_cm_s = decode_i16_le(&input[26]);
    decoded.cadence_q8_8 = read_u16_le(&input[28]);
    decoded.confidence_q15 = read_u16_le(&input[30]);

    if (sensory_event_validate(&decoded) != SENSORY_OK) {
        return SENSORY_E_INVALID;
    }

    *event = decoded;
    return SENSORY_OK;
}

uint32_t sensory_elapsed_ms(uint32_t later_ms, uint32_t earlier_ms)
{
    return later_ms - earlier_ms;
}
