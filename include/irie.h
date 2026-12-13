#pragma once

#include <stdint.h>
#include <stddef.h>

namespace Irie
{
    // Configure the single engine. Invalid arguments leave it unchanged.
    bool init(uint32_t sample_rate,
              uint8_t polyphony);

    void reset();

    // MIDI note and velocity (0..127); velocity zero releases a note.
    void note_on(uint8_t note, uint8_t velocity);
    void note_off(uint8_t note);

    // Patch 0: triangle, 1: square, 2: saw. Future notes only.
    void set_patch(uint8_t patch);
    void set_volume(uint8_t volume);

    // Render count mono PCM16 samples. Caller serializes all API calls.
    // nullptr is a no-op; before init the output is silence.
    void render(int16_t* samples, size_t count);
}
