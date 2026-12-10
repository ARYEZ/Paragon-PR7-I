// THE PLUGIN (PR7-I 0.2.0): an instrument playing the guitar folder's takes; importing through it; projects, presets,
// undo, MIDI learn; the window (its tabs, the GUITAR page, the fretboard).
#include "TestUtils.h"

#include "NoteNames.h"
#include "Parameters.h"
#include "PluginEditor.h"
#include "PluginProcessor.h"
#include "ui/ArtStyle.h"
#include "ui/Finish.h"
#include "ui/ParagonLookAndFeel.h"
#include "ui/PedalBody.h"

#include <juce_audio_formats/juce_audio_formats.h>

using namespace guitar;

namespace
{
    juce::File temp (const juce::String& name)
    {
        auto f = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("PR7-I plugin tests").getChildFile (name);
        f.deleteRecursively();
        f.createDirectory();
        return f;
    }

    // A processor with its presets (and so its "guitar chosen last") in a folder of its own.
    struct Plugin
    {
        ParagonX1AudioProcessor p;
        juce::File folder;
        explicit Plugin (const juce::String& name = "Plugin") : folder (temp (name))   // (0.7.5: two at once need two folders)
        {
            p.useRigFolder (folder.getChildFile ("Rigs"));
            p.setPlayConfigDetails (0, 2, sampleRate, blockSize);
            p.setNonRealtime (true);   // as bouncing: streamed takes wait for the disk (blocks here run far faster than real time)
            p.getParameters().getParameter (ParamIDs::variation)->setValueNotifyingHost (0.0f);   // the takes exactly (levels measured)
            p.prepareToPlay (sampleRate, blockSize);
        }
        // Plays `blocks` blocks, `events` (note, velocity: 0 off) at the first block's start; MAIN's left channel back.
        std::vector<float> play (int blocks, std::vector<std::pair<int, int>> events = {})
        {
            std::vector<float> out;
            for (int b = 0; b < blocks; ++b)
            {
                juce::AudioBuffer<float> buffer (2, blockSize);
                juce::MidiBuffer midi;
                if (b == 0)
                    for (const auto& [note, velocity] : events)
                        midi.addEvent (velocity > 0 ? juce::MidiMessage::noteOn (1, note, (juce::uint8) velocity)
                                                    : juce::MidiMessage::noteOff (1, note), 0);
                p.processBlock (buffer, midi);
                out.insert (out.end(), buffer.getReadPointer (0), buffer.getReadPointer (0) + blockSize);
            }
            return out;
        }
    };

    // A made-up render of a string's list (tones at each take's pitch, a little late), as a WAV file at 8 kHz.
    juce::File fakeRenderFile (int string, const juce::File& file, Articulation a = Articulation::sustain)
    {
        constexpr double rate = 8000.0;
        std::vector<float> audio ((size_t) (renders::lengthSeconds (a, string) * rate), 0.0f);
        for (const auto& take : renders::takes (a, string))
        {
            const auto hz = guitar::frequencyOf (take.note());
            const auto start = (int) ((take.noteSeconds + 0.015) * rate);
            const auto overtone = hz * (2.0 + take.roundRobin);   // each round-robin its own recording
            for (int i = 0; i < (int) (renders::spec (a).holdSeconds * rate); ++i)
                audio[(size_t) (start + i)] += (0.2f + 0.3f * (float) take.layer) * std::exp (-0.6f * (float) i / (float) rate)
                                             * (float) (std::sin (juce::MathConstants<double>::twoPi * hz * i / rate)
                                                        + (overtone < 3600.0 ? 0.3 * std::sin (juce::MathConstants<double>::twoPi * overtone * i / rate) : 0.0));
        }
        juce::WavAudioFormat wav;
        file.deleteFile();
        std::unique_ptr<juce::OutputStream> stream (file.createOutputStream().release());
        auto writer = wav.createWriterFor (stream, juce::AudioFormatWriterOptions().withSampleRate (rate).withNumChannels (1).withBitsPerSample (24));
        const float* channels[] { audio.data() };
        writer->writeFromFloatArrays (channels, 1, (int) audio.size());
        return file;
    }

    template <typename Type>
    void findAll (juce::Component& parent, std::vector<Type*>& found)
    {
        for (auto* child : parent.getChildren())
        {
            if (auto* match = dynamic_cast<Type*> (child))
                found.push_back (match);
            findAll (*child, found);
        }
    }

    // Every visible component sits inside its parent and has some size.
    void checkLayout (juce::Component& parent, const juce::String& path)
    {
        for (auto* child : parent.getChildren())
        {
            if (! child->isVisible() || dynamic_cast<juce::TooltipWindow*> (child) != nullptr)
                continue;
            INFO (path << " / " << child->getName() << " " << child->getBounds().toString());
            CHECK (parent.getLocalBounds().contains (child->getBounds()));
            CHECK (child->getWidth() > 0);
            if (dynamic_cast<juce::ListBox*> (child) == nullptr)   // (a list box keeps a row for every row that fits, used or not)
                checkLayout (*child, path + " / " + child->getName());
        }
    }
}

TEST_CASE ("PR7-I is an instrument: no audio in, MIDI in, one output (mono or stereo)", "[plugin]")
{
    ParagonX1AudioProcessor p;
    CHECK (p.acceptsMidi());
    CHECK_FALSE (p.producesMidi());
    CHECK (p.getBusCount (true) == 0);
    CHECK (p.getBusCount (false) == 1);
    juce::AudioProcessor::BusesLayout stereo, mono, withInput;
    stereo.outputBuses.add (juce::AudioChannelSet::stereo());
    mono.outputBuses.add (juce::AudioChannelSet::mono());
    withInput.inputBuses.add (juce::AudioChannelSet::stereo());
    withInput.outputBuses.add (juce::AudioChannelSet::stereo());
    CHECK (p.checkBusesLayoutSupported (stereo));
    CHECK (p.checkBusesLayoutSupported (mono));
    CHECK_FALSE (p.checkBusesLayoutSupported (withInput));
    CHECK (juce::String (JucePlugin_Name) == "Paragon PR7-I");
}

TEST_CASE ("THE PLUGIN: a render imported, the guitar folder loaded, notes played on their strings; OUTPUT, TONE, BYPASS", "[plugin]")
{
    Plugin t;
    const auto guitarFolder = t.folder.getChildFile ("My Guitar");
    t.p.setGuitarFolder (guitarFolder);
    REQUIRE (t.p.waitUntilIdle (10000));
    CHECK (t.p.getLibrary()->isEmpty());
    CHECK (t.play (40, { { 45, 100 } }) == std::vector<float> ((size_t) (40 * blockSize), 0.0f));   // nothing to play yet

    // IMPORT A RENDER through the plugin (in the background): the A string's takes in the folder, the guitar reloaded.
    const auto render = fakeRenderFile (2, t.folder.getChildFile ("A string.wav"));
    t.p.startImport (render, Articulation::sustain, 2);
    REQUIRE (t.p.waitUntilIdle (60000));
    CHECK (t.p.getImportReport (Articulation::sustain, 2) == "300 notes imported, all in tune");
    CHECK (t.p.getLibrary()->count (Articulation::sustain, 2) == 300);
    CHECK (guitarFolder.getChildFile ("Sustain/s2_f00_l1_d_r0.wav").existsAsFile());
    CHECK (t.p.getImportReport (Articulation::sustain, 3).isEmpty());

    // A2 on the A string at its pitch, at OUTPUT's -6 dB; the guitar says where it's played.
    t.play (1, { { 45, 120 } });
    const auto out = t.play (100);
    const auto atPitch = levelAt (out, 110.0, 4000, 19200);
    CHECK (atPitch > 0.1);                                    // A2's pitch...
    CHECK (levelAt (out, 116.5, 4000, 19200) < 0.2 * atPitch);   // ... not a semitone off (that would be as loud)
    const auto level = rms (out, 4000, 24000);
    CHECK (level > 0.1);
    CHECK (t.p.getGuitar().getSounding (2).fret == 0);
    CHECK (t.p.getActiveVoices() == 1);

    // OUTPUT +6 dB: twice as loud. TONE at 1 kHz: a high note quieter, the A2 hardly touched.
    t.p.setParameterNow (ParamIDs::outputGain, 0.0f);
    t.play (10);
    CHECK_THAT (rms (t.play (40), 0, 8000) / rms (out, 16000, 24000), WithinAbs (2.0 * std::exp (-0.6 * (50 * 256) / sampleRate), 0.15));
    t.p.setParameterNow (ParamIDs::tone, 1000.0f);
    t.play (10);
    CHECK (rms (t.play (40), 0, 8000) > 0.5 * rms (out, 16000, 24000));

    // BYPASS: silence.
    t.p.setParameterNow (ParamIDs::bypass, 1.0f);
    t.play (20);
    CHECK (rms (t.play (10), 0, 2560) < 1.0e-6);

    // An import of the wrong file: refused, said on the row, nothing changed.
    t.p.startImport (render, Articulation::sustain, 4);
    REQUIRE (t.p.waitUntilIdle (60000));
    CHECK (t.p.getImportReport (Articulation::sustain, 4).contains ("aren't the pitch"));
    CHECK (t.p.getLibrary()->count (Articulation::sustain, 4) == 0);
}

TEST_CASE ("THE PLUGIN: the project keeps the guitar's folder, settings, preset and MIDI links; a new one starts on the folder chosen last", "[plugin]")
{
    juce::MemoryBlock state;
    const auto folder = temp ("Project");
    {
        Plugin t;
        t.p.setGuitarFolder (folder.getChildFile ("Guitar A"));
        t.p.setParameterNow (ParamIDs::fretMode, 1.0f);
        t.p.setParameterNow (ParamIDs::handPosition, 7.0f);
        MidiLinks links;
        links.link (20, ParamIDs::tone);
        t.p.setMidiLinks (links);
        t.p.getStateInformation (state);
        // A new instance on this computer: the folder chosen last.
        ParagonX1AudioProcessor again;
        again.useRigFolder (t.folder.getChildFile ("Rigs"));
        REQUIRE (again.waitUntilIdle (5000));
    }
    Plugin t;
    t.p.setStateInformation (state.getData(), (int) state.getSize());
    REQUIRE (t.p.waitUntilIdle (5000));
    CHECK (t.p.getGuitarFolder() == folder.getChildFile ("Guitar A"));
    CHECK (juce::roundToInt (t.p.getParameters().getRawParameterValue (ParamIDs::fretMode)->load()) == 1);
    CHECK (t.p.getGuitarSettings().hand == 7);
    CHECK (t.p.getGuitarSettings().fretMode == FretMode::polyphonic);
    CHECK (t.p.getMidiLinks().controllerFor (ParamIDs::tone) == 20);
    CHECK (t.p.getGuitarSettings().forceString == -1);   // FORCE STRING's "Off"
    t.p.setParameterNow (ParamIDs::forceString, 1.0f);
    CHECK (t.p.getGuitarSettings().forceString == 0);    // "String 7 (low A)"
}

TEST_CASE ("PRESETS: their own folder; ways of playing; saved, loaded, stepped; undo", "[plugin][rigs]")
{
    Plugin t;
    CHECK (RigLibrary().getFolder().getParentDirectory().getFileName() == "Paragon PR7-I");
    auto& library = t.p.getRigLibrary();
    juce::StringArray names;
    for (const auto& e : library.getEntries())
        if (e.isFactory)
            names.add (e.rig.name);
    CHECK (names == juce::StringArray { "Init", "Tight Rhythm", "Chords", "Lead Up The Neck", "Down Picked" });

    const auto* chords = library.findFactory ("Chords");
    REQUIRE (chords != nullptr);
    t.p.loadRig (*chords);
    t.p.flushUndoStep();
    CHECK (t.p.getGuitarSettings().fretMode == FretMode::polyphonic);
    CHECK (t.p.getCurrentRig().name == "Chords");
    CHECK_FALSE (t.p.isRigModified());

    // An edit marks it changed; undo takes it back (and the preset's name stays).
    t.p.setParameterNow (ParamIDs::release, 0.3f);
    t.p.flushUndoStep();
    CHECK (t.p.isRigModified());
    t.p.undo();
    CHECK_THAT (t.p.getGuitarSettings().releaseSeconds, WithinAbs (0.12, 0.002));
    t.p.redo();
    CHECK_THAT (t.p.getGuitarSettings().releaseSeconds, WithinAbs (0.3, 0.002));

    // SAVE AS: a user preset with the guitar's settings; loading Init and back brings them.
    REQUIRE (t.p.saveCurrentRigAs ("My Chords"));
    CHECK (t.p.getCurrentRig().isUserRig());
    t.p.loadRig (*library.findFactory ("Init"));
    CHECK (t.p.getGuitarSettings().fretMode == FretMode::natural);
    const auto* mine = library.find (t.p.getCurrentRig().file);
    CHECK (mine == nullptr);
    for (const auto& e : library.getEntries())
        if (e.rig.name == "My Chords")
            t.p.loadRig (e);
    CHECK (t.p.getGuitarSettings().fretMode == FretMode::polyphonic);
    CHECK_THAT (t.p.getGuitarSettings().releaseSeconds, WithinAbs (0.3, 0.002));
    // OUTPUT isn't part of a preset.
    CHECK (ParamIDs::notInRigs.contains (ParamIDs::outputGain));
}

TEST_CASE ("MIDI LEARN: a knob learns the controller moved next", "[plugin]")
{
    Plugin t;
    t.p.startMidiLearn (ParamIDs::velocityToVolume);
    t.p.controllerForTest (21, 0.25f);
    t.p.finishMidiLearn();
    CHECK (t.p.getMidiLinks().controllerFor (ParamIDs::velocityToVolume) == 21);
    t.p.controllerForTest (21, 1.0f);
    CHECK_THAT (t.p.getGuitarSettings().velocityToVolume, WithinAbs (1.0, 0.01));
}

TEST_CASE ("The window opens as big as fits above the taskbar, up to 1824 x 1026", "[ui]")
{
    using Editor = ParagonX1AudioProcessorEditor;
    const auto fullHd = Editor::openingSize ({ 1920, 1040 });
    CHECK (fullHd == juce::Point<int> (1706, 959));
    CHECK (Editor::openingSize ({ 2560, 1400 }) == juce::Point<int> (1824, 1026));
    CHECK (Editor::openingSize ({ 800, 600 }).x == 960);   // never below the smallest size
}

TEST_CASE ("THE WINDOW: GUITAR, RENDERS, PRESETS and SETTINGS tabs; the GUITAR page lights the notes played; the fretboard strip", "[ui]")
{
    Plugin t;
    // A guitar of short tones in memory, every string and fret.
    auto library = std::make_shared<Library>();
    for (int s = 0; s < numStrings; ++s)
        for (int f = 0; f <= numFrets; ++f)
        {
            auto take = std::make_shared<Take>();
            take->sampleRate = 8000.0;
            for (int i = 0; i < 16000; ++i)
                take->head.push_back (0.3f * (float) std::sin (juce::MathConstants<double>::twoPi * guitar::frequencyOf (noteOf (s, f)) * i / 8000.0));
            take->frames = (juce::int64) take->head.size();
            library->add (Articulation::sustain, s, f, 1, Stroke::down, 0, take);
        }
    t.p.setLibraryForTest (library);
    REQUIRE (t.p.waitUntilIdle (5000));

    std::unique_ptr<juce::AudioProcessorEditor> editor (t.p.createEditor());
    editor->setSize (1600, 900);
    auto* view = dynamic_cast<MainView*> (editor->getChildComponent (0));
    REQUIRE (view != nullptr);
    CHECK (view->getPage() == MainView::Page::guitar);
    CHECK (view->getGuitarView().isVisible());
    CHECK_FALSE (view->getRendersPage().isVisible());
    CHECK_FALSE (view->getFretboard().isVisible());   // (the GUITAR page has its own neck)
    CHECK (view->findChildWithID ("drumsTab") == nullptr);
    std::vector<juce::MidiKeyboardComponent*> keyboards;
    findAll (*view, keyboards);
    CHECK (keyboards.empty());   // no on-screen keyboard (PR7-D 0.41.0, the owner's ask)
    checkLayout (*view, "guitar");

    std::vector<juce::Button*> tabs;
    for (const auto* id : { "guitarTab", "rendersTab", "presetsTab", "settingsTab" })
    {
        auto* tab = dynamic_cast<juce::Button*> (view->findChildWithID (id));
        INFO (id);
        REQUIRE (tab != nullptr);
        CHECK (tab->getBottom() < 64);
        if (! tabs.empty())
            CHECK (tab->getX() >= tabs.back()->getRight());
        tabs.push_back (tab);
    }
    view->showPage (MainView::Page::renders);
    CHECK (view->getRendersPage().isVisible());
    CHECK_FALSE (view->getGuitarView().isVisible());
    CHECK (view->getFretboard().isVisible());
    CHECK (tabs[1]->getToggleState());
    checkLayout (*view, "renders");
    view->showPage (MainView::Page::presets);
    CHECK_FALSE (view->getRendersPage().isVisible());
    CHECK (tabs[2]->getToggleState());
    checkLayout (*view, "presets");
    view->showPage (MainView::Page::settings);
    CHECK (view->getSettingsPage().isVisible());
    checkLayout (*view, "settings");
    view->showPage (MainView::Page::guitar);
    CHECK (view->getGuitarView().isVisible());

    // The rows of RENDERS: each string's, what's there for it.
    CHECK (view->getRendersPage().getRow (0).getStatus().startsWith ("25 different takes (the other 275"));   // (0.6.1: what's there, not "of 300")
    view->getRendersPage().refresh();
    CHECK (view->getRendersPage().getGuitarStatus().contains ("175 takes"));

    // A power chord on the low strings: the fretboard lights the strings and frets it's played on.
    t.play (2, { { 33, 100 }, { 40, 100 }, { 45, 100 } });
    view->getFretboard().refresh();
    view->getGuitarView().refresh();
    CHECK (view->getFretboard().shownFret (0) == 0);
    CHECK (view->getFretboard().shownFret (1) == 0);
    CHECK (view->getFretboard().shownFret (2) == 0);
    CHECK (view->getFretboard().shownFret (3) == -1);
    for (int s = 0; s < 4; ++s)
        CHECK (view->getGuitarView().shownFret (s) == view->getFretboard().shownFret (s));
    t.play (2, { { 33, 0 }, { 40, 0 }, { 45, 0 }, { 38, 100 } });
    t.play (2);
    view->getFretboard().refresh();
    view->getGuitarView().refresh();
    CHECK (view->getFretboard().shownFret (0) == 5);
    CHECK (view->getFretboard().shownFret (2) == -1);
    CHECK (view->getGuitarView().shownFret (0) == 5);
    CHECK (view->getGuitarView().getNowPlayingText().startsWith (notenames::name (38)));
    // THE GUITAR page's neck: the render's frets as on a real neck (the 12th two-thirds of the way to the 24th), the nut
    // on the right, the low A's string on top, the notes on their strings.
    const auto& neck = view->getGuitarView();
    CHECK_THAT ((neck.fretX (12) - neck.fretX (0)) / (neck.fretX (24) - neck.fretX (0)), WithinAbs (2.0 / 3.0, 0.001));
    CHECK (neck.fretX (0) > neck.fretX (24));
    CHECK (neck.noteCentre (0, 5).y < neck.noteCentre (6, 5).y);
    CHECK (neck.fretAt (neck.noteCentre (0, 7).x) == 7);
    CHECK (neck.fretAt (neck.fretX (0) - 5.0f) == 0);
    // The fret wires as on a real neck: the 12th halfway to the bridge's end of the neck's span (2/3 of the drawn neck).
    const auto& board = view->getFretboard();
    CHECK_THAT ((board.fretX (12) - board.fretX (0)) / (board.fretX (24) - board.fretX (0)), WithinAbs (2.0 / 3.0, 0.001));

    // The colours: pink on the low A to orange on the high E, all in the family's range (318 to 42 degrees).
    for (int s = 0; s < numStrings; ++s)
    {
        const auto hue = Fretboard::stringColour (s).getHue() * 360.0f;
        INFO (s << ": " << hue);
        CHECK ((hue >= 318.0f || hue <= 42.0f));
    }
}

TEST_CASE ("0.2.2: VARIATION off by default, and in projects and presets saved before (0.2.1's 50% was never chosen)", "[plugin]")
{
    Plugin t;
    CHECK (t.p.getGuitarSettings().variation == 0.0f);
    // A 0.2.1 project: VARIATION stored at 50%, no state version.
    t.p.setParameterNow (ParamIDs::variation, 0.5f);
    juce::MemoryBlock state;
    t.p.getStateInformation (state);
    auto xml = juce::AudioProcessor::getXmlFromBinary (state.getData(), (int) state.getSize());
    REQUIRE (xml != nullptr);
    xml->removeAttribute ("stateVersion");
    juce::MemoryBlock old;
    juce::AudioProcessor::copyXmlToBinary (*xml, old);
    Plugin again;
    again.p.setStateInformation (old.getData(), (int) old.getSize());
    CHECK (again.p.getGuitarSettings().variation == 0.0f);
    // A 0.2.2 project keeps what was chosen.
    Plugin third;
    third.p.setStateInformation (state.getData(), (int) state.getSize());
    CHECK_THAT (third.p.getGuitarSettings().variation, WithinAbs (0.5, 0.001));
    // A preset saved by 0.2.1 (parameter version 1): VARIATION off.
    Rig rig;
    rig.parameters[ParamIDs::variation] = 0.5f;
    auto rigXml = rig.toXml();
    rigXml->setAttribute ("parameterVersion", 1);
    CHECK (Rig::fromXml (*rigXml)->parameters.at (ParamIDs::variation) == 0.0f);
    CHECK (Rig::fromXml (*rig.toXml())->parameters.at (ParamIDs::variation) == 0.5f);

    // 0.7.4: a preset saved before it with RELEASE and SCRAPES at the old defaults (80 ms, 12%) gets the new ones (40 ms,
    // 100%); a value set by hand stays.
    Rig oldRig;
    oldRig.parameters[ParamIDs::release] = 0.08f;
    oldRig.parameters[ParamIDs::scrapes] = 0.12f;
    auto oldRigXml = oldRig.toXml();
    oldRigXml->setAttribute ("parameterVersion", 2);
    CHECK_THAT (Rig::fromXml (*oldRigXml)->parameters.at (ParamIDs::release), Catch::Matchers::WithinAbs (0.04, 1e-6));
    CHECK_THAT (Rig::fromXml (*oldRigXml)->parameters.at (ParamIDs::scrapes), Catch::Matchers::WithinAbs (1.0, 1e-6));
    oldRig.parameters[ParamIDs::release] = 0.02f;
    oldRigXml = oldRig.toXml();
    oldRigXml->setAttribute ("parameterVersion", 2);
    CHECK_THAT (Rig::fromXml (*oldRigXml)->parameters.at (ParamIDs::release), Catch::Matchers::WithinAbs (0.02, 1e-6));
}

TEST_CASE ("PALM MUTE 0.3.0: a palm-mute render imported into Mute; played palm-muted by the owner's split map; KEY MAP", "[plugin]")
{
    Plugin t;
    CHECK (t.p.getGuitarSettings().keyMap == guitar::KeyMap::split);     // the owner's own map, by default
    CHECK (ParamIDs::notInRigs.contains (ParamIDs::keyMap));            // it belongs to the MIDI parts, not the sound
    const auto guitarFolder = t.folder.getChildFile ("Mutes");
    t.p.setGuitarFolder (guitarFolder);
    REQUIRE (t.p.waitUntilIdle (10000));
    t.p.startImport (fakeRenderFile (0, t.folder.getChildFile ("Low A mutes.wav"), Articulation::mute), Articulation::mute, 0);
    REQUIRE (t.p.waitUntilIdle (120000));
    INFO (t.p.getImportReport (Articulation::mute, 0));
    CHECK (t.p.getImportReport (Articulation::mute, 0).startsWith ("2000 notes imported, all in tune"));
    CHECK (t.p.getLibrary()->count (Articulation::mute, 0) == 2000);
    CHECK (guitarFolder.getChildFile ("Mute/s0_f00_l4_u_r7.wav").existsAsFile());
    CHECK (t.p.getImportReport (Articulation::sustain, 0).isEmpty());

    // C-1 (latched from the start) at velocity 30: the low A palm-muted; 100: sustain (none imported: the mutes stand in,
    // at the nearest... as the library finds them).
    t.play (1, { { 33, 30 } });
    t.play (4);
    CHECK (t.p.getGuitar().getSounding (0).muted);
    CHECK (t.p.getGuitar().getSounding (0).fret == 0);

    // The GUITAR page's RENDERS, on PALM MUTE: the low A's row says what came in.
    std::unique_ptr<juce::AudioProcessorEditor> editor (t.p.createEditor());
    auto* view = dynamic_cast<MainView*> (editor->getChildComponent (0));
    REQUIRE (view != nullptr);
    auto& page = view->getRendersPage();
    page.showArticulation (Articulation::mute);
    page.refresh();
    CHECK (page.getRow (0).getStatus().startsWith ("2000 notes imported"));
    CHECK (page.getRow (1).getStatus() == "Not imported");
    page.showArticulation (Articulation::sustain);
    CHECK (page.getRow (0).getStatus() == "Not imported");
}

TEST_CASE ("THE NOISES 0.6.0: a release render imported from its NOISES row, played at note-offs; RELEASE NOISE; the rack's NOISES page", "[plugin]")
{
    Plugin t;
    const auto guitarFolder = t.folder.getChildFile ("Noises");
    t.p.setGuitarFolder (guitarFolder);
    REQUIRE (t.p.waitUntilIdle (10000));
    t.p.startImport (fakeRenderFile (0, t.folder.getChildFile ("Low A.wav")), Articulation::sustain, 0);
    REQUIRE (t.p.waitUntilIdle (120000));

    // The low A's release list rendered (the notes' Volume down): from each note-off a short decaying tone at the
    // note's pitch (as the owner's noise check measured them), 8 kHz.
    const auto writeRender = [&t] (int string, const juce::String& name)
    {
        constexpr double rate = 8000.0;
        using namespace guitar::noises;
        std::vector<float> audio ((size_t) (lengthSeconds (List::pitchedRelease, string) * rate), 0.0f);
        for (const auto& h : hits (List::pitchedRelease, string))
            for (int i = 0; i < (int) (0.3 * rate); ++i)
                audio[(size_t) (h.offSeconds * rate) + (size_t) i] += 0.05f * std::exp (-(float) i / (float) (0.08 * rate))
                                                                      * (float) std::sin (juce::MathConstants<double>::twoPi * guitar::frequencyOf (h.note) * i / rate);
        const auto file = t.folder.getChildFile (name);
        juce::WavAudioFormat wav;
        file.deleteFile();
        std::unique_ptr<juce::OutputStream> stream (file.createOutputStream().release());
        auto writer = wav.createWriterFor (stream, juce::AudioFormatWriterOptions().withSampleRate (rate).withNumChannels (1).withBitsPerSample (24));
        const float* channels[] { audio.data() };
        writer->writeFromFloatArrays (channels, 1, (int) audio.size());
        return file;
    };
    const auto renderFile = writeRender (0, "Low A releases.wav");
    // Dropped on the D string's row: its times line up (every string's list has the same), its pitches don't: refused.
    t.p.startNoiseImport (renderFile, 3);
    REQUIRE (t.p.waitUntilIdle (60000));
    CHECK (t.p.getNoiseReport (3).contains ("aren't at the pitches"));
    CHECK (t.p.getLibrary()->noiseCount (guitar::noises::List::pitchedRelease, 3) == 0);
    t.p.startNoiseImport (renderFile, 0);
    REQUIRE (t.p.waitUntilIdle (60000));
    INFO (t.p.getNoiseReport (0));
    CHECK (t.p.getNoiseReport (0).startsWith ("25 releases imported, 75 copies left out"));
    CHECK (t.p.getLibrary()->noiseCount (guitar::noises::List::pitchedRelease, 0) == 25);
    CHECK (guitarFolder.getChildFile ("Release/s0_f12_r0.wav").existsAsFile());

    // Played: the low A held, then let go: its release at the note-off; none with RELEASE NOISE off. (0.7.5: a short
    // note rings on 0.15 s after its note-off, so the release is measured as the difference between this plugin and a
    // second one on the same folder with RELEASE NOISE off, played the same way: the notes cancel, the release is left.)
    Plugin quiet ("Quiet plugin");
    quiet.p.setGuitarFolder (guitarFolder);
    REQUIRE (quiet.p.waitUntilIdle (60000));
    quiet.p.setParameterNow (ParamIDs::releaseNoise, ParamRanges::noiseMinDb);
    CHECK (quiet.p.getGuitarSettings().releaseNoise == 0.0f);
    const auto played = [] (Plugin& x)
    {
        x.p.setParameterNow (ParamIDs::release, 0.01f);
        x.play (1, { { 33, 100 } });
        x.play (20);
        auto out = x.play (40, { { 33, 0 } });
        x.play (60);
        return out;
    };
    const auto with = played (t), without = played (quiet);
    std::vector<float> difference (with.size());
    for (size_t i = 0; i < with.size(); ++i)
        difference[i] = with[i] - without[i];
    CHECK (levelAt (difference, 55.0, (size_t) (0.05 * sampleRate), (size_t) (0.15 * sampleRate)) > 0.004);   // (~0.012 rendered, through OUTPUT's -6 dB)
    CHECK (rms (without, (size_t) (0.4 * sampleRate), without.size()) < 1.0e-4);   // and without it, silence once the ring is over

    // The pages: RENDERS' NOISES row says what came in; the rack's NOISES page shows its three knobs and what's imported.
    std::unique_ptr<juce::AudioProcessorEditor> editor (t.p.createEditor());
    editor->setSize (1600, 900);
    auto* view = dynamic_cast<MainView*> (editor->getChildComponent (0));
    REQUIRE (view != nullptr);
    auto& renders = view->getRendersPage();
    renders.showNoises();
    renders.refresh();
    CHECK (renders.getNoiseRow (0).getStatus().startsWith ("25 releases imported"));
    CHECK (renders.getNoiseRow (9).getStatus() == "Not imported");
    checkLayout (renders, "renders (noises)");
    auto& page = view->getGuitarView();
    std::vector<ParamControl*> controls;
    findAll (page, controls);
    const auto control = [&controls] (const char* id) -> juce::Component*
    {
        for (auto* c : controls)
            if (c->getParameterId() == id)
                return c;
        return nullptr;
    };
    REQUIRE (control (ParamIDs::releaseNoise) != nullptr);
    CHECK_FALSE (control (ParamIDs::releaseNoise)->isVisible());
    page.getRack().getPageKey (GuitarRack::Page::noises).onClick();
    CHECK (control (ParamIDs::releaseNoise)->isVisible());
    CHECK (control (ParamIDs::scrapes)->isVisible());
    CHECK (control (ParamIDs::fretNoise)->isVisible());
    CHECK_FALSE (control (ParamIDs::tone)->isVisible());
    checkLayout (page, "guitar view (noises)");
}

TEST_CASE ("THE GUITAR PAGE 0.4.0: its controls; the capo dragged on the neck; PERFORMANCE; the family's colours only", "[ui]")
{
    Plugin t;
    std::unique_ptr<juce::AudioProcessorEditor> editor (t.p.createEditor());
    editor->setSize (1600, 900);
    auto* view = dynamic_cast<MainView*> (editor->getChildComponent (0));
    REQUIRE (view != nullptr);
    auto& page = view->getGuitarView();
    checkLayout (page, "guitar view");
    const auto value = [&t] (const char* id) { return t.p.getParameters().getRawParameterValue (id)->load(); };

    // The value boxes: dragged (stepped) up, MONO clicked on.
    std::vector<GuitarView::ValueBox*> boxes;
    findAll (page, boxes);
    REQUIRE (boxes.size() == 4);
    boxes[0]->step (3);
    CHECK (value (ParamIDs::capo) == 3.0f);
    CHECK (boxes[0]->getValueText() == "3");
    boxes[1]->step (4);
    CHECK (t.p.getGuitarSettings().handSpan == 5);
    boxes[2]->step (-5);
    CHECK_THAT (value (ParamIDs::handReset), WithinAbs (0.5, 0.001));
    boxes[3]->mouseUp (juce::MouseEvent (juce::Desktop::getInstance().getMainMouseSource(), {}, {}, 1.0f, 0, 0, 0, 0, boxes[3], boxes[3],
                                         juce::Time::getCurrentTime(), {}, juce::Time::getCurrentTime(), 1, false));
    CHECK (t.p.getGuitarSettings().mono);

    // PERFORMANCE: a style sets the fretting controls together; the page shows the one they match.
    t.p.applyPerformance (ParagonX1AudioProcessor::Performance::chords);
    CHECK (t.p.getGuitarSettings().fretMode == FretMode::polyphonic);
    CHECK_FALSE (t.p.getGuitarSettings().mono);
    CHECK (t.p.getGuitarSettings().handSpan == 0);
    CHECK (t.p.currentPerformance() == ParagonX1AudioProcessor::Performance::chords);
    t.p.applyPerformance (ParagonX1AudioProcessor::Performance::lead);
    CHECK (t.p.currentPerformance() == ParagonX1AudioProcessor::Performance::lead);
    t.p.setParameterNow (ParamIDs::handPosition, 7.0f);
    CHECK (t.p.currentPerformance() == ParagonX1AudioProcessor::Performance::custom);

    // THE CAPO dragged from its bar along the neck, then double-clicked off.
    t.p.setParameterNow (ParamIDs::capo, 0.0f);
    page.refresh();
    const auto mouse = [&page] (juce::Point<float> at) { return juce::MouseEvent (juce::Desktop::getInstance().getMainMouseSource(), at, {}, 1.0f, 0, 0, 0, 0,
                                                                                   &page, &page, juce::Time::getCurrentTime(), at, juce::Time::getCurrentTime(), 1, false); };
    const auto nut = juce::Point<float> (page.fretX (0), page.noteCentre (3, 0).y);
    page.mouseDown (mouse (nut));
    page.mouseDrag (mouse (page.noteCentre (3, 5)));
    page.mouseUp (mouse (page.noteCentre (3, 5)));
    CHECK (value (ParamIDs::capo) == 5.0f);
    page.refresh();
    page.mouseDoubleClick (mouse ({ page.fretX (4) * 0.35f + page.fretX (5) * 0.65f, page.noteCentre (3, 5).y }));
    CHECK (value (ParamIDs::capo) == 0.0f);

    // The page drawn: every coloured pixel in the family's range (318 to 42 degrees through red), the picture included.
    const auto image = page.createComponentSnapshot (page.getLocalBounds(), true, 1.0f);
    auto coloured = 0, outside = 0;
    for (int y = 0; y < image.getHeight(); y += 3)
        for (int x = 0; x < image.getWidth(); x += 3)
        {
            const auto c = image.getPixelAt (x, y);
            if (c.getSaturation() < 0.25f || c.getBrightness() < 0.15f)
                continue;   // (greys and near black: hue doesn't show)
            ++coloured;
            const auto hue = c.getHue() * 360.0f;
            if (hue > 44.0f && hue < 316.0f)
                ++outside;
        }
    INFO (outside << " of " << coloured);
    CHECK (coloured > 1000);
    // A real colour outside the range (a green, a blue) would be thousands of pixels; Windows' text smoothing and JPEG
    // decoding can leave a stray blended edge pixel or two (1 in 41972 on CI for 0.4.0), so allow 1 in 2000.
    CHECK (outside * 2000 <= coloured);
}

TEST_CASE ("THE RACK 0.5.0: the GUITAR page's controls on a rack unit with two pages; its screen; the family's colours", "[ui]")
{
    Plugin t;
    std::unique_ptr<juce::AudioProcessorEditor> editor (t.p.createEditor());
    editor->setSize (1600, 900);
    auto* view = dynamic_cast<MainView*> (editor->getChildComponent (0));
    REQUIRE (view != nullptr);
    auto& page = view->getGuitarView();
    auto& rack = page.getRack();

    std::vector<ParamControl*> controls;
    findAll (rack, controls);
    const auto control = [&controls] (const char* id) -> juce::Component*
    {
        for (auto* c : controls)
            if (c->getParameterId() == id)
                return c;
        return nullptr;
    };
    // Every control on the rack (none left floating on the page), the rack across the top above the neck.
    for (const auto* id : { ParamIDs::tone, ParamIDs::bite, ParamIDs::attack, ParamIDs::transpose, ParamIDs::velocityToVolume,
                            ParamIDs::release, ParamIDs::polyWindow, ParamIDs::variation, ParamIDs::patchLevel, ParamIDs::outputGain,
                            ParamIDs::pickMode, ParamIDs::fretMode, ParamIDs::forceString, ParamIDs::handPosition })
    {
        INFO (id);
        REQUIRE (control (id) != nullptr);
    }
    CHECK (rack.getWidth() > 1500);
    CHECK (rack.getBottom() < page.noteCentre (0, 12).y - 60.0f);
    std::vector<GuitarView::ValueBox*> boxes;
    findAll (rack, boxes);
    CHECK (boxes.size() == 4);

    // PLAYING first: its knobs shown, FRETTING's hidden; OUTPUT on both pages.
    CHECK (rack.getPage() == GuitarRack::Page::playing);
    CHECK (control (ParamIDs::tone)->isVisible());
    CHECK_FALSE (control (ParamIDs::pickMode)->isVisible());
    CHECK_FALSE (boxes[0]->isVisible());
    CHECK (control (ParamIDs::outputGain)->isVisible());
    CHECK (rack.getPageKey (GuitarRack::Page::playing).getToggleState());
    checkLayout (page, "guitar view (playing)");

    // The FRETTING key: the other page.
    rack.getPageKey (GuitarRack::Page::fretting).onClick();   // (as clicked: triggerClick would wait for the message loop)
    CHECK (rack.getPage() == GuitarRack::Page::fretting);
    CHECK_FALSE (control (ParamIDs::tone)->isVisible());
    CHECK (control (ParamIDs::pickMode)->isVisible());
    CHECK (control (ParamIDs::forceString)->isVisible());
    CHECK (boxes[0]->isVisible());
    CHECK (control (ParamIDs::outputGain)->isVisible());
    CHECK (rack.getPageKey (GuitarRack::Page::fretting).getToggleState());
    CHECK_FALSE (rack.getPageKey (GuitarRack::Page::playing).getToggleState());
    checkLayout (page, "guitar view (fretting)");

    // 0.6.3: HIDE RACK, bottom right (never under the rack): the rack hidden, saved with the project, shown again.
    auto& rackButton = page.getRackButton();
    CHECK (rackButton.getButtonText() == "HIDE RACK");
    CHECK_FALSE (rack.getBounds().intersects (rackButton.getBounds()));
    rackButton.onClick();
    CHECK_FALSE (rack.isVisible());
    CHECK (rackButton.isVisible());
    CHECK (rackButton.getButtonText() == "SHOW RACK");
    CHECK (t.p.isRackHidden());
    {
        juce::MemoryBlock saved;
        t.p.getStateInformation (saved);
        rackButton.onClick();   // shown again...
        CHECK (rack.isVisible());
        CHECK_FALSE (t.p.isRackHidden());
        t.p.setStateInformation (saved.getData(), (int) saved.getSize());   // ...and the project reopened: hidden, as saved
        CHECK (t.p.isRackHidden());
        page.refresh();
        CHECK_FALSE (rack.isVisible());
        rackButton.onClick();
        CHECK (rack.isVisible());
    }

    // The screen: what's latched before anything is played.
    page.refresh();
    CHECK (rack.getScreen().articulation == "SUSTAIN");
    CHECK (rack.getScreen().line1 == "PLAY A NOTE");

    // The FRETTING page drawn in the family's colours too (the PLAYING page is checked by the 0.4.0 test).
    const auto image = page.createComponentSnapshot (page.getLocalBounds(), true, 1.0f);
    auto coloured = 0, outside = 0;
    for (int y = 0; y < image.getHeight(); y += 3)
        for (int x = 0; x < image.getWidth(); x += 3)
        {
            const auto c = image.getPixelAt (x, y);
            if (c.getSaturation() < 0.25f || c.getBrightness() < 0.15f)
                continue;
            ++coloured;
            const auto hue = c.getHue() * 360.0f;
            if (hue > 44.0f && hue < 316.0f)
                ++outside;
        }
    INFO (outside << " of " << coloured);
    CHECK (coloured > 1000);
    CHECK (outside * 2000 <= coloured);
}

TEST_CASE ("0.4.0: BITE (less low-mid, more top); POLY WINDOW reported as latency; old presets get the new controls' defaults", "[plugin]")
{
    Plugin t;
    auto library = std::make_shared<Library>();
    for (int s = 0; s < numStrings; ++s)
        for (int f = 0; f <= numFrets; ++f)
        {
            auto take = std::make_shared<Take>();
            take->sampleRate = 48000.0;
            // (the high E's 24th fret holds a 5 kHz tone instead: something up where BITE lifts)
            const auto hz = s == 6 && f == numFrets ? 5000.0 : guitar::frequencyOf (noteOf (s, f));
            for (int i = 0; i < 48000; ++i)
                take->head.push_back (0.3f * (float) std::sin (juce::MathConstants<double>::twoPi * hz * i / 48000.0));
            take->frames = (juce::int64) take->head.size();
            library->add (Articulation::sustain, s, f, 1, Stroke::down, 0, take);
        }
    t.p.setLibraryForTest (library);
    REQUIRE (t.p.waitUntilIdle (5000));
    const auto levelOf = [&t] (int note, float bite, double hz = 0.0)
    {
        t.p.setParameterNow (ParamIDs::bite, bite);
        auto out = t.play (40, { { note, 100 } });
        t.play (40, { { note, 0 } });
        t.play (20);
        return levelAt (out, hz > 0.0 ? hz : guitar::frequencyOf (note), 4000, 4800);
    };
    const auto midDown = levelOf (64, 1.0f) / levelOf (64, 0.0f);                   // E4, 330 Hz: near the 400 Hz cut
    const auto topUp = levelOf (88, 1.0f, 5000.0) / levelOf (88, 0.0f, 5000.0);     // 5 kHz: on the shelf
    CHECK (juce::Decibels::gainToDecibels (midDown) < -3.0f);
    CHECK (juce::Decibels::gainToDecibels (topUp) > 4.0f);

    CHECK (t.p.getLatencySamples() == 0);
    t.p.setParameterNow (ParamIDs::polyWindow, 10.0f);
    t.p.prepareToPlay (sampleRate, blockSize);
    CHECK (t.p.getLatencySamples() == 480);

    // A preset saved before 0.4.0 (none of the new controls in it): their defaults.
    Rig old;
    old.name = "Old";
    old.parameters[ParamIDs::fretMode] = 1.0f;
    t.p.setParameterNow (ParamIDs::capo, 4.0f);
    t.p.setParameterNow (ParamIDs::mono, 1.0f);
    const auto file = t.p.getRigLibrary().saveAsNew (old);
    REQUIRE (t.p.getRigLibrary().find (file) != nullptr);
    t.p.loadRig (*t.p.getRigLibrary().find (file));
    CHECK (t.p.getGuitarSettings().capo == 0);
    CHECK_FALSE (t.p.getGuitarSettings().mono);
    CHECK (t.p.getGuitarSettings().fretMode == FretMode::polyphonic);
}

TEST_CASE ("0.4.1: clicking a tab lights only that tab (the old page's stayed lit too)", "[ui]")
{
    Plugin t;
    std::unique_ptr<juce::AudioProcessorEditor> editor (t.p.createEditor());
    editor->setSize (1600, 900);
    auto* view = dynamic_cast<MainView*> (editor->getChildComponent (0));
    REQUIRE (view != nullptr);
    std::vector<juce::Button*> tabs;
    for (const auto* id : { "guitarTab", "rendersTab", "presetsTab", "settingsTab" })
        tabs.push_back (dynamic_cast<juce::Button*> (view->findChildWithID (id)));
    const MainView::Page pages[] = { MainView::Page::guitar, MainView::Page::renders, MainView::Page::presets, MainView::Page::settings };
    for (const auto [from, to] : { std::pair { 0, 1 }, std::pair { 1, 2 }, std::pair { 2, 0 }, std::pair { 0, 3 }, std::pair { 3, 1 } })
    {
        view->showPage (pages[from]);
        tabs[(size_t) to]->setToggleState (true, juce::sendNotificationSync);   // what a click does (Button::internalClickCallback)
        INFO (from << " -> " << to);
        CHECK (view->getPage() == pages[to]);
        for (int i = 0; i < 4; ++i)
            CHECK (tabs[(size_t) i]->getToggleState() == (i == to));
    }
}

TEST_CASE ("0.7.0: OBSIDIAN and AURORA; SETTINGS offers only those two; the rack follows the finish", "[ui]")
{
    // The saved numbers stay: Pearl Black (1) is Obsidian, Pearl White + Neon (2) Aurora; 0, the retired Pearl White,
    // is only read from an old settings file (and opens as Obsidian).
    CHECK ((int) Finish::Type::obsidian == 1);
    CHECK ((int) Finish::Type::aurora == 2);

    Plugin t;
    Finish::set (Finish::Type::obsidian, false);
    std::unique_ptr<juce::AudioProcessorEditor> editor (t.p.createEditor());
    editor->setSize (1600, 900);
    auto* view = dynamic_cast<MainView*> (editor->getChildComponent (0));
    REQUIRE (view != nullptr);

    // SETTINGS > FINISH: two buttons, OBSIDIAN and AURORA; clicking one sets the finish.
    std::vector<juce::TextButton*> buttons;
    findAll (view->getSettingsPage(), buttons);
    juce::StringArray finishes;
    juce::TextButton* auroraButton = nullptr;
    juce::TextButton* obsidianButton = nullptr;
    for (auto* b : buttons)
    {
        const auto text = b->getButtonText();
        if (text == "OBSIDIAN" || text == "AURORA" || text.containsIgnoreCase ("PEARL") || text.containsIgnoreCase ("NEON"))
            finishes.add (text);
        if (text == "AURORA") auroraButton = b;
        if (text == "OBSIDIAN") obsidianButton = b;
    }
    CHECK (finishes.joinIntoString (",") == "OBSIDIAN,AURORA");
    REQUIRE (auroraButton != nullptr);
    REQUIRE (obsidianButton != nullptr);

    // The rack in each: its knobs' names in the finish's ink, its face dark on Obsidian and light on Aurora.
    auto& page = view->getGuitarView();
    auto& rack = page.getRack();
    const auto toneLabelColour = [&rack]
    {
        std::vector<juce::Label*> labels;
        findAll (rack, labels);
        for (auto* l : labels)
            if (l->getText() == "TONE")
                return l->findColour (juce::Label::textColourId);
        return juce::Colour();
    };
    const auto faceBrightness = [&rack]
    {
        const auto image = rack.createComponentSnapshot (rack.getLocalBounds(), true, 1.0f);
        double sum = 0.0;
        int n = 0;
        for (int y = image.getHeight() / 4; y < image.getHeight() * 3 / 4; y += 2)
            for (int x = 20; x < 180; x += 2)   // the badge column's pearl, beside the lettering
            {
                sum += image.getPixelAt (x, y).getBrightness();
                ++n;
            }
        return sum / n;
    };
    CHECK (toneLabelColour() == Finish::ink());
    const auto dark = faceBrightness();

    auroraButton->onClick();   // (as clicked)
    CHECK (Finish::get() == Finish::Type::aurora);
    CHECK (toneLabelColour() == Finish::ink());
    CHECK (toneLabelColour() == ParagonColours::ink);   // dark lettering on the white pearl
    const auto light = faceBrightness();
    INFO ("obsidian " << dark << ", aurora " << light);
    CHECK (dark < 0.25);
    CHECK (light > 0.7);
    CHECK (light < 0.92);   // 10% less bright than full white

    // AURORA's GUITAR page in the family's colours too (pearl white counts: it's one of them).
    {
        const auto image = page.createComponentSnapshot (page.getLocalBounds(), true, 1.0f);
        auto coloured = 0, outside = 0;
        for (int y = 0; y < image.getHeight(); y += 3)
            for (int x = 0; x < image.getWidth(); x += 3)
            {
                const auto c = image.getPixelAt (x, y);
                if (c.getSaturation() < 0.25f || c.getBrightness() < 0.15f)
                    continue;
                ++coloured;
                const auto hue = c.getHue() * 360.0f;
                if (hue > 44.0f && hue < 316.0f)
                    ++outside;
            }
        INFO (outside << " of " << coloured);
        CHECK (outside * 2000 <= coloured);
    }

    obsidianButton->onClick();
    CHECK (Finish::get() == Finish::Type::obsidian);
    CHECK (toneLabelColour() == Finish::ink());
    CHECK (std::abs (faceBrightness() - dark) < 0.01);
}

TEST_CASE ("0.9.0: ART STYLE TRON or COMIC and a BACKGROUND picture of your own, shown as it is; the notes line up in each", "[ui]")
{
    // (Nothing here is remembered: the settings file is left alone.)
    ArtStyle::setStyle (ArtStyle::Style::tron, false);
    ArtStyle::setBackground (ArtStyle::Background::grid, false);
    CHECK ((int) ArtStyle::Style::tron == 0);    // saved by number
    CHECK ((int) ArtStyle::Style::comic == 1);

    Plugin t;
    std::unique_ptr<juce::AudioProcessorEditor> editor (t.p.createEditor());
    editor->setSize (1600, 900);
    auto* view = dynamic_cast<MainView*> (editor->getChildComponent (0));
    REQUIRE (view != nullptr);
    auto& page = view->getGuitarView();
    auto& settings = view->getSettingsPage();

    const auto familyOnly = [] (const juce::Image& image)
    {
        auto coloured = 0, outside = 0;
        for (int y = 0; y < image.getHeight(); y += 3)
            for (int x = 0; x < image.getWidth(); x += 3)
            {
                const auto c = image.getPixelAt (x, y);
                if (c.getSaturation() < 0.25f || c.getBrightness() < 0.15f)
                    continue;
                ++coloured;
                const auto hue = c.getHue() * 360.0f;
                if (hue > 44.0f && hue < 316.0f)
                    ++outside;
            }
        INFO (outside << " of " << coloured);
        CHECK (coloured > 1000);
        return outside * 2000 <= coloured;
    };
    // How different two pictures are: the mean of every channel's difference over a grid of points (0..1).
    const auto difference = [] (const juce::Image& a, const juce::Image& b)
    {
        double sum = 0.0;
        int n = 0;
        for (int y = 0; y < a.getHeight(); y += 7)
            for (int x = 0; x < a.getWidth(); x += 7)
            {
                const auto p = a.getPixelAt (x, y), q = b.getPixelAt (x, y);
                sum += std::abs (p.getFloatRed() - q.getFloatRed()) + std::abs (p.getFloatGreen() - q.getFloatGreen())
                     + std::abs (p.getFloatBlue() - q.getFloatBlue());
                n += 3;
            }
        return sum / n;
    };

    // TRON, the default: the picture every version before 0.9.0 drew, at twice the canvas.
    const auto tron = GuitarView::picture();
    REQUIRE (tron.isValid());
    CHECK (tron.getWidth() == 3200);
    CHECK (tron.getHeight() == 1800);
    const auto noteBefore = page.noteCentre (3, 7);

    // COMIC: another picture, the same size, the family's colours only, the GUITAR page repainted with it.
    ArtStyle::setStyle (ArtStyle::Style::comic, false);
    const auto comic = GuitarView::picture();
    REQUIRE (comic.isValid());
    CHECK (comic.getBounds() == tron.getBounds());
    CHECK (difference (tron, comic) > 0.03);
    CHECK (familyOnly (comic));
    CHECK (familyOnly (page.createComponentSnapshot (page.getLocalBounds(), true, 1.0f)));
    CHECK (page.noteCentre (3, 7) == noteBefore);   // one geometry: the frets don't move
    // The comic strings are drawn bold on the picture: in the 14th fret's space (no inlay there), across the neck, the
    // seven strings show as seven bright lines (dark between them).
    {
        const auto x = juce::roundToInt ((page.fretX (13) + page.fretX (14)) * 0.5f * 2.0f);
        auto lines = 0;
        auto wasBright = false;
        const auto y0 = juce::roundToInt ((page.noteCentre (0, 14).y + GuitarView::top) * 2.0f) - 14;
        const auto y1 = juce::roundToInt ((page.noteCentre (guitar::numStrings - 1, 14).y + GuitarView::top) * 2.0f) + 14;
        for (int y = y0; y <= y1; ++y)
        {
            const auto bright = comic.getPixelAt (x, y).getBrightness() > 0.55f;
            lines += bright && ! wasBright ? 1 : 0;
            wasBright = bright;
        }
        CHECK (lines == guitar::numStrings);
    }

    // SETTINGS > ART STYLE: TRON and COMIC lit as chosen, GRID lit, YOUR PICTURE off until a picture is chosen.
    const auto lit = [] (juce::TextButton& b) { return b.findColour (juce::TextButton::textColourOffId) == ParagonColours::accent; };
    CHECK (settings.getArtButton (0).getButtonText() == "TRON");
    CHECK (! lit (settings.getArtButton (0)));
    CHECK (lit (settings.getArtButton (1)));
    CHECK (lit (settings.getArtButton (2)));

    // A file that isn't a picture: refused, nothing changes.
    const auto folder = juce::File::createTempFile ("pr7i-art");
    folder.createDirectory();
    const auto notPicture = folder.getChildFile ("notes.png");
    notPicture.replaceWithText ("not a picture");
    CHECK (! ArtStyle::choosePicture (notPicture, false));
    CHECK (! ArtStyle::showsPicture());

    // A picture of your own: deep blue (outside the family's colours, kept as it is), 2:1 so it's cut at the sides.
    // Behind the guitar it's blue where nothing covers it, the guitar is on top, the page is repainted with it.
    juce::Image blue (juce::Image::RGB, 1200, 600, true);
    blue.clear (blue.getBounds(), juce::Colour (0xff1840c8));
    const auto pictureFile = folder.getChildFile ("sky.png");
    {
        juce::FileOutputStream out (pictureFile);
        REQUIRE (juce::PNGImageFormat().writeImageToStream (blue, out));
    }
    REQUIRE (ArtStyle::choosePicture (pictureFile, false));
    CHECK (ArtStyle::showsPicture());
    CHECK (ArtStyle::getPictureFile() == pictureFile);
    CHECK (settings.getArtButton (3).isEnabled());
    CHECK (lit (settings.getArtButton (3)));
    CHECK (! lit (settings.getArtButton (2)));
    for (auto style : { ArtStyle::Style::comic, ArtStyle::Style::tron })
    {
        ArtStyle::setStyle (style, false);
        const auto withPicture = GuitarView::picture();
        REQUIRE (withPicture.getBounds() == tron.getBounds());
        const auto corner = withPicture.getPixelAt (3100, 100);   // top right: sky, far from the guitar
        CHECK (corner.getBlue() > 190);
        CHECK (corner.getRed() < 40);
        const auto board = juce::Point<float> ((page.fretX (5) + page.fretX (6)) * 0.5f,
                                               (page.noteCentre (3, 6).y + page.noteCentre (4, 6).y) * 0.5f + GuitarView::top) * 2.0f;
        const auto neck = withPicture.getPixelAt (juce::roundToInt (board.x), juce::roundToInt (board.y));
        INFO ("neck " << neck.toDisplayString (false));
        CHECK (neck.getBlue() < 80);   // the guitar's neck over it, between two strings
        const auto shot = page.createComponentSnapshot (page.getLocalBounds(), true, 1.0f);
        CHECK (shot.getPixelAt (900, 780).getBlue() > 150);   // under the neck, below the rack
    }

    // GRID again: the style's own picture, exactly as before.
    ArtStyle::setBackground (ArtStyle::Background::grid, false);
    CHECK (! ArtStyle::showsPicture());
    ArtStyle::setStyle (ArtStyle::Style::tron, false);
    CHECK (difference (GuitarView::picture(), tron) < 0.001);
    folder.deleteRecursively();
}

TEST_CASE ("AURORA's pearl is 10% less bright; OBSIDIAN is unchanged", "[ui]")
{
    // The unit's chassis and face drawn with and without the dimming: on Aurora every pixel of the pearl comes out at
    // 90% (to within rounding), so pure white is about 230; on Obsidian the two are identical.
    const auto draw = [] (bool dim)
    {
        juce::Image image (juce::Image::ARGB, 400, 300, true, juce::SoftwareImageType());
        juce::Graphics g (image);
        g.fillAll (juce::Colours::black);
        const auto grain = Finish::makeSatinGrain (400, 300, 99);
        PedalBody::paintUnit (g, { 40.0f, 40.0f, 320.0f, 220.0f }, { 70.0f, 70.0f, 260.0f, 150.0f },
                              [&grain] (juce::Graphics& gg) { gg.drawImageAt (grain, 0, 0); }, {}, dim);
        return image;
    };
    const auto brightness = [] (juce::Colour c) { return juce::jmax (c.getRed(), c.getGreen(), c.getBlue()); };

    Finish::set (Finish::Type::aurora, false);
    const auto bright = draw (false), dimmed = draw (true);
    int worst = 0, brightest = 0;
    juce::Path inside;   // the chassis, 2 px in from its edge (outside it is the glow, which isn't pearl)
    inside.addRoundedRectangle (juce::Rectangle<float> (40.0f, 40.0f, 320.0f, 220.0f).reduced (2.0f), PedalBody::Shape{}.chassisRadius - 2.0f);
    for (int y = 40; y < 260; ++y)
        for (int x = 40; x < 360; ++x)
        {
            if (! inside.contains ((float) x + 0.5f, (float) y + 0.5f))
                continue;
            const auto before = bright.getPixelAt (x, y), after = dimmed.getPixelAt (x, y);
            for (const auto [b, a] : { std::pair { before.getRed(), after.getRed() }, { before.getGreen(), after.getGreen() }, { before.getBlue(), after.getBlue() } })
                worst = juce::jmax (worst, std::abs ((int) a - juce::roundToInt ((1.0f - Finish::auroraDimming) * (float) b)));
            brightest = juce::jmax (brightest, (int) brightness (after));
        }
    CHECK (worst <= 1);
    CHECK (Finish::auroraDimming == 0.10f);
    CHECK (brightest <= 231);
    CHECK (brightest >= 215);   // still a white unit, not grey: the brightest pearl near 230

    Finish::set (Finish::Type::obsidian, false);
    const auto blackPlain = draw (false), blackDimmed = draw (true);
    int blackDifference = 0;
    for (int y = 0; y < 300; ++y)
        for (int x = 0; x < 400; ++x)
            if (blackPlain.getPixelAt (x, y) != blackDimmed.getPixelAt (x, y))
                ++blackDifference;
    CHECK (blackDifference == 0);
}

// 0.7.9 (hidden): PARAGON_GUIDES=<folder> ParagonX1Tests "[player-guides]" writes every player guide and cue sheet there,
// as SAVE PLAYER GUIDES does (about 1.5 GB), to check them by hand.
TEST_CASE ("0.7.9: write the player guides", "[.][player-guides]")
{
    const auto path = juce::SystemStats::getEnvironmentVariable ("PARAGON_GUIDES", {});
    if (path.isEmpty())
        SKIP ("PARAGON_GUIDES not set");
    ParagonX1AudioProcessor processor;
    CHECK (processor.savePlayerGuidesNow (juce::File (path)));
}
