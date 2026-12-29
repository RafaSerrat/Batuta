// 1.10: Batuta shares your orchestra and your song with Synthfonía (and anything else of Score Design Lab's): one file
// in your user folder, rewritten when they change. Synthfonía reads it on "Use Batuta's orchestra" / "Use Batuta's song".
#pragma once
#include <juce_core/juce_core.h>

namespace sdl {
// ~/Library/Application Support/Score Design Lab on a Mac (elsewhere the user's application data folder)
inline juce::File sharedFolder() {
   #if JUCE_MAC
    return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("Application Support/Score Design Lab");
   #else
    if (const char* t = std::getenv("SDL_SHARED_DIR")) return juce::File(juce::String(t));
    return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("Score Design Lab");
   #endif
}
inline juce::File sharedOrchestraFile() { return sharedFolder().getChildFile("Orchestra.xml"); }
}
