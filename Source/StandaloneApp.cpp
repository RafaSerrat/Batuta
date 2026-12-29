// 1.14: Batuta's app (Standalone). The same as JUCE's own, except that closing it (the red button, Cmd+Q,
// Quit in the menu) asks first when the song changed since it was saved: Save, Don't save, or Cancel.
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_gui_extra/juce_gui_extra.h>
#include <juce_audio_plugin_client/Standalone/juce_StandaloneFilterWindow.h>
#include "Editor.h"

#if JucePlugin_Build_Standalone && JUCE_USE_CUSTOM_PLUGIN_STANDALONE_APP

namespace {

// asks Batuta's window, if it's open and the song changed; `quit` runs when it's fine to close
void askThenQuit(juce::StandalonePluginHolder* holder, std::function<void()> quit) {
    auto* ed = holder != nullptr && holder->processor != nullptr ? dynamic_cast<BatutaEditor*>(holder->processor->getActiveEditor()) : nullptr;
    if (ed == nullptr) { quit(); return; }
    ed->askBeforeClosing(std::move(quit));
}

class BatutaWindow final : public juce::StandaloneFilterWindow {
public:
    BatutaWindow(const juce::String& title, juce::Colour c, juce::PropertySet* settings)
        : juce::StandaloneFilterWindow(title, c, settings, false) {}
    void closeButtonPressed() override {
        askThenQuit(pluginHolder.get(), [this] { pluginHolder->savePluginState(); juce::JUCEApplicationBase::quit(); });
    }
};

class BatutaApp final : public juce::JUCEApplication {
public:
    BatutaApp() {
        juce::PropertiesFile::Options o;
        o.applicationName = juce::CharPointer_UTF8(JucePlugin_Name);
        o.filenameSuffix = ".settings";
        o.osxLibrarySubFolder = "Application Support";
       #if JUCE_LINUX || JUCE_BSD
        o.folderName = "~/.config";
       #else
        o.folderName = "";
       #endif
        props.setStorageParameters(o);
    }
    const juce::String getApplicationName() override { return juce::CharPointer_UTF8(JucePlugin_Name); }
    const juce::String getApplicationVersion() override { return JucePlugin_VersionString; }
    bool moreThanOneInstanceAllowed() override { return true; }
    void anotherInstanceStarted(const juce::String&) override {}
    void initialise(const juce::String&) override {
        if (juce::Desktop::getInstance().getDisplays().displays.isEmpty()) return;
        window = std::make_unique<BatutaWindow>(getApplicationName(), juce::LookAndFeel::getDefaultLookAndFeel().findColour(juce::ResizableWindow::backgroundColourId),
                                                props.getUserSettings());
        window->setVisible(true);
    }
    void shutdown() override { window = nullptr; props.saveIfNeeded(); }
    void systemRequestedQuit() override {   // Cmd+Q, Quit in the menu, logging out
        if (window == nullptr) { quit(); return; }
        if (asking) return;
        asking = true;
        askThenQuit(window->pluginHolder.get(), [this] {
            if (window != nullptr) window->pluginHolder->savePluginState();
            juce::JUCEApplicationBase::quit();
        });
        juce::Timer::callAfterDelay(400, [this] { asking = false; });
    }
private:
    juce::ApplicationProperties props;
    std::unique_ptr<BatutaWindow> window;
    bool asking = false;
};

} // namespace

juce::JUCEApplicationBase* juce_CreateApplication() { return new BatutaApp(); }

#endif
