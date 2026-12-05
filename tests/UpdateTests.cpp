// CHECK FOR UPDATES (0.7.8): the studio's engine/Updates.* (PR7-S 0.299.1, copied unchanged) with PR7-I's source, its
// tests taken from PR7-S's UpdateTests where they fit, and PR7-I's own: the bundle found from the plug-in's binary, the
// helper swapping a bundle as the plug-in uses it, the panel and the key, the settings. `[.updates-live]` really asks
// GitHub (hidden: run it by hand).
#include <catch2/catch_test_macros.hpp>

#include <thread>

#include "PluginEditor.h"
#include "PluginProcessor.h"
#include "engine/Updates.h"
#include "ui/Finish.h"
#include "ui/MainView.h"
#include "ui/UpdatePanel.h"

using namespace paragon::updates;

namespace
{
    // Shaped like GitHub's answer (fields we don't read left out), with PR7-I's zips: a draft and a prerelease that
    // mustn't count, one release with no Linux zip yet.
    const char* releasesJson = R"([
      { "tag_name": "v0.9.0", "name": "Paragon PR7-I v0.9.0", "draft": true, "prerelease": false,
        "body": "a draft", "html_url": "https://example.com/draft", "assets": [] },
      { "tag_name": "v0.8.5-beta", "name": "beta", "draft": false, "prerelease": true,
        "body": "a prerelease", "html_url": "https://example.com/beta", "assets": [] },
      { "tag_name": "v0.8.1", "name": "Paragon PR7-I v0.8.1", "draft": false, "prerelease": false,
        "html_url": "https://github.com/ARYEZ/Paragon-PR7-I/releases/tag/v0.8.1",
        "body": "\n**Tighter chugs.** The `RELEASE` and [a link](https://example.com).\n\n* one\n* two\n\n\n## Installing\n\nDownload the zip for your computer below.",
        "assets": [
          { "name": "ParagonPR7-I-v0.8.1-Linux-VST3.zip", "size": 6139773,
            "browser_download_url": "https://github.com/ARYEZ/Paragon-PR7-I/releases/download/v0.8.1/ParagonPR7-I-v0.8.1-Linux-VST3.zip" },
          { "name": "ParagonPR7-I-v0.8.1-Windows-VST3.zip", "size": 8371478,
            "browser_download_url": "https://github.com/ARYEZ/Paragon-PR7-I/releases/download/v0.8.1/ParagonPR7-I-v0.8.1-Windows-VST3.zip" } ] },
      { "tag_name": "v0.8.0", "name": "Paragon PR7-I v0.8.0", "draft": false, "prerelease": false,
        "body": "- **Pinch** harmonics.\n\n## Installing\nnot this", "html_url": "x",
        "assets": [ { "name": "ParagonPR7-I-v0.8.0-Windows-VST3.zip", "size": 10, "browser_download_url": "w" } ] },
      { "tag_name": "v0.7.8", "name": "Paragon PR7-I v0.7.8", "draft": false, "prerelease": false,
        "body": "ours", "html_url": "y", "assets": [] },
      { "tag_name": "v0.7.7", "name": "old", "draft": false, "prerelease": false, "body": "older", "html_url": "z", "assets": [] }
    ])";

    UpdateSource sourceAt (const juce::String& version)
    {
        auto s = UpdatePanel::pluginUpdateSource();
        s.currentVersion = version;
        return s;
    }

    std::vector<Release> testReleases()
    {
        juce::String error;
        return parseReleases (releasesJson, error);
    }

    // A zip shaped as PR7-I's release zips: the Paragon PR7-I.vst3 bundle at its top.
    juce::File makeReleaseZip (const juce::File& folder, const juce::String& binaryText)
    {
        const auto source = folder.getChildFile ("zip source");
        const auto contents = source.getChildFile ("Paragon PR7-I.vst3").getChildFile ("Contents");
        contents.getChildFile ("x86_64-win").createDirectory();
        contents.getChildFile ("x86_64-win").getChildFile ("Paragon PR7-I.vst3").replaceWithText (binaryText);
        contents.getChildFile ("x86_64-linux").createDirectory();
        contents.getChildFile ("x86_64-linux").getChildFile ("Paragon PR7-I.so").replaceWithText (binaryText);
        contents.getChildFile ("Resources").createDirectory();
        contents.getChildFile ("Resources").getChildFile ("moduleinfo.json").replaceWithText ("{}");
        juce::ZipFile::Builder builder;
        for (const auto& entry : juce::RangedDirectoryIterator (source, true, "*", juce::File::findFiles))
            builder.addFile (entry.getFile(), 6, entry.getFile().getRelativePathFrom (source).replaceCharacter ('\\', '/'));
        const auto zip = folder.getChildFile ("ParagonPR7-I-v0.8.1-Windows-VST3.zip");
        juce::FileOutputStream out (zip);
        builder.writeToStream (out, nullptr);
        return zip;
    }
}

TEST_CASE ("0.7.8: PR7-I's update source; versions compare number by number", "[updates]")
{
    const auto source = UpdatePanel::pluginUpdateSource();
    CHECK (source.currentVersion == JucePlugin_VersionString);
    CHECK (source.product == "Paragon PR7-I");
    CHECK (source.releasesUrl() == "https://api.github.com/repos/ARYEZ/Paragon-PR7-I/releases?per_page=30");
    CHECK (source.assetEndingFor (Platform::windows) == "-Windows-VST3.zip");
    CHECK (source.assetEndingFor (Platform::linux) == "-Linux-VST3.zip");
    CHECK (source.assetEndingFor (Platform::mac).isEmpty());   // (no macOS build)
    CHECK (source.downloadFolder.getFullPathName().endsWith (juce::File::getSeparatorString() + "Paragon"
                                                             + juce::File::getSeparatorString() + "Paragon PR7-I"
                                                             + juce::File::getSeparatorString() + "Updates"));
    CHECK (source.downloadFolder.isAChildOf (juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)));
    CHECK (source.notesEndAt == "## Installing");   // (where .github/release-install.md starts in every release's notes)

    CHECK (compareVersions ("0.7.8", "0.10.0") < 0);
    CHECK (compareVersions ("0.9.10", "0.9.9") > 0);      // (not as text)
    CHECK (compareVersions ("v0.7.8", "0.7.8") == 0);
    CHECK (compareVersions ("1.2", "1.2.0") == 0);
    CHECK (compareVersions ("1.2.3-beta", "1.2.3") == 0);
    CHECK (versionOfTag ("v0.7.8") == "0.7.8");
    CHECK (versionNumbers ("garbage").empty());
}

TEST_CASE ("0.7.8: GitHub's releases read, drafts and prereleases left out", "[updates]")
{
    juce::String error;
    const auto releases = parseReleases (releasesJson, error);
    CHECK (error.isEmpty());
    REQUIRE (releases.size() == 4);
    CHECK (releases[0].version == "0.8.1");
    CHECK (releases[3].version == "0.7.7");
    REQUIRE (releases[0].assets.size() == 2);
    CHECK (releases[0].assets[1].size == 8371478);
    CHECK (releases[0].assetEndingWith ("-Windows-VST3.zip")->name == "ParagonPR7-I-v0.8.1-Windows-VST3.zip");
    CHECK (releases[0].assetEndingWith ("-macOS.zip") == nullptr);

    juce::String limited;
    CHECK (parseReleases (R"({ "message": "API rate limit exceeded" })", limited).empty());
    CHECK (limited.contains ("rate limit"));
    juce::String bad;
    CHECK (parseReleases ("<html>", bad).empty());
    CHECK (bad.isNotEmpty());
}

TEST_CASE ("0.7.8: the answer: newer or not, the notes since ours, PR7-I's zip for this computer", "[updates]")
{
    const auto releases = testReleases();
    const auto ours = answerFrom (sourceAt ("0.7.8"), releases, Platform::windows);
    CHECK (ours.reached);
    CHECK (ours.newer);
    CHECK (ours.newest == "0.8.1");
    REQUIRE (ours.since.size() == 2);   // 0.8.1 and 0.8.0, not ours or older
    REQUIRE (ours.asset.has_value());
    CHECK (ours.asset->name == "ParagonPR7-I-v0.8.1-Windows-VST3.zip");
    CHECK (answerFrom (sourceAt ("0.7.8"), releases, Platform::linux).asset->name == "ParagonPR7-I-v0.8.1-Linux-VST3.zip");
    const auto mac = answerFrom (sourceAt ("0.7.8"), releases, Platform::mac);
    CHECK (! mac.asset.has_value());
    CHECK (mac.noAsset.contains ("macOS"));

    const auto notes = ours.notesText ("## Installing");
    CHECK (notes.startsWith ("0.8.1\nTighter chugs. The RELEASE and a link."));
    CHECK (notes.contains ("- one\n- two"));
    CHECK (notes.contains ("0.8.0\n- Pinch harmonics."));
    CHECK (! notes.contains ("Download the zip"));
    CHECK (! notes.contains ("not this"));

    const auto upToDate = answerFrom (sourceAt ("0.8.1"), releases, Platform::windows);
    CHECK (! upToDate.newer);
    CHECK (upToDate.since.empty());
    CHECK (! answerFrom (sourceAt ("0.9.0"), releases, Platform::windows).newer);   // (ahead of the releases: a build here)
}

TEST_CASE ("0.7.8: the helper scripts quote every path, wait for the DAW and start nothing", "[updates]")
{
   #if JUCE_WINDOWS
    HelperPlan plan;
    plan.copies.push_back ({ juce::File ("C:\\Users\\Me\\Documents\\Paragon\\Paragon PR7-I\\Updates\\0.8.1\\Paragon PR7-I.vst3"),
                             juce::File ("C:\\Program Files\\Common Files\\VST3\\Paragon PR7-I.vst3") });
    plan.waitForPid = 4321;
    plan.waitSeconds = 604800;
    plan.log = juce::File ("C:\\Users\\Me\\Documents\\Paragon\\Paragon PR7-I\\Updates\\update log.txt");
    const auto windows = helperScript (plan, Platform::windows);
    CHECK (windows.contains ("tasklist /FI \"PID eq 4321\""));
    CHECK (windows.contains ("robocopy \"C:\\Users\\Me\\Documents\\Paragon\\Paragon PR7-I\\Updates\\0.8.1\\Paragon PR7-I.vst3\" "
                             "\"C:\\Program Files\\Common Files\\VST3\\Paragon PR7-I.vst3\" /E"));
    CHECK (windows.contains ("GEQ 604800"));
    CHECK (! windows.contains ("start \"\""));   // (a plug-in: nothing restarted)
   #else
    HelperPlan linux;
    linux.copies.push_back ({ juce::File ("/home/me/Documents/Paragon/Paragon PR7-I/Updates/0.8.1/Paragon PR7-I.vst3"),
                              juce::File ("/home/me/.vst3/it's here/Paragon PR7-I.vst3") });
    linux.waitForPid = 4321;
    linux.log = juce::File ("/home/me/update log.txt");
    const auto sh = helperScript (linux, Platform::linux);
    CHECK (sh.startsWith ("#!/bin/sh"));
    CHECK (sh.contains ("while kill -0 4321"));
    CHECK (sh.contains ("cp -a '/home/me/Documents/Paragon/Paragon PR7-I/Updates/0.8.1/Paragon PR7-I.vst3'/. "
                        "'/home/me/.vst3/it'\\''s here/Paragon PR7-I.vst3'/"));
    CHECK (! sh.contains ("nohup"));   // (a plug-in: nothing restarted)
   #endif
    CHECK (helperScript ({}, Platform::linux).contains ("kill -0") == false);   // (no process: no wait)
}

TEST_CASE ("0.7.8: the Windows helper runs through cmd.exe, its path quoted twice", "[updates]")
{
    // (the owner's PC has no program set for .cmd files: never started by its own file association)
    CHECK (helperCommandLine ("C:\\Users\\me\\Documents\\Paragon\\Paragon PR7-I\\Updates\\update.cmd")
           == "/d /c \"\"C:\\Users\\me\\Documents\\Paragon\\Paragon PR7-I\\Updates\\update.cmd\"\"");
}

TEST_CASE ("0.7.8: the .vst3 bundle found from the plug-in's binary", "[updates]")
{
   #if JUCE_WINDOWS
    const juce::File windowsModule ("C:\\Program Files\\Common Files\\VST3\\Paragon PR7-I.vst3\\Contents\\x86_64-win\\Paragon PR7-I.vst3");
    CHECK (UpdatePanel::vst3BundleOf (windowsModule) == juce::File ("C:\\Program Files\\Common Files\\VST3\\Paragon PR7-I.vst3"));
    // (an old single-file install: the file is its own bundle)
    CHECK (UpdatePanel::vst3BundleOf (juce::File ("C:\\VST3\\Paragon PR7-I.vst3")) == juce::File ("C:\\VST3\\Paragon PR7-I.vst3"));
    CHECK (UpdatePanel::vst3BundleOf (juce::File ("C:\\Program Files\\Some DAW\\daw.exe")) == juce::File());
   #else
    // The binary's own name ends .vst3 on Windows; the walk starts at its folder, so the bundle (a folder) is found, not the file.
    const juce::File windowsShaped ("/home/me/.vst3/Paragon PR7-I.vst3/Contents/x86_64-win/Paragon PR7-I.vst3");
    CHECK (UpdatePanel::vst3BundleOf (windowsShaped) == juce::File ("/home/me/.vst3/Paragon PR7-I.vst3"));
    const juce::File linuxModule ("/home/me/.vst3/Paragon PR7-I.vst3/Contents/x86_64-linux/Paragon PR7-I.so");
    CHECK (UpdatePanel::vst3BundleOf (linuxModule) == juce::File ("/home/me/.vst3/Paragon PR7-I.vst3"));
    CHECK (UpdatePanel::vst3BundleOf (juce::File ("/home/me/.vst3/Paragon PR7-I.vst3")) == juce::File ("/home/me/.vst3/Paragon PR7-I.vst3"));
    CHECK (UpdatePanel::vst3BundleOf (juce::File ("/usr/bin/reaper")) == juce::File());
    // Linux's VST3 folder is ~/.vst3: a folder named only ".vst3" isn't a bundle.
    CHECK (UpdatePanel::vst3BundleOf (juce::File ("/home/me/.vst3/loose.so")) == juce::File());
   #endif
    // The test program isn't in a bundle: UPDATE says it can't tell what to replace (and copies nothing).
    CHECK (UpdatePanel::vst3BundleOf (juce::File::getSpecialLocation (juce::File::currentExecutableFile)) == juce::File());
}

TEST_CASE ("0.7.8: a release zip unpacked, its bundle found as UPDATE finds it, a folder tried for writing", "[updates]")
{
    const juce::TemporaryFile temp;
    const auto folder = temp.getFile();
    REQUIRE (folder.createDirectory());
    CHECK (canWriteTo (folder));
    CHECK (folder.getNumberOfChildFiles (juce::File::findFilesAndDirectories) == 0);   // (the probe removed)
    CHECK (! canWriteTo (folder.getChildFile ("missing")));

    const auto zip = makeReleaseZip (folder, "new version");
    const auto into = folder.getChildFile ("0.8.1");
    into.getChildFile ("leftover.txt").create();   // (emptied first)
    juce::String error;
    REQUIRE (extractZip (zip, into, error));
    CHECK (error.isEmpty());
    CHECK (! into.getChildFile ("leftover.txt").exists());
    // As UPDATE does: the file named as the running binary, then the bundle above it.
    for (const auto* binary : { "Paragon PR7-I.vst3", "Paragon PR7-I.so" })
    {
        const auto fresh = findFileNamed (into, binary);
        CHECK (fresh.loadFileAsString() == "new version");
        CHECK (UpdatePanel::vst3BundleOf (fresh) == into.getChildFile ("Paragon PR7-I.vst3"));
    }

    const auto broken = folder.getChildFile ("broken.zip");
    broken.replaceWithText ("not a zip");
    juce::String brokenError;
    CHECK (! extractZip (broken, folder.getChildFile ("b"), brokenError));
    CHECK (brokenError.isNotEmpty());
}

#if ! JUCE_WINDOWS
TEST_CASE ("0.7.8: the Linux helper waits for the DAW, then copies the new bundle over the loaded one", "[updates]")
{
    const juce::TemporaryFile temp;
    const auto folder = temp.getFile();
    REQUIRE (folder.createDirectory());
    juce::String error;
    REQUIRE (extractZip (makeReleaseZip (folder, "new version"), folder.getChildFile ("0.8.1"), error));
    const auto fresh = folder.getChildFile ("0.8.1").getChildFile ("Paragon PR7-I.vst3");
    const auto installed = folder.getChildFile ("my .vst3 folder").getChildFile ("Paragon PR7-I.vst3");
    const auto loaded = installed.getChildFile ("Contents").getChildFile ("x86_64-linux").getChildFile ("Paragon PR7-I.so");
    loaded.getParentDirectory().createDirectory();
    loaded.replaceWithText ("old version");

    juce::ChildProcess daw;   // (stands in for the DAW: says its own id, then runs for a second)
    REQUIRE (daw.start (juce::StringArray { "/bin/sh", "-c", "echo $$; exec sleep 1" }));
    juce::String said;
    char buffer[1];
    for (int i = 0; i < 100 && ! said.containsChar ('\n'); ++i)
    {
        const auto got = daw.readProcessOutput (buffer, (int) sizeof (buffer));
        if (got > 0)
            said += juce::String::fromUTF8 (buffer, got);
        else
            juce::Thread::sleep (10);
    }
    const auto dawId = said.trim().getIntValue();
    REQUIRE (dawId > 0);

    HelperPlan plan;   // (as UpdatePanel::install makes it)
    plan.copies.push_back ({ fresh, installed });
    plan.waitForPid = dawId;
    plan.log = folder.getChildFile ("update log.txt");
    const auto script = folder.getChildFile ("update.sh");
    script.replaceWithText (helperScript (plan, Platform::linux), false, false, "\n");
    std::thread reaper ([&daw] { daw.waitForProcessToFinish (10000); });
    const auto started = juce::Time::getMillisecondCounterHiRes();
    juce::ChildProcess helper;
    REQUIRE (helper.start (juce::StringArray { "/bin/sh", script.getFullPathName() }));
    // While the DAW runs, the loaded binary is untouched.
    juce::Thread::sleep (300);
    CHECK (loaded.loadFileAsString() == "old version");
    helper.waitForProcessToFinish (20000);
    reaper.join();
    INFO (plan.log.loadFileAsString());
    CHECK (juce::Time::getMillisecondCounterHiRes() - started > 500.0);   // (it waited for the DAW)
    CHECK (helper.getExitCode() == 0);
    CHECK (loaded.loadFileAsString() == "new version");
    CHECK (installed.getChildFile ("Contents").getChildFile ("Resources").getChildFile ("moduleinfo.json").existsAsFile());
    CHECK (plan.log.loadFileAsString().contains ("Copied."));
}
#endif

TEST_CASE ("0.7.8: the update panel with answers handed in: quiet, asked, up to date, failed", "[updates][ui]")
{
    UpdatePanel panel;
    auto litChanges = 0;
    panel.onLitChanged = [&litChanges] { ++litChanges; };
    CHECK (panel.getKeyText() == "CHECK FOR UPDATES");
    CHECK (! panel.checkIfDue());   // (no settings file: never)
    CHECK (! panel.isChecking());
    CHECK (panel.getState() == UpdatePanel::State::hidden);
    CHECK (! panel.isVisible());

    const auto releases = testReleases();
    // A quiet check finding nothing newer: nothing shown, nothing lit.
    panel.showAnswer (answerFrom (sourceAt ("9.9.9"), releases), true);
    CHECK (! panel.isVisible());
    CHECK (! panel.isUpdateReady());

    // A newer one, quietly: the key lit, no panel.
    Answer newer = answerFrom (sourceAt (JucePlugin_VersionString), releases);
    newer.newer = true;   // (whatever this build's version, as if 0.8.1 were newer)
    newer.newest = "0.8.1";
    newer.since = { releases[0], releases[1] };
    newer.asset = releases[0].assets[1];
    panel.showAnswer (newer, true);
    CHECK (! panel.isVisible());
    CHECK (panel.isUpdateReady());
    CHECK (litChanges > 0);
    CHECK (panel.getKeyText() == "0.8.1 IS READY");

    // The key pressed: the notes and the three choices.
    panel.open();
    CHECK (panel.isVisible());
    CHECK (panel.getState() == UpdatePanel::State::ready);
    CHECK (panel.getTitle() == "0.8.1 IS READY");
    CHECK (panel.getNotes().contains ("Tighter chugs."));
    CHECK (panel.getNotes().contains ("Pinch harmonics."));
    CHECK (panel.getUpdateKey().isVisible());
    CHECK (panel.getDownloadKey().isVisible());
    CHECK (panel.getLaterKey().isVisible());
    CHECK (! panel.getCloseKey().isVisible());
    // LATER: hidden, the key still lit.
    panel.getLaterKey().onClick();
    CHECK (! panel.isVisible());
    CHECK (panel.isUpdateReady());

    // Up to date.
    panel.showAnswer (answerFrom (sourceAt ("9.9.9"), releases), false);
    CHECK (panel.getState() == UpdatePanel::State::upToDate);
    CHECK (panel.getTitle() == "UP TO DATE: " + juce::String (JucePlugin_VersionString));   // (the version running)
    CHECK (! panel.getUpdateKey().isVisible());
    CHECK (panel.getCheckAgainKey().isVisible());
    CHECK (! panel.isUpdateReady());
    CHECK (panel.getKeyText() == "CHECK FOR UPDATES");

    // Failed.
    Answer failed;
    failed.error = "Couldn't reach GitHub (no internet, or it's blocked)";
    panel.showAnswer (failed, false);
    CHECK (panel.getState() == UpdatePanel::State::failed);
    CHECK (panel.getSubtitle().contains ("Couldn't reach GitHub"));
    // A quiet check that fails says nothing and changes nothing.
    panel.getCloseKey().onClick();
    panel.showAnswer (failed, true);
    CHECK (! panel.isVisible());

    // A newer version with no zip for this computer: no UPDATE, the release page instead.
    auto noZip = newer;
    noZip.asset.reset();
    noZip.noAsset = "0.8.1 has no Windows zip yet (it may still be uploading: try again later).";
    panel.showAnswer (noZip, false);
    CHECK (panel.getState() == UpdatePanel::State::ready);
    CHECK (! panel.getUpdateKey().isVisible());
    CHECK (panel.getSubtitle().contains ("no Windows zip yet"));

}

TEST_CASE ("0.7.8: the update settings in PR7-I's settings file, kept beside the finish; UPDATED TO once", "[updates][ui]")
{
    const juce::TemporaryFile temp (".settings");
    {
        juce::PropertiesFile file (temp.getFile(), Finish::settingsOptions());
        file.setValue ("chassisFinish", 2);
        file.saveIfNeeded();
    }
    UpdatePanel panel;
    panel.setSettingsFile (temp.getFile());
    const auto read = [&temp] { return std::make_unique<juce::PropertiesFile> (temp.getFile(), Finish::settingsOptions()); };

    CHECK (panel.getAutoUpdates());   // (on by default)
    panel.setAutoUpdates (false);
    CHECK (! read()->getBoolValue ("updateCheckAuto", true));
    CHECK (read()->getIntValue ("chassisFinish") == 2);   // (opened, changed and saved at once: the finish kept)
    CHECK (! panel.checkIfDue());   // (switched off)
    panel.setAutoUpdates (true);
    // Asked within the last day: not again (the case that would ask GitHub isn't run here: no network in tests).
    {
        auto file = read();
        file->setValue ("updateCheckLast", juce::String (juce::Time::currentTimeMillis() - 60 * 60 * 1000));
        file->saveIfNeeded();
    }
    CHECK (! panel.checkIfDue());
    CHECK (! panel.isChecking());

    // After an update: UPDATED TO once, the keys removed.
    {
        auto file = read();
        file->setValue ("updateJustInstalled", JucePlugin_VersionString);
        file->setValue ("updatePid", 1);
        file->saveIfNeeded();
    }
    panel.showJustInstalled();
    CHECK (panel.isVisible());
    CHECK (panel.getState() == UpdatePanel::State::installed);
    CHECK (panel.getTitle() == "UPDATED TO " + juce::String (JucePlugin_VersionString));
    CHECK (read()->getValue ("updateJustInstalled").isEmpty());
    panel.getCloseKey().onClick();
    panel.showJustInstalled();   // (once)
    CHECK (! panel.isVisible());

    // UPDATE pressed in this same DAW session: the helper's still waiting; nothing shown, the key says so.
    {
        auto file = read();
        file->setValue ("updateJustInstalled", "99.0.0");
        file->setValue ("updatePid", currentProcessId());
        file->saveIfNeeded();
    }
    panel.showJustInstalled();
    CHECK (! panel.isVisible());
    CHECK (panel.isInstallPending());
    CHECK (panel.getKeyText() == "UPDATE INSTALLS ON CLOSE");
    CHECK (read()->getValue ("updateJustInstalled") == "99.0.0");   // (kept for the next load)
    panel.open();
    CHECK (panel.getState() == UpdatePanel::State::installPending);
    CHECK (panel.getTitle().startsWith ("THE UPDATE INSTALLS WHEN YOU CLOSE "));

    // Loaded again in another DAW session, still the old version: the copy didn't happen; where the log is.
    UpdatePanel later;
    later.setSettingsFile (temp.getFile());
    {
        auto file = read();
        file->setValue ("updatePid", currentProcessId() + 1);
        file->saveIfNeeded();
    }
    later.showJustInstalled();
    CHECK (later.getState() == UpdatePanel::State::notInstalled);
    CHECK (later.getSubtitle().contains ("update log.txt"));
    CHECK (later.getOpenFolderKey().isVisible());
    CHECK (read()->getValue ("updateJustInstalled").isEmpty());
    CHECK (read()->getIntValue ("chassisFinish") == 2);
}

TEST_CASE ("0.7.8: CHECK FOR UPDATES on SETTINGS; a newer version lights the key and the SETTINGS tab", "[updates][ui]")
{
    ParagonX1AudioProcessor processor;
    std::unique_ptr<juce::AudioProcessorEditor> editor (processor.createEditor());
    auto* view = dynamic_cast<MainView*> (editor->getChildComponent (0));
    REQUIRE (view != nullptr);
    auto& settings = view->getSettingsPage();
    auto& panel = view->getUpdatePanel();
    CHECK (! panel.isVisible());   // (not in a host: no quiet check, no UPDATED TO)
    CHECK (! panel.isChecking());
    view->showPage (MainView::Page::settings);
    CHECK (settings.getCheckUpdatesKey().isVisible());
    CHECK (settings.isVisible());
    CHECK (settings.getCheckUpdatesKey().getButtonText() == "CHECK FOR UPDATES");
    CHECK (settings.getAutoUpdatesToggle().isVisible());
    CHECK (settings.getAutoUpdatesToggle().getToggleState());
    CHECK (! view->getSettingsTab().hasBadge());

    const auto releases = testReleases();
    auto newer = answerFrom (sourceAt (JucePlugin_VersionString), releases);
    newer.newer = true;
    newer.newest = "0.8.1";
    newer.since = { releases[0] };
    newer.asset = releases[0].assets[1];
    panel.showAnswer (newer, true);
    CHECK (settings.getCheckUpdatesKey().getButtonText() == "0.8.1 IS READY");
    CHECK (view->getSettingsTab().hasBadge());
    CHECK (! panel.isVisible());
    settings.getCheckUpdatesKey().onClick();
    CHECK (panel.isVisible());
    CHECK (view->getIndexOfChildComponent (&panel) > view->getIndexOfChildComponent (&settings));   // (over the page)
    CHECK (panel.getBounds().getCentre() == view->getLocalBounds().getCentre());
    CHECK (panel.getTitle() == "0.8.1 IS READY");
    view->showPage (MainView::Page::guitar);   // (the panel stays over whichever page)
    CHECK (panel.isVisible());
    CHECK (view->getIndexOfChildComponent (&panel) > view->getIndexOfChildComponent (&view->getGuitarView()));
    panel.getLaterKey().onClick();
    CHECK (! panel.isVisible());
    CHECK (view->getSettingsTab().hasBadge());
}

TEST_CASE ("0.7.8: GitHub really asked for PR7-I's releases (needs the internet)", "[.updates-live]")
{
    auto source = UpdatePanel::pluginUpdateSource();
    source.currentVersion = "0.1.0";
    const auto answer = checkReleases (source);
    INFO (answer.error);
    REQUIRE (answer.reached);
    CHECK (answer.newer);
    CHECK (compareVersions (answer.newest, "0.7.7") >= 0);
    REQUIRE (answer.asset.has_value());
    CHECK (answer.asset->size > 1000000);
    std::printf ("Newest: %s, %d newer releases, this computer's zip: %s (%lld bytes)\nNotes of the newest:\n%s\n",
                 answer.newest.toRawUTF8(), (int) answer.since.size(), answer.asset->name.toRawUTF8(), (long long) answer.asset->size,
                 plainNotes (answer.since.front().notes, source.notesEndAt).substring (0, 600).toRawUTF8());

    // The real zip downloaded, unpacked and its bundle found, as UPDATE does (into a temporary folder, not Documents).
    const juce::TemporaryFile temp;
    source.downloadFolder = temp.getFile();
    juce::String error;
    double lastProgress = -2.0;
    const auto zip = downloadAsset (*answer.asset, source.downloadFolder, source, error, nullptr, [&] (double p) { lastProgress = p; });
    INFO (error);
    REQUIRE (zip.existsAsFile());
    CHECK (zip.getSize() == answer.asset->size);
    CHECK (lastProgress == 1.0);
    const auto into = source.downloadFolder.getChildFile (answer.newest);
    REQUIRE (extractZip (zip, into, error));
    const auto binary = findFileNamed (into, thisPlatform() == Platform::windows ? "Paragon PR7-I.vst3" : "Paragon PR7-I.so");
    REQUIRE (binary.existsAsFile());
    CHECK (UpdatePanel::vst3BundleOf (binary) == into.getChildFile ("Paragon PR7-I.vst3"));
    std::printf ("Unpacked: %s\n", binary.getFullPathName().toRawUTF8());
}

//==============================================================================
// GitHub's web pages when its API says no (Updates.cpp, the family's copy): the API answers 60 requests an hour
// per internet address, shared by every family app on the computer and PR7-U, which asks for all of them at once.
TEST_CASE ("Updates: the web pages stand in when GitHub's API says no", "[updates]")
{
    using namespace paragon::updates;
    const juce::String repo = "ARYEZ/Paragon-Example";

    // The latest release's page names its tag; a repository without one shows its releases list instead.
    REQUIRE (tagFromReleasePage ("<head><meta property=\"og:url\" content=\"/ARYEZ/Paragon-Example/releases/tag/v1.4.0\" />")
             == "v1.4.0");
    REQUIRE (tagFromReleasePage ("<meta property=\"og:url\" content=\"/ARYEZ/Paragon-Example/releases\" />").isEmpty());
    REQUIRE (tagFromReleasePage ("<html>nothing</html>").isEmpty());

    // The files list: every download link once (sizes aren't on the page).
    const auto files = assetsFromFilesList (
        "<a href=\"/ARYEZ/Paragon-Example/releases/download/v1.4.0/Example-v1.4.0-Windows-VST3.zip\" rel=\"nofollow\">"
        "<a href=\"/ARYEZ/Paragon-Example/releases/download/v1.4.0/Example-v1.4.0-Windows-VST3.zip\">"
        "<a href=\"/ARYEZ/Paragon-Example/archive/refs/tags/v1.4.0.zip\">"
        "<a href=\"/ARYEZ/Paragon-Example/releases/download/v1.4.0/Example-v1.4.0-Linux-VST3.zip\">");
    REQUIRE (files.size() == 2);
    CHECK (files[0].name == "Example-v1.4.0-Windows-VST3.zip");
    CHECK (files[0].url == "https://github.com/ARYEZ/Paragon-Example/releases/download/v1.4.0/Example-v1.4.0-Windows-VST3.zip");
    CHECK (files[0].size == 0);

    // The tag's CHANGELOG.md: each version's notes; nothing newer than the tag; the files on the tag's release.
    const juce::String changelog = "# Changelog\n\n## 1.5.0\n\n- Not out yet\n\n## 1.4.0\n\n- **New** sound\n- A fix\n\n"
                                   "## 1.3.2\n\n- Older\n\n## 1.2.0\n\n- Oldest\n";
    const auto releases = releasesFromChangelog (changelog, "v1.4.0", files, repo);
    REQUIRE (releases.size() == 3);
    CHECK (releases[0].version == "1.4.0");
    CHECK (releases[0].notes == "- **New** sound\n- A fix");
    CHECK (releases[0].page == "https://github.com/ARYEZ/Paragon-Example/releases/tag/v1.4.0");
    CHECK (releases[0].assets.size() == 2);
    CHECK (releases[1].version == "1.3.2");
    CHECK (releases[1].assets.empty());

    // The answer from them is the API's: every newer version's notes, the zip for this computer.
    UpdateSource source;
    source.repository = repo;
    source.product = "Paragon Example";
    source.currentVersion = "1.3.0";
    source.windowsAsset = "-Windows-VST3.zip";
    source.linuxAsset = "-Linux-VST3.zip";
    const auto answer = answerFrom (source, releases, Platform::windows);
    CHECK (answer.reached);
    CHECK (answer.newer);
    CHECK (answer.newest == "1.4.0");
    CHECK (answer.since.size() == 2);
    REQUIRE (answer.asset.has_value());
    CHECK (answer.asset->name == "Example-v1.4.0-Windows-VST3.zip");
    CHECK (answer.notesText().contains ("1.3.2"));

    // A CHANGELOG without the tag's section (or none at all): the release is still offered, without notes.
    const auto bare = releasesFromChangelog ({}, "v2.0.0", files, repo);
    REQUIRE (bare.size() == 1);
    CHECK (bare[0].version == "2.0.0");
    CHECK (bare[0].assets.size() == 2);

    CHECK (source.latestPageUrl() == "https://github.com/ARYEZ/Paragon-Example/releases/latest");
    CHECK (source.filesListUrl ("v1.4.0") == "https://github.com/ARYEZ/Paragon-Example/releases/expanded_assets/v1.4.0");
    CHECK (source.changelogUrl ("v1.4.0") == "https://raw.githubusercontent.com/ARYEZ/Paragon-Example/v1.4.0/CHANGELOG.md");
}
