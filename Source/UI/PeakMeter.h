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
    static constexpr float clipThreshold = 0.999f;

    float level = 0.0f, peak = 0.0f;
    int holdTicks = 0;
    bool clipLatched = false;

    // Returns true when the lit set, held segment or clip latch changes.
    bool advance (float input)
    {
        const int oldLit = litSegments(), oldHeld = heldSegment();
        const bool oldClip = clipLatched;
        if (input >= clipThreshold)
            clipLatched = true;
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
        return litSegments() != oldLit || heldSegment() != oldHeld || clipLatched != oldClip;
    }

    // Returns true when a latched clip was cleared.
    bool clearClip()
    {
        const bool wasLatched = clipLatched;
        clipLatched = false;
        return wasLatched;
    }

    int litSegments() const { return lampsFor (level); }
    int heldSegment() const { return lampsFor (peak) - 1; }

private:
    static int lampsFor (float value)
    {
        return (int) std::ceil (std::min (1.0f, value) * (float) segments);
    }
};
