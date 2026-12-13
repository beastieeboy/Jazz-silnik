#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"

namespace skj::theme {
    inline const juce::Colour bg{0xff0b0f16}, panel{0xff141b27}, panel2{0xff1e2738}, line{0xff2a3446}, text{0xffe8eef7}, dim{0xff8a97ab},
        teal{0xff55e6d6}, violet{0xffa99bff}, amber{0xffffbe73}, pink{0xffff6fae}, blue{0xff4c9dff}, red{0xffff6b6b};
}

class SkjLook : public juce::LookAndFeel_V4 {
public:
    SkjLook();
    void drawRotarySlider(juce::Graphics&, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider&) override;
    void drawToggleButton(juce::Graphics&, juce::ToggleButton&, bool hl, bool down) override;
    void drawButtonBackground(juce::Graphics&, juce::Button&, const juce::Colour&, bool hl, bool down) override;
    void drawComboBox(juce::Graphics&, int w, int h, bool down, int bx, int by, int bw, int bh, juce::ComboBox&) override;
};

class SekcjaJazzEditor : public juce::AudioProcessorEditor, private juce::Timer {
public:
    explicit SekcjaJazzEditor(SekcjaJazzProcessor&);
    ~SekcjaJazzEditor() override;
    void paint(juce::Graphics&) override;
    void resized() override;
private:
    void timerCallback() override;
    void applyProgression();
    using SA = juce::AudioProcessorValueTreeState::SliderAttachment;
    using BA = juce::AudioProcessorValueTreeState::ButtonAttachment;
    using CA = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

    struct Knob { juce::Slider s; juce::Label l; std::unique_ptr<SA> a; };
    struct Num { juce::Slider s; juce::Label l; std::unique_ptr<SA> a; };
    void setupKnob(Knob&, const char* pid, const juce::String& label, juce::Colour c);
    void setupNum(Num&, const char* pid, const juce::String& label);

    SekcjaJazzProcessor& proc;
    SkjLook look;
    Knob wariacja, ozdobniki, gestSaks, gestGit, miejsce, wirt;
    Num ksOpen, ksMute, ksSlideIn, ksDown, ksUp, gNajnizsza, gRejestr; Num mapa[8]; juce::ComboBox cUcz; juce::Label lUcz, lMapa;
    juce::ToggleButton tComp{"Pianista"}, tBas{"Bas"}, tSaks{"Saksofon"}, tOdp{"Odpowiedzi"}, tGit{"Gitara"}, tProw{"Pianista prowadzi"}, tPass{juce::String(juce::CharPointer_UTF8("Przepuść bębny"))}, tTempo{juce::String(juce::CharPointer_UTF8("Łap tempo"))};
    juce::TextButton bSection{"BREAK / ZMIANA SEKCJI"}, bApply{"Zastosuj"};
    juce::ComboBox cBas, cRola, cPreset, cZegar, cWyjscie, cKanal, cZrodlo; juce::Slider sCzul; juce::Label lZrodlo, lCzul, lWejscie; std::unique_ptr<SA> aCzul;
    juce::TextEditor progEdit;
    juce::ToggleButton tBpm{juce::String(juce::CharPointer_UTF8("BPM projektu"))}, tLat{juce::String(juce::CharPointer_UTF8("Latencja (RTL)"))};
    juce::ComboBox cTempo, cIface; juce::Label lTempo, lIface, lLat; std::unique_ptr<BA> aBpm, aLat; std::unique_ptr<CA> aTempo2, aIface;
    juce::ComboBox cFeel; juce::Label lFeel; std::unique_ptr<CA> aFeel;
    juce::ComboBox cProwadzi; juce::Label lProwadzi; std::unique_ptr<CA> aProwadzi;
    juce::ComboBox cForma; juce::Label lForma, lReak, lStan; juce::Slider sReak; juce::ToggleButton tReag{juce::String(juce::CharPointer_UTF8("Zagrywki, czeka na bębny"))}; std::unique_ptr<BA> aReag;
    juce::TextButton bTemat{juce::String(juce::CharPointer_UTF8("Wczytaj temat (MIDI)…"))}, bTematX{juce::String(juce::CharPointer_UTF8("Usuń"))};
    juce::ComboBox cTemat, cAkordy, cBez; juce::Label lBez; std::unique_ptr<CA> aBez; int intendedBars() const; juce::Label lAkordy; std::unique_ptr<CA> aAkordy;
    juce::ToggleButton tTemat{juce::String(juce::CharPointer_UTF8("Graj temat"))}; juce::Slider sCyt; juce::Label lCyt, lTemat; std::unique_ptr<BA> aTemat; std::unique_ptr<SA> aCyt;
    std::unique_ptr<juce::FileChooser> chooser; juce::String themeInfo, themeErr; void refreshThemeLabel();
    juce::ToggleButton tLos{juce::String(juce::CharPointer_UTF8("Inny start za każdym razem"))};
    std::unique_ptr<CA> aForma; std::unique_ptr<SA> aReak; std::unique_ptr<BA> aLos;
    juce::Label progStatus, lBas, lRola, lZegar, lWyjscie, lKanal;
    std::unique_ptr<BA> aComp, aBas, aSaks, aOdp, aGit, aProw, aPass, aSection;
    std::unique_ptr<CA> aBasTryb, aRola, aZegar, aWyjscie, aKanal, aZrodlo, aUcz; std::unique_ptr<BA> aTempo;
    juce::Rectangle<int> rSetup, rHeader, rBand, rProg, rKnobs, rKontakt;
    int lastHits[5]{}; float glow[5]{}; float drumGlow = 0; int lastDrum = 0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SekcjaJazzEditor)
};
