#pragma once

#include <atomic>
#include <juce_audio_processors/juce_audio_processors.h>

/**
    User presets: one APVTS-state XML file per preset. Message thread only,
    except for the atomic marker the host may clear from any thread.
*/
class PresetManager
{
public:
    explicit PresetManager (juce::AudioProcessorValueTreeState& state,
                            juce::File presetDirectory = defaultDirectory());

    static juce::File defaultDirectory();

    const juce::File& getDirectory() const noexcept { return directory; }
    juce::StringArray getNames() const;
    bool exists (const juce::String& name) const;

    /** Writes the current parameters, replacing a preset of the same name. */
    bool save (const juce::String& name);
    /** Restores a preset; a missing or malformed file changes nothing. */
    bool load (const juce::String& name);
    bool remove (const juce::String& name);

    /** Name of the user preset in use, or empty when a factory program is. */
    juce::String getCurrentName() const;
    /** The host chose a program or restored a session: the name no longer applies. */
    void clearCurrent() noexcept { active.store (false); }

private:
    juce::File fileFor (const juce::String& name) const;
    void setCurrent (const juce::String& name);

    juce::AudioProcessorValueTreeState& apvts;
    const juce::File directory;
    juce::String currentName;
    std::atomic<bool> active { false };
};
