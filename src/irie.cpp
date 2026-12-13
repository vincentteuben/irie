#include "irie.h"

namespace
{
    const uint8_t MAX_VOICES = 16;
    const uint16_t RAMP = 128;
    const uint32_t SEMITONE_Q24 = 17774841u;

    struct Voice
    {
        uint32_t phase;
        uint32_t step;
        uint16_t envelope;
        uint8_t note;
        uint8_t velocity;
        uint8_t patch;
        bool active;
        bool releasing;
    };

    Voice voices[MAX_VOICES] = {};
    uint32_t rate = 0;
    uint8_t polyphony = 0;
    uint8_t volume = 127;
    uint8_t patch = 0;
    uint8_t next_voice = 0;

    // Q32 phase increment, derived from A4 using an integer semitone ratio.
    uint32_t phase_step(uint8_t note)
    {
        uint64_t step = (uint64_t(440) << 32) / rate;
        for (int n = 69; n < note; ++n)
            step = (step * SEMITONE_Q24 + (1u << 23)) >> 24;
        for (int n = 69; n > note; --n)
            step = ((step << 24) + SEMITONE_Q24 / 2) / SEMITONE_Q24;

        return step >= (uint64_t(1) << 31) ? 0 : uint32_t(step);
    }

    int32_t oscillator(const Voice& voice)
    {
        const int32_t p = int32_t(voice.phase >> 16);
        switch (voice.patch)
        {
            case 1: return p < 32768 ? 32767 : -32767;
            case 2: return p - 32768;
            default:
                return p < 32768 ? -32768 + 2 * p : 98302 - 2 * p;
        }
    }

    uint8_t allocate_voice(uint8_t note)
    {
        for (uint8_t i = 0; i < polyphony; ++i)
            if (voices[i].active && voices[i].note == note)
                return i;

        for (uint8_t i = 0; i < polyphony; ++i)
            if (!voices[i].active)
                return i;

        for (uint8_t i = 0; i < polyphony; ++i)
        {
            const uint8_t index = uint8_t((next_voice + i) % polyphony);
            if (voices[index].releasing)
            {
                next_voice = uint8_t((index + 1) % polyphony);
                return index;
            }
        }

        const uint8_t index = next_voice;
        next_voice = uint8_t((next_voice + 1) % polyphony);
        return index;
    }
}

namespace Irie
{
    bool init(uint32_t sample_rate, uint8_t count)
    {
        if (sample_rate < 8000 || sample_rate > 192000 ||
            count == 0 || count > MAX_VOICES)
            return false;

        rate = sample_rate;
        polyphony = count;
        reset();
        return true;
    }

    void reset()
    {
        for (uint8_t i = 0; i < MAX_VOICES; ++i)
            voices[i] = Voice{};

        volume = 127;
        patch = 0;
        next_voice = 0;
    }

    void note_on(uint8_t note, uint8_t velocity)
    {
        if (!rate || note > 127 || velocity > 127)
            return;

        if (velocity == 0)
        {
            note_off(note);
            return;
        }

        const uint32_t step = phase_step(note);
        if (!step)
            return;

        Voice& voice = voices[allocate_voice(note)];
        voice = Voice{0, step, 0, note, velocity, patch, true, false};
    }

    void note_off(uint8_t note)
    {
        for (uint8_t i = 0; i < polyphony; ++i)
            if (voices[i].active && voices[i].note == note)
                voices[i].releasing = true;
    }

    void set_patch(uint8_t value)
    {
        if (value <= 2)
            patch = value;
    }

    void set_volume(uint8_t value)
    {
        if (value <= 127)
            volume = value;
    }

    void render(int16_t* samples, size_t count)
    {
        if (!samples)
            return;

        for (size_t s = 0; s < count; ++s)
        {
            int32_t mix = 0;

            for (uint8_t i = 0; i < polyphony; ++i)
            {
                Voice& voice = voices[i];
                if (!voice.active)
                    continue;

                // Linear attack and release. No wall-clock dependencies.
                if (voice.releasing)
                {
                    if (voice.envelope > 0)
                        --voice.envelope;

                    if (voice.envelope == 0)
                    {
                        voice.active = false;
                        continue;
                    }
                }
                else if (voice.envelope < RAMP)
                    ++voice.envelope;

                const int32_t sample = oscillator(voice);
                mix += (sample * voice.velocity * voice.envelope) /
                       (127 * RAMP);

                // Unsigned wrap implements the oscillator phase cycle.
                voice.phase += voice.step;
            }

            // Normalize first to keep the gain multiplication in range.
            if (polyphony)
                mix = (mix / polyphony) * volume / 127;

            samples[s] = int16_t(mix);
        }
    }
}
