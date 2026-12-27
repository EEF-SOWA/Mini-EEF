#pragma once

#include <JuceHeader.h>
#include "../Identifiers/ParamIDs.h"

// Editor-only value formatting.  The host-facing parameter text is part of the
// released automation surface and stays as it is.
inline juce::String editorValueText (const juce::String& id, double value)
{
    const auto isOneOf = [&id] (std::initializer_list<const char*> ids)
    {
        return std::any_of (ids.begin(), ids.end(), [&id] (const char* other) { return id == other; });
    };
    const auto withSign = [] (double v, int decimals, const juce::String& unit)
    {
        const auto magnitude = decimals == 0 ? juce::String (juce::roundToInt (std::abs (v)))
                                             : juce::String (std::abs (v), decimals);
        const bool isZero = magnitude.getDoubleValue() < 1.0e-9;
        return (isZero ? "" : v < 0.0 ? "-" : "+") + magnitude + unit;
    };
    const bool isOscillator = id.length() > 3 && id.startsWith ("osc") && juce::CharacterFunctions::isDigit (id[3]);

    if (isOscillator && id.endsWith ("Coarse"))
        return withSign (value, 0, " st");
    if (isOscillator && id.endsWith ("Fine"))
        return withSign (value, 1, " ct");
    if (isOscillator && id.endsWith ("Phase"))
        return juce::String (juce::roundToInt (value * 360.0)) + juce::String::charToString (0x00b0);
    if (isOscillator && id.endsWith ("Pan"))
    {
        const int amount = juce::roundToInt (std::abs (value) * 100.0);
        return amount == 0 ? juce::String ("C") : (value < 0.0 ? "L" : "R") + juce::String (amount);
    }
    if (id == ParamIDs::cutoff)
        return value < 999.5 ? juce::String (juce::roundToInt (value)) + " Hz"
                             : juce::String (value / 1000.0, 2) + " kHz";
    if (isOneOf ({ ParamIDs::lfoRate, ParamIDs::chorusRate }))
        return juce::String (value, 2) + " Hz";
    if (isOneOf ({ ParamIDs::attack, ParamIDs::decay, ParamIDs::release,
                   ParamIDs::filterAttack, ParamIDs::filterDecay, ParamIDs::filterRelease,
                   ParamIDs::delayTime, ParamIDs::chorusDepth }))
    {
        // juce::String (x, 0) prints full precision, so whole numbers are rounded.
        if (value < 0.09995)
            return juce::String (value * 1000.0, 1) + " ms";
        return value < 0.9995 ? juce::String (juce::roundToInt (value * 1000.0)) + " ms"
                              : juce::String (value, 2) + " s";
    }
    if (id == ParamIDs::unisonVoices)
        return "x" + juce::String (juce::roundToInt (value));
    if (id == ParamIDs::unisonDetune)
        return juce::String (value, 1) + " ct";
    if (id == ParamIDs::lfoPitch)
        return juce::String (value, 1) + " st";
    if (id == ParamIDs::filterEnvAmount || id.startsWith ("mod"))
        return withSign (value * 100.0, 0, " %");
    return juce::String (juce::roundToInt (value * 100.0)) + " %";
}
