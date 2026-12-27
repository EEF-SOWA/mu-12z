// User presets: a saved preset restores every parameter, and a file that is not
// a valid preset leaves the parameters alone.

#include "RegressionHelpers.h"

using namespace tc_test;

int main()
{
    juce::ScopedJuceInitialiser_GUI juceInit;
    bool passed = true;

    const auto directory = juce::File::getSpecialLocation (juce::File::tempDirectory)
                               .getNonexistentChildFile ("mu-12z-preset-test", {});
    const ParamList saved { { ParamIDs::threshold, -31.5f }, { ParamIDs::ratio, 7.0f },
                            { ParamIDs::timeConstant, 4.0f }, { ParamIDs::linkMode, 2.0f },
                            { ParamIDs::transformer, 1.0f }, { ParamIDs::mix, 0.25f } };

    auto processor = makeProcessor (saved);
    PresetManager presets (processor->apvts, directory);
    auto value = [&] (const juce::String& id) { return processor->apvts.getRawParameterValue (id)->load(); };
    auto allSaved = [&]
    {
        for (const auto& [id, expected] : saved)
            if (std::abs (value (id) - expected) > 0.02f)
                return false;
        return true;
    };

    passed &= check (presets.getNames().isEmpty(), "no presets before the first save");
    passed &= check (presets.save ("Loud / Vocal"), "save succeeds");
    passed &= check (presets.getNames().size() == 1 && presets.getCurrentName() == presets.getNames()[0],
                     "the saved preset is listed and current");
    passed &= check (! presets.save ("   "), "a blank name is refused");

    // 1. Round trip.
    const auto name = presets.getNames()[0];
    processor->setCurrentProgram (3);
    setParam (*processor, ParamIDs::transformer, 0.0f);
    passed &= check (! allSaved(), "parameters moved away from the preset");
    passed &= check (presets.load (name) && allSaved(), "load restores the saved values");

    // 2. Malformed files change nothing.
    directory.getChildFile ("broken.xml").replaceWithText ("<PARAMETERS><PARAM id=\"ratio\"");
    directory.getChildFile ("foreign.xml").replaceWithText ("<OTHER><PARAM id=\"ratio\" value=\"1\"/></OTHER>");
    directory.getChildFile ("empty.xml").replaceWithText ("<PARAMETERS/>");
    for (const auto* bad : { "broken", "foreign", "empty", "missing" })
        passed &= check (! presets.load (bad) && allSaved() && presets.getCurrentName() == name,
                         "an invalid preset is ignored");

    // 3. Delete.
    passed &= check (presets.remove (name) && ! presets.exists (name) && presets.getCurrentName().isEmpty(),
                     "delete removes the file and clears the current name");

    directory.deleteRecursively();
    std::printf (passed ? "PASS\n" : "FAIL\n");
    return passed ? 0 : 1;
}
