#include "TutorialOverlay.h"

TutorialOverlay::TutorialOverlay()
{
    setWantsKeyboardFocus(true);
    setInterceptsMouseClicks(true, true);

    prevButton.onClick = [this]() { showStep(currentIndex - 1); };
    nextButton.onClick = [this]()
    {
        if (currentIndex + 1 < static_cast<int>(steps.size()))
            showStep(currentIndex + 1);
        else
            close(true);
    };
    skipButton.onClick = [this]() { close(true); };

    dontShowToggle.setColour(juce::ToggleButton::textColourId, SadalarasPalette::textMuted);
    dontShowToggle.setColour(juce::ToggleButton::tickColourId, SadalarasPalette::accent);

    addAndMakeVisible(prevButton);
    addAndMakeVisible(nextButton);
    addAndMakeVisible(skipButton);
    addAndMakeVisible(dontShowToggle);
    setVisible(false);
}

void TutorialOverlay::start(std::vector<Step> stepsToShow, int startIndex, bool defaultDontShowChecked)
{
    steps = std::move(stepsToShow);
    if (steps.empty())
        return;

    dontShowToggle.setToggleState(defaultDontShowChecked, juce::dontSendNotification);
    setVisible(true);
    toFront(true);
    showStep(juce::jlimit(0, static_cast<int>(steps.size()) - 1, startIndex));
    grabKeyboardFocus();
}

void TutorialOverlay::close(bool savePreference)
{
    setVisible(false);
    if (savePreference && onFinished != nullptr)
        onFinished(dontShowToggle.getToggleState());
}

void TutorialOverlay::showStep(int index)
{
    if (steps.empty())
        return;

    currentIndex = juce::jlimit(0, static_cast<int>(steps.size()) - 1, index);
    const auto& step = steps[static_cast<size_t>(currentIndex)];
    const bool isLast = (currentIndex + 1 == static_cast<int>(steps.size()));

    if (step.isWelcome)
    {
        prevButton.setVisible(false);
        nextButton.setButtonText("Mulai Tur Panduan");
        skipButton.setButtonText("Langsung Gunakan");
    }
    else
    {
        prevButton.setVisible(currentIndex > 0);
        nextButton.setButtonText(isLast ? "Selesai" : "Lanjut");
        skipButton.setButtonText("Tutup");
    }

    layoutCard();
    repaint();
}

void TutorialOverlay::layoutCard()
{
    if (steps.empty() || getWidth() <= 0 || getHeight() <= 0)
        return;

    const auto& step = steps[static_cast<size_t>(currentIndex)];
    spotlightRect = (step.targetBounds != nullptr) ? step.targetBounds() : juce::Rectangle<int>();

    const int cardW = step.isWelcome ? juce::jmin(560, getWidth() - 40) : juce::jmin(470, getWidth() - 40);
    const int desiredH = step.isWelcome ? 276 : 288;
    const int cardH = juce::jmin(desiredH, juce::jmax(190, getHeight() - 32));

    if (step.isWelcome || spotlightRect.isEmpty())
    {
        cardRect = juce::Rectangle<int>(0, 0, cardW, cardH).withCentre(getLocalBounds().getCentre());
    }
    else
    {
        const int margin = 14;
        const int spaceBelow = getHeight() - spotlightRect.getBottom();
        const int spaceAbove = spotlightRect.getY();

        int y = 0;
        if (spaceBelow >= cardH + margin)
            y = spotlightRect.getBottom() + margin;
        else if (spaceAbove >= cardH + margin)
            y = spotlightRect.getY() - cardH - margin;
        else
            y = juce::jlimit(margin, juce::jmax(margin, getHeight() - cardH - margin),
                             getLocalBounds().getCentreY() - cardH / 2);

        const int x = juce::jlimit(margin, juce::jmax(margin, getWidth() - cardW - margin),
                                   spotlightRect.getCentreX() - cardW / 2);
        cardRect = { x, y, cardW, cardH };
    }

    auto inner = cardRect.reduced(16, 14);
    auto btnRow = inner.removeFromBottom(28);
    inner.removeFromBottom(6);
    auto toggleRow = inner.removeFromBottom(22);

    dontShowToggle.setBounds(toggleRow);

    const int nextW = step.isWelcome ? 148 : 92;
    const int skipW = step.isWelcome ? 136 : 74;
    nextButton.setBounds(btnRow.removeFromRight(nextW));
    btnRow.removeFromRight(8);
    if (prevButton.isVisible())
    {
        prevButton.setBounds(btnRow.removeFromRight(92));
        btnRow.removeFromRight(8);
    }
    skipButton.setBounds(btnRow.removeFromLeft(skipW));
}

void TutorialOverlay::resized()
{
    layoutCard();
}

bool TutorialOverlay::keyPressed(const juce::KeyPress& key)
{
    if (!isVisible())
        return false;

    if (key == juce::KeyPress::escapeKey)
    {
        close(true);
        return true;
    }
    if (key == juce::KeyPress::rightKey || key == juce::KeyPress::returnKey)
    {
        if (currentIndex + 1 < static_cast<int>(steps.size()))
            showStep(currentIndex + 1);
        else
            close(true);
        return true;
    }
    if (key == juce::KeyPress::leftKey && currentIndex > 0)
    {
        showStep(currentIndex - 1);
        return true;
    }
    return true;
}

void TutorialOverlay::paint(juce::Graphics& g)
{
    using namespace SadalarasPalette;
    if (steps.empty())
        return;

    const auto& step = steps[static_cast<size_t>(currentIndex)];
    const auto full = getLocalBounds().toFloat();

    // Latar gelap transparan dengan bukaan sorotan di sekitar komponen target
    if (!step.isWelcome && !spotlightRect.isEmpty())
    {
        const auto hole = spotlightRect.expanded(4).toFloat().getIntersection(full);
        juce::Path scrim;
        scrim.setUsingNonZeroWinding(false);
        scrim.addRectangle(full);
        scrim.addRoundedRectangle(hole, 7.0f);
        g.setColour(juce::Colours::black.withAlpha(0.70f));
        g.fillPath(scrim);

        g.setColour(accent);
        g.drawRoundedRectangle(hole, 7.0f, 2.2f);
    }
    else
    {
        g.setColour(juce::Colours::black.withAlpha(0.72f));
        g.fillRect(full);
    }

    // Kartu panduan utama
    const auto cardF = cardRect.toFloat();
    g.setColour(surface);
    g.fillRoundedRectangle(cardF, 10.0f);
    g.setColour(accent);
    g.drawRoundedRectangle(cardF, 10.0f, 1.8f);

    auto area = cardRect.reduced(16, 14);
    area.removeFromBottom(62); // ruang toggle & tombol

    // Header badge langkah
    auto topRow = area.removeFromTop(18);
    g.setColour(accent);
    g.setFont(juce::FontOptions(11.0f, juce::Font::bold));
    const int totalTourSteps = juce::jmax(1, static_cast<int>(steps.size()) - (steps.front().isWelcome ? 1 : 0));
    const juce::String stepLabel = step.isWelcome
                                       ? "VLT SADALARAS  |  SAMBUTAN AWAL"
                                       : ("PANDUAN INTERAKTIF  |  LANGKAH "
                                          + juce::String(steps.front().isWelcome ? currentIndex : currentIndex + 1)
                                          + " DARI " + juce::String(totalTourSteps));
    g.drawText(stepLabel, topRow, juce::Justification::centredLeft);

    area.removeFromTop(6);

    // Judul langkah
    auto titleRow = area.removeFromTop(24);
    g.setColour(textPrimary);
    g.setFont(juce::FontOptions(step.isWelcome ? 17.5f : 15.0f, juce::Font::bold));
    g.drawText(step.title, titleRow, juce::Justification::centredLeft, true);

    area.removeFromTop(6);

    // Isi penjelasan
    auto tipBox = step.tip.isNotEmpty() ? area.removeFromBottom(44) : juce::Rectangle<int>();
    if (step.tip.isNotEmpty())
        area.removeFromBottom(8);

    g.setColour(textPrimary.withAlpha(0.92f));
    g.setFont(juce::FontOptions(12.5f));
    g.drawFittedText(step.body, area, juce::Justification::topLeft, 7);

    if (step.tip.isNotEmpty())
    {
        g.setColour(surfaceInner);
        g.fillRoundedRectangle(tipBox.toFloat(), 5.0f);
        g.setColour(brassBorder);
        g.drawRoundedRectangle(tipBox.toFloat(), 5.0f, 1.0f);

        g.setColour(focusRing);
        g.setFont(juce::FontOptions(11.0f));
        g.drawFittedText("Tips: " + step.tip, tipBox.reduced(8, 4), juce::Justification::centredLeft, 3);
    }
}
