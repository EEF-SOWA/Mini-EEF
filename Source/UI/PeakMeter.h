#pragma once

#include <algorithm>
#include <cmath>

// Lamp ladder with a one-second peak hold, advanced once per editor tick.
struct PeakMeter
{
    static constexpr int segments = 12;
    static constexpr int holdLength = 30;
    // -60 dBFS: above the analogue noise floor, so silence reads as dark.
    static constexpr float floorLevel = 1.0e-3f;

    float level = 0.0f, peak = 0.0f;
    int holdTicks = 0;

    // Returns true when a different set of lamps is lit.
    bool advance (float input)
    {
        const int oldLit = litSegments(), oldHeld = heldSegment();
        level = std::max (input, level * 0.82f);
        if (level < floorLevel)
            level = 0.0f;
        if (level > 0.0f && level >= peak)
        {
            peak = level;
            holdTicks = holdLength;
        }
        else if (holdTicks > 0)
            --holdTicks;
        else
            peak = level;
        return litSegments() != oldLit || heldSegment() != oldHeld;
    }

    int litSegments() const { return lampsFor (level); }
    int heldSegment() const { return lampsFor (peak) - 1; }

private:
    static int lampsFor (float value)
    {
        return (int) std::ceil (std::min (1.0f, value) * (float) segments);
    }
};
