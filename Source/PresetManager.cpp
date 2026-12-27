#include "PresetManager.h"

PresetManager::PresetManager (juce::AudioProcessorValueTreeState& state, juce::File presetDirectory)
    : apvts (state), directory (std::move (presetDirectory))
{
}

juce::File PresetManager::defaultDirectory()
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
        .getChildFile ("EON Audio/MU-12Z/Presets");
}

juce::File PresetManager::fileFor (const juce::String& name) const
{
    const auto legalName = juce::File::createLegalFileName (name.trim());
    return legalName.isEmpty() ? juce::File() : directory.getChildFile (legalName + ".xml");
}

juce::StringArray PresetManager::getNames() const
{
    juce::StringArray names;
    for (const auto& file : directory.findChildFiles (juce::File::findFiles, false, "*.xml"))
        names.add (file.getFileNameWithoutExtension());
    names.sortNatural();
    return names;
}

bool PresetManager::exists (const juce::String& name) const
{
    return fileFor (name).existsAsFile();
}

bool PresetManager::save (const juce::String& name)
{
    const auto file = fileFor (name);
    if (file == juce::File() || ! directory.createDirectory())
        return false;

    const auto xml = apvts.copyState().createXml();
    if (xml == nullptr || ! xml->writeTo (file))
        return false;

    setCurrent (file.getFileNameWithoutExtension());
    return true;
}

bool PresetManager::load (const juce::String& name)
{
    const auto file = fileFor (name);
    const auto xml = file.existsAsFile() ? juce::XmlDocument::parse (file) : nullptr;
    // An empty state would silently reset every parameter to its default.
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType()) || xml->getNumChildElements() == 0)
        return false;

    apvts.replaceState (juce::ValueTree::fromXml (*xml));
    setCurrent (file.getFileNameWithoutExtension());
    return true;
}

bool PresetManager::remove (const juce::String& name)
{
    const auto file = fileFor (name);
    if (! file.existsAsFile() || ! file.deleteFile())
        return false;

    if (getCurrentName() == file.getFileNameWithoutExtension())
        clearCurrent();
    return true;
}

juce::String PresetManager::getCurrentName() const
{
    return active.load() ? currentName : juce::String();
}

void PresetManager::setCurrent (const juce::String& name)
{
    currentName = name;
    active.store (true);
}
