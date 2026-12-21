#include "FactoryPresets.h"

#include "Limiter1976PresetData.h"

#include <algorithm>

namespace analog::asp_1976::shell {

namespace {

// The host program order. Never reorder or remove entries: hosts store program numbers.
// Append new presets at the end. Files in presets/ missing from this list are still embedded and
// follow the listed ones in alphabetical order.
const char *const programOrder[] = {
    "Default.aspreset",
    "Vocals/Album Ready Vocal.aspreset",
    "Vocals/Lead Vocal Steady.aspreset",
    "Vocals/Rap Vocal Grip.aspreset",
    "Vocals/Smooth Vocal.aspreset",
    "Vocals/Soft Voice Slam.aspreset",
    "Vocals/Vocal Attitude.aspreset",
    "Vocals/Vocal Backgrounds.aspreset",
    "Vocals/Vocal Bite.aspreset",
    "Vocals/Vocal Excite Parallel.aspreset",
    "Vocals/Vocal Up Front.aspreset",
    "Bass/Bass Dirt Parallel.aspreset",
    "Bass/Bass Fat and Warm.aspreset",
    "Bass/Bass Growl.aspreset",
    "Bass/Bass Hold.aspreset",
    "Bass/Bass In Your Face.aspreset",
    "Bass/Bass Limiter.aspreset",
    "Drums/All Buttons Crush.aspreset",
    "Drums/Drum Smash Parallel.aspreset",
    "Drums/Kick Punch.aspreset",
    "Drums/Overheads Hold.aspreset",
    "Drums/Room All Buttons.aspreset",
    "Drums/Room Mics.aspreset",
    "Drums/Snare Crack.aspreset",
    "Drums/Snare Smack.aspreset",
    "Drums/Thicker Drums.aspreset",
    "Guitar/Acoustic Strum.aspreset",
    "Guitar/Direct Guitar Drive.aspreset",
    "Guitar/Electric Guitars.aspreset",
    "Guitar/Heavy Rhythm Guitar.aspreset",
    "Guitar/Lead Guitar.aspreset",
    "Guitar/Strum All Buttons.aspreset",
    "Keys/Electric Piano.aspreset",
    "Keys/Endless Piano.aspreset",
    "Keys/Piano Beauty.aspreset",
    "Keys/Synth and Keys.aspreset",
    "Bus/Drum Bus.aspreset",
    "Bus/Peak Stop.aspreset",
    "Chains/Peaks Before Opto.aspreset",
    "Creative/Colour Only.aspreset",
    "Creative/Distorted Crush.aspreset",
};

juce::MemoryBlock resourceNamed(const juce::String &fileName) {
    for (int i = 0; i < Limiter1976PresetData::namedResourceListSize; ++i)
        if (fileName == Limiter1976PresetData::originalFilenames[i]) {
            int size = 0;
            const char *data =
                Limiter1976PresetData::getNamedResource(Limiter1976PresetData::namedResourceList[i], size);
            return juce::MemoryBlock(data, static_cast<size_t>(size));
        }
    return {};
}

std::vector<std::pair<juce::String, juce::MemoryBlock>> buildFactoryPresetFiles() {
    std::vector<std::pair<juce::String, juce::MemoryBlock>> files;
    juce::StringArray listed;
    for (const char *path : programOrder) {
        const juce::String relativePath(path);
        auto bytes = resourceNamed(relativePath.fromLastOccurrenceOf("/", false, false));
        if (bytes.getSize() == 0)
            continue;
        listed.add(relativePath.fromLastOccurrenceOf("/", false, false));
        files.emplace_back(relativePath, std::move(bytes));
    }
    juce::StringArray unlisted;
    for (int i = 0; i < Limiter1976PresetData::namedResourceListSize; ++i)
        if (!listed.contains(Limiter1976PresetData::originalFilenames[i]))
            unlisted.add(Limiter1976PresetData::originalFilenames[i]);
    unlisted.sort(true);
    for (const auto &name : unlisted)
        files.emplace_back(name, resourceNamed(name));
    return files;
}

} // namespace

const std::vector<std::pair<juce::String, juce::MemoryBlock>> &factoryPresetFiles() {
    static const auto files = buildFactoryPresetFiles();
    return files;
}

} // namespace analog::asp_1976::shell
