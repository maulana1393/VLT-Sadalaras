#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "SadalarasPalette.h"
#include "SampleBank.h"
#include <array>
#include <cmath>
#include <functional>
#include <memory>
#include <vector>

class StereoLevelMeter final : public juce::Component,
                               public juce::SettableTooltipClient
{
public:
    void setLevels(float leftLinear, float rightLinear)
    {
        levelL = juce::jmax(leftLinear, levelL * 0.82f);
        levelR = juce::jmax(rightLinear, levelR * 0.82f);
        peakL  = juce::jmax(levelL, peakL * 0.96f);
        peakR  = juce::jmax(levelR, peakR * 0.96f);
        repaint();
    }

    void paint(juce::Graphics& g) override
    {
        using namespace SadalarasPalette;
        auto bounds = getLocalBounds().toFloat();

        g.setColour(background);
        g.fillRoundedRectangle(bounds, 5.0f);
        g.setColour(border);
        g.drawRoundedRectangle(bounds, 5.0f, 1.0f);

        auto inner = bounds.reduced(4.0f, 5.0f);
        auto labelRow = inner.removeFromBottom(12.0f);
        inner.removeFromBottom(2.0f);

        const float gap = 3.0f;
        const float barW = (inner.getWidth() - gap) * 0.5f;
        auto leftBar  = inner.removeFromLeft(barW);
        inner.removeFromLeft(gap);
        auto rightBar = inner;

        auto drawBar = [&g](juce::Rectangle<float> bar, float linLevel, float linPeak)
        {
            const float db = juce::Decibels::gainToDecibels(linLevel, -60.0f);
            const float norm = juce::jlimit(0.0f, 1.0f, (db + 60.0f) / 60.0f);
            const float peakDb = juce::Decibels::gainToDecibels(linPeak, -60.0f);
            const float peakNorm = juce::jlimit(0.0f, 1.0f, (peakDb + 60.0f) / 60.0f);

            g.setColour(surfaceInner);
            g.fillRoundedRectangle(bar, 2.0f);

            if (norm > 0.005f)
            {
                const float fillH = bar.getHeight() * norm;
                auto fillRect = bar.withTop(bar.getBottom() - fillH);

                juce::ColourGradient grad(juce::Colour(0xff52b788), bar.getBottomLeft(),
                                          error, bar.getTopLeft(), false);
                grad.addColour(0.72, accent);
                g.setGradientFill(grad);
                g.fillRoundedRectangle(fillRect, 2.0f);
            }

            if (peakNorm > 0.02f)
            {
                const float py = bar.getBottom() - bar.getHeight() * peakNorm;
                g.setColour(peakNorm > 0.94f ? error : textPrimary);
                g.fillRect(bar.getX(), py, bar.getWidth(), 1.8f);
            }
        };

        drawBar(leftBar, levelL, peakL);
        drawBar(rightBar, levelR, peakR);

        g.setColour(textMuted);
        g.setFont(juce::FontOptions(9.0f, juce::Font::bold));
        g.drawText("L", labelRow.removeFromLeft(barW).toNearestInt(), juce::Justification::centred);
        labelRow.removeFromLeft(gap);
        g.drawText("R", labelRow.toNearestInt(), juce::Justification::centred);
    }

private:
    float levelL = 0.0f;
    float levelR = 0.0f;
    float peakL  = 0.0f;
    float peakR  = 0.0f;
};

class AdsrCurveDisplay final : public juce::Component,
                               public juce::SettableTooltipClient
{
public:
    void setParameters(float a, float d, float s, float r)
    {
        if (std::abs(attack - a) > 0.0005f || std::abs(decay - d) > 0.0005f
            || std::abs(sustain - s) > 0.002f || std::abs(release - r) > 0.0005f)
        {
            attack = a;
            decay = d;
            sustain = s;
            release = r;
            repaint();
        }
    }

    void paint(juce::Graphics& g) override
    {
        using namespace SadalarasPalette;
        auto bounds = getLocalBounds().toFloat();

        g.setColour(background);
        g.fillRoundedRectangle(bounds, 5.0f);
        g.setColour(border);
        g.drawRoundedRectangle(bounds, 5.0f, 1.0f);

        auto area = bounds.reduced(8.0f, 6.0f);
        const float w = area.getWidth();
        const float h = area.getHeight();
        const float left = area.getX();
        const float bottom = area.getBottom();
        const float top = area.getY();

        // Subtle horizontal mid-line
        g.setColour(border.withAlpha(0.55f));
        g.drawHorizontalLine(static_cast<int>(top + h * 0.5f), left, area.getRight());

        const float aNorm = juce::jlimit(0.02f, 0.28f, std::sqrt(attack / 2.0f) * 0.28f);
        const float dNorm = juce::jlimit(0.04f, 0.28f, std::sqrt(decay / 4.0f) * 0.28f);
        const float rNorm = juce::jlimit(0.05f, 0.30f, std::sqrt(release / 6.0f) * 0.30f);
        const float sNorm = juce::jmax(0.14f, 1.0f - (aNorm + dNorm + rNorm));

        const float x0 = left;
        const float xA = x0 + w * aNorm;
        const float xD = xA + w * dNorm;
        const float xS = xD + w * sNorm;
        const float xR = area.getRight();
        const float ySus = bottom - h * juce::jlimit(0.0f, 1.0f, sustain);

        juce::Path strokePath;
        strokePath.startNewSubPath(x0, bottom);
        strokePath.lineTo(xA, top);
        strokePath.lineTo(xD, ySus);
        strokePath.lineTo(xS, ySus);
        strokePath.lineTo(xR, bottom);

        juce::Path fillPath(strokePath);
        fillPath.lineTo(x0, bottom);
        fillPath.closeSubPath();

        juce::ColourGradient grad(accent.withAlpha(0.28f), left, top,
                                  accent.withAlpha(0.03f), left, bottom, false);
        g.setGradientFill(grad);
        g.fillPath(fillPath);

        g.setColour(accent);
        g.strokePath(strokePath, juce::PathStrokeType(1.8f, juce::PathStrokeType::curved,
                                                      juce::PathStrokeType::rounded));

        // Node dots
        g.setColour(textPrimary);
        auto drawNode = [&g](float x, float y) { g.fillEllipse(x - 2.3f, y - 2.3f, 4.6f, 4.6f); };
        drawNode(xA, top);
        drawNode(xD, ySus);
        drawNode(xS, ySus);
    }

private:
    float attack  = 0.005f;
    float decay   = 0.50f;
    float sustain = 1.0f;
    float release = 0.80f;
};

class MiniWaveformDisplay final : public juce::Component
{
public:
    void setSampleVariation(std::shared_ptr<SampleVariation> var)
    {
        if (currentVariation == var)
            return;

        currentVariation = std::move(var);
        peaks.clear();

        if (currentVariation != nullptr && currentVariation->buffer.getNumSamples() > 0)
        {
            constexpr int numBins = 96;
            const auto& buf = currentVariation->buffer;
            const int total = buf.getNumSamples();
            const int step = juce::jmax(1, total / numBins);
            peaks.reserve(numBins);

            float maxPeak = 0.0001f;
            for (int b = 0; b < numBins; ++b)
            {
                const int start = b * step;
                const int count = juce::jmin(step, total - start);
                float mag = count > 0 ? buf.getMagnitude(0, start, count) : 0.0f;
                peaks.push_back(mag);
                maxPeak = juce::jmax(maxPeak, mag);
            }
            for (auto& p : peaks)
                p /= maxPeak;
        }

        repaint();
    }

    void paint(juce::Graphics& g) override
    {
        using namespace SadalarasPalette;
        auto bounds = getLocalBounds().toFloat();

        g.setColour(surfaceInner);
        g.fillRoundedRectangle(bounds, 4.0f);
        g.setColour(border);
        g.drawRoundedRectangle(bounds, 4.0f, 1.0f);

        auto area = bounds.reduced(6.0f, 4.0f);
        const float midY = area.getCentreY();

        if (peaks.empty())
        {
            g.setColour(border);
            g.drawHorizontalLine(static_cast<int>(midY), area.getX(), area.getRight());
            return;
        }

        const float binW = area.getWidth() / static_cast<float>(peaks.size());
        const float maxHalfH = area.getHeight() * 0.46f;

        g.setColour(accent.withAlpha(0.85f));
        for (size_t i = 0; i < peaks.size(); ++i)
        {
            const float h = juce::jmax(1.2f, peaks[i] * maxHalfH);
            const float x = area.getX() + static_cast<float>(i) * binW;
            g.fillRect(x, midY - h, juce::jmax(1.2f, binW - 1.0f), h * 2.0f);
        }
    }

private:
    std::shared_ptr<SampleVariation> currentVariation;
    std::vector<float> peaks;
};

class PitchWheelComponent final : public juce::Component,
                                  public juce::SettableTooltipClient
{
public:
    std::function<void(double normalizedMinusOneToOne)> onPitchBendChanged;

    void paint(juce::Graphics& g) override
    {
        using namespace SadalarasPalette;
        auto bounds = getLocalBounds().toFloat();

        g.setColour(surface);
        g.fillRoundedRectangle(bounds, 6.0f);
        g.setColour(border);
        g.drawRoundedRectangle(bounds, 6.0f, 1.0f);

        auto inner = bounds.reduced(5.0f, 4.0f);
        auto labelArea = inner.removeFromBottom(14.0f);
        inner.removeFromBottom(2.0f);

        // Wheel recessed track
        g.setColour(background);
        g.fillRoundedRectangle(inner, 4.0f);
        g.setColour(border);
        g.drawRoundedRectangle(inner, 4.0f, 1.0f);

        // Center zero notch
        const float midY = inner.getCentreY();
        g.setColour(textMuted.withAlpha(0.55f));
        g.drawHorizontalLine(static_cast<int>(midY), inner.getX() + 3.0f, inner.getRight() - 3.0f);

        // Thumb indicator (value +1 at top, -1 at bottom)
        const float travel = (inner.getHeight() - 16.0f) * 0.5f;
        const float thumbY = midY - static_cast<float>(value) * travel;
        juce::Rectangle<float> thumb(inner.getX() + 3.0f, thumbY - 6.0f,
                                     inner.getWidth() - 6.0f, 12.0f);

        g.setColour(std::abs(value) > 0.02 ? accent : knobBody.brighter(0.2f));
        g.fillRoundedRectangle(thumb, 3.0f);
        g.setColour(textPrimary);
        g.drawHorizontalLine(static_cast<int>(thumb.getCentreY()), thumb.getX() + 3.0f, thumb.getRight() - 3.0f);

        g.setColour(textMuted);
        g.setFont(juce::FontOptions(8.5f, juce::Font::bold));
        g.drawText("BEND", labelArea.toNearestInt(), juce::Justification::centred);
    }

    void mouseDown(const juce::MouseEvent& e) override { updateFromY(e.position.y); }
    void mouseDrag(const juce::MouseEvent& e) override { updateFromY(e.position.y); }

    void mouseUp(const juce::MouseEvent&) override
    {
        // Spring-return to center (0 ct) on release
        value = 0.0;
        if (onPitchBendChanged != nullptr)
            onPitchBendChanged(0.0);
        repaint();
    }

private:
    void updateFromY(float y)
    {
        auto inner = getLocalBounds().toFloat().reduced(5.0f, 4.0f);
        inner.removeFromBottom(16.0f);
        const float norm = 1.0f - 2.0f * ((y - inner.getY()) / juce::jmax(1.0f, inner.getHeight()));
        value = juce::jlimit(-1.0, 1.0, static_cast<double>(norm));
        if (onPitchBendChanged != nullptr)
            onPitchBendChanged(value);
        repaint();
    }

    double value = 0.0;
};

class LiveOscilloscope final : public juce::Component
{
public:
    void pushSamples(const float* samples, int numSamples)
    {
        const int n = juce::jmin(numSamples, kPoints);
        for (int i = 0; i < n; ++i)
            points[static_cast<size_t>(i)] = samples[i];
        repaint();
    }

    void paint(juce::Graphics& g) override
    {
        using namespace SadalarasPalette;
        auto bounds = getLocalBounds().toFloat();

        g.setColour(background);
        g.fillRoundedRectangle(bounds, 4.0f);
        g.setColour(border);
        g.drawRoundedRectangle(bounds, 4.0f, 1.0f);

        auto area = bounds.reduced(5.0f, 3.0f);
        const float midY = area.getCentreY();
        const float halfH = area.getHeight() * 0.45f;

        g.setColour(border.withAlpha(0.5f));
        g.drawHorizontalLine(static_cast<int>(midY), area.getX(), area.getRight());

        juce::Path wave;
        const float dx = area.getWidth() / static_cast<float>(kPoints - 1);
        for (int i = 0; i < kPoints; ++i)
        {
            const float x = area.getX() + static_cast<float>(i) * dx;
            const float y = midY - juce::jlimit(-1.0f, 1.0f, points[static_cast<size_t>(i)] * 1.4f) * halfH;
            if (i == 0) wave.startNewSubPath(x, y);
            else        wave.lineTo(x, y);
        }

        g.setColour(accent.withAlpha(0.28f));
        g.strokePath(wave, juce::PathStrokeType(3.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour(focusRing);
        g.strokePath(wave, juce::PathStrokeType(1.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

private:
    static constexpr int kPoints = 128;
    std::array<float, kPoints> points {};
};
