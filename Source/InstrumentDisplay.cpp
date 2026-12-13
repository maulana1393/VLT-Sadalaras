#include "InstrumentDisplay.h"
#include "SadalarasPalette.h"
#include <cmath>

InstrumentDisplay::InstrumentDisplay()
{
    addAndMakeVisible(waveformDisplay);
    addAndMakeVisible(oscilloscope);
}

void InstrumentDisplay::setWaveformSample(std::shared_ptr<SampleVariation> var)
{
    waveformDisplay.setSampleVariation(std::move(var));
}

void InstrumentDisplay::updateOscilloscope(const float* samples, int numSamples)
{
    oscilloscope.pushSamples(samples, numSamples);
}

void InstrumentDisplay::setSessionSummaryText(const juce::String& text)
{
    if (sessionSummary != text)
    {
        sessionSummary = text;
        repaint();
    }
}

void InstrumentDisplay::setDemoPlaybackStatus(bool playing, const juce::String& demoTitle,
                                              bool isAudioDemo, float progressNorm,
                                              double posSec, double durSec)
{
    const bool changed = (demoPlaying != playing)
                      || (demoIsAudio != isAudioDemo)
                      || (demoTitleText != demoTitle)
                      || (std::abs(demoProgress - progressNorm) > 0.004f)
                      || (static_cast<int>(demoPosSec) != static_cast<int>(posSec));
    if (changed)
    {
        demoPlaying = playing;
        demoIsAudio = isAudioDemo;
        demoTitleText = demoTitle;
        demoProgress = juce::jlimit(0.0f, 1.0f, progressNorm);
        demoPosSec = posSec;
        demoDurSec = durSec;
        repaint();
    }
}

void InstrumentDisplay::resized()
{
    auto content = getLocalBounds().reduced(12);
    content.removeFromTop(30);
    content.removeFromBottom(48);
    auto visRow = content.removeFromBottom(28);
    const int halfW = (visRow.getWidth() - 6) / 2;
    waveformDisplay.setBounds(visRow.removeFromLeft(halfW));
    visRow.removeFromLeft(6);
    oscilloscope.setBounds(visRow);
}

void InstrumentDisplay::setInstrument(InstrumentId newInstrument, Laras newLaras,
                                      const juce::File& customImageFile,
                                      int loadedFileCount, int totalSlotCount,
                                      int failedFileCount, const juce::String& errorMsg)
{
    instrument = newInstrument;
    laras = newLaras;
    fileCount = loadedFileCount;
    slotCount = totalSlotCount;
    failedCount = failedFileCount;
    errorMessage = errorMsg;

    if (customImageFile.existsAsFile())
        customImage = juce::ImageFileFormat::loadFrom(customImageFile);
    else
        customImage = {};

    repaint();
}

void InstrumentDisplay::setLoading(bool isLoadingNow)
{
    if (loading != isLoadingNow)
    {
        loading = isLoadingNow;
        repaint();
    }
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
    using namespace SadalarasPalette;
    auto bounds = getLocalBounds().toFloat();

    g.setColour(surface);
    g.fillRoundedRectangle(bounds, 8.0f);
    g.setColour(brassBorder);
    g.drawRoundedRectangle(bounds, 8.0f, 1.2f);

    // Subtle Nusantara corner brass ornaments
    g.setColour(accent.withAlpha(0.55f));
    const float cLen = 10.0f;
    g.drawLine(bounds.getX() + 6.0f, bounds.getY() + 2.0f, bounds.getX() + 6.0f + cLen, bounds.getY() + 2.0f, 1.6f);
    g.drawLine(bounds.getRight() - 6.0f - cLen, bounds.getY() + 2.0f, bounds.getRight() - 6.0f, bounds.getY() + 2.0f, 1.6f);

    auto content = bounds.reduced(12.0f);
    const auto& info = InstrumentModel::getInfo(instrument);

    // Top metadata row
    auto topBar = content.removeFromTop(24.0f);
    g.setColour(textPrimary);
    g.setFont(juce::FontOptions(15.5f, juce::Font::bold));
    g.drawText(juce::String(info.displayName).toUpperCase(),
               topBar.removeFromLeft(160.0f).toNearestInt(),
               juce::Justification::centredLeft);

    const juce::String badge = juce::String(info.category) + "  |  "
                             + (laras == Laras::Slendro ? "Slendro" : "Pelog");
    g.setColour(accent);
    g.setFont(juce::FontOptions(11.5f, juce::Font::bold));
    g.drawText(badge, topBar.toNearestInt(), juce::Justification::centredRight);

    content.removeFromTop(6.0f);

    // Bottom status bar (3 rows: sample count, last triggered, active Excel session) + visualizer space
    auto footer = content.removeFromBottom(44.0f);
    content.removeFromBottom(38.0f);

    // Visual showcase frame with warm stage spotlight
    juce::ColourGradient spotlight(accent.withAlpha(0.14f), content.getCentreX(), content.getCentreY() - 8.0f,
                                   background, content.getX(), content.getBottom(), true);
    g.setGradientFill(spotlight);
    g.fillRoundedRectangle(content, 6.0f);
    g.setColour(border);
    g.drawRoundedRectangle(content, 6.0f, 1.0f);

    if (loading)
    {
        g.setColour(accent);
        g.setFont(juce::FontOptions(13.0f, juce::Font::bold));
        g.drawText("Memuat berkas rekaman audio...", content.toNearestInt(), juce::Justification::centred);
    }
    else if (customImage.isValid())
    {
        g.drawImageWithin(customImage,
                          static_cast<int>(content.getX()) + 8,
                          static_cast<int>(content.getY()) + 8,
                          static_cast<int>(content.getWidth()) - 16,
                          static_cast<int>(content.getHeight()) - (demoPlaying ? 36 : 16),
                          juce::RectanglePlacement::centred | juce::RectanglePlacement::onlyReduceInSize);
    }
    else
    {
        drawFallbackIllustration(g, content.reduced(16.0f, 20.0f));

        auto noteArea = content.reduced(8.0f, 4.0f).removeFromBottom(16.0f);
        if (!demoPlaying)
        {
            g.setColour(textMuted);
            g.setFont(juce::FontOptions(10.0f));
            g.drawText(instrument == InstrumentId::Lainnya
                           ? juce::String("Ilustrasi bawaan (unggah foto lewat Rekaman... > Ganti Foto Instrumen)")
                           : "Ilustrasi bawaan (ganti foto lewat Rekaman... > Ganti Foto Instrumen)",
                       noteArea.toNearestInt(), juce::Justification::centredRight, true);
        }
    }

    if (demoPlaying)
    {
        auto formatTime = [](double sec)
        {
            const int total = juce::jmax(0, static_cast<int>(sec));
            const int mins = total / 60;
            const int secs = total % 60;
            return juce::String(mins).paddedLeft('0', 2) + ":" + juce::String(secs).paddedLeft('0', 2);
        };

        auto demoStrip = content.reduced(6.0f, 4.0f).removeFromBottom(24.0f);
        g.setColour(background.withAlpha(0.90f));
        g.fillRoundedRectangle(demoStrip, 4.0f);
        g.setColour(accent.withAlpha(0.75f));
        g.drawRoundedRectangle(demoStrip, 4.0f, 1.0f);

        auto textRow = demoStrip.reduced(6.0f, 2.0f).removeFromTop(14.0f);
        g.setColour(accent);
        g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
        const juce::String suffix = (demoIsAudio && demoDurSec > 0.05)
                                        ? (" (" + formatTime(demoPosSec) + " / " + formatTime(demoDurSec) + ")")
                                        : juce::String();
        g.drawText("Memutar Demo: " + demoTitleText + suffix,
                   textRow.toNearestInt(), juce::Justification::centredLeft, true);

        if (demoIsAudio)
        {
            auto bar = demoStrip.reduced(6.0f, 2.0f).removeFromBottom(3.0f);
            g.setColour(trackOff);
            g.fillRoundedRectangle(bar, 1.5f);
            g.setColour(accent);
            g.fillRoundedRectangle(bar.withWidth(bar.getWidth() * demoProgress), 1.5f);
        }
    }

    // Footer text: loading / error / loaded / empty state (R-27)
    auto countRow = footer.removeFromTop(15.0f);
    g.setFont(juce::FontOptions(11.0f));

    if (loading)
    {
        g.setColour(accent);
        g.drawText("Status: memuat bank rekaman...", countRow.toNearestInt(), juce::Justification::centredLeft);
    }
    else if (failedCount > 0)
    {
        g.setColour(error);
        const juce::String errText = juce::String(failedCount) + " berkas gagal dibaca ("
                                   + errorMessage + ")";
        g.drawText(errText, countRow.toNearestInt(), juce::Justification::centredLeft, true);
    }
    else if (fileCount > 0)
    {
        g.setColour(textPrimary);
        g.drawText(juce::String(fileCount) + " berkas audio termuat (" + juce::String(slotCount) + " pad)",
                   countRow.toNearestInt(), juce::Justification::centredLeft);
    }
    else
    {
        g.setColour(textMuted);
        g.drawText("Kosong: belum ada berkas audio pada instrumen " + juce::String(info.displayName),
                   countRow.toNearestInt(), juce::Justification::centredLeft);
    }

    g.setColour(textMuted);
    g.setFont(juce::FontOptions(10.5f));
    g.drawText(lastTriggered, footer.removeFromTop(14.0f).toNearestInt(), juce::Justification::centredLeft, true);

    if (sessionSummary.isNotEmpty())
    {
        g.setColour(accent.withAlpha(0.9f));
        g.setFont(juce::FontOptions(10.0f));
        g.drawText(sessionSummary, footer.toNearestInt(), juce::Justification::centredLeft, true);
    }
}

void InstrumentDisplay::drawFallbackIllustration(juce::Graphics& g, juce::Rectangle<float> area) const
{
    using namespace SadalarasPalette;
    const auto cx = area.getCentreX();
    const auto cy = area.getCentreY();
    const float w = area.getWidth();
    const float h = area.getHeight();

    switch (instrument)
    {
        case InstrumentId::Kendang:
        {
            const float bw = juce::jmin(w * 0.68f, 180.0f);
            const float bh = juce::jmin(h * 0.56f, 78.0f);
            juce::Path body;
            body.startNewSubPath(cx - bw * 0.5f, cy - bh * 0.36f);
            body.quadraticTo(cx, cy - bh * 0.62f, cx + bw * 0.5f, cy - bh * 0.28f);
            body.lineTo(cx + bw * 0.5f, cy + bh * 0.28f);
            body.quadraticTo(cx, cy + bh * 0.62f, cx - bw * 0.5f, cy + bh * 0.36f);
            body.closeSubPath();

            g.setColour(woodLight);
            g.fillPath(body);
            g.setColour(woodDark);
            g.strokePath(body, juce::PathStrokeType(2.0f));

            g.setColour(bamboo);
            g.fillEllipse(cx - bw * 0.5f - 8.0f, cy - bh * 0.36f, 16.0f, bh * 0.72f);
            g.fillEllipse(cx + bw * 0.5f - 6.0f, cy - bh * 0.28f, 12.0f, bh * 0.56f);

            g.setColour(textPrimary.withAlpha(0.55f));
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
            const float bw = juce::jmin(w * 0.48f, 125.0f);
            const float bh = juce::jmin(h * 0.48f, 64.0f);
            juce::Rectangle<float> body(cx - bw * 0.5f, cy - bh * 0.42f, bw, bh * 0.84f);
            g.setColour(woodLight);
            g.fillRoundedRectangle(body, 14.0f);
            g.setColour(woodDark);
            g.drawRoundedRectangle(body, 14.0f, 2.0f);

            g.setColour(bamboo);
            g.fillEllipse(body.getX() - 6.0f, body.getY() + 2.0f, 12.0f, body.getHeight() - 4.0f);
            g.fillEllipse(body.getRight() - 6.0f, body.getY() + 4.0f, 12.0f, body.getHeight() - 8.0f);
            break;
        }

        case InstrumentId::Slompret:
        {
            const float len = juce::jmin(w * 0.74f, 200.0f);
            juce::Path tube;
            tube.startNewSubPath(cx - len * 0.48f, cy - 4.0f);
            tube.lineTo(cx + len * 0.30f, cy - 11.0f);
            tube.lineTo(cx + len * 0.48f, cy - 26.0f);
            tube.lineTo(cx + len * 0.48f, cy + 26.0f);
            tube.lineTo(cx + len * 0.30f, cy + 11.0f);
            tube.lineTo(cx - len * 0.48f, cy + 4.0f);
            tube.closeSubPath();

            g.setColour(woodLight);
            g.fillPath(tube);
            g.setColour(bronzeLight);
            g.strokePath(tube, juce::PathStrokeType(1.8f));

            g.setColour(background);
            for (int i = 0; i < 6; ++i)
            {
                const float hx = cx - len * 0.28f + static_cast<float>(i) * (len * 0.09f);
                g.fillEllipse(hx - 2.5f, cy - 2.5f, 5.0f, 5.0f);
            }
            break;
        }

        case InstrumentId::Gong:
        {
            const float frameW = juce::jmin(w * 0.62f, 150.0f);
            const float frameH = juce::jmin(h * 0.85f, 118.0f);
            const float topY = cy - frameH * 0.45f;
            const float botY = cy + frameH * 0.48f;

            g.setColour(woodDark);
            g.fillRoundedRectangle(cx - frameW * 0.5f, topY, frameW, 8.0f, 3.0f);
            g.fillRect(cx - frameW * 0.42f, topY + 6.0f, 7.0f, botY - topY - 6.0f);
            g.fillRect(cx + frameW * 0.42f - 7.0f, topY + 6.0f, 7.0f, botY - topY - 6.0f);

            const float gongR = juce::jmin(frameW * 0.31f, frameH * 0.36f);
            g.setColour(textMuted);
            g.drawLine(cx - gongR * 0.45f, topY + 8.0f, cx - gongR * 0.35f, cy - gongR * 0.7f, 1.5f);
            g.drawLine(cx + gongR * 0.45f, topY + 8.0f, cx + gongR * 0.35f, cy - gongR * 0.7f, 1.5f);

            g.setColour(bronzeDark);
            g.fillEllipse(cx - gongR, cy - gongR + 4.0f, gongR * 2.0f, gongR * 2.0f);
            g.setColour(bronzeLight);
            g.drawEllipse(cx - gongR + 4.0f, cy - gongR + 8.0f, gongR * 2.0f - 8.0f, gongR * 2.0f - 8.0f, 2.0f);
            g.fillEllipse(cx - gongR * 0.28f, cy - gongR * 0.28f + 4.0f, gongR * 0.56f, gongR * 0.56f);
            break;
        }

        case InstrumentId::Kethuk:
        {
            const float boxW = juce::jmin(w * 0.52f, 130.0f);
            const float boxH = juce::jmin(h * 0.34f, 44.0f);
            g.setColour(woodDark);
            g.fillRoundedRectangle(cx - boxW * 0.5f, cy + 4.0f, boxW, boxH, 5.0f);

            const float potW = boxW * 0.72f;
            const float potH = boxH * 0.75f;
            g.setColour(bronzeDark);
            g.fillRoundedRectangle(cx - potW * 0.5f, cy - potH * 0.65f, potW, potH, 10.0f);
            g.setColour(bronzeLight);
            g.fillEllipse(cx - 14.0f, cy - potH * 0.9f, 28.0f, 14.0f);
            break;
        }

        case InstrumentId::Angklung:
        {
            const float fw = juce::jmin(w * 0.48f, 115.0f);
            const float fh = juce::jmin(h * 0.82f, 112.0f);
            const float left = cx - fw * 0.5f;
            const float top = cy - fh * 0.5f;

            g.setColour(bamboo);
            g.fillRoundedRectangle(left, top + fh - 10.0f, fw, 10.0f, 4.0f);
            g.fillRect(left + 6.0f, top, 5.0f, fh - 8.0f);
            g.fillRect(left + fw - 11.0f, top, 5.0f, fh - 8.0f);
            g.fillRect(left + 6.0f, top + 6.0f, fw - 12.0f, 4.0f);

            g.setColour(bronzeLight);
            g.fillRoundedRectangle(cx - 22.0f, top + 14.0f, 16.0f, fh - 30.0f, 4.0f);
            g.fillRoundedRectangle(cx + 6.0f, top + 28.0f, 14.0f, fh - 44.0f, 4.0f);
            break;
        }

        case InstrumentId::Bonang:
        {
            const float rackW = juce::jmin(w * 0.78f, 210.0f);
            const float rackH = juce::jmin(h * 0.54f, 70.0f);
            g.setColour(woodDark);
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
                    g.setColour(bronzeDark);
                    g.fillEllipse(px - r, py - r, r * 2.0f, r * 2.0f);
                    g.setColour(bronzeLight);
                    g.fillEllipse(px - r * 0.42f, py - r * 0.42f, r * 0.84f, r * 0.84f);
                }
            }
            break;
        }

        case InstrumentId::Senggak:
        {
            g.setColour(accent);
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

        case InstrumentId::Lainnya:
        {
            const float r = juce::jmin(w, h) * 0.34f;
            g.setColour(woodDark);
            g.fillEllipse(cx - r, cy - r, r * 2.0f, r * 2.0f);
            g.setColour(bronzeLight);
            g.drawEllipse(cx - r, cy - r, r * 2.0f, r * 2.0f, 2.0f);
            g.drawEllipse(cx - r * 0.72f, cy - r * 0.72f, r * 1.44f, r * 1.44f, 1.2f);
            g.setColour(accent);
            static constexpr float barsH[5] = { 0.42f, 0.76f, 1.0f, 0.72f, 0.46f };
            const float bw = 5.0f, gap = 5.0f;
            const float sx = cx - (5.0f * bw + 4.0f * gap) * 0.5f;
            for (int i = 0; i < 5; ++i)
            {
                const float bh = r * 0.9f * barsH[i];
                g.fillRoundedRectangle(sx + static_cast<float>(i) * (bw + gap), cy - bh * 0.5f, bw, bh, 2.5f);
            }
            break;
        }

        case InstrumentId::Count:
            break;
    }
}
