#include "InstrumentDisplay.h"

namespace DisplayPalette
{
    const juce::Colour surface     { 0xff20242c };
    const juce::Colour innerBg     { 0xff16181d };
    const juce::Colour border      { 0xff2e3440 };
    const juce::Colour accent      { 0xffe59a3c };
    const juce::Colour bronzeLight { 0xffd4a259 };
    const juce::Colour bronzeDark  { 0xff8c6230 };
    const juce::Colour woodLight   { 0xff9e6b43 };
    const juce::Colour woodDark    { 0xff5e3a21 };
    const juce::Colour bamboo      { 0xffc7a96b };
    const juce::Colour textPrimary { 0xffeceff4 };
    const juce::Colour textMuted   { 0xff9aa4b2 };
}

void InstrumentDisplay::setInstrument(InstrumentId newInstrument, Laras newLaras,
                                      const juce::File& customImageFile,
                                      int loadedFileCount, int totalSlotCount)
{
    instrument = newInstrument;
    laras = newLaras;
    fileCount = loadedFileCount;
    slotCount = totalSlotCount;

    if (customImageFile.existsAsFile())
        customImage = juce::ImageFileFormat::loadFrom(customImageFile);
    else
        customImage = {};

    repaint();
}

void InstrumentDisplay::setLastTriggeredText(const juce::String& text)
{
    if (lastTriggered != text)
    {
        lastTriggered = text;
        repaint();
    }
}

void InstrumentDisplay::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();

    g.setColour(DisplayPalette::surface);
    g.fillRoundedRectangle(bounds, 8.0f);
    g.setColour(DisplayPalette::border);
    g.drawRoundedRectangle(bounds, 8.0f, 1.0f);

    auto content = bounds.reduced(12.0f);
    const auto& info = InstrumentModel::getInfo(instrument);

    // Top metadata row
    auto topBar = content.removeFromTop(24.0f);
    g.setColour(DisplayPalette::textPrimary);
    g.setFont(juce::FontOptions(15.0f, juce::Font::bold));
    g.drawText(juce::String(info.displayName).toUpperCase(),
               topBar.removeFromLeft(160.0f).toNearestInt(),
               juce::Justification::centredLeft);

    const juce::String badge = juce::String(info.category) + "  |  "
                             + (laras == Laras::Slendro ? "Slendro" : "Pelog");
    g.setColour(DisplayPalette::accent);
    g.setFont(juce::FontOptions(11.5f, juce::Font::bold));
    g.drawText(badge, topBar.toNearestInt(), juce::Justification::centredRight);

    content.removeFromTop(6.0f);

    // Bottom status bar
    auto footer = content.removeFromBottom(32.0f);
    content.removeFromBottom(6.0f);

    // Visual showcase frame
    g.setColour(DisplayPalette::innerBg);
    g.fillRoundedRectangle(content, 6.0f);
    g.setColour(DisplayPalette::border);
    g.drawRoundedRectangle(content, 6.0f, 1.0f);

    if (customImage.isValid())
    {
        g.drawImageWithin(customImage,
                          static_cast<int>(content.getX()) + 8,
                          static_cast<int>(content.getY()) + 8,
                          static_cast<int>(content.getWidth()) - 16,
                          static_cast<int>(content.getHeight()) - 16,
                          juce::RectanglePlacement::centred | juce::RectanglePlacement::onlyReduceInSize);
    }
    else
    {
        drawFallbackIllustration(g, content.reduced(16.0f));
    }

    // Footer text: sample count + last triggered
    auto countRow = footer.removeFromTop(15.0f);
    g.setColour(fileCount > 0 ? DisplayPalette::textPrimary : DisplayPalette::textMuted);
    g.setFont(juce::FontOptions(11.0f));
    const juce::String sampleStatus = (fileCount > 0)
        ? (juce::String(fileCount) + " file .wav termuat (" + juce::String(slotCount) + " slot)")
        : ("Belum ada .wav di folder " + juce::String(info.folderName));
    g.drawText(sampleStatus, countRow.toNearestInt(), juce::Justification::centredLeft);

    g.setColour(DisplayPalette::textMuted);
    g.setFont(juce::FontOptions(10.5f));
    g.drawText(lastTriggered, footer.toNearestInt(), juce::Justification::centredLeft, true);
}

void InstrumentDisplay::drawFallbackIllustration(juce::Graphics& g, juce::Rectangle<float> area) const
{
    const auto cx = area.getCentreX();
    const auto cy = area.getCentreY();
    const float w = area.getWidth();
    const float h = area.getHeight();

    switch (instrument)
    {
        case InstrumentId::Kendang:
        {
            // Barrel-shaped kendang with diagonal lacing straps
            const float bw = juce::jmin(w * 0.68f, 180.0f);
            const float bh = juce::jmin(h * 0.56f, 78.0f);
            juce::Path body;
            body.startNewSubPath(cx - bw * 0.5f, cy - bh * 0.36f);
            body.quadraticTo(cx, cy - bh * 0.62f, cx + bw * 0.5f, cy - bh * 0.28f);
            body.lineTo(cx + bw * 0.5f, cy + bh * 0.28f);
            body.quadraticTo(cx, cy + bh * 0.62f, cx - bw * 0.5f, cy + bh * 0.36f);
            body.closeSubPath();

            g.setColour(DisplayPalette::woodLight);
            g.fillPath(body);
            g.setColour(DisplayPalette::woodDark);
            g.strokePath(body, juce::PathStrokeType(2.0f));

            // Drum heads
            g.setColour(DisplayPalette::bamboo);
            g.fillEllipse(cx - bw * 0.5f - 8.0f, cy - bh * 0.36f, 16.0f, bh * 0.72f);
            g.fillEllipse(cx + bw * 0.5f - 6.0f, cy - bh * 0.28f, 12.0f, bh * 0.56f);

            // Lacing lines
            g.setColour(DisplayPalette::textPrimary.withAlpha(0.55f));
            for (int i = -2; i <= 2; ++i)
            {
                const float x0 = cx - bw * 0.42f;
                const float x1 = cx + bw * 0.42f;
                const float y0 = cy + static_cast<float>(i) * (bh * 0.14f);
                g.drawLine(x0, y0, x1, -y0 + 2.0f * cy, 1.3f);
            }
            break;
        }

        case InstrumentId::Ketipung:
        {
            // Compact double-headed drum
            const float bw = juce::jmin(w * 0.48f, 125.0f);
            const float bh = juce::jmin(h * 0.48f, 64.0f);
            juce::Rectangle<float> body(cx - bw * 0.5f, cy - bh * 0.42f, bw, bh * 0.84f);
            g.setColour(DisplayPalette::woodLight);
            g.fillRoundedRectangle(body, 14.0f);
            g.setColour(DisplayPalette::woodDark);
            g.drawRoundedRectangle(body, 14.0f, 2.0f);

            g.setColour(DisplayPalette::bamboo);
            g.fillEllipse(body.getX() - 6.0f, body.getY() + 2.0f, 12.0f, body.getHeight() - 4.0f);
            g.fillEllipse(body.getRight() - 6.0f, body.getY() + 4.0f, 12.0f, body.getHeight() - 8.0f);
            break;
        }

        case InstrumentId::Slompret:
        {
            // Conical traditional reed wind instrument with flared bell
            const float len = juce::jmin(w * 0.74f, 200.0f);
            juce::Path tube;
            tube.startNewSubPath(cx - len * 0.48f, cy - 4.0f);
            tube.lineTo(cx + len * 0.30f, cy - 11.0f);
            tube.lineTo(cx + len * 0.48f, cy - 26.0f);
            tube.lineTo(cx + len * 0.48f, cy + 26.0f);
            tube.lineTo(cx + len * 0.30f, cy + 11.0f);
            tube.lineTo(cx - len * 0.48f, cy + 4.0f);
            tube.closeSubPath();

            g.setColour(DisplayPalette::woodLight);
            g.fillPath(tube);
            g.setColour(DisplayPalette::bronzeLight);
            g.strokePath(tube, juce::PathStrokeType(1.8f));

            // Finger holes
            g.setColour(DisplayPalette::innerBg);
            for (int i = 0; i < 6; ++i)
            {
                const float hx = cx - len * 0.28f + static_cast<float>(i) * (len * 0.09f);
                g.fillEllipse(hx - 2.5f, cy - 2.5f, 5.0f, 5.0f);
            }
            break;
        }

        case InstrumentId::Gong:
        {
            // Hanging gong on wooden gayor frame
            const float frameW = juce::jmin(w * 0.62f, 150.0f);
            const float frameH = juce::jmin(h * 0.85f, 118.0f);
            const float topY = cy - frameH * 0.45f;
            const float botY = cy + frameH * 0.48f;

            g.setColour(DisplayPalette::woodDark);
            g.fillRoundedRectangle(cx - frameW * 0.5f, topY, frameW, 8.0f, 3.0f);
            g.fillRect(cx - frameW * 0.42f, topY + 6.0f, 7.0f, botY - topY - 6.0f);
            g.fillRect(cx + frameW * 0.42f - 7.0f, topY + 6.0f, 7.0f, botY - topY - 6.0f);

            const float gongR = juce::jmin(frameW * 0.31f, frameH * 0.36f);
            g.setColour(DisplayPalette::textMuted);
            g.drawLine(cx - gongR * 0.45f, topY + 8.0f, cx - gongR * 0.35f, cy - gongR * 0.7f, 1.5f);
            g.drawLine(cx + gongR * 0.45f, topY + 8.0f, cx + gongR * 0.35f, cy - gongR * 0.7f, 1.5f);

            g.setColour(DisplayPalette::bronzeDark);
            g.fillEllipse(cx - gongR, cy - gongR + 4.0f, gongR * 2.0f, gongR * 2.0f);
            g.setColour(DisplayPalette::bronzeLight);
            g.drawEllipse(cx - gongR + 4.0f, cy - gongR + 8.0f, gongR * 2.0f - 8.0f, gongR * 2.0f - 8.0f, 2.0f);
            g.fillEllipse(cx - gongR * 0.28f, cy - gongR * 0.28f + 4.0f, gongR * 0.56f, gongR * 0.56f);
            break;
        }

        case InstrumentId::Kethuk:
        {
            // Single flat-bossed kettle on wooden box
            const float boxW = juce::jmin(w * 0.52f, 130.0f);
            const float boxH = juce::jmin(h * 0.34f, 44.0f);
            g.setColour(DisplayPalette::woodDark);
            g.fillRoundedRectangle(cx - boxW * 0.5f, cy + 4.0f, boxW, boxH, 5.0f);

            const float potW = boxW * 0.72f;
            const float potH = boxH * 0.75f;
            g.setColour(DisplayPalette::bronzeDark);
            g.fillRoundedRectangle(cx - potW * 0.5f, cy - potH * 0.65f, potW, potH, 10.0f);
            g.setColour(DisplayPalette::bronzeLight);
            g.fillEllipse(cx - 14.0f, cy - potH * 0.9f, 28.0f, 14.0f);
            break;
        }

        case InstrumentId::Angklung:
        {
            // Bamboo frame with suspended resonant bamboo tubes
            const float fw = juce::jmin(w * 0.48f, 115.0f);
            const float fh = juce::jmin(h * 0.82f, 112.0f);
            const float left = cx - fw * 0.5f;
            const float top = cy - fh * 0.5f;

            g.setColour(DisplayPalette::bamboo);
            g.fillRoundedRectangle(left, top + fh - 10.0f, fw, 10.0f, 4.0f);
            g.fillRect(left + 6.0f, top, 5.0f, fh - 8.0f);
            g.fillRect(left + fw - 11.0f, top, 5.0f, fh - 8.0f);
            g.fillRect(left + 6.0f, top + 6.0f, fw - 12.0f, 4.0f);

            // Two bamboo resonator tubes
            g.setColour(DisplayPalette::bronzeLight);
            g.fillRoundedRectangle(cx - 22.0f, top + 14.0f, 16.0f, fh - 30.0f, 4.0f);
            g.fillRoundedRectangle(cx + 6.0f, top + 28.0f, 14.0f, fh - 44.0f, 4.0f);
            break;
        }

        case InstrumentId::Bonang:
        {
            // Double row of bronze kettles on wooden rack
            const float rackW = juce::jmin(w * 0.78f, 210.0f);
            const float rackH = juce::jmin(h * 0.54f, 70.0f);
            g.setColour(DisplayPalette::woodDark);
            g.fillRoundedRectangle(cx - rackW * 0.5f, cy - rackH * 0.5f, rackW, rackH, 6.0f);

            const int cols = 5;
            const float cellW = (rackW - 20.0f) / static_cast<float>(cols);
            for (int row = 0; row < 2; ++row)
            {
                for (int col = 0; col < cols; ++col)
                {
                    const float px = cx - rackW * 0.5f + 10.0f + (static_cast<float>(col) + 0.5f) * cellW;
                    const float py = cy + (row == 0 ? -rackH * 0.22f : rackH * 0.22f);
                    const float r = juce::jmin(cellW * 0.36f, 12.0f);
                    g.setColour(DisplayPalette::bronzeDark);
                    g.fillEllipse(px - r, py - r, r * 2.0f, r * 2.0f);
                    g.setColour(DisplayPalette::bronzeLight);
                    g.fillEllipse(px - r * 0.42f, py - r * 0.42f, r * 0.84f, r * 0.84f);
                }
            }
            break;
        }

        case InstrumentId::Senggak:
        {
            // Expressive vocal wave emblem
            g.setColour(DisplayPalette::accent);
            const int bars = 9;
            const float barW = 7.0f;
            const float gap = 6.0f;
            const float totalW = bars * barW + (bars - 1) * gap;
            const float startX = cx - totalW * 0.5f;
            static constexpr float heights[9] = { 0.22f, 0.45f, 0.72f, 0.55f, 0.92f, 0.60f, 0.76f, 0.40f, 0.24f };
            for (int i = 0; i < bars; ++i)
            {
                const float bh = juce::jmin(h * 0.68f, 84.0f) * heights[i];
                g.fillRoundedRectangle(startX + static_cast<float>(i) * (barW + gap),
                                       cy - bh * 0.5f, barW, bh, 3.5f);
            }
            break;
        }

        case InstrumentId::Count:
            break;
    }
}
