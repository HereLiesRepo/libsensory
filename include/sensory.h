#ifndef SENSORY_H
#define SENSORY_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SENSORY_PROTOCOL_VERSION 1u
#define SENSORY_WIRE_SIZE 32u
#define SENSORY_Q15_MAX 32767u
#define SENSORY_CLASS_CUSTOM_MIN 9u

typedef enum SensoryStatus {
    SENSORY_OK = 0,
    SENSORY_E_NULL = -1,
    SENSORY_E_SIZE = -2,
    SENSORY_E_VERSION = -3,
    SENSORY_E_INVALID = -4
} SensoryStatus;

typedef enum SensoryOperation {
    SENSORY_OP_BEGIN = 1,
    SENSORY_OP_UPDATE = 2,
    SENSORY_OP_END = 3
} SensoryOperation;

typedef enum SensoryEventClass {
    SENSORY_CLASS_SPEECH = 1,
    SENSORY_CLASS_FOOTSTEP = 2,
    SENSORY_CLASS_IMPACT = 3,
    SENSORY_CLASS_PROJECTILE = 4,
    SENSORY_CLASS_AMBIENT = 5,
    SENSORY_CLASS_SYSTEM = 6,
    SENSORY_CLASS_ACTOR_STATE = 7,
    SENSORY_CLASS_OBJECT_STATE = 8
} SensoryEventClass;

typedef enum SensoryEventFlags {
    SENSORY_FLAG_DIRECTION_VALID  = 1u << 0,
    SENSORY_FLAG_DISTANCE_VALID   = 1u << 1,
    SENSORY_FLAG_VELOCITY_VALID   = 1u << 2,
    SENSORY_FLAG_CADENCE_VALID    = 1u << 3,
    SENSORY_FLAG_CONFIDENCE_VALID = 1u << 4,
    SENSORY_FLAG_OCCLUDED         = 1u << 5,
    SENSORY_FLAG_APPROXIMATE      = 1u << 6,
    SENSORY_FLAG_CRITICAL         = 1u << 7
} SensoryEventFlags;

/*
 * In-memory API object. This struct is NOT the wire format.
 * Use sensory_event_encode/decode for portable 32-byte records.
 */
typedef struct SensoryEvent {
    uint16_t class_id;
    uint16_t source_id;
    uint16_t flags;
    uint8_t operation;
    uint32_t event_id;
    uint32_t timestamp_ms;
    int16_t azimuth_cdeg;
    int16_t elevation_cdeg;
    uint16_t distance_cm;
    uint16_t intensity_q15;
    int16_t radial_velocity_cm_s;
    int16_t tangential_velocity_cm_s;
    uint16_t cadence_q8_8;
    uint16_t confidence_q15;
} SensoryEvent;

/* Validate ranges, flags, and canonical zero values. */
SensoryStatus sensory_event_validate(const SensoryEvent *event);

/* Encode/decode exactly one portable little-endian 32-byte record. */
SensoryStatus sensory_event_encode(
    const SensoryEvent *event,
    uint8_t output[SENSORY_WIRE_SIZE]);

SensoryStatus sensory_event_decode(
    const uint8_t *input,
    size_t input_size,
    SensoryEvent *event);

/*
 * Return elapsed milliseconds modulo 2^32.
 * Valid for intervals shorter than 2^31 milliseconds.
 */
uint32_t sensory_elapsed_ms(uint32_t later_ms, uint32_t earlier_ms);

#ifdef __cplusplus
}
#endif

#endif
