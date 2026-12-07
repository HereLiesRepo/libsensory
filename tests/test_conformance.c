#include "sensory.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static SensoryEvent make_event(void)
{
    SensoryEvent event;

    memset(&event, 0, sizeof(event));
    event.class_id = SENSORY_CLASS_FOOTSTEP;
    event.source_id = 7u;
    event.flags = SENSORY_FLAG_DIRECTION_VALID
        | SENSORY_FLAG_DISTANCE_VALID
        | SENSORY_FLAG_VELOCITY_VALID
        | SENSORY_FLAG_CONFIDENCE_VALID;
    event.operation = SENSORY_OP_BEGIN;
    event.event_id = 0x12345678u;
    event.timestamp_ms = 0x01020304u;
    event.azimuth_cdeg = -9000;
    event.elevation_cdeg = 1250;
    event.distance_cm = 420u;
    event.intensity_q15 = 16384u;
    event.radial_velocity_cm_s = -125;
    event.tangential_velocity_cm_s = 25;
    event.confidence_q15 = 30000u;
    return event;
}

static void test_round_trip(void)
{
    SensoryEvent input = make_event();
    SensoryEvent output;
    uint8_t wire[SENSORY_WIRE_SIZE];

    memset(&output, 0xA5, sizeof(output));
    assert(sensory_event_encode(&input, wire) == SENSORY_OK);
    assert(sensory_event_decode(wire, sizeof(wire), &output) == SENSORY_OK);

    assert(output.class_id == input.class_id);
    assert(output.source_id == input.source_id);
    assert(output.flags == input.flags);
    assert(output.operation == input.operation);
    assert(output.event_id == input.event_id);
    assert(output.timestamp_ms == input.timestamp_ms);
    assert(output.azimuth_cdeg == input.azimuth_cdeg);
    assert(output.elevation_cdeg == input.elevation_cdeg);
    assert(output.distance_cm == input.distance_cm);
    assert(output.intensity_q15 == input.intensity_q15);
    assert(output.radial_velocity_cm_s == input.radial_velocity_cm_s);
    assert(output.tangential_velocity_cm_s == input.tangential_velocity_cm_s);
    assert(output.cadence_q8_8 == input.cadence_q8_8);
    assert(output.confidence_q15 == input.confidence_q15);
}

static void test_wire_layout(void)
{
    SensoryEvent event = make_event();
    uint8_t wire[SENSORY_WIRE_SIZE];

    assert(sensory_event_encode(&event, wire) == SENSORY_OK);
    assert(sizeof(wire) == 32u);
    assert(wire[0] == 1u);
    assert(wire[1] == SENSORY_OP_BEGIN);
    assert(wire[2] == SENSORY_CLASS_FOOTSTEP);
    assert(wire[3] == 0u);
    assert(wire[8] == 0x78u);
    assert(wire[9] == 0x56u);
    assert(wire[10] == 0x34u);
    assert(wire[11] == 0x12u);
    assert(wire[12] == 0x04u);
    assert(wire[13] == 0x03u);
    assert(wire[14] == 0x02u);
    assert(wire[15] == 0x01u);
}

static void test_rejects_invalid_values(void)
{
    SensoryEvent event = make_event();
    uint8_t wire[SENSORY_WIRE_SIZE];

    event.elevation_cdeg = 9001;
    assert(sensory_event_validate(&event) == SENSORY_E_INVALID);

    event = make_event();
    event.flags = 0u;
    event.azimuth_cdeg = 1;
    assert(sensory_event_validate(&event) == SENSORY_E_INVALID);

    event = make_event();
    event.flags |= 0x8000u;
    assert(sensory_event_validate(&event) == SENSORY_E_INVALID);

    event = make_event();
    event.intensity_q15 = 32768u;
    assert(sensory_event_validate(&event) == SENSORY_E_INVALID);

    event = make_event();
    assert(sensory_event_encode(&event, wire) == SENSORY_OK);
    wire[0] = 2u;
    assert(sensory_event_decode(wire, sizeof(wire), &event) == SENSORY_E_VERSION);
    assert(sensory_event_decode(wire, sizeof(wire) - 1u, &event) == SENSORY_E_SIZE);
}

static void test_optional_fields_are_canonical(void)
{
    SensoryEvent event = make_event();
    uint8_t wire[SENSORY_WIRE_SIZE];

    event.flags = SENSORY_FLAG_DIRECTION_VALID;
    event.distance_cm = 0u;
    event.radial_velocity_cm_s = 0;
    event.tangential_velocity_cm_s = 0;
    event.confidence_q15 = 0u;
    assert(sensory_event_encode(&event, wire) == SENSORY_OK);

    event.distance_cm = 25u;
    assert(sensory_event_validate(&event) == SENSORY_E_INVALID);
}

static void test_clock_wrap(void)
{
    assert(sensory_elapsed_ms(5u, 0xFFFFFFFEu) == 7u);
}

int main(void)
{
    test_round_trip();
    test_wire_layout();
    test_rejects_invalid_values();
    test_optional_fields_are_canonical();
    test_clock_wrap();

    puts("libsensory conformance tests: PASS");
    return 0;
}
