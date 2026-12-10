#include "ArtStyle.h"

#include "GuitarPicture.h"
#include "ui/Finish.h"

namespace ArtStyle
{
    namespace
    {
        constexpr auto styleKey = "artStyle", backgroundKey = "artBackground", pictureKey = "artPicture";
        constexpr int pictureWidth = 3200, pictureHeight = 1800;

        // The family's colours only (PR7-D's KitView): any hue outside 318 to 42 degrees (through red) turned to the
        // nearer end, as JPEG moves a few colours a few degrees. Our own pictures only, never the person's.
        void familyHues (juce::Image& image)
        {
            juce::Image::BitmapData data (image, juce::Image::BitmapData::readWrite);
            for (int y = 0; y < data.height; ++y)
                for (int x = 0; x < data.width; ++x)
                {
                    const auto c = data.getPixelColour (x, y);
                    const auto hue = c.getHue() * 360.0f;
                    if (c.getSaturation() <= 0.0f || hue <= 42.0f || hue >= 318.0f)
                        continue;
                    const auto to = hue < 180.0f ? 40.0f : 320.0f;
                    data.setPixelColour (x, y, c.withHue (to / 360.0f));
                }
        }

        juce::Image builtIn (const void* data, int size, bool hues)
        {
            auto image = juce::ImageFileFormat::loadFrom (data, (size_t) size);
            if (! image.isValid())
                return {};
            image = image.convertedToFormat (juce::Image::RGB);
            if (hues)
                familyHues (image);
            return image;
        }

        // The person's picture scaled to cover 3200 x 1800 (cut at the edges that don't fit), its colours untouched.
        juce::Image coverCanvas (juce::Image source)
        {
            if (! source.isValid())
                return {};
            source = source.convertedToFormat (juce::Image::ARGB);
            // halve a big photo first: one big step down would skip pixels and shimmer
            const auto scale = juce::jmax ((double) pictureWidth / source.getWidth(), (double) pictureHeight / source.getHeight());
            while (scale * source.getWidth() < source.getWidth() / 2.0 && source.getWidth() > 2 * pictureWidth)
                source = source.rescaled (source.getWidth() / 2, source.getHeight() / 2, juce::Graphics::highResamplingQuality);
            juce::Image out (juce::Image::RGB, pictureWidth, pictureHeight, true);
            juce::Graphics g (out);
            g.fillAll (juce::Colours::black);
            g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
            g.drawImageWithin (source, 0, 0, pictureWidth, pictureHeight, juce::RectanglePlacement::fillDestination);
            return out;
        }

        // The style's guitar alone (colour and a grey mask: white the guitar, its soft shadow round it) laid over a
        // background: background x (1 - mask) + colour x mask.
        void layOver (juce::Image& background, const juce::Image& colour, const juce::Image& mask)
        {
            if (! colour.isValid() || ! mask.isValid() || colour.getBounds() != background.getBounds() || mask.getBounds() != background.getBounds())
                return;
            juce::Image::BitmapData out (background, juce::Image::BitmapData::readWrite);
            const juce::Image::BitmapData c (colour, juce::Image::BitmapData::readOnly);
            const juce::Image::BitmapData m (mask, juce::Image::BitmapData::readOnly);
            for (int y = 0; y < out.height; ++y)
                for (int x = 0; x < out.width; ++x)
                {
                    const auto a = m.getPixelColour (x, y).getFloatRed();
                    if (a <= 0.0f)
                        continue;
                    const auto b = out.getPixelColour (x, y), f = c.getPixelColour (x, y);
                    const auto mix = [a] (float under, float over) { return (juce::uint8) juce::roundToInt ((under * (1.0f - a) + over * a) * 255.0f); };
                    out.setPixelColour (x, y, juce::Colour (mix (b.getFloatRed(), f.getFloatRed()), mix (b.getFloatGreen(), f.getFloatGreen()),
                                                            mix (b.getFloatBlue(), f.getFloatBlue())));
                }
        }

        struct State
        {
            State()
            {
                // Read once, the first time anything is drawn.
                juce::PropertiesFile file (Finish::settingsOptions());
                style = file.getIntValue (styleKey, 0) == (int) Style::comic ? Style::comic : Style::tron;
                background = file.getIntValue (backgroundKey, 0) == (int) Background::picture ? Background::picture : Background::grid;
                pictureFile = juce::File (file.getValue (pictureKey));
                if (pictureFile.existsAsFile())
                    userPicture = coverCanvas (juce::ImageFileFormat::loadFrom (pictureFile));
            }

            Style style = Style::tron;
            Background background = Background::grid;
            juce::File pictureFile;
            juce::Image userPicture;     // the person's picture at 3200 x 1800, or none

            juce::Image made;            // the whole picture, for:
            Style madeStyle = Style::tron;
            bool madeWithPicture = false;
            int madeVersion = -1;
            int pictureVersion = 0;      // goes up with each picture chosen

            juce::ChangeBroadcaster broadcaster;
        };

        State& state()
        {
            static State instance;   // shared by every PR7-I window open in the DAW (one process)
            return instance;
        }

        void save (const std::function<void (juce::PropertiesFile&)>& write)
        {
            juce::PropertiesFile file (Finish::settingsOptions());
            write (file);
            file.saveIfNeeded();
        }

        void changed() { state().broadcaster.sendSynchronousChangeMessage(); }
    }

    Style getStyle() { return state().style; }
    Background getBackground() { return state().background; }
    bool showsPicture() { return state().background == Background::picture && state().userPicture.isValid(); }
    juce::File getPictureFile() { return state().userPicture.isValid() ? state().pictureFile : juce::File(); }

    void setStyle (Style style, bool remember)
    {
        if (remember)
            save ([style] (juce::PropertiesFile& f) { f.setValue (styleKey, (int) style); });
        if (state().style != style)
        {
            state().style = style;
            changed();
        }
    }

    void setBackground (Background background, bool remember)
    {
        if (remember)
            save ([background] (juce::PropertiesFile& f) { f.setValue (backgroundKey, (int) background); });
        if (state().background != background)
        {
            state().background = background;
            changed();
        }
    }

    bool choosePicture (const juce::File& chosen, bool remember)
    {
        auto picture = coverCanvas (juce::ImageFileFormat::loadFrom (chosen));
        if (! picture.isValid())
            return false;
        auto kept = chosen;
        if (remember)
        {
            // A copy beside the settings file (any earlier one replaced), unless it's that copy already.
            const auto folder = Finish::settingsOptions().getDefaultFile().getParentDirectory();
            const auto copy = folder.getChildFile ("Paragon PR7-I Background" + chosen.getFileExtension().toLowerCase());
            if (chosen != copy)
            {
                folder.createDirectory();
                for (const auto& old : folder.findChildFiles (juce::File::findFiles, false, "Paragon PR7-I Background.*"))
                    old.deleteFile();
                if (chosen.copyFileTo (copy))
                    kept = copy;
            }
            save ([kept] (juce::PropertiesFile& f)
            {
                f.setValue (pictureKey, kept.getFullPathName());
                f.setValue (backgroundKey, (int) Background::picture);
            });
        }
        state().pictureFile = kept;
        state().userPicture = picture;
        state().background = Background::picture;
        ++state().pictureVersion;
        changed();
        return true;
    }

    juce::Image picture()
    {
        auto& s = state();
        const auto withPicture = showsPicture();
        if (s.made.isValid() && s.madeStyle == s.style && s.madeWithPicture == withPicture && (! withPicture || s.madeVersion == s.pictureVersion))
            return s.made;

        using namespace GuitarPicture;
        const auto comic = s.style == Style::comic;
        if (withPicture)
        {
            auto out = s.userPicture.createCopy();
            layOver (out, comic ? builtIn (comiclayer_jpg, comiclayer_jpgSize, true) : builtIn (tronlayer_jpg, tronlayer_jpgSize, true),
                     comic ? builtIn (comiclayer_png, comiclayer_pngSize, false) : builtIn (tronlayer_png, tronlayer_pngSize, false));
            s.made = out;
        }
        else
        {
            s.made = comic ? builtIn (comic_jpg, comic_jpgSize, true) : builtIn (guitar_jpg, guitar_jpgSize, true);
        }
        s.madeStyle = s.style;
        s.madeWithPicture = withPicture;
        s.madeVersion = s.pictureVersion;
        return s.made;
    }

    juce::ChangeBroadcaster& changes() { return state().broadcaster; }
}
