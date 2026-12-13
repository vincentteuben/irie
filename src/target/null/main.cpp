#include "irie.h"
#include <cstdio>

int main()
{
    if (!Irie::init(48000, 4))
        return 1;

    Irie::note_on(57, 110);
    Irie::note_on(64, 100);
    Irie::note_on(69, 100);

    int16_t block[256];
    uint32_t checksum = 2166136261u;
    int peak = 0;
    bool silent_tail = true;

    for (unsigned b = 0; b < 192; ++b)
    {
        if (b == 180)
        {
            Irie::note_off(57);
            Irie::note_off(64);
            Irie::note_off(69);
        }

        Irie::render(block, 256);

        for (int16_t sample : block)
        {
            const int magnitude = sample < 0 ? -int(sample) : int(sample);
            if (magnitude > peak)
                peak = magnitude;

            const uint16_t bits = uint16_t(sample);
            checksum = (checksum ^ (bits & 255u)) * 16777619u;
            checksum = (checksum ^ (bits >> 8)) * 16777619u;

            if (b > 180 && sample != 0)
                silent_tail = false;
        }
    }

    std::printf("IRIE NULL: %u samples, peak=%d, checksum=%08lx, tail=%s\n",
                192u * 256u, peak, static_cast<unsigned long>(checksum),
                silent_tail ? "silent" : "FAIL");
    return peak > 0 && silent_tail ? 0 : 1;
}
