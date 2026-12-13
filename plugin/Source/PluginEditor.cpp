#include "PluginEditor.h"
using namespace skj;
namespace T = skj::theme;

// ---------------- LookAndFeel ----------------
SkjLook::SkjLook() {
    setColour(juce::Slider::textBoxTextColourId, T::text); setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour(juce::Slider::textBoxBackgroundColourId, T::panel2);
    setColour(juce::Label::textColourId, T::text);
    setColour(juce::ComboBox::backgroundColourId, T::panel2); setColour(juce::ComboBox::textColourId, T::text); setColour(juce::ComboBox::outlineColourId, T::line);
    setColour(juce::ComboBox::arrowColourId, T::teal);
    setColour(juce::PopupMenu::backgroundColourId, T::panel); setColour(juce::PopupMenu::textColourId, T::text); setColour(juce::PopupMenu::highlightedBackgroundColourId, T::panel2);
    setColour(juce::PopupMenu::highlightedTextColourId, T::teal);
    setColour(juce::TextEditor::backgroundColourId, T::bg); setColour(juce::TextEditor::textColourId, T::amber); setColour(juce::TextEditor::outlineColourId, T::line);
    setColour(juce::TextEditor::focusedOutlineColourId, T::teal); setColour(juce::CaretComponent::caretColourId, T::teal);
    setColour(juce::TextButton::buttonColourId, T::panel2); setColour(juce::TextButton::buttonOnColourId, T::pink);
    setColour(juce::TextButton::textColourOffId, T::text); setColour(juce::TextButton::textColourOnId, T::bg);
}
void SkjLook::drawRotarySlider(juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& s) {
    auto r = juce::Rectangle<float>(float(x), float(y), float(w), float(h)).reduced(6.f);
    float d = std::min(r.getWidth(), r.getHeight()); r = r.withSizeKeepingCentre(d, d);
    auto c = s.findColour(juce::Slider::rotarySliderFillColourId); float ang = a0 + pos * (a1 - a0), cx = r.getCentreX(), cy = r.getCentreY(), rad = d * 0.5f;
    juce::Path bgArc; bgArc.addCentredArc(cx, cy, rad - 3, rad - 3, 0, a0, a1, true);
    g.setColour(T::line); g.strokePath(bgArc, juce::PathStrokeType(4.f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    juce::Path arc; arc.addCentredArc(cx, cy, rad - 3, rad - 3, 0, a0, ang, true);
    g.setColour(c.withAlpha(0.25f)); g.strokePath(arc, juce::PathStrokeType(9.f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour(c); g.strokePath(arc, juce::PathStrokeType(4.f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour(T::panel2); g.fillEllipse(r.reduced(10.f));
    juce::Point<float> tip(cx + (rad - 14) * std::sin(ang), cy - (rad - 14) * std::cos(ang));
    g.setColour(T::text); g.drawLine(cx + (rad * 0.25f) * std::sin(ang), cy - (rad * 0.25f) * std::cos(ang), tip.x, tip.y, 2.5f);
}
void SkjLook::drawToggleButton(juce::Graphics& g, juce::ToggleButton& b, bool hl, bool) {
    auto r = b.getLocalBounds().toFloat().reduced(1.f); bool on = b.getToggleState();
    auto c = b.findColour(juce::ToggleButton::tickColourId);
    g.setColour(on ? c.withAlpha(0.16f) : T::panel2); g.fillRoundedRectangle(r, 6.f);
    g.setColour(on ? c : (hl ? T::dim : T::line)); g.drawRoundedRectangle(r, 6.f, 1.2f);
    auto dot = r.removeFromLeft(r.getHeight()).reduced(r.getHeight() * 0.32f);
    g.setColour(on ? c : T::line); g.fillEllipse(dot);
    g.setColour(on ? T::text : T::dim); g.setFont(juce::FontOptions(13.f, juce::Font::bold)); g.drawText(b.getButtonText(), r.reduced(2, 0), juce::Justification::centredLeft);
}
void SkjLook::drawButtonBackground(juce::Graphics& g, juce::Button& b, const juce::Colour&, bool hl, bool down) {
    auto r = b.getLocalBounds().toFloat().reduced(1.f); bool on = b.getToggleState() || down;
    g.setColour(on ? T::pink : (hl ? T::panel2.brighter(0.15f) : T::panel2)); g.fillRoundedRectangle(r, 6.f);
    g.setColour(on ? T::pink : T::line); g.drawRoundedRectangle(r, 6.f, 1.2f);
}
void SkjLook::drawComboBox(juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox&) {
    auto r = juce::Rectangle<float>(0, 0, float(w), float(h)).reduced(1.f);
    g.setColour(T::panel2); g.fillRoundedRectangle(r, 6.f); g.setColour(T::line); g.drawRoundedRectangle(r, 6.f, 1.2f);
    juce::Path p; float ax = w - 16.f, ay = h * 0.5f; p.addTriangle(ax - 5, ay - 3, ax + 5, ay - 3, ax, ay + 4); g.setColour(T::teal); g.fillPath(p);
}

// ---------------- Edytor ----------------
static const char* kMembersRaw[5] = {"AKORDY: RHODES / PADY", "BAS", "SAKSOFON", "FORTEPIAN", "GITARA"};
static const char* kMemberSubRaw[5] = {"staccato albo długie pady · kanał 1", "walking · razem ze stopą · kanał 2", "kanał 3", "melodie, biegniki, tryle · kanał 4", "kanał 5"};
static juce::Colour memberColour(int i) { const juce::Colour c[5] = {T::teal, T::violet, T::amber, T::blue, T::pink}; return c[i]; }

void SekcjaJazzEditor::setupKnob(Knob& k, const char* pid, const juce::String& label, juce::Colour c) {
    k.s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag); k.s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 70, 18);
    k.s.setColour(juce::Slider::rotarySliderFillColourId, c); addAndMakeVisible(k.s);
    k.l.setText(label, juce::dontSendNotification); k.l.setJustificationType(juce::Justification::centred); k.l.setFont(juce::FontOptions(12.f, juce::Font::bold));
    k.l.setColour(juce::Label::textColourId, T::dim); addAndMakeVisible(k.l);
    k.a = std::make_unique<SA>(proc.apvts, pid, k.s);
}
void SekcjaJazzEditor::setupNum(Num& k, const char* pid, const juce::String& label) {
    k.s.setSliderStyle(juce::Slider::IncDecButtons); k.s.setTextBoxStyle(juce::Slider::TextBoxLeft, false, 74, 22);
    k.s.setColour(juce::TextButton::buttonColourId, T::panel2); addAndMakeVisible(k.s);
    k.l.setText(label, juce::dontSendNotification); k.l.setFont(juce::FontOptions(12.f)); k.l.setColour(juce::Label::textColourId, T::dim); addAndMakeVisible(k.l);
    k.a = std::make_unique<SA>(proc.apvts, pid, k.s);
}

SekcjaJazzEditor::SekcjaJazzEditor(SekcjaJazzProcessor& p) : AudioProcessorEditor(p), proc(p) {
    setLookAndFeel(&look);
    setupKnob(wariacja, id::wariacja, "WARIACJA", T::teal);
    setupKnob(ozdobniki, id::ozdobniki, "OZDOBNIKI", T::amber);
    setupKnob(gestSaks, id::gestoscSaksu, juce::String(juce::CharPointer_UTF8("GĘST. MELODII")), T::amber);
    setupKnob(wirt, id::wirtuozeria, juce::String(juce::CharPointer_UTF8("WIRTUOZERIA")), T::amber);
    setupKnob(gestGit, id::gitaraGestosc, juce::String(juce::CharPointer_UTF8("GĘST. GITARY")), T::pink);
    setupKnob(miejsce, id::miejscePiano, "MIEJSCE DLA PIANO", T::teal);
    setupNum(ksOpen, id::ksOpen, "open"); setupNum(ksMute, id::ksMute, "palm mute"); setupNum(ksSlideIn, id::ksSlideIn, "slajd do nuty (trzymany)");
    setupNum(ksDown, id::ksSlideDown, juce::String(juce::CharPointer_UTF8("zjazd w dół"))); setupNum(ksUp, id::ksSlideUp, juce::String(juce::CharPointer_UTF8("zjazd w górę")));
    {
        const char* ids[] = {id::nutaStopy, id::nutaWerbla, id::nutaCross, id::nutaHihat, id::nutaHihatOtw, id::nutaRide, id::nutaTom1, id::nutaTom2};
        const char* nm[] = {"stopa", "werbel", "cross-stick", "hi-hat", "hi-hat otw.", "ride", "tom 1", "tom 2"};
        for (int i = 0; i < 8; ++i) { setupNum(mapa[i], ids[i], juce::String(juce::CharPointer_UTF8(nm[i]))); mapa[i].s.setTextBoxStyle(juce::Slider::TextBoxLeft, false, 40, 22); }
    }
    setupNum(gNajnizsza, id::gitaraNajnizsza, juce::String(juce::CharPointer_UTF8("najniższa nuta"))); setupNum(gRejestr, id::gitaraRejestr, juce::String(juce::CharPointer_UTF8("środek rejestru")));

    juce::ToggleButton* tg[] = {&tComp, &tBas, &tSaks, &tOdp, &tGit};
    for (int i = 0; i < 5; ++i) { tg[i]->setColour(juce::ToggleButton::tickColourId, memberColour(i)); addAndMakeVisible(*tg[i]); }
    tProw.setColour(juce::ToggleButton::tickColourId, T::teal); tPass.setColour(juce::ToggleButton::tickColourId, T::dim);
    addAndMakeVisible(tProw); addAndMakeVisible(tPass);
    aComp = std::make_unique<BA>(proc.apvts, id::comping, tComp); aBas = std::make_unique<BA>(proc.apvts, id::bas, tBas);
    aSaks = std::make_unique<BA>(proc.apvts, id::saks, tSaks); aOdp = std::make_unique<BA>(proc.apvts, id::odpowiedzi, tOdp);
    aGit = std::make_unique<BA>(proc.apvts, id::gitara, tGit); aProw = std::make_unique<BA>(proc.apvts, id::pianistaProwadzi, tProw);
    aPass = std::make_unique<BA>(proc.apvts, id::przepuscBebny, tPass);
    bSection.setClickingTogglesState(true); addAndMakeVisible(bSection);
    aSection = std::make_unique<BA>(proc.apvts, id::zmianaSekcji, bSection);

    for (auto* c : {&cBas, &cRola}) addAndMakeVisible(*c);
    cBas.addItemList(dynamic_cast<juce::AudioParameterChoice*>(proc.apvts.getParameter(id::basTryb))->choices, 1);
    cRola.addItemList(dynamic_cast<juce::AudioParameterChoice*>(proc.apvts.getParameter(id::gitaraRola))->choices, 1);
    aBasTryb = std::make_unique<CA>(proc.apvts, id::basTryb, cBas); aRola = std::make_unique<CA>(proc.apvts, id::gitaraRola, cRola);
    for (auto* l : {&lBas, &lRola}) { l->setFont(juce::FontOptions(12.f, juce::Font::bold)); l->setColour(juce::Label::textColourId, T::dim); addAndMakeVisible(*l); }
    lBas.setText("TRYB BASU", juce::dontSendNotification); lRola.setText("ROLA GITARY", juce::dontSendNotification);
    auto addCombo = [&](juce::ComboBox& c, juce::Label& l, const char* pid, const juce::String& text, std::unique_ptr<CA>& att) {
        addAndMakeVisible(c); c.addItemList(dynamic_cast<juce::AudioParameterChoice*>(proc.apvts.getParameter(pid))->choices, 1);
        att = std::make_unique<CA>(proc.apvts, pid, c);
        l.setText(text, juce::dontSendNotification); l.setFont(juce::FontOptions(12.f, juce::Font::bold)); l.setColour(juce::Label::textColourId, T::dim); addAndMakeVisible(l); };
    addCombo(cZegar, lZegar, id::zegar, "ZEGAR", aZegar);
    addCombo(cUcz, lUcz, id::uczNute, juce::String(juce::CharPointer_UTF8("UCZ NUTĘ: wybierz i uderz")), aUcz);
    lMapa.setText(juce::String(juce::CharPointer_UTF8("MAPA BĘBNÓW MIDI  ·  nuta, która przychodzi -> rola")), juce::dontSendNotification);
    lMapa.setFont(juce::FontOptions(12.f, juce::Font::bold)); lMapa.setColour(juce::Label::textColourId, T::amber); addAndMakeVisible(lMapa);
    addCombo(cZrodlo, lZrodlo, id::zrodloBebnow, juce::String(juce::CharPointer_UTF8("ŹRÓDŁO BĘBNÓW")), aZrodlo);
    sCzul.setSliderStyle(juce::Slider::LinearHorizontal); sCzul.setTextBoxStyle(juce::Slider::TextBoxRight, false, 52, 22);
    sCzul.setColour(juce::Slider::trackColourId, T::amber); sCzul.textFromValueFunction = [](double v) { return juce::String(juce::roundToInt(v * 100)) + " %"; };
    addAndMakeVisible(sCzul); aCzul = std::make_unique<SA>(proc.apvts, id::czuloscAudio, sCzul); sCzul.updateText();
    lCzul.setText(juce::String(juce::CharPointer_UTF8("CZUŁOŚĆ AUDIO")), juce::dontSendNotification); lCzul.setFont(juce::FontOptions(12.f, juce::Font::bold)); lCzul.setColour(juce::Label::textColourId, T::dim); addAndMakeVisible(lCzul);
    lWejscie.setFont(juce::FontOptions(13.f)); lWejscie.setColour(juce::Label::textColourId, T::text); addAndMakeVisible(lWejscie);
    addCombo(cWyjscie, lWyjscie, id::wyjscie, juce::String(juce::CharPointer_UTF8("WYJŚCIE")), aWyjscie);
    addCombo(cKanal, lKanal, id::kanalBebnow, juce::String(juce::CharPointer_UTF8("KANAŁ BĘBNÓW")), aKanal);
    tTempo.setColour(juce::ToggleButton::tickColourId, T::amber); addAndMakeVisible(tTempo); aTempo = std::make_unique<BA>(proc.apvts, id::tempoZBebnow, tTempo);

    cPreset.setTextWhenNothingSelected("Gotowe progresje...");
    for (int i = 0; i < int(std::size(kPresets)); ++i) cPreset.addItem(kPresets[i].name, i + 1);
    cPreset.onChange = [this] { int i = cPreset.getSelectedId() - 1; if (i >= 0) { progEdit.setText(kPresets[i].prog, false); applyProgression(); } };
    addAndMakeVisible(cPreset);
    progEdit.setMultiLine(false); progEdit.setFont(juce::FontOptions(juce::Font::getDefaultMonospacedFontName(), 15.f, juce::Font::plain));
    progEdit.setText(proc.getProgressionText(), false); progEdit.onReturnKey = [this] { applyProgression(); };
    progEdit.onTextChange = [this] { int bars = 0; bool ok = SekcjaJazzProcessor::validateProgression(progEdit.getText(), &bars);
        progStatus.setText(ok ? juce::String(bars) + juce::String(juce::CharPointer_UTF8(" taktów · Enter lub Zastosuj")) : juce::String(juce::CharPointer_UTF8("Nie rozumiem akordów")), juce::dontSendNotification);
        progStatus.setColour(juce::Label::textColourId, ok ? T::dim : T::red); };
    addAndMakeVisible(progEdit);
    bApply.onClick = [this] { applyProgression(); }; addAndMakeVisible(bApply);
    progStatus.setFont(juce::FontOptions(12.f)); progStatus.setColour(juce::Label::textColourId, T::dim); addAndMakeVisible(progStatus);
    { int bars = 0; SekcjaJazzProcessor::validateProgression(proc.getProgressionText(), &bars); progStatus.setText(juce::String(bars) + juce::String(juce::CharPointer_UTF8(" taktów w pętli")), juce::dontSendNotification); }

    addCombo(cProwadzi, lProwadzi, id::prowadzi, "PROWADZI", aProwadzi);
    addCombo(cFeel, lFeel, id::feel, "FEEL", aFeel);
    addCombo(cBez, lBez, id::bezTematu, juce::String(juce::CharPointer_UTF8("GDY NIE WYBRANO TEMATU")), aBez);
    addCombo(cAkordy, lAkordy, id::akordy, juce::String(juce::CharPointer_UTF8("AKORDY (kanał 1)")), aAkordy);
    addCombo(cTempo, lTempo, id::tempoTryb, "TEMPO (double / half time)", aTempo2);
    addCombo(cIface, lIface, id::interfejs, "INTERFEJS (tabela RTL)", aIface);
    for (auto* b : {&tBpm, &tLat}) { b->setColour(juce::ToggleButton::tickColourId, T::amber); addAndMakeVisible(*b); }
    aBpm = std::make_unique<BA>(proc.apvts, id::bpmProjektu, tBpm); aLat = std::make_unique<BA>(proc.apvts, id::latencja, tLat);
    lLat.setFont(juce::FontOptions(12.f)); lLat.setColour(juce::Label::textColourId, T::text); addAndMakeVisible(lLat);
    tSaks.setButtonText("Fortepian (melodie)"); tComp.setButtonText("Akordy (Rhodes / pady)");
    // od 0.9: bez gitary i saksu (zostają w stanie projektu, ale nie w oknie)
    for (juce::Component* c : std::initializer_list<juce::Component*>{&tOdp, &tGit, &cRola, &lRola, &cProwadzi, &lProwadzi, &gestGit.s, &gestGit.l, &ksOpen.s, &ksOpen.l, &ksMute.s, &ksMute.l, &ksSlideIn.s, &ksSlideIn.l, &ksDown.s, &ksDown.l, &ksUp.s, &ksUp.l, &gNajnizsza.s, &gNajnizsza.l, &gRejestr.s, &gRejestr.l})
        c->setVisible(false);
    addCombo(cForma, lForma, id::forma, juce::String(juce::CharPointer_UTF8("FORMA (standardy z Real Booka)")), aForma);
    sReak.setSliderStyle(juce::Slider::LinearHorizontal); sReak.setTextBoxStyle(juce::Slider::TextBoxRight, false, 52, 22);
    sReak.setColour(juce::Slider::trackColourId, T::teal); addAndMakeVisible(sReak); aReak = std::make_unique<SA>(proc.apvts, id::reakcja, sReak); sReak.updateText();
    lReak.setText(juce::String(juce::CharPointer_UTF8("REAKCJA NA BĘBNY")), juce::dontSendNotification); lReak.setFont(juce::FontOptions(12.f, juce::Font::bold)); lReak.setColour(juce::Label::textColourId, T::dim); addAndMakeVisible(lReak);
    tLos.setColour(juce::ToggleButton::tickColourId, T::amber); addAndMakeVisible(tLos); aLos = std::make_unique<BA>(proc.apvts, id::losowyStart, tLos);
    tReag.setColour(juce::ToggleButton::tickColourId, T::amber); addAndMakeVisible(tReag); aReag = std::make_unique<BA>(proc.apvts, id::saksReaguje, tReag);
    lStan.setFont(juce::FontOptions(13.f, juce::Font::bold)); lStan.setColour(juce::Label::textColourId, T::amber); addAndMakeVisible(lStan);
    // TEMAT z pliku MIDI
    addAndMakeVisible(bTemat); addAndMakeVisible(bTematX); addAndMakeVisible(cTemat);
    cTemat.setTextWhenNothingSelected(juce::String(juce::CharPointer_UTF8("Polskie tematy: Chopin…")));
    for (int i = 0; i < skj::kNumBuiltinThemes; ++i) cTemat.addItem(juce::String(juce::CharPointer_UTF8(skj::kBuiltinThemes[i].name)), i + 1);
    if (proc.theme.has() && proc.theme.path().isEmpty() && proc.builtinTheme >= 0) cTemat.setSelectedId(proc.builtinTheme + 1, juce::dontSendNotification);
    cTemat.onChange = [this] {
        const int i = cTemat.getSelectedId() - 1; if (i < 0) return;
        themeErr = {}; themeInfo = proc.useBuiltinTheme(i);
        progEdit.setText(proc.getProgressionText(), false); applyProgression(); refreshThemeLabel();
    };
    tTemat.setColour(juce::ToggleButton::tickColourId, T::teal); addAndMakeVisible(tTemat); aTemat = std::make_unique<BA>(proc.apvts, id::tematGraj, tTemat);
    sCyt.setSliderStyle(juce::Slider::LinearHorizontal); sCyt.setTextBoxStyle(juce::Slider::TextBoxRight, false, 52, 22); sCyt.setColour(juce::Slider::trackColourId, T::teal);
    addAndMakeVisible(sCyt); aCyt = std::make_unique<SA>(proc.apvts, id::cytaty, sCyt); sCyt.updateText();
    lCyt.setText(juce::String(juce::CharPointer_UTF8("CYTATY TEMATU W SOLÓWKACH")), juce::dontSendNotification); lCyt.setFont(juce::FontOptions(12.f, juce::Font::bold)); lCyt.setColour(juce::Label::textColourId, T::dim); addAndMakeVisible(lCyt);
    lTemat.setFont(juce::FontOptions(13.f, juce::Font::bold)); addAndMakeVisible(lTemat);
    bTemat.onClick = [this] {
        chooser = std::make_unique<juce::FileChooser>(juce::String(juce::CharPointer_UTF8("Melodia tematu (plik MIDI, od 1. taktu formy)")), juce::File(), "*.mid;*.midi");
        chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this](const juce::FileChooser& fc) {
            const auto f = fc.getResult(); if (!f.existsAsFile()) return;
            themeErr = {}; themeInfo = proc.theme.load(f, themeErr); if (themeErr.isEmpty()) { proc.userTheme = true; proc.themeAuto = false; } cTemat.setSelectedId(0, juce::dontSendNotification); refreshThemeLabel();
        });
    };
    bTematX.onClick = [this] { cTemat.setSelectedId(0, juce::dontSendNotification); proc.theme.clear(); proc.userTheme = false; proc.themeAuto = false; themeInfo = {}; themeErr = {}; refreshThemeLabel(); };
    if (proc.theme.has()) { const auto& d = proc.theme.get(); themeInfo = juce::String(juce::CharPointer_UTF8(d.name)) + juce::String(juce::CharPointer_UTF8(" · ")) + juce::String(d.bars) + juce::String(juce::CharPointer_UTF8(" taktów · ")) + juce::String(d.count) + " nut"; }
    refreshThemeLabel();

    setSize(1090, 850);
    startTimerHz(30);
}
SekcjaJazzEditor::~SekcjaJazzEditor() { setLookAndFeel(nullptr); }

int SekcjaJazzEditor::intendedBars() const {   // długość formy liczona w oknie (nie czeka na odtwarzanie)
    const int sel = int(proc.apvts.getRawParameterValue(id::forma)->load());
    if (sel == 0) { int b = 0; SekcjaJazzProcessor::validateProgression(proc.getProgressionText(), &b); return std::max(1, b); }
    if (sel >= 2) return int(skj::allForms()[size_t(std::min(sel - 2, skj::kNumForms - 1))].label.size());
    return std::max(1, proc.uiProgBars.load());
}

void SekcjaJazzEditor::refreshThemeLabel() {
    if (themeErr.isNotEmpty()) { lTemat.setColour(juce::Label::textColourId, T::pink); lTemat.setText(juce::String(juce::CharPointer_UTF8("✗ Nie wczytano tematu: ")) + themeErr, juce::dontSendNotification); return; }
    if (!proc.theme.has()) { static const char* m[] = {"Brak tematu: przy starcie wybiorę losowy temat Chopina (z jego akordami)", "Brak tematu: fortepian improwizuje na formie", "Brak tematu: fortepian milczy, grają akordy i bas"};
        lTemat.setColour(juce::Label::textColourId, T::dim); lTemat.setText(juce::String(juce::CharPointer_UTF8(m[std::clamp(int(proc.apvts.getRawParameterValue(id::bezTematu)->load()), 0, 2)])), juce::dontSendNotification); return; }
    const int tb = proc.theme.get().bars, fb = proc.themeAuto.load() ? tb : intendedBars();
    lTemat.setColour(juce::Label::textColourId, tb == fb ? T::teal : T::amber);
    lTemat.setText(juce::String(juce::CharPointer_UTF8("✓ TEMAT: ")) + themeInfo + (tb == fb ? juce::String(juce::CharPointer_UTF8(" · zgodny z formą")) : juce::String(juce::CharPointer_UTF8(" · uwaga: forma ma ")) + juce::String(fb) + juce::String(juce::CharPointer_UTF8(" t., temat liczony od startu"))), juce::dontSendNotification);
}

void SekcjaJazzEditor::applyProgression() {
    int bars = 0;
    if (SekcjaJazzProcessor::validateProgression(progEdit.getText(), &bars)) {
        proc.setProgressionText(progEdit.getText());
        progStatus.setText("Zastosowano: " + juce::String(bars) + juce::String(juce::CharPointer_UTF8(" taktów w pętli")), juce::dontSendNotification); progStatus.setColour(juce::Label::textColourId, T::teal);
    }
}

void SekcjaJazzEditor::timerCallback() {
    bool changed = false;
    for (int i = 0; i < 5; ++i) { int h = proc.uiChannelHits[i].load(); if (h != lastHits[i]) { glow[i] = 1.f; lastHits[i] = h; } glow[i] *= 0.88f; changed = true; }
    int d = proc.uiDrumHits.load(); if (d != lastDrum) { drumGlow = 1.f; lastDrum = d; } drumGlow *= 0.85f;
    if (changed) repaint(rHeader.getUnion(rBand));
    {   // UCZ NUTĘ: pierwsza nuta, która przyszła, trafia w wybrane pole mapy
        const int ucz = int(proc.apvts.getRawParameterValue(id::uczNute)->load()); const int ln = proc.learnedNote.exchange(-1);
        if (ucz > 0 && ln >= 0) {
            if (auto* pr = proc.apvts.getParameter(mapa[ucz - 1].a ? juce::StringArray{id::nutaStopy, id::nutaWerbla, id::nutaCross, id::nutaHihat, id::nutaHihatOtw, id::nutaRide, id::nutaTom1, id::nutaTom2}[ucz - 1] : juce::String()))
                pr->setValueNotifyingHost(pr->convertTo0to1(float(ln)));
            if (auto* u = proc.apvts.getParameter(id::uczNute)) u->setValueNotifyingHost(0.f);
        }
    }
    {   const float m = proc.uiMult.load();
        lLat.setText(juce::String(juce::CharPointer_UTF8("RTL ")) + juce::String(proc.uiLatMs.load(), 1) + " ms" + (proc.apvts.getRawParameterValue(id::latencja)->load() > 0.5f ? juce::String(juce::CharPointer_UTF8(" · zespół gra o tyle wcześniej")) : juce::String(juce::CharPointer_UTF8(" · wyłączone")))
                     + juce::String(juce::CharPointer_UTF8("  ·  tempo ")) + (m > 1.5f ? juce::String("double time") : m < 0.75f ? juce::String("half time") : juce::String(juce::CharPointer_UTF8("×1"))), juce::dontSendNotification); }
    {   // stan utworu: forma, chorus, sekcja, kto prowadzi, reakcje
        static const char* modes[] = {"temat", "solo fortepianu", "Rhodes sam, fortepian czeka", "wymiana z bębnami"};
        const int f = proc.uiForm.load();
        juce::String t = f >= 0 ? juce::String(juce::CharPointer_UTF8(skj::kForms[f].name)) : juce::String("progresja z pola");
        if (proc.uiPlaying.load() > 0) t << juce::String(juce::CharPointer_UTF8("  ·  chorus ")) << proc.uiChorus.load() << juce::String(juce::CharPointer_UTF8("  ·  sekcja ")) << juce::String::charToString(proc.uiSection.load())
                                         << juce::String(juce::CharPointer_UTF8("  ·  ")) << modes[std::clamp(proc.uiChorusMode.load(), 0, 3)];
        t << juce::String(juce::CharPointer_UTF8("  ·  na zawołanie ")) << proc.uiCues.load() << juce::String(juce::CharPointer_UTF8("  ·  reakcje ")) << proc.uiStabs.load() << juce::String(juce::CharPointer_UTF8("  ·  przejścia ")) << proc.uiFills.load();
        if (proc.theme.has() && proc.uiPlaying.load() > 0) {
            static const char* ts[] = {"", "GRAM TEMAT", "CYTUJĘ TEMAT", "improwizuję wokół tematu", "BĘBNY SKOŃCZYŁY: DOGRYWAM FRAZĘ TEMATU"};
            const int st = std::clamp(proc.uiThemeState.load(), 0, 4);
            if (st > 0) t = juce::String(juce::CharPointer_UTF8(ts[st])) + juce::String(juce::CharPointer_UTF8(" · takt ")) + juce::String(proc.uiThemeBar.load()) + "/" + juce::String(proc.theme.get().bars) + juce::String(juce::CharPointer_UTF8("  ·  cytaty ")) + juce::String(proc.uiThemeQuotes.load()) + juce::String(juce::CharPointer_UTF8("  ·  ")) + t;
        }
        lStan.setText(t, juce::dontSendNotification);
        { static int lastKey = -1; const int key = intendedBars() * 1000 + (proc.theme.has() ? 1 : 0) * 100 + int(proc.apvts.getRawParameterValue(id::bezTematu)->load()) * 10 + proc.uiAutoTheme.load() + 1; if (key != lastKey) { lastKey = key; if (proc.themeAuto.load() && proc.theme.has()) { const auto& d = proc.theme.get(); themeInfo = juce::String(juce::CharPointer_UTF8(d.name)) + juce::String(juce::CharPointer_UTF8(" · losowy, bo nie wybrano tematu")); } refreshThemeLabel(); } }
    }
    { const int ln = proc.uiLastNote.load();
      lWejscie.setText(juce::String(juce::CharPointer_UTF8("wejście: MIDI ")) + juce::String(proc.uiMidiHits.load()) + "  ·  audio " + juce::String(proc.uiAudioHits.load())
                       + (ln >= 0 ? juce::String(juce::CharPointer_UTF8("  ·  ostatnia nuta ")) + juce::String(ln) + " (kan. " + juce::String(proc.uiLastCh.load()) + ")" : juce::String()), juce::dontSendNotification); }
}

void SekcjaJazzEditor::paint(juce::Graphics& g) {
    g.fillAll(T::bg);
    auto panelAt = [&](juce::Rectangle<int> r, const juce::String& title, juce::Colour c) {
        g.setColour(T::panel); g.fillRoundedRectangle(r.toFloat(), 10.f); g.setColour(T::line); g.drawRoundedRectangle(r.toFloat().reduced(0.5f), 10.f, 1.f);
        g.setColour(c); g.setFont(juce::FontOptions(11.f, juce::Font::bold)); g.drawText(title, r.reduced(14, 8).removeFromTop(14), juce::Justification::centredLeft);
    };
    // nagłówek
    {
        auto r = rHeader;
        juce::ColourGradient gr(T::teal, float(r.getX()), 0, T::pink, float(r.getX() + 330), 0, false); gr.addColour(0.5, T::violet);
        g.setGradientFill(gr); g.fillRoundedRectangle(float(r.getX()), float(r.getBottom() - 3), 330.f, 3.f, 1.5f);
        g.setColour(T::teal); g.setFont(juce::FontOptions(24.f, juce::Font::bold)); g.drawText("SEKCJA KRZEMOWA", r.removeFromLeft(236), juce::Justification::centredLeft);
        g.setColour(T::text); g.setFont(juce::FontOptions(24.f)); g.drawText("JAZZ", r.removeFromLeft(80), juce::Justification::centredLeft);
        g.setColour(T::amber); g.setFont(juce::FontOptions(15.f, juce::Font::bold)); g.drawText("v" SKJ_VERSION, r.removeFromLeft(70).withTrimmedTop(6), juce::Justification::centredLeft);
        int plState = proc.uiPlaying.load(); bool pl = plState != 0; float sw = proc.uiSwing.load();
        static const char* dnRaw[3] = {"rzadko", "średnio", "gęsto"};
        juce::String st = pl ? juce::String(plState == 2 ? juce::String(juce::CharPointer_UTF8("NA ŻYWO  ·  ")) : juce::String()) + juce::String(proc.uiBpm.load(), 1) + juce::String(juce::CharPointer_UTF8(" BPM  ·  ")) + (sw > 0.52f ? "swing " + juce::String(juce::roundToInt(sw * 100)) + "%" : juce::String("straight"))
                               + juce::String(juce::CharPointer_UTF8("  ·  bębny ")) + juce::String::fromUTF8(dnRaw[juce::jlimit(0, 2, proc.uiDensity.load())]) + juce::String(juce::CharPointer_UTF8("  ·  takt ")) + juce::String(proc.uiBar.load() + 1)
                             : juce::String(juce::CharPointer_UTF8("Czekam na bębny (MIDI albo audio)  ·  pierwsze uderzenie = „raz”"));
        g.setColour(pl ? T::text : T::dim); g.setFont(juce::FontOptions(13.f)); g.drawText(st, r.withTrimmedRight(4), juce::Justification::centredRight);
    }
    // zespół: bębny -> pianista -> reszta
    panelAt(rBand, juce::String(juce::CharPointer_UTF8("PRZEPŁYW:  BĘBNY  →  AKORDY (Rhodes / pady)  →  BAS (stopa)  ·  FORTEPIAN (melodie, czeka na bębny)")), T::dim);
    {
        auto r = rBand.reduced(14, 0).withTrimmedTop(30).withTrimmedBottom(52);
        int cw = (r.getWidth() - 4 * 10) / 4;
        auto card = [&](juce::Rectangle<int> c, const juce::String& name, const juce::String& sub, juce::Colour col, float gl) {
            g.setColour(T::panel2); g.fillRoundedRectangle(c.toFloat(), 8.f);
            g.setColour(col.withAlpha(0.15f + 0.6f * gl)); g.drawRoundedRectangle(c.toFloat().reduced(0.5f), 8.f, 1.5f + 2.f * gl);
            g.setColour(col.withAlpha(0.35f + 0.65f * gl)); g.fillEllipse(float(c.getX() + 12), float(c.getY() + 14), 10.f, 10.f);
            g.setColour(T::text); g.setFont(juce::FontOptions(13.f, juce::Font::bold)); g.drawText(name, c.withTrimmedLeft(30).withTrimmedTop(8).removeFromTop(22), juce::Justification::centredLeft);
            g.setColour(T::dim); g.setFont(juce::FontOptions(11.f)); g.drawFittedText(sub, c.reduced(10, 6).withTrimmedTop(28), juce::Justification::topLeft, 2);
        };
        auto c0 = r.removeFromLeft(cw); card(c0, juce::String(juce::CharPointer_UTF8("BĘBNY")), juce::String(juce::CharPointer_UTF8("MIDI lub audio · analiza swingu, gęstości, stopy")), T::dim.brighter(0.4f), drumGlow);
        r.removeFromLeft(10);
        for (int i = 0; i < 3; ++i) {
            auto c = r.removeFromLeft(cw); r.removeFromLeft(10);
            int src = i == 0 ? 0 : (i == 1 ? 1 : 3);
            card(c, juce::String::fromUTF8(kMembersRaw[src]), juce::String::fromUTF8(kMemberSubRaw[src]), memberColour(src), glow[src]);
        }
        g.setColour(T::teal.withAlpha(0.5f)); g.drawArrow(juce::Line<float>(float(c0.getRight() + 1), float(c0.getCentreY()), float(c0.getRight() + 9), float(c0.getCentreY())), 1.5f, 6.f, 6.f);
    }
    panelAt(rProg, juce::String(juce::CharPointer_UTF8("HARMONIA I FORMA  ·  '|' dzieli takty, dwa akordy w takcie = po pół  ·  pętla")), T::amber);
    panelAt(rKnobs, juce::String(juce::CharPointer_UTF8("ZESPÓŁ")), T::teal);
    panelAt(rSetup, juce::String(juce::CharPointer_UTF8("BĘBNY: ZEGAR, WEJŚCIE, MAPA MIDI")), T::amber);
    if (false) {
        auto r = rKontakt.reduced(14, 0); r = r.withTop(r.getBottom() - 46);
        g.setColour(T::dim); g.setFont(juce::FontOptions(11.f));
        g.drawFittedText(juce::String(juce::CharPointer_UTF8("Nuty melodii zawsze ≥ 48: klawisze 40–43 (E1–G1) włączają patterny. Nakładka + cichsza nuta = hammer-on, więc zwykłe nuty się nie nakładają. "
                         "Pitch bend w Kontakcie ±2, vibrato = kółko modulacji. Wyłącz w instrumencie Humanize i Doubling, jeśli gra „pływa”.")), r, juce::Justification::topLeft, 3);
    }
}

void SekcjaJazzEditor::resized() {
    // układ szeroki: nagłówek + zespół na całą szerokość, pod spodem 3 kolumny
    auto r = getLocalBounds().reduced(14);
    rHeader = r.removeFromTop(40); r.removeFromTop(8);
    rBand = r.removeFromTop(150); r.removeFromTop(10);
    {   // przełączniki członków pod kartami
        auto t = rBand.reduced(14, 0); t = t.withTop(t.getBottom() - 44).withHeight(30);
        int cw = (t.getWidth() - 4 * 10) / 4; t.removeFromLeft(cw + 10);
        juce::ToggleButton* tg[] = {&tComp, &tBas, &tSaks};
        for (auto* b : tg) { b->setBounds(t.removeFromLeft(cw)); t.removeFromLeft(10); }
    }
    auto colA = r.removeFromLeft(580); r.removeFromLeft(10);
    rSetup = r; rKontakt = {};
    rProg = colA.removeFromTop(380); colA.removeFromTop(10); rKnobs = colA;
    {
        auto p = rProg.reduced(14, 0).withTrimmedTop(26).withTrimmedBottom(8);
        auto top = p.removeFromTop(30);
        cPreset.setBounds(top.removeFromLeft(170)); top.removeFromLeft(8);
        bApply.setBounds(top.removeFromRight(90)); top.removeFromRight(8);
        progEdit.setBounds(top);
        progStatus.setBounds(p.removeFromTop(20).withTrimmedLeft(178));
        p.removeFromTop(2);
        auto f = p.removeFromTop(44);
        auto f1 = f.removeFromLeft(300); lForma.setBounds(f1.removeFromTop(16)); cForma.setBounds(f1.removeFromTop(26)); f.removeFromLeft(12);
        lReak.setBounds(f.removeFromTop(16)); sReak.setBounds(f.removeFromTop(26));
        p.removeFromTop(4);
        auto rr = p.removeFromTop(26); tReag.setBounds(rr.removeFromLeft(rr.getWidth() / 2 - 4)); rr.removeFromLeft(8); tLos.setBounds(rr);
        p.removeFromTop(8);
        auto tr = p.removeFromTop(44); auto tr1 = tr.removeFromLeft(350).withTrimmedTop(16);
        bTemat.setBounds(tr1.removeFromLeft(168)); tr1.removeFromLeft(6); bTematX.setBounds(tr1.removeFromLeft(52)); tr1.removeFromLeft(6); tTemat.setBounds(tr1);
        tr.removeFromLeft(12); lCyt.setBounds(tr.removeFromTop(16)); sCyt.setBounds(tr.removeFromTop(26));
        p.removeFromTop(4); cTemat.setBounds(p.removeFromTop(28).removeFromLeft(350));
        lTemat.setBounds(p.removeFromTop(22));
        p.removeFromTop(2); { auto bz = p.removeFromTop(44).removeFromLeft(350); lBez.setBounds(bz.removeFromTop(16)); cBez.setBounds(bz.removeFromTop(26)); }
        p.removeFromTop(2); lStan.setBounds(p.removeFromTop(22));
    }
    {
        auto k = rKnobs.reduced(12, 0).withTrimmedTop(26).withTrimmedBottom(8);
        auto row = k.removeFromTop(104); int kw = row.getWidth() / 5;
        Knob* ks[] = {&wariacja, &ozdobniki, &gestSaks, &wirt, &miejsce};
        for (auto* kn : ks) { auto c = row.removeFromLeft(kw); kn->l.setBounds(c.removeFromTop(16)); kn->s.setBounds(c); }
        k.removeFromTop(6);
        auto r2 = k.removeFromTop(44); int w4 = (r2.getWidth() - 24) / 4;
        auto c0 = r2.removeFromLeft(w4); lFeel.setBounds(c0.removeFromTop(16)); cFeel.setBounds(c0.removeFromTop(26)); r2.removeFromLeft(8);
        auto ca = r2.removeFromLeft(w4); lAkordy.setBounds(ca.removeFromTop(16)); cAkordy.setBounds(ca.removeFromTop(26)); r2.removeFromLeft(8);
        auto c1 = r2.removeFromLeft(w4); lBas.setBounds(c1.removeFromTop(16)); cBas.setBounds(c1.removeFromTop(26)); r2.removeFromLeft(8);
        bSection.setBounds(r2.withTrimmedTop(16).withHeight(26));
        k.removeFromTop(8);
        auto r3 = k.removeFromTop(28); tProw.setBounds(r3.removeFromLeft(r3.getWidth() / 2 - 4)); r3.removeFromLeft(8); tPass.setBounds(r3);
    }
    {
        auto k = rSetup.reduced(12, 0).withTrimmedTop(26).withTrimmedBottom(8);
        {   // tempo i latencja
            auto t1 = k.removeFromTop(44); const int hw = (t1.getWidth() - 8) / 2;
            tBpm.setBounds(t1.removeFromLeft(hw).withTrimmedTop(16).withHeight(26)); t1.removeFromLeft(8);
            lTempo.setBounds(t1.removeFromTop(16)); cTempo.setBounds(t1.removeFromTop(26));
            k.removeFromTop(4);
            auto t2 = k.removeFromTop(44);
            tLat.setBounds(t2.removeFromLeft(hw).withTrimmedTop(16).withHeight(26)); t2.removeFromLeft(8);
            lIface.setBounds(t2.removeFromTop(16)); cIface.setBounds(t2.removeFromTop(26));
            lLat.setBounds(k.removeFromTop(20)); k.removeFromTop(6);
        }
        auto r4 = k.removeFromTop(44); int w3 = (r4.getWidth() - 16) / 3;
        auto d1 = r4.removeFromLeft(w3); lZegar.setBounds(d1.removeFromTop(16)); cZegar.setBounds(d1.removeFromTop(26)); r4.removeFromLeft(8);
        auto d2 = r4.removeFromLeft(w3); lWyjscie.setBounds(d2.removeFromTop(16)); cWyjscie.setBounds(d2.removeFromTop(26)); r4.removeFromLeft(8);
        lKanal.setBounds(r4.removeFromTop(16)); cKanal.setBounds(r4.removeFromTop(26));
        k.removeFromTop(6);
        auto r5 = k.removeFromTop(44);
        auto e1 = r5.removeFromLeft(w3); lZrodlo.setBounds(e1.removeFromTop(16)); cZrodlo.setBounds(e1.removeFromTop(26)); r5.removeFromLeft(8);
        auto e2 = r5.removeFromLeft(w3); lCzul.setBounds(e2.removeFromTop(16)); sCzul.setBounds(e2.removeFromTop(26)); r5.removeFromLeft(8);
        tTempo.setBounds(r5.withTrimmedTop(16).withHeight(26));
        k.removeFromTop(8);
        lMapa.setBounds(k.removeFromTop(20));
        for (int row = 0; row < 2; ++row) {
            auto rw = k.removeFromTop(42); const int w = (rw.getWidth() - 24) / 4;
            for (int c = 0; c < 4; ++c) { auto cell = rw.removeFromLeft(w); auto& m = mapa[row * 4 + c]; m.l.setBounds(cell.removeFromTop(16)); m.s.setBounds(cell.removeFromLeft(100).removeFromTop(26)); rw.removeFromLeft(8); }
            k.removeFromTop(4);
        }
        auto ru = k.removeFromTop(44); lUcz.setBounds(ru.removeFromTop(16)); cUcz.setBounds(ru.removeFromLeft(ru.getWidth() / 2).removeFromTop(26));
        k.removeFromTop(4); lWejscie.setBounds(k.removeFromTop(24));
    }
    {
        auto k = rKontakt.reduced(14, 0).withTrimmedTop(28).withTrimmedBottom(60);
        Num* ns[] = {&ksOpen, &ksMute, &ksSlideIn, &ksDown, &ksUp, &gNajnizsza, &gRejestr};
        int h = k.getHeight() / 7;
        for (auto* n : ns) { auto row = k.removeFromTop(h).reduced(0, 2); n->s.setBounds(row.removeFromRight(150)); n->l.setBounds(row); }
    }
}
