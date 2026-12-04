// The Standalone's application (JUCE_USE_CUSTOM_PLUGIN_STANDALONE_APP): JUCE's own StandaloneFilterApp
// (juce_audio_plugin_client_Standalone.cpp, JUCE 8.0.16) with one change, the close asks about an unsaved
// disk first (A120), and SysEx longer than a MidiBuffer holds goes around it (A145). Same settings file and window as
// JUCE's, so nothing the user set moves.
#include "Processor.h"

#include <deque>
#include <mutex>
#include <vector>

#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_audio_plugin_client/Standalone/juce_StandaloneFilterWindow.h>

namespace {

// DECISION A120: closing the window (or the system asking the app to quit) goes through the drive's prompt
// when the disk has unsaved writes; Cancel keeps the app open. A close while a dialog is up is ignored: Windows
// blocks it behind the modal dialog, Linux does not (juce_XWindowSystem_linux.cpp hands it to the window).
class TsWindow final : public juce::StandaloneFilterWindow {
public:
    using StandaloneFilterWindow::StandaloneFilterWindow;

    void closeButtonPressed() override {
        if (juce::ModalComponentManager::getInstance()->getNumModalComponents() > 0) return;
        auto* p = dynamic_cast<TsProcessor*>(pluginHolder->processor.get());
        if (p == nullptr) {
            quitNow();
            return;
        }
        p->drive().askThen([this] { quitNow(); });
    }

private:
    void quitNow() {
        pluginHolder->savePluginState();
        juce::JUCEApplicationBase::quit();
    }
};

// DECISION A145: JUCE's player carries MIDI in a MidiBuffer, which refuses a message over 65,535 bytes (a program
// BankSet is 73,928). Out: the firmware's message (TsProcessor::takeLongMidiOut, 30 Hz) is sent on the player's MIDI
// output from a thread of its own, since a send can last the wire's time (WinMM's sendMessageNow waits until a cable
// has carried it: about 24 s). An audio callback learns the port as the player does (JUCE's StandalonePluginHolder),
// so a port the device manager closes is never used: it stops the callbacks first, and waits for a send under way.
// In: a message from any enabled input goes to the processor's MIDI in (receiveLongMidi) through the message thread.
// ponytail: so a short message a sender puts right behind a long one (within a few ms) can reach the OS first; taking
// over the Standalone's whole MIDI input would keep the order.
class LongSysex final : private juce::AudioIODeviceCallback,
                        private juce::MidiInputCallback,
                        private juce::AsyncUpdater,
                        private juce::Timer,
                        private juce::Thread {
public:
    explicit LongSysex(juce::StandalonePluginHolder& h) : juce::Thread("TS Reborn SysEx out"), h_(h) {
        startThread();
        h_.deviceManager.addAudioCallback(this);
        h_.deviceManager.addMidiInputDeviceCallback({}, this);
        startTimerHz(30);
    }

    ~LongSysex() override {
        stopTimer();
        h_.deviceManager.removeMidiInputDeviceCallback({}, this);
        cancelPendingUpdate();
        h_.deviceManager.removeAudioCallback(this);  // audioDeviceStopped: waits for a send under way
        signalThreadShouldExit();
        notify();
        stopThread(-1);
    }

private:
    TsProcessor* proc() const { return dynamic_cast<TsProcessor*>(h_.processor.get()); }  // message thread

    void timerCallback() override {
        std::vector<uint8_t> m;
        auto* p = proc();
        if (p == nullptr || !p->takeLongMidiOut(m)) return;
        {
            const std::lock_guard<std::mutex> lock(outMu_);
            out_.push_back(std::move(m));
        }
        notify();
    }

    void run() override {
        while (!threadShouldExit()) {
            std::vector<uint8_t> m;
            {
                const std::lock_guard<std::mutex> lock(outMu_);
                if (!out_.empty()) {
                    m = std::move(out_.front());
                    out_.pop_front();
                }
            }
            if (m.empty()) {
                wait(-1);
                continue;
            }
            const std::lock_guard<std::mutex> lock(portMu_);
            if (port_ != nullptr) port_->sendMessageNow(juce::MidiMessage(m.data(), static_cast<int>(m.size())));
        }
    }

    void audioDeviceAboutToStart(juce::AudioIODevice*) override {
        const std::lock_guard<std::mutex> lock(portMu_);
        port_ = h_.deviceManager.getDefaultMidiOutput();
    }

    void audioDeviceStopped() override {
        const std::lock_guard<std::mutex> lock(portMu_);
        port_ = nullptr;
    }

    // A second callback gets its own output buffers, which the device manager adds into the player's: silence.
    void audioDeviceIOCallbackWithContext(const float* const*, int, float* const* out, int numOut, int n,
                                          const juce::AudioIODeviceCallbackContext&) override {
        for (int c = 0; c < numOut; ++c)
            if (out[c] != nullptr) juce::FloatVectorOperations::clear(out[c], n);
    }

    void handleIncomingMidiMessage(juce::MidiInput*, const juce::MidiMessage& m) override {  // a MIDI thread
        if (m.getRawDataSize() <= TsProcessor::kMidiBufferMax) return;  // the player's MidiBuffer takes it
        {
            const std::lock_guard<std::mutex> lock(inMu_);
            in_.emplace_back(m.getRawData(), m.getRawData() + m.getRawDataSize());
        }
        triggerAsyncUpdate();
    }

    void handleAsyncUpdate() override {
        std::deque<std::vector<uint8_t>> in;
        {
            const std::lock_guard<std::mutex> lock(inMu_);
            in.swap(in_);
        }
        if (auto* p = proc())
            for (auto& m : in) p->receiveLongMidi(std::move(m));
    }

    juce::StandalonePluginHolder& h_;
    std::mutex outMu_, portMu_, inMu_;
    std::deque<std::vector<uint8_t>> out_, in_;
    juce::MidiOutput* port_ = nullptr;  // under portMu_
};

class TsApp final : public juce::JUCEApplication {
public:
    TsApp() {
        juce::PropertiesFile::Options options;
        options.applicationName = juce::CharPointer_UTF8(JucePlugin_Name);
        options.filenameSuffix = ".settings";
        options.osxLibrarySubFolder = "Application Support";
#if JUCE_LINUX || JUCE_BSD
        options.folderName = "~/.config";
#else
        options.folderName = "";
#endif
        appProperties_.setStorageParameters(options);
    }

    const juce::String getApplicationName() override { return juce::CharPointer_UTF8(JucePlugin_Name); }
    const juce::String getApplicationVersion() override { return JucePlugin_VersionString; }
    bool moreThanOneInstanceAllowed() override { return true; }
    void anotherInstanceStarted(const juce::String&) override {}

    void initialise(const juce::String&) override {
        if (juce::Desktop::getInstance().getDisplays().displays.isEmpty()) {  // no display: audio only, as JUCE's
            holder_ = holder();
            longSysex_ = std::make_unique<LongSysex>(*holder_);
            return;
        }
        window_ = std::make_unique<TsWindow>(
            getApplicationName(),
            juce::LookAndFeel::getDefaultLookAndFeel().findColour(juce::ResizableWindow::backgroundColourId),
            holder());
        window_->setVisible(true);
        longSysex_ = std::make_unique<LongSysex>(*window_->getPluginHolder());
    }

    void shutdown() override {
        longSysex_ = nullptr;  // before the device manager it uses
        holder_ = nullptr;
        window_ = nullptr;
        appProperties_.saveIfNeeded();
    }

    // As JUCE's: open dialogs are cancelled first and the request comes back 100 ms later; then the close
    // (with its prompt, A120).
    void systemRequestedQuit() override {
        if (juce::ModalComponentManager::getInstance()->cancelAllModalComponents()) {
            juce::Timer::callAfterDelay(100, [] {
                if (auto* app = juce::JUCEApplicationBase::getInstance()) app->systemRequestedQuit();
            });
            return;
        }
        if (window_ != nullptr) {
            window_->closeButtonPressed();
            return;
        }
        if (holder_ != nullptr) holder_->savePluginState();
        quit();
    }

private:
    std::unique_ptr<juce::StandalonePluginHolder> holder() {
        return std::make_unique<juce::StandalonePluginHolder>(appProperties_.getUserSettings(), false);
    }

    juce::ApplicationProperties appProperties_;
    std::unique_ptr<TsWindow> window_;
    std::unique_ptr<juce::StandalonePluginHolder> holder_;
    std::unique_ptr<LongSysex> longSysex_;  // A145
};

}  // namespace

juce::JUCEApplicationBase* juce_CreateApplication();
juce::JUCEApplicationBase* juce_CreateApplication() { return new TsApp(); }
