#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "SadalarasPalette.h"
#include <functional>
#include <vector>

// Overlay pop-up selamat datang dan tur panduan interaktif langkah demi langkah.
class TutorialOverlay final : public juce::Component,
                              private juce::Timer
{
public:
    struct Step
    {
        juce::String title;
        juce::String body;
        juce::String tip;
        std::function<juce::Rectangle<int>()> targetBounds; // kosong = kartu selamat datang di tengah
        bool isWelcome = false;
        juce::String badgeText;             // opsional: pengganti label "LANGKAH X DARI Y"
        juce::String altLabel;              // opsional: tombol kedua (mis. "Tur Lengkap")
        int altJumpIndex = -1;              // langkah tujuan tombol kedua
        std::function<void()> onShow;       // dipanggil saat langkah mulai tampil
        juce::String practiceHint;          // opsional: instruksi latihan ("coba klik pad")
        std::function<bool()> practiceDone; // opsional: latihan selesai bila true

        struct Choice
        {
            juce::String label;
            int jumpIndex = -1;
        };
        std::vector<Choice> choices;        // opsional: daftar pertanyaan/tindakan
        bool closeOnNext = false;           // tombol Lanjut menutup panduan
        int backIndex = -1;                 // tombol kembali menuju indeks ini
    };

    TutorialOverlay();

    void start(std::vector<Step> stepsToShow, int startIndex = 0, bool defaultDontShowChecked = false);
    void close(bool savePreference);
    bool isActive() const noexcept { return isVisible(); }

    std::function<void(bool dontShowAgain)> onFinished;

    void paint(juce::Graphics& g) override;
    void resized() override;
    bool keyPressed(const juce::KeyPress& key) override;

private:
    void showStep(int index);
    void layoutCard();
    void updateNextState();
    void timerCallback() override;
    bool isPracticeLocked() const;

    std::vector<Step> steps;
    int currentIndex = 0;
    bool practiceSatisfied = false;
    juce::Rectangle<int> spotlightRect;
    juce::Rectangle<int> cardRect;
    std::vector<std::unique_ptr<juce::TextButton>> choiceButtons;

    juce::TextButton prevButton { "Sebelumnya" };
    juce::TextButton nextButton { "Lanjut" };
    juce::TextButton altButton;
    juce::TextButton skipButton { "Lewati" };
    juce::ToggleButton dontShowToggle { "Jangan tampilkan otomatis saat dibuka" };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TutorialOverlay)
};