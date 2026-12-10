#include "DockPanels.h"
#include "NoteNames.h"

#include "Parameters.h"
#include "guitar/Tuning.h"
#include "ui/ArtStyle.h"
#include "ui/Finish.h"
#include "ui/ParagonLookAndFeel.h"
#include "ui/UpdatePanel.h"

namespace DockStyle
{
    void drawPanel (juce::Graphics& g, juce::Rectangle<float> area)
    {
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff0e0b0f), 0.0f, area.getY(),
                                                 juce::Colour (0xff09070a), 0.0f, area.getBottom(), false));
        g.fillRoundedRectangle (area, 8.0f);
        g.setColour (ParagonColours::panelEdge);
        g.drawRoundedRectangle (area.reduced (0.5f), 8.0f, 1.0f);
    }

    void drawTitle (juce::Graphics& g, juce::Rectangle<int> area, const juce::String& title)
    {
        g.setColour (ParagonColours::text.withAlpha (0.9f));
        g.setFont (juce::FontOptions (12.5f, juce::Font::bold));
        g.drawText (title, area, juce::Justification::centredLeft, false);
    }
}

namespace
{
    void styleButton (juce::TextButton& button, bool primary)
    {
        button.setColour (juce::TextButton::buttonColourId, primary ? ParagonColours::accentDim.withAlpha (0.6f) : juce::Colour (0xff151217));
        button.setColour (juce::TextButton::textColourOffId, primary ? ParagonColours::accent : ParagonColours::text);
    }
}

//==============================================================================
SettingsPage::SettingsPage (ParagonX1AudioProcessor& p, UpdatePanel& updates)
    : processor (p),
      namesChoice (p.getParameters(), ParamIDs::noteNames, "NOTE NAMES",
                   "How notes are named. C3: middle C (note 60) is C3, the low A (33) A0, as in Cubase and Yamaha. C4: middle C "
                   "is C4, the low A A1, as in Roland and most other software. Only the names change, never which note plays "
                   "what. Not part of a preset."),
      updatePanel (updates)
{
    // CHECK FOR UPDATES (0.7.8).
    checkUpdatesKey.setTooltip ("Ask GitHub whether there's a newer Paragon PR7-I, and what's new in it");
    checkUpdatesKey.onClick = [this] { updatePanel.open(); };
    autoUpdates.setTooltip ("When PR7-I's window opens, at most once a day, ask GitHub quietly: the key above lights up if "
                            "there's a newer version (nothing else is shown)");
    autoUpdates.setColour (juce::ToggleButton::textColourId, ParagonColours::text);
    autoUpdates.setColour (juce::ToggleButton::tickColourId, ParagonColours::accent);
    autoUpdates.setColour (juce::ToggleButton::tickDisabledColourId, ParagonColours::textDim);
    autoUpdates.onClick = [this] { updatePanel.setAutoUpdates (autoUpdates.getToggleState()); };
    addAndMakeVisible (checkUpdatesKey);
    addAndMakeVisible (autoUpdates);
    refreshUpdates();

    addAndMakeVisible (namesChoice);
    styleButton (openFolder, false);
    openFolder.onClick = [this]
    {
        processor.getRigLibrary().getFolder().createDirectory();
        processor.getRigLibrary().getFolder().startAsProcess();
    };

    obsidian.setTooltip ("OBSIDIAN: a pearl black unit, with black keys and knobs in neon pink-to-orange rings");
    aurora.setTooltip ("AURORA: a pearl white unit, with black keys and knobs in neon pink-to-orange rings");
    obsidian.onClick = [] { Finish::set (Finish::Type::obsidian); };
    aurora.onClick = [] { Finish::set (Finish::Type::aurora); };
    Finish::changes().addChangeListener (this);
    showFinish();

    for (auto* component : std::initializer_list<juce::Component*> { &openFolder, &obsidian, &aurora })
        addAndMakeVisible (component);

    // ART STYLE (0.9.0).
    tronStyle.setTooltip ("TRON: the glowing guitar on its red grid");
    comicStyle.setTooltip ("COMIC: the guitar painted as a poster's (copper metal, the accent stripes, every string drawn bold), on the grid drawn in comic ink");
    gridBackground.setTooltip ("The style's own grid behind the guitar");
    choosePicture.setTooltip ("Choose a picture of yours (JPG or PNG) to put behind the guitar. It's shown as it is, its colours untouched, "
                              "scaled to fill the window (16:9, such as 3200 x 1800, fits exactly). A copy is kept, so the original can move");
    tronStyle.onClick = [] { ArtStyle::setStyle (ArtStyle::Style::tron); };
    comicStyle.onClick = [] { ArtStyle::setStyle (ArtStyle::Style::comic); };
    gridBackground.onClick = [] { ArtStyle::setBackground (ArtStyle::Background::grid); };
    pictureBackground.onClick = [] { ArtStyle::setBackground (ArtStyle::Background::picture); };
    choosePicture.onClick = [this]
    {
        pictureChooser = std::make_unique<juce::FileChooser> ("Choose a background picture",
                                                              juce::File::getSpecialLocation (juce::File::userPicturesDirectory), "*.jpg;*.jpeg;*.png");
        pictureChooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                                     [this] (const juce::FileChooser& c)
                                     {
                                         const auto file = c.getResult();
                                         if (file.existsAsFile() && ! ArtStyle::choosePicture (file))
                                             juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, "Paragon PR7-I",
                                                                                     "That file couldn't be read as a picture. Choose a JPG or PNG.", {}, this);
                                     });
    };
    ArtStyle::changes().addChangeListener (this);
    for (auto* component : std::initializer_list<juce::Component*> { &tronStyle, &comicStyle, &gridBackground, &pictureBackground, &choosePicture })
        addAndMakeVisible (component);
    showArt();
    processor.rigBroadcaster.addChangeListener (this);

    // MIDI LINKS.
    for (auto* button : { &saveDefault, &exportLinks, &importLinks, &clearLinks })
    {
        styleButton (*button, button == &saveDefault);
        addAndMakeVisible (*button);
    }
    saveDefault.setTooltip ("A new PR7-I (in any project) starts with these links");
    exportLinks.setTooltip ("Save these links to a file, to back them up or use on another computer");
    importLinks.setTooltip ("Load links from a file saved with EXPORT");
    clearLinks.setTooltip ("Forget every link (undo isn't kept for links: EXPORT first if you might want them back)");
    saveDefault.onClick = [this] { processor.saveMidiLinksAsDefault(); };
    clearLinks.onClick = [this] { processor.setMidiLinks ({}); rebuildLinks(); };
    exportLinks.onClick = [this]
    {
        chooser = std::make_unique<juce::FileChooser> ("Export MIDI links", processor.getRigLibrary().getFolder().getChildFile ("MIDI Links.xml"), "*.xml");
        chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting,
                              [this] (const juce::FileChooser& c) { if (c.getResult() != juce::File()) processor.exportMidiLinks (c.getResult().withFileExtension ("xml")); });
    };
    importLinks.onClick = [this]
    {
        chooser = std::make_unique<juce::FileChooser> ("Import MIDI links", processor.getRigLibrary().getFolder(), "*.xml");
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                              [this] (const juce::FileChooser& c) { if (c.getResult().existsAsFile()) { processor.importMidiLinks (c.getResult()); rebuildLinks(); } });
    };
    linkView.setViewedComponent (&linkList, false);
    linkView.setScrollBarsShown (true, false);
    addAndMakeVisible (linkView);
    rebuildLinks();
    startTimerHz (4);
}

void SettingsPage::LinkRow::resized()
{
    auto area = getLocalBounds();
    remove->setBounds (area.removeFromRight (28).reduced (2));
    text.setBounds (area);
}

void SettingsPage::refreshUpdates()
{
    checkUpdatesKey.setButtonText (updatePanel.getKeyText());
    styleButton (checkUpdatesKey, updatePanel.isUpdateReady());
    autoUpdates.setToggleState (updatePanel.getAutoUpdates(), juce::dontSendNotification);
}

void SettingsPage::visibilityChanged()
{
    refreshUpdates();
    if (isVisible() && ! (processor.getMidiLinks() == shownLinks))
        rebuildLinks();
}

void SettingsPage::timerCallback()
{
    if (! (processor.getMidiLinks() == shownLinks))
        rebuildLinks();
    if (isVisible())
        repaint (keysArea);   // THE KEYSWITCHES name their notes as NOTE NAMES says
}

void SettingsPage::rebuildLinks()
{
    shownLinks = processor.getMidiLinks();
    linkRows.clear();
    for (const auto& link : shownLinks.links)
    {
        auto row = std::make_unique<LinkRow>();
        const auto* parameter = processor.getParameters().getParameter (link.parameterId);
        row->text.setText ("CC " + juce::String (link.controller) + "   " + juce::String::fromUTF8 ("\xe2\x86\x92") + "   "
                           + (parameter != nullptr ? parameter->getName (60) : link.parameterId), juce::dontSendNotification);
        row->text.setColour (juce::Label::textColourId, ParagonColours::text);
        row->text.setFont (juce::FontOptions (13.0f));
        row->remove = std::make_unique<juce::TextButton> ("X");
        row->remove->setTooltip ("Remove this link");
        const auto id = link.parameterId;
        row->remove->onClick = [this, id]
        {
            auto links = processor.getMidiLinks();
            links.forget (id);
            processor.setMidiLinks (links);
            juce::MessageManager::callAsync ([safe = juce::Component::SafePointer<SettingsPage> (this)] { if (safe != nullptr) safe->rebuildLinks(); });
        };
        row->addAndMakeVisible (row->text);
        row->addAndMakeVisible (*row->remove);
        linkList.addAndMakeVisible (*row);
        linkRows.push_back (std::move (row));
    }
    resized();
    repaint();
}

SettingsPage::~SettingsPage()
{
    stopTimer();
    processor.rigBroadcaster.removeChangeListener (this);
    Finish::changes().removeChangeListener (this);
    ArtStyle::changes().removeChangeListener (this);
}

void SettingsPage::showArt()
{
    // What's chosen is lit like the primary buttons; YOUR PICTURE only once there's a picture.
    styleButton (tronStyle, ArtStyle::getStyle() == ArtStyle::Style::tron);
    styleButton (comicStyle, ArtStyle::getStyle() == ArtStyle::Style::comic);
    styleButton (gridBackground, ! ArtStyle::showsPicture());
    styleButton (pictureBackground, ArtStyle::showsPicture());
    styleButton (choosePicture, false);
    const auto picture = ArtStyle::getPictureFile();
    pictureBackground.setEnabled (picture != juce::File());
    pictureBackground.setTooltip (picture != juce::File() ? "Your picture behind the guitar: " + picture.getFileName()
                                                          : juce::String ("Choose a picture first (CHOOSE PICTURE...)"));
    repaint();
}

void SettingsPage::showFinish()
{
    // The chosen finish is lit like the primary buttons.
    styleButton (obsidian, Finish::get() == Finish::Type::obsidian);
    styleButton (aurora, Finish::get() == Finish::Type::aurora);
    repaint();
}

void SettingsPage::paint (juce::Graphics& g)
{
    const auto section = [&g] (juce::Rectangle<int> area, const juce::String& title, const juce::String& body)
    {
        DockStyle::drawPanel (g, area.toFloat());
        auto inner = area.reduced (24, 18);
        g.setColour (ParagonColours::text);
        g.setFont (juce::FontOptions (16.0f, juce::Font::bold));
        g.drawText (title, inner.removeFromTop (24), juce::Justification::centredLeft, false);
        g.setColour (ParagonColours::textDim);
        g.setFont (juce::FontOptions (13.0f));
        g.drawFittedText (body, inner.removeFromTop (64), juce::Justification::topLeft, 4, 1.0f);
    };

    const auto note = [] (int n) { return notenames::name (n); };
    section (keysArea, "THE KEYSWITCHES", "Below the guitar's lowest note and above its highest, as your guitar instrument's "
                                          "defaults, so parts written for it play the same here:");
    {
        auto list = keysArea.reduced (24, 18).withTrimmedTop (84).withTrimmedBottom (ParamControl::knobHeight);
        const std::pair<juce::String, juce::String> keys[] {
            { note (0) + " to " + note (6), "Force string: " + note (0) + " the low A (string 7) ... " + note (6) + " the high E (string 1)" },
            { note (7), "Force string off" },
            { note (10), "Hand position: the fret is the key's velocity" },
            { note (11), "Hand position AUTO" },
            { note (12) + " / " + note (13), "SPLIT map (your own): palm mute at velocity 1-59, sustain at 60-119 (C#-1: as power chords)" },
            { note (12) + " / " + note (13), "FACTORY map: C-1 sustain, C#-1 palm mute (D#-1 / E-1: power chords)" },
            { note (108) + " / " + note (109) + " / " + note (110), "Picking mode: up / down / alternate" },
            { note (guitar::lowestNote) + " to " + note (guitar::highestNote), "The notes: low A open to the high E's 24th fret" } };
        g.setFont (juce::FontOptions (13.5f));
        for (const auto& [k, what] : keys)
        {
            auto row = list.removeFromTop (26);
            g.setColour (ParagonColours::accent);
            g.drawText (k, row.removeFromLeft (150), juce::Justification::centredLeft, false);
            g.setColour (ParagonColours::text);
            g.drawFittedText (what, row, juce::Justification::centredLeft, 1, 0.8f);
        }
    }
    section (finishArea, "FINISH",
             "The rack's colour: OBSIDIAN (pearl black) or AURORA (pearl white), both with black keys and knobs in neon pink-to-orange rings. "
             "Saved on this computer, so every Paragon PR7-I you open uses it.");
    section (artArea, "ART STYLE",
             "The GUITAR page's look: TRON (the glowing guitar on its red grid) or COMIC (the guitar painted as a poster's, on the grid "
             "drawn in comic ink). Behind it: the style's own GRID, or a picture of yours, shown as it is. Saved on this computer, "
             "so every Paragon PR7-I you open uses it.");
    section (rigsArea, "PRESETS", "Your presets are files in this folder, so you can back them up or share them:\n"
                                  + processor.getRigLibrary().getFolder().getFullPathName());
    section (midiArea, "MIDI LINKS", shownLinks.isEmpty()
                 ? juce::String ("None yet. Right-click a knob and choose MIDI learn, then move a knob or fader on your controller.")
                 : juce::String ("Your controller's knobs and faders, and the knobs they turn. Kept with the project; "
                                 "SAVE AS DEFAULT for every new PR7-I."));
    section (aboutArea, "ABOUT",
             juce::String ("Paragon PR7-I v") + JucePlugin_VersionString
                 + ". The PR7 family's guitar instrument: a 7-string in drop A played from MIDI, from takes you render or record "
                   "and import (none ship with it). Our own design and code, inspired by how commercial guitar instruments play. "
                   "Put PR7-G after it for amps, cabinets and effects. Free and open source under the GNU AGPLv3.\n"
                   "Built with JUCE (AGPLv3) and the Inter typeface (SIL OFL).");
}

void SettingsPage::resized()
{
    auto area = getLocalBounds();
    // THE KEYSWITCHES (and NOTE NAMES) down the left; PRESETS, MIDI LINKS and ABOUT down the right.
    // FINISH under them on the left.
    keysArea = area.removeFromLeft (area.getWidth() / 2 - 6);
    finishArea = keysArea.removeFromBottom (170);
    keysArea.removeFromBottom (12);
    area.removeFromLeft (12);
    rigsArea = area.removeFromTop (150);
    area.removeFromTop (12);
    artArea = area.removeFromTop (150);
    area.removeFromTop (12);
    aboutArea = area.removeFromBottom (196);
    area.removeFromBottom (12);
    midiArea = area;
    namesChoice.setBounds (keysArea.reduced (24, 18).removeFromBottom (ParamControl::knobHeight - 20).withWidth (140));
    auto midi = midiArea.reduced (24, 18).withTrimmedTop (84);
    auto buttons = midi.removeFromBottom (30);
    for (auto* button : { &saveDefault, &exportLinks, &importLinks, &clearLinks })
    {
        button->setBounds (buttons.removeFromLeft (button == &saveDefault ? 150 : 100));
        buttons.removeFromLeft (8);
    }
    midi.removeFromBottom (8);
    linkView.setBounds (midi);
    linkView.setVisible (! linkRows.empty());   // (nothing to show: the text above says how to make one)
    linkList.setSize (juce::jmax (10, midi.getWidth() - linkView.getScrollBarThickness()), (int) linkRows.size() * 26);
    for (size_t i = 0; i < linkRows.size(); ++i)
        linkRows[i]->setBounds (0, (int) i * 26, linkList.getWidth(), 24);

    openFolder.setBounds (rigsArea.reduced (24, 18).withTrimmedTop (82).removeFromTop (32).withWidth (220));
    auto artButtons = artArea.reduced (24, 18).withTrimmedTop (82).removeFromTop (32);
    for (auto* button : { &tronStyle, &comicStyle, &gridBackground, &pictureBackground, &choosePicture })
    {
        button->setBounds (artButtons.removeFromLeft (button == &choosePicture ? 170 : button == &pictureBackground ? 130 : 96));
        artButtons.removeFromLeft (button == &comicStyle ? 32 : 8);   // a wider gap between the style and the background
    }
    auto finishButtons = finishArea.reduced (24, 18).withTrimmedTop (98).removeFromTop (32);
    const auto buttonWidth = juce::jmin (150, (finishButtons.getWidth() - 12) / 2);
    obsidian.setBounds (finishButtons.removeFromLeft (buttonWidth));
    aurora.setBounds (finishButtons.withTrimmedLeft (12).removeFromLeft (buttonWidth));
    auto updateRow = aboutArea.reduced (24, 18).withTrimmedTop (122).removeFromTop (32);
    checkUpdatesKey.setBounds (updateRow.removeFromLeft (240));
    autoUpdates.setBounds (updateRow.withTrimmedLeft (16));
}
