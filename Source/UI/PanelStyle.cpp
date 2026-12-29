#include "PanelStyle.h"
#include "BinaryData.h"

namespace eon::style
{
namespace
{
struct UiFaces
{
    juce::Typeface::Ptr regular;
    juce::Typeface::Ptr semiBold;
};

const UiFaces& faces()
{
    // BinaryData outlives the process; cache both in-memory faces for every caller.
    static const UiFaces cached {
        juce::Typeface::createSystemTypefaceFor (EonUiAssets::IBMPlexSansRegular_ttf,
                                                 static_cast<size_t> (EonUiAssets::IBMPlexSansRegular_ttfSize)),
        juce::Typeface::createSystemTypefaceFor (EonUiAssets::IBMPlexSansSemiBold_ttf,
                                                 static_cast<size_t> (EonUiAssets::IBMPlexSansSemiBold_ttfSize))
    };
    return cached;
}
}

juce::Font font (float size, Weight weight, float tracking)
{
    const auto face = weight == Weight::semiBold ? faces().semiBold : faces().regular;
    return juce::Font (juce::FontOptions (face)
                           .withHeight (size)
                           .withKerningFactor (tracking)
                           .withHorizontalScale (1.0f));
}

juce::Font microFont()          { return font (micro); }
juce::Font compactCaptionFont() { return font (compactCaption); }
juce::Font labelFont()          { return font (label); }
juce::Font bodyFont()           { return font (body); }
juce::Font valueFont()          { return font (value); }
juce::Font titleFont()          { return font (title); }
juce::Font popupFont()          { return font (body); }
juce::Font popupHeaderFont()    { return font (label); }

juce::Font captionFont (DialGrade grade)
{
    return font (dialSpec (grade).caption);
}
}
