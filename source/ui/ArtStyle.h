#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

// THE GUITAR page's look (PR7-I 0.9.0, the owner's ask after mock-ups: "make it a choice you switch in SETTINGS").
//
//   ART STYLE: TRON, the glowing 3D guitar on its red grid (every version before 0.9.0, the default), or COMIC: the
//   same guitar dressed as a painted poster's (copper-orange metal, the accent stripes in the family's gradient, all
//   seven strings drawn bold), on the grid redrawn in comic ink (resources/guitar/art).
//   BACKGROUND: the style's own grid, or a picture of the person's own (JPG or PNG) behind the guitar, shown as it is:
//   its colours are never pulled into the family's (the owner: "show it as is"). It's scaled to cover the window and
//   cut at the edges that don't fit (16:9, 3200 x 1800, fits exactly).
//
// The frets and strings land in the same place in every picture (one camera, one geometry), so the notes lit on the
// neck line up whatever is chosen.
//
// A preference of the person, as FINISH is: kept in the same settings file (Finish::settingsOptions), so every PR7-I
// opened afterwards uses it; a copy of the chosen picture is kept beside that file, so moving or deleting the
// original doesn't lose it. Message thread only.
namespace ArtStyle
{
    // Saved by number: only ever add to the end.
    enum class Style { tron, comic };
    enum class Background { grid, picture };

    Style getStyle();
    Background getBackground();       // what's chosen (picture even if the picture can't be read: see showsPicture)
    bool showsPicture();              // a picture is chosen and was read: it's what's drawn behind the guitar
    juce::File getPictureFile();      // the picture chosen (the copy kept), or none

    // `remember` saves to the settings file (off for tests and snapshots).
    void setStyle (Style, bool remember = true);
    void setBackground (Background, bool remember = true);
    // Reads the picture; if it's a picture, keeps a copy beside the settings file (when remembering) and shows it
    // (BACKGROUND becomes the picture). False (nothing changed) if it can't be read as an image.
    bool choosePicture (const juce::File&, bool remember = true);

    // THE GUITAR page's whole picture as chosen, 3200 x 1800 (the 1600 x 900 canvas at twice its size): the guitar on
    // its background. Made when first asked for after a change (a few tenths of a second), then kept.
    juce::Image picture();

    // Told whenever the style, the background or the picture changes, to repaint.
    juce::ChangeBroadcaster& changes();
}
