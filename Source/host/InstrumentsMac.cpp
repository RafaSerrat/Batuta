// Mac only: an Audio Unit's "Maker: Name" from macOS's catalogue, without loading the plugin.
// Kept in its own file: AudioToolbox's names (Component, Point...) stay out of the rest of the code.
#include <AudioToolbox/AudioToolbox.h>
#include <juce_core/juce_core.h>

static OSType batutaOsType(juce::String s) {
    s += "    ";
    return ((OSType)(juce::uint8)s[0] << 24) | ((OSType)(juce::uint8)s[1] << 16) | ((OSType)(juce::uint8)s[2] << 8) | (OSType)(juce::uint8)s[3];
}

juce::String batutaAudioUnitName(const juce::String& identifier) {
    // "AudioUnit:Synths/aumu,BBCS,Spit"
    const auto codes = juce::StringArray::fromTokens(identifier.fromLastOccurrenceOf("/", false, false), ",", "");
    if (codes.size() != 3) return {};
    AudioComponentDescription d{};
    d.componentType = batutaOsType(codes[0]);
    d.componentSubType = batutaOsType(codes[1]);
    d.componentManufacturer = batutaOsType(codes[2]);
    AudioComponent c = AudioComponentFindNext(nullptr, &d);
    if (c == nullptr) return {};
    CFStringRef cf = nullptr;
    juce::String out;
    if (AudioComponentCopyName(c, &cf) == noErr && cf != nullptr) {
        out = juce::String::fromCFString(cf);
        CFRelease(cf);
    }
    return out;
}
