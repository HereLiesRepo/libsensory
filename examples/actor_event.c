#include "sensory.h"

#include <stdio.h>
#include <string.h>

int main(void)
{
    SensoryEvent event;
    uint8_t packet[SENSORY_WIRE_SIZE];
    size_t i;

    memset(&event, 0, sizeof(event));
    event.class_id = SENSORY_CLASS_ACTOR_STATE;
    event.source_id = 1u;
    event.event_id = 1u;
    event.operation = SENSORY_OP_BEGIN;
    event.timestamp_ms = 1000u;
    event.flags = SENSORY_FLAG_DIRECTION_VALID
        | SENSORY_FLAG_DISTANCE_VALID
        | SENSORY_FLAG_CONFIDENCE_VALID;
    event.azimuth_cdeg = 3500;
    event.elevation_cdeg = 0;
    event.distance_cm = 240u;
    event.intensity_q15 = 12000u;
    event.confidence_q15 = 30000u;

    if (sensory_event_encode(&event, packet) != SENSORY_OK) {
        fputs("could not encode actor event\n", stderr);
        return 1;
    }

    for (i = 0u; i < SENSORY_WIRE_SIZE; ++i) {
        printf("%02X%s", (unsigned)packet[i],
            (i + 1u == SENSORY_WIRE_SIZE) ? "\n" : " ");
    }

    return 0;
}
