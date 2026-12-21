#include "MainComponent.h"
#include "WindowFrame.h"

namespace rkapp {

class MainWindow : public juce::DocumentWindow {
public:
    explicit MainWindow(const juce::String& name)
        : DocumentWindow(name, rkui::palette().bg, DocumentWindow::allButtons) {
        setUsingNativeTitleBar(true);
        auto* content = new MainComponent();
        setContentOwned(content, true);
        setResizable(true, true);
        const juce::String saved = content->settings().getValue("window");
        if (saved.isEmpty() || !restoreWindowStateFromString(saved)) centreWithSize(getWidth(), getHeight());
        setVisible(true);
        // Only now the frame size is known: shrink and move the window until the title bar
        // with its buttons lies fully on the screen.
        fitOnScreen(*this);
        styleTitleBar(*this);
    }
    ~MainWindow() override {
        if (auto* mc = dynamic_cast<MainComponent*>(getContentComponent())) {
            mc->settings().setValue("window", getWindowStateAsString());
            mc->settings().saveIfNeeded();
        }
    }
    // Moved to another screen or the screen setup changed (resolution, scaling, taskbar).
    void parentSizeChanged() override {
        DocumentWindow::parentSizeChanged();
        fitOnScreen(*this);
    }
    void closeButtonPressed() override { juce::JUCEApplication::getInstance()->systemRequestedQuit(); }
    // After sleep or a display change macOS can drop what the window showed; only the parts
    // that animate would be drawn again. Coming back to the front redraws everything.
    void activeWindowStatusChanged() override {
        DocumentWindow::activeWindowStatusChanged();
        repaint();
    }
};

class RaumklangApplication : public juce::JUCEApplication {
public:
    const juce::String getApplicationName() override { return JUCE_APPLICATION_NAME_STRING; }
    const juce::String getApplicationVersion() override { return JUCE_APPLICATION_VERSION_STRING; }
    bool moreThanOneInstanceAllowed() override { return false; }

    void initialise(const juce::String& commandLine) override {
        // A crash leaves its call stack in Absturz.log, next to Audio.log and Update.log.
        juce::SystemStats::setApplicationCrashHandler([](void*) {
            const juce::File f = rkui::appDataFolder().getChildFile("Absturz.log");
            if (f.getSize() > 200 * 1024) f.deleteFile();
            f.appendText(juce::Time::getCurrentTime().toString(true, true) + "  Raumklang " + juce::String(JUCE_APPLICATION_VERSION_STRING) + "\n" +
                         juce::SystemStats::getStackBacktrace() + "\n");
        });
        window_ = std::make_unique<MainWindow>("Raumklang");
        openProjectFiles(commandLine);
    }

    void shutdown() override { window_.reset(); }
    void resumed() override {
        if (window_ != nullptr) window_->repaint();
    }

    void systemRequestedQuit() override {
        if (window_ != nullptr)
            if (auto* mc = dynamic_cast<MainComponent*>(window_->getContentComponent())) mc->saveNow();
        quit();
    }

    // macOS hands files from the Finder (double click on a .raumklang file) over here, also
    // when the app was not running yet; Windows and Linux pass them to a second instance.
    void anotherInstanceStarted(const juce::String& commandLine) override {
        if (window_ == nullptr) return;
        window_->toFront(true);
        openProjectFiles(commandLine);
    }

private:
    // Paths come space-separated, quoted where they contain spaces. Only the last project counts,
    // the app shows one project at a time.
    void openProjectFiles(const juce::String& commandLine) {
        juce::StringArray args;
        args.addTokens(commandLine, " ", "\"");
        juce::File project;
        for (auto a : args) {
            a = a.unquoted().trim();
            if (a.isEmpty() || !juce::File::isAbsolutePath(a)) continue;
            const juce::File f(a);
            if (f.hasFileExtension("raumklang") && f.existsAsFile()) project = f;
        }
        if (project == juce::File()) return;
        if (auto* mc = dynamic_cast<MainComponent*>(window_->getContentComponent())) mc->openProjectFile(project);
    }

    std::unique_ptr<MainWindow> window_;
};

} // namespace rkapp

START_JUCE_APPLICATION(rkapp::RaumklangApplication)
