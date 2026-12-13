#include "irie.h"
#include <cstdio>
#include <cstdlib>

namespace
{
    unsigned checks = 0;

    void check(bool result, const char* message)
    {
        ++checks;
        if (!result)
        {
            std::fprintf(stderr, "FAIL: %s\n", message);
            std::exit(1);
        }
    }

    bool silent(const int16_t* samples, size_t count)
    {
        for (size_t i = 0; i < count; ++i)
            if (samples[i] != 0)
                return false;
        return true;
    }

    bool equal(const int16_t* a, const int16_t* b, size_t count)
    {
        for (size_t i = 0; i < count; ++i)
            if (a[i] != b[i])
                return false;
        return true;
    }

    void chord()
    {
        Irie::set_patch(1);
        Irie::note_on(69, 127);
        Irie::set_patch(2);
        Irie::note_on(76, 80);
    }
}

int main()
{
    int16_t a[2048], b[2048];

    Irie::render(a, 2048);
    check(silent(a, 2048), "before init");
    Irie::render(nullptr, 20);
    check(!Irie::init(0, 1), "invalid rate");
    check(!Irie::init(48000, 0), "zero voices");
    check(!Irie::init(48000, 17), "too many voices");
    check(Irie::init(48000, 4), "valid init");
    Irie::render(a, 2048);
    check(silent(a, 2048), "idle");
    chord();
    Irie::render(a, 2048);
    check(!silent(a, 2048), "chord is audible");

    Irie::reset();
    chord();
    Irie::render(b, 127);
    Irie::render(b + 127, 1921);
    check(equal(a, b, 2048), "determinism and block partition");

    Irie::reset();
    chord();
    check(!Irie::init(1, 1), "invalid reinit");
    Irie::render(b, 2048);
    check(equal(a, b, 2048), "invalid init preserves configuration");

    Irie::set_volume(0);
    Irie::render(b, 2048);
    check(silent(b, 2048), "mute");
    Irie::set_volume(127);
    Irie::render(b, 2048);
    check(!silent(b, 2048), "unmute");

    Irie::note_on(69, 0);
    Irie::note_off(76);
    Irie::render(b, 128);
    Irie::render(b, 2048);
    check(silent(b, 2048), "release reaches silence");

    check(Irie::init(48000, 1), "monophonic init");
    Irie::set_patch(1);
    Irie::note_on(69, 127);
    Irie::render(a, 2048);
    unsigned crossings = 0;
    for (size_t i = 129; i < 2048; ++i)
        if (a[i - 1] < 0 && a[i] > 0)
            ++crossings;
    check(crossings >= 17 && crossings <= 18, "A4 frequency");
    check(a[200] == 32767 || a[200] == -32767, "full square amplitude");

    Irie::note_on(72, 127);
    Irie::note_off(69);
    Irie::render(b, 2048);
    check(!silent(b, 2048), "voice stealing");
    Irie::note_off(72);
    Irie::render(b, 2048);
    check(silent(b + 128, 1920), "stolen voice does not survive");

    Irie::reset();
    Irie::note_on(69, 127);
    Irie::render(a, 2048);
    Irie::note_on(69, 127);
    Irie::render(b, 2048);
    check(equal(a, b, 2048), "same-note retrigger");

    Irie::reset();
    Irie::note_on(255, 127);
    Irie::note_on(69, 255);
    Irie::render(b, 2048);
    check(silent(b, 2048), "invalid MIDI inputs ignored");

    check(Irie::init(8000, 1), "minimum sample rate");
    Irie::note_on(127, 127);
    Irie::render(b, 2048);
    check(silent(b, 2048), "above Nyquist ignored");

    check(Irie::init(192000, 16), "maximum configuration");
    for (uint8_t n = 60; n < 76; ++n)
        Irie::note_on(n, 127);
    Irie::render(b, 2048);
    check(!silent(b, 2048), "full polyphony");
    Irie::reset();
    Irie::render(b, 2048);
    check(silent(b, 2048), "reset");

    // Repeat the same long sequence with irregular block sizes.
    // Includes every oscillator, note release and retrigger, and state reset.
    check(Irie::init(48000, 4), "stream init");
    auto sequence = [](int16_t* out, bool split)
    {
        Irie::reset();
        for (unsigned block = 0; block < 64; ++block)
        {
            Irie::set_patch(uint8_t(block % 3));
            Irie::note_on(uint8_t(60 + block % 8), 96);
            Irie::note_off(uint8_t(60 + (block + 3) % 8));
            if (split)
            {
                Irie::render(out, 31);
                Irie::render(out + 31, 1);
            }
            else
                Irie::render(out, 32);
            out += 32;
        }
    };
    sequence(a, false);
    sequence(b, true);
    check(equal(a, b, 2048), "multi-patch stream partition invariance");

    std::printf("PASS: %u checks\n", checks);
}
