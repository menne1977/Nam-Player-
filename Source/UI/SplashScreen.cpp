#include "SplashScreen.h"
#include "UiSettings.h"
#include "LookAndFeel.h"

namespace dtm
{
bool NamSplash::shownThisSession = false;

NamSplash::NamSplash()
{
    setInterceptsMouseClicks (true, false);
    reloadImage();
}

void NamSplash::reloadImage()
{
    const auto f = UiSettings::splashImageFile();
    custom = f.existsAsFile() ? juce::ImageFileFormat::loadFrom (f) : juce::Image();
}

void NamSplash::start (int durationMs)
{
    duration = durationMs;
    startMs = juce::Time::getMillisecondCounterHiRes();
    shownThisSession = true;
    setAlpha (0.0f);
    setVisible (true);
    toFront (false);
    startTimerHz (60);
}

void NamSplash::timerCallback()
{
    const double t = juce::Time::getMillisecondCounterHiRes() - startMs;
    const float fadeIn = 350.0f, fadeOut = 450.0f;
    float a = 1.0f;
    if (t < fadeIn) a = (float) t / fadeIn;
    else if (t > duration - fadeOut) a = juce::jmax (0.0f, (float) (duration - t) / fadeOut);
    setAlpha (a);
    repaint();
    if (t >= duration) finish();
}

void NamSplash::finish()
{
    stopTimer();
    setVisible (false);
    if (onFinished) { auto cb = onFinished; cb(); }
}

void NamSplash::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colours::black);
    if (custom.isValid())
    {
        g.drawImageWithin (custom, 0, 0, getWidth(), getHeight(), juce::RectanglePlacement::centred);
        return;
    }
    const double t = juce::Time::getMillisecondCounterHiRes() - startMs;
    drawLogo (g, getLocalBounds().toFloat(), (float) std::fmod (t / 1800.0, 1.0));
}

// --------------------------------------------------------------------------- eingebautes Logo
void NamSplash::drawLogo (juce::Graphics& g, juce::Rectangle<float> area, float shimmer)
{
    using namespace juce;
    const Colour blue (0xff3aa0ff), orange (0xffffa53a);
    // Logo-Flaeche 3:2 in die Mitte setzen
    auto r = area.withSizeKeepingCentre (jmin (area.getWidth(), area.getHeight() * 1.5f), jmin (area.getHeight(), area.getWidth() / 1.5f));
    const float u = r.getWidth() / 1536.0f;   // Einheit: Breite 1536 wie beim Vorbild
    auto P = [&] (float x, float y) { return Point<float> (r.getX() + x * u, r.getY() + y * u); };

    ColourGradient bgGrad (Colour (0xff15181d), r.getCentreX(), r.getY() + r.getHeight() * 0.45f,
                           Colours::black, r.getX(), r.getBottom(), true);
    g.setGradientFill (bgGrad);
    g.fillRect (area);

    const auto c = P (768.0f, 560.0f);
    const float R = 380.0f * u;

    // Lautsprecher-Gitter im Kreis
    {
        Graphics::ScopedSaveState s (g);
        Path circle;
        circle.addEllipse (c.x - R * 0.92f, c.y - R * 0.92f, R * 1.84f, R * 1.84f);
        g.reduceClipRegion (circle);
        g.setColour (Colour (0xff0b0d10));
        g.fillPath (circle);
        g.setColour (Colour (0xff23272e));
        const float step = 14.0f * u;
        for (float y = c.y - R; y < c.y + R; y += step)
            for (float x = c.x - R + (std::fmod ((y - c.y) / step, 2.0f) > 0.5f ? step * 0.5f : 0.0f); x < c.x + R; x += step)
                g.fillEllipse (x - 3.2f * u, y - 3.2f * u, 6.4f * u, 6.4f * u);
    }

    // Metallbogen (obere Haelfte) mit blauem / orangem Schein
    {
        Path arc;
        arc.addCentredArc (c.x, c.y, R, R, 0.0f, -MathConstants<float>::halfPi * 1.05f, MathConstants<float>::halfPi * 1.05f, true);
        PathStrokeType st (34.0f * u, PathStrokeType::curved, PathStrokeType::butt);
        Path thick;
        st.createStrokedPath (thick, arc);
        DropShadow (blue.withAlpha (0.55f), (int) (26 * u), {}).drawForPath (g, thick);
        ColourGradient metal (Colour (0xff5a5f66), c.x - R, c.y - R, Colour (0xffd9dce0), c.x, c.y - R, false);
        metal.addColour (0.75, Colour (0xff8a8f96));
        g.setGradientFill (metal);
        g.fillPath (thick);
        g.setColour (Colour (0xff2b2f35));
        g.strokePath (thick, PathStrokeType (1.5f * u));
        Path inner;
        inner.addCentredArc (c.x, c.y, R - 26.0f * u, R - 26.0f * u, 0.0f, -MathConstants<float>::halfPi * 1.05f, MathConstants<float>::halfPi * 1.05f, true);
        g.setColour (blue.withAlpha (0.8f));
        g.strokePath (inner, PathStrokeType (3.0f * u));
    }

    // Gitarrenhals mit Kopfplatte
    {
        const float nx = c.x, top = r.getY() + 20.0f * u, bottom = c.y + 40.0f * u, w = 34.0f * u;
        Path head;
        head.startNewSubPath (nx - w * 0.5f, top + 150.0f * u);
        head.lineTo (nx - w * 0.9f, top + 40.0f * u);
        head.quadraticTo (nx - w * 0.2f, top - 6.0f * u, nx + w * 1.4f, top + 18.0f * u);
        head.lineTo (nx + w * 0.5f, top + 150.0f * u);
        head.closeSubPath();
        g.setColour (Colour (0xff111316));
        g.fillPath (head);
        g.setColour (Colour (0xff9aa0a8));
        g.strokePath (head, PathStrokeType (2.0f * u));
        for (int i = 0; i < 6; ++i)
            g.fillEllipse (nx - w * 1.2f, top + (40.0f + i * 18.0f) * u, 9.0f * u, 9.0f * u);
        auto neck = Rectangle<float> (nx - w * 0.5f, top + 150.0f * u, w, bottom - top - 150.0f * u);
        g.setColour (Colour (0xff15171a));
        g.fillRect (neck);
        g.setColour (Colour (0xff8f959c));
        for (float y = neck.getY() + 10 * u; y < neck.getBottom(); y += 28.0f * u)
            g.fillRect (neck.getX(), y, neck.getWidth(), 1.6f * u);
        g.setColour (blue.withAlpha (0.85f));
        g.fillRect (nx - 1.2f * u, neck.getY(), 2.4f * u, neck.getHeight() + 120.0f * u);
    }

    // Wellenform-Schein links (blau) und rechts (orange)
    auto wave = [&] (float x0, float x1, Colour col, int seed)
    {
        Path p;
        Random rnd (seed);
        const float y = c.y - 20.0f * u;
        p.startNewSubPath (x0, y);
        const int n = 28;
        for (int i = 1; i <= n; ++i)
        {
            const float x = x0 + (x1 - x0) * (float) i / n;
            const float env = std::sin (MathConstants<float>::pi * (float) i / n);
            p.lineTo (x, y + (i % 2 ? -1.0f : 1.0f) * env * (20.0f + rnd.nextFloat() * 70.0f) * u);
        }
        DropShadow (col, (int) (18 * u), {}).drawForPath (g, p);
        g.setColour (col.brighter (0.5f));
        g.strokePath (p, PathStrokeType (2.2f * u));
        g.setColour (col.withAlpha (0.6f));
        g.fillRect (x0 - 120.0f * u * (x0 < c.x ? 1.0f : -0.2f), y - 1.0f * u, 260.0f * u, 2.0f * u);
    };
    wave (P (110, 0).x, P (300, 0).x, blue, 7);
    wave (P (1236, 0).x, P (1426, 0).x, orange, 11);

    // Grosser Schriftzug "NAM"
    {
        Path text;
        GlyphArrangement ga;
        ga.addLineOfText (Fonts::title (420.0f * u).withExtraKerningFactor (0.04f), "NAM", 0, 0);
        ga.createPath (text);
        auto b = text.getBounds();
        text.applyTransform (AffineTransform::translation (c.x - b.getCentreX(), c.y + 30.0f * u - b.getCentreY()));
        b = text.getBounds();
        // Schein: links blau, rechts orange
        {
            Graphics::ScopedSaveState s (g);
            g.reduceClipRegion (Rectangle<float> (area.getX(), area.getY(), c.x - area.getX(), area.getHeight()).toNearestInt());
            DropShadow (blue.withAlpha (0.9f), (int) (34 * u), {}).drawForPath (g, text);
        }
        {
            Graphics::ScopedSaveState s (g);
            g.reduceClipRegion (Rectangle<float> (c.x, area.getY(), area.getRight() - c.x, area.getHeight()).toNearestInt());
            DropShadow (orange.withAlpha (0.9f), (int) (34 * u), {}).drawForPath (g, text);
        }
        // gebuerstetes Metall
        ColourGradient metal (Colour (0xffeef0f2), b.getX(), b.getY(), Colour (0xff6d7177), b.getX(), b.getBottom(), false);
        metal.addColour (0.45, Colour (0xffc4c8cd));
        metal.addColour (0.55, Colour (0xff9da2a8));
        g.setGradientFill (metal);
        g.fillPath (text);
        // Glanzstreifen, wandert langsam
        {
            Graphics::ScopedSaveState s (g);
            g.reduceClipRegion (text);
            const float sx = b.getX() - b.getWidth() * 0.3f + shimmer * b.getWidth() * 1.6f;
            ColourGradient sh (Colours::white.withAlpha (0.0f), sx - 60 * u, b.getY(), Colours::white.withAlpha (0.0f), sx + 60 * u, b.getY(), false);
            sh.addColour (0.5, Colours::white.withAlpha (0.45f));
            g.setGradientFill (sh);
            g.fillRect (b);
            Random rnd (3);
            g.setColour (Colours::white.withAlpha (0.10f));
            for (int i = 0; i < 260; ++i)
            {
                const float x = b.getX() + rnd.nextFloat() * b.getWidth(), y = b.getY() + rnd.nextFloat() * b.getHeight();
                g.drawLine (x, y, x + (rnd.nextFloat() * 40 - 20) * u, y + (rnd.nextFloat() * 10 - 5) * u, 0.8f * u);
            }
        }
        g.setColour (Colour (0xff1a1c20));
        g.strokePath (text, PathStrokeType (3.0f * u));
        // Kanten in Blau / Orange
        {
            Graphics::ScopedSaveState s (g);
            g.reduceClipRegion (Rectangle<float> (area.getX(), area.getY(), c.x - area.getX(), area.getHeight()).toNearestInt());
            g.setColour (blue.withAlpha (0.8f));
            g.strokePath (text, PathStrokeType (1.6f * u));
        }
        {
            Graphics::ScopedSaveState s (g);
            g.reduceClipRegion (Rectangle<float> (c.x, area.getY(), area.getRight() - c.x, area.getHeight()).toNearestInt());
            g.setColour (orange.withAlpha (0.8f));
            g.strokePath (text, PathStrokeType (1.6f * u));
        }
    }

    // "PLAYER" und Unterzeile
    auto spaced = [&] (const String& s, float y, float size, Colour col, float kern)
    {
        g.setFont (Fonts::label (size * u).withExtraKerningFactor (kern));
        g.setColour (col);
        g.drawText (s, Rectangle<float> (r.getX(), r.getY() + y * u, r.getWidth(), size * 1.2f * u), Justification::centred);
    };
    {
        GlyphArrangement ga;
        ga.addLineOfText (Fonts::label (110.0f * u).withExtraKerningFactor (0.22f), "PLAYER", 0, 0);
        Path p;
        ga.createPath (p);
        auto b = p.getBounds();
        p.applyTransform (AffineTransform::translation (c.x - b.getCentreX(), r.getY() + 790.0f * u - b.getCentreY()));
        b = p.getBounds();
        ColourGradient metal (Colour (0xfff2f3f5), b.getX(), b.getY(), Colour (0xff7d8288), b.getX(), b.getBottom(), false);
        g.setGradientFill (metal);
        g.fillPath (p);
        g.setColour (Colour (0xffb9bdc2));
        g.fillRect (r.getX() + 60 * u, b.getCentreY(), b.getX() - r.getX() - 100 * u, 1.5f * u);
        g.fillRect (b.getRight() + 40 * u, b.getCentreY(), r.getRight() - b.getRight() - 100 * u, 1.5f * u);
    }
    spaced (String::fromUTF8 ("NEURAL AMP MODELER  ·  SPLIT  ·  IR  ·  EFFEKTE"), 872.0f, 40.0f, orange.withAlpha (0.9f), 0.30f);
}
}
