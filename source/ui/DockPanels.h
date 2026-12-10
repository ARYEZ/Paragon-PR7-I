#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include "PluginProcessor.h"
#include "ui/Icons.h"
#include "ui/SynthControls.h"

class UpdatePanel;

// The panels' shared style, and the SETTINGS page.

// Dark rounded panel with a small grey title, shared by the panels.
namespace DockStyle
{
    void drawPanel (juce::Graphics&, juce::Rectangle<float> area);
    void drawTitle (juce::Graphics&, juce::Rectangle<int> area, const juce::String& title);
}

//==============================================================================
// THE NOTE MAP's list (0.2.0): every MIDI note, 0 to 127, and the drum it plays (or none). Changing one makes the map
// CUSTOM (a copy of the layout chosen, with the change).
class SettingsPage final : public juce::Component,
                           private juce::ChangeListener,
                           private juce::Timer
{
public:
    SettingsPage (ParagonX1AudioProcessor&, UpdatePanel&);
    ~SettingsPage() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void visibilityChanged() override;

    // MIDI LINKS (PR7-K's stage 4f): one row per link, each with a button to remove it. For tests: the rows shown.
    int getNumLinkRows() const noexcept { return (int) linkRows.size(); }
    juce::TextButton* getRemoveButton (int row) { return row < (int) linkRows.size() ? linkRows[(size_t) row]->remove.get() : nullptr; }

    // CHECK FOR UPDATES (0.7.8), in ABOUT: the key (lit when a newer version is ready) and the daily check's switch.
    juce::TextButton& getCheckUpdatesKey() noexcept { return checkUpdatesKey; }
    juce::ToggleButton& getAutoUpdatesToggle() noexcept { return autoUpdates; }

    // ART STYLE (0.9.0), for tests: TRON, COMIC, GRID, YOUR PICTURE, CHOOSE PICTURE...
    juce::TextButton& getArtButton (int i) { juce::TextButton* b[] { &tronStyle, &comicStyle, &gridBackground, &pictureBackground, &choosePicture }; return *b[i]; }
    void refreshUpdates();   // the key's text and light, the switch from the settings file

private:
    void timerCallback() override;
    void rebuildLinks();

    struct LinkRow final : public juce::Component
    {
        juce::Label text;
        std::unique_ptr<juce::TextButton> remove;
        void resized() override;
    };
    std::vector<std::unique_ptr<LinkRow>> linkRows;
    juce::Viewport linkView;
    juce::Component linkList;
    juce::TextButton saveDefault { "SAVE AS DEFAULT" }, exportLinks { "EXPORT..." }, importLinks { "IMPORT..." }, clearLinks { "CLEAR ALL" };
    std::unique_ptr<juce::FileChooser> chooser;
    MidiLinks shownLinks;
    juce::Rectangle<int> midiArea;

    ParagonX1AudioProcessor& processor;
    juce::TextButton openFolder { "OPEN PRESETS FOLDER" };
    juce::TextButton obsidian { "OBSIDIAN" }, aurora { "AURORA" };   // FINISH (0.7.0)
    juce::Rectangle<int> keysArea, finishArea, rigsArea, aboutArea, artArea;
    void showFinish();
    // ART STYLE (0.9.0): the GUITAR page's look and what's behind the guitar.
    juce::TextButton tronStyle { "TRON" }, comicStyle { "COMIC" }, gridBackground { "GRID" }, pictureBackground { "YOUR PICTURE" },
                     choosePicture { "CHOOSE PICTURE..." };
    void showArt();
    std::unique_ptr<juce::FileChooser> pictureChooser;
    ParamControl namesChoice;
    UpdatePanel& updatePanel;
    juce::TextButton checkUpdatesKey { "CHECK FOR UPDATES" };
    juce::ToggleButton autoUpdates { "CHECK ONCE A DAY WHEN PR7-I OPENS" };

    void changeListenerCallback (juce::ChangeBroadcaster*) override { showFinish(); showArt(); }
};
