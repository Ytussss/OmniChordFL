#include "PluginEditor.h"

using namespace juce;

static const Colour kBg     (0xff17171d);
static const Colour kPanel  (0xff22222b);
static const Colour kRow[3] = { Colour (0xffe8a33d), Colour (0xff4aa3df), Colour (0xffd45a7a) };

// ---------------------------------------------------------------- ChordGrid

int ChordGrid::cellAt (Point<int> p) const
{
    auto r = getLocalBounds().reduced (4);
    if (! r.contains (p)) return -1;
    const int col = jlimit (0, 11, (p.x - r.getX()) * 12 / jmax (1, r.getWidth()));
    const int row = jlimit (0, 2,  (p.y - r.getY()) * 3  / jmax (1, r.getHeight()));
    return row * 12 + col;
}

int ChordGrid::noteFor (int idx) const
{
    return omni::kChordLow + 12 * (idx / 12) + omni::kColumnRoots[idx % 12];
}

void ChordGrid::press (int idx)
{
    if (idx == pressed) return;
    releaseCell();
    if (idx >= 0) { pressed = idx; state.noteOn (1, noteFor (idx), 0.8f); }
    repaint();
}

void ChordGrid::keyDown (int idx)
{
    if (idx < 0 || idx > 35 || kb[idx]) return;
    kb[idx] = true;
    state.noteOn (1, noteFor (idx), 0.8f);
    repaint();
}

void ChordGrid::keyUp (int idx)
{
    if (idx < 0 || idx > 35 || ! kb[idx]) return;
    kb[idx] = false;
    state.noteOff (1, noteFor (idx), 0.0f);
    repaint();
}

void ChordGrid::releaseCell()
{
    if (pressed >= 0) { state.noteOff (1, noteFor (pressed), 0.0f); pressed = -1; repaint(); }
}

void ChordGrid::paint (Graphics& g)
{
    auto r = getLocalBounds().reduced (4);
    const float cw = r.getWidth() / 12.0f, ch = r.getHeight() / 3.0f;
    g.setFont (Font (15.0f, Font::bold));
    for (int row = 0; row < 3; ++row)
        for (int col = 0; col < 12; ++col)
        {
            auto cell = Rectangle<float> (r.getX() + col * cw, r.getY() + row * ch, cw, ch).reduced (3.0f);
            const bool on = (row * 12 + col) == pressed || kb[row * 12 + col];
            g.setColour (on ? kRow[row].brighter (0.5f) : kRow[row].withAlpha (0.78f));
            g.fillRoundedRectangle (cell, 7.0f);
            g.setColour (Colours::black.withAlpha (0.35f));
            g.drawRoundedRectangle (cell, 7.0f, 1.5f);
            g.setColour (Colours::black.withAlpha (0.85f));
            const int root = omni::kColumnRoots[col];
            g.drawText (String (omni::kRootNames[root]) + omni::kQualitySuffix[row], cell.toNearestInt(), Justification::centred);
        }
}

// ---------------------------------------------------------------- StrumPlate

int StrumPlate::keyAt (int x) const
{
    auto r = getLocalBounds().reduced (4);
    if (x < r.getX() || x >= r.getRight()) return -1;
    return jlimit (0, omni::kNumStrumKeys - 1, (x - r.getX()) * omni::kNumStrumKeys / jmax (1, r.getWidth()));
}

void StrumPlate::trigger (int k)
{
    state.noteOn (1, omni::kStrumLow + k, 0.85f);
    state.noteOff (1, omni::kStrumLow + k, 0.0f);
    flash[k] = 1.0f;
}

void StrumPlate::slide (int x)
{
    const int idx = keyAt (x);
    if (idx < 0) return;
    if (lastIdx < 0) trigger (idx);
    else if (idx != lastIdx)
    {
        const int step = idx > lastIdx ? 1 : -1;
        for (int k = lastIdx + step; k != idx + step; k += step) trigger (k);
    }
    lastIdx = idx;
}

void StrumPlate::timerCallback()
{
    bool any = false;
    for (auto& f : flash) if (f > 0.0f) { f = jmax (0.0f, f - 0.08f); any = true; }
    if (any) repaint();
}

void StrumPlate::paint (Graphics& g)
{
    auto r = getLocalBounds().reduced (4).toFloat();
    g.setColour (Colour (0xff0d0d11));
    g.fillRoundedRectangle (r.expanded (3.0f), 10.0f);
    const float kw = r.getWidth() / omni::kNumStrumKeys;
    for (int k = 0; k < omni::kNumStrumKeys; ++k)
    {
        auto key = Rectangle<float> (r.getX() + k * kw, r.getY(), kw, r.getHeight()).reduced (2.0f);
        g.setGradientFill (ColourGradient (Colour (0xffb9bcc6).interpolatedWith (Colour (0xfff2c14e), flash[k]), key.getX(), key.getY(),
                                           Colour (0xff6c6f7a).interpolatedWith (Colour (0xffe8a33d), flash[k]), key.getX(), key.getBottom(), false));
        g.fillRoundedRectangle (key, 5.0f);
    }
}

// ---------------------------------------------------------------- DragHandle

void DragHandle::paint (Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (1.0f);
    g.setColour (kPanel.brighter (0.15f));
    g.fillRoundedRectangle (r, 6.0f);
    g.setColour (Colours::white.withAlpha (0.7f));
    g.setFont (13.0f);
    g.drawText ("Drag last take (mix + chords + arp) into FL Studio", getLocalBounds(), Justification::centred);
}

void DragHandle::mouseDrag (const MouseEvent& e)
{
    if (e.getDistanceFromDragStart() < 8 || ! getFiles) return;
    auto files = getFiles();
    StringArray existing;
    for (auto& f : files) if (File (f).existsAsFile()) existing.add (f);
    if (! existing.isEmpty())
        DragAndDropContainer::performExternalDragDropOfFiles (existing, false, this);
}

// ---------------------------------------------------------------- Knob

void OmniChordEditor::Knob::init (Component& parent, AudioProcessorValueTreeState& apvts,
                                  const String& id, const String& name, const String& suffix)
{
    slider.setTextBoxStyle (Slider::TextBoxBelow, false, 70, 16);
    slider.setTextValueSuffix (suffix);
    slider.setColour (Slider::rotarySliderFillColourId, Colour (0xffe8a33d));
    slider.setColour (Slider::thumbColourId, Colours::white);
    parent.addAndMakeVisible (slider);
    label.setText (name, dontSendNotification);
    label.setJustificationType (Justification::centred);
    label.setFont (Font (13.0f, Font::bold));
    parent.addAndMakeVisible (label);
    att = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (apvts, id, slider);
}

void OmniChordEditor::Knob::place (Rectangle<int> r)
{
    label.setBounds (r.removeFromTop (16));
    slider.setBounds (r);
}

// ---------------------------------------------------------------- Clavier

// Rangée 1 = accords majeurs, rangée 2 = mineurs, rangée 3 = septièmes (AZERTY, par ordre de colonnes).
// 0 = pas de touche. Les touches de ponctuation sont "au mieux" selon la disposition du clavier.
static const juce_wchar kChordKeys[3][12] = {
    { 'A', 'Z', 'E', 'R', 'T', 'Y', 'U', 'I', 'O', 'P', '^', '$' },
    { 'Q', 'S', 'D', 'F', 'G', 'H', 'J', 'K', 'L', 'M', 0x00F9, '*' },
    { 'W', 'X', 'C', 'V', 'B', 'N', ',', ';', ':', '!', 0, 0 }
};

// Pavé numérique : 12 touches de la strumplate + 0 (Auto Arp) et / (Hold)
static const int kNumStrum[12] = {
    KeyPress::numberPad1, KeyPress::numberPad2, KeyPress::numberPad3,
    KeyPress::numberPad4, KeyPress::numberPad5, KeyPress::numberPad6,
    KeyPress::numberPad7, KeyPress::numberPad8, KeyPress::numberPad9,
    KeyPress::numberPadAdd, KeyPress::numberPadSubtract, KeyPress::numberPadMultiply
};

// Rangée de chiffres au-dessus des lettres (1 2 3 4 5 6 7 8 9 0 ) =) -> 12 touches de la strumplate.
// Identifie les touches par leur position physique : fonctionne en AZERTY (& é " ' ( - è _ ç à ) =) comme en QWERTY.
static bool topRowDown (int k)
{
    static const juce_wchar c[12] = { '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', ')', '=' };
    if (k == 10) // ')' : en QWERTY c'est Maj+0, on l'ignore s'il se confond avec la touche 0
        return KeyPress::isKeyCurrentlyDown ((int) ')') && ! KeyPress::isKeyCurrentlyDown ((int) '0');
    return KeyPress::isKeyCurrentlyDown ((int) c[k]);
}

void OmniChordEditor::togglePar (const char* id)
{
    if (auto* p = proc.apvts.getParameter (id))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->getValue() > 0.5f ? 0.0f : 1.0f);
        p->endChangeGesture();
    }
}

bool OmniChordEditor::keyPressed (const KeyPress& k)
{
    const int code = k.getKeyCode();
    const int up = (int) CharacterFunctions::toUpperCase ((juce_wchar) code);
    for (auto& row : kChordKeys)
        for (auto ch : row)
            if (ch != 0 && (int) CharacterFunctions::toUpperCase (ch) == up) return true;
    for (int c : kNumStrum) if (c == code) return true;
    for (int i = 0; i < 12; ++i) if (topRowDown (i)) return true;
    return code == KeyPress::numberPad0 || code == KeyPress::numberPadDivide;
}

bool OmniChordEditor::keyStateChanged (bool)
{
    return pollKeys();
}

bool OmniChordEditor::pollKeys()
{
    // Pas de raccourcis de l'hôte détournés (Ctrl / Alt enfoncés)
    const auto mods = ModifierKeys::getCurrentModifiersRealtime();
    if (mods.isCtrlDown() || mods.isAltDown() || mods.isCommandDown()) { releaseAllKeys(); return false; }

    bool handled = false;

    for (int r = 0; r < 3; ++r)
        for (int col = 0; col < 12; ++col)
        {
            const auto ch = kChordKeys[r][col];
            if (ch == 0) continue;
            const int idx = r * 12 + col;
            const bool down = KeyPress::isKeyCurrentlyDown ((int) ch);
            if (down != kbChord[idx])
            {
                kbChord[idx] = down;
                if (down) grid.keyDown (idx); else grid.keyUp (idx);
                handled = true;
            }
        }

    for (int k = 0; k < 12; ++k)
    {
        const bool down = KeyPress::isKeyCurrentlyDown (kNumStrum[k]);
        if (down != kbNum[k])
        {
            kbNum[k] = down;
            if (down) plate.trigger (k);
            handled = true;
        }
    }

    for (int k = 0; k < 12; ++k)
    {
        const bool down = topRowDown (k);
        if (down != kbTop[k])
        {
            kbTop[k] = down;
            if (down) plate.trigger (k);
            handled = true;
        }
    }

    const bool d0 = KeyPress::isKeyCurrentlyDown (KeyPress::numberPad0);
    if (d0 != kbNum[12]) { kbNum[12] = d0; if (d0) togglePar ("autoArp"); handled = true; }
    const bool dd = KeyPress::isKeyCurrentlyDown (KeyPress::numberPadDivide);
    if (dd != kbNum[13]) { kbNum[13] = dd; if (dd) togglePar ("hold"); handled = true; }
    return handled;
}

// Prend le focus clavier dès que la souris survole le plugin : plus besoin de cliquer dans une zone précise.
void OmniChordEditor::grabFocusIfNeeded()
{
    if (isShowing() && ! hasKeyboardFocus (true))
        grabKeyboardFocus();
}

void OmniChordEditor::releaseAllKeys()
{
    for (int i = 0; i < 36; ++i) if (kbChord[i]) { kbChord[i] = false; grid.keyUp (i); }
    for (auto& b : kbNum) b = false;
    for (auto& b : kbTop) b = false;
}

void OmniChordEditor::focusLost (FocusChangeType) { releaseAllKeys(); }

// ---------------------------------------------------------------- Editor

OmniChordEditor::OmniChordEditor (OmniChordProcessor& p)
    : AudioProcessorEditor (&p), proc (p), grid (p.uiKeys), plate (p.uiKeys)
{
    auto& a = proc.apvts;
    chordLevel.init (*this, a, "chordLevel", "Level");
    chordAttack.init (*this, a, "chordAttack", "Attack", " s");
    chordRelease.init (*this, a, "chordRelease", "Release", " s");
    chordCutoff.init (*this, a, "chordCutoff", "Cutoff", " Hz");
    chordDetune.init (*this, a, "chordDetune", "Detune", " ct");
    arpLevel.init (*this, a, "arpLevel", "Level");
    arpDecay.init (*this, a, "arpDecay", "Decay", " s");
    arpTone.init (*this, a, "arpTone", "Tone");
    arpOctave.init (*this, a, "arpOctave", "Octave");
    arpRange.init (*this, a, "arpRange", "Range (oct)");
    for (auto* k : { &chordCutoff, &chordAttack, &chordRelease, &arpDecay })
        k->slider.setNumDecimalPlacesToDisplay (2);
    chordCutoff.slider.setNumDecimalPlacesToDisplay (0);
    chordDetune.slider.setNumDecimalPlacesToDisplay (1);

    for (auto* id : { "arpRate", "arpPattern" })
    {
        auto& box = (String (id) == "arpRate") ? rateBox : patternBox;
        if (auto* pc = dynamic_cast<AudioParameterChoice*> (a.getParameter (id)))
            box.addItemList (pc->choices, 1);
        addAndMakeVisible (box);
    }
    rateAtt = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment> (a, "arpRate", rateBox);
    patternAtt = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment> (a, "arpPattern", patternBox);

    for (auto* b : { &autoBtn, &holdBtn })
    {
        b->setClickingTogglesState (true);
        b->setColour (TextButton::buttonOnColourId, Colour (0xffe8a33d));
        b->setColour (TextButton::textColourOnId, Colours::black);
        addAndMakeVisible (*b);
    }
    autoAtt = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (a, "autoArp", autoBtn);
    holdAtt = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (a, "hold", holdBtn);

    recBtn.setColour (TextButton::buttonColourId, Colour (0xff7a1f2b));
    recBtn.onClick = [this]
    {
        if (proc.isRecording()) proc.stopRecording(); else proc.startRecording();
        updateRecordUi();
    };
    folderBtn.onClick = [this]
    {
        auto f = proc.getOutputFolder();
        f.createDirectory();
        f.startAsProcess();
    };
    dragHandle.getFiles = [this] { return proc.getLastTake(); };

    status.setJustificationType (Justification::centredLeft);
    status.setFont (13.0f);
    status.setText ("Stems saved in Documents/OmniChordFL", dontSendNotification);

    addAndMakeVisible (grid);
    addAndMakeVisible (plate);
    addAndMakeVisible (dragHandle);
    addAndMakeVisible (recBtn);
    addAndMakeVisible (folderBtn);
    addAndMakeVisible (status);

    // Les enfants ne volent jamais le focus clavier : l'éditeur le garde pour jouer au clavier.
    for (auto* c : getChildren()) { c->setWantsKeyboardFocus (false); c->setMouseClickGrabsKeyboardFocus (false); }
    addMouseListener (this, true);
    setWantsKeyboardFocus (true);
    setMouseClickGrabsKeyboardFocus (true);
    setSize (800, 620);
    startTimerHz (60);
    MessageManager::callAsync ([safe = Component::SafePointer<OmniChordEditor> (this)] { if (safe != nullptr) safe->grabFocusIfNeeded(); });
}

OmniChordEditor::~OmniChordEditor() { stopTimer(); releaseAllKeys(); }

void OmniChordEditor::timerCallback()
{
    // Lecture du clavier à 60 Hz tant que le plugin est survolé ou actif :
    // fonctionne même si l'hôte ne transmet pas les événements clavier.
    if (isMouseOver (true) || hasKeyboardFocus (true))
    {
        grabFocusIfNeeded();
        pollKeys();
    }
    else
        releaseAllKeys();

    if (++tick % 6 == 0) updateRecordUi();
}

void OmniChordEditor::updateRecordUi()
{
    if (proc.isRecording())
    {
        recBtn.setButtonText ("STOP (" + String (proc.getRecordedSeconds(), 1) + " s)");
        recBtn.setColour (TextButton::buttonColourId, Colour (0xffd9293d));
        status.setText ("Recording chords / arp / mix...", dontSendNotification);
    }
    else
    {
        recBtn.setButtonText ("REC STEMS");
        recBtn.setColour (TextButton::buttonColourId, Colour (0xff7a1f2b));
        if (! proc.getLastTake().isEmpty())
            status.setText ("Saved: " + File (proc.getLastTake()[0]).getParentDirectory().getFullPathName(), dontSendNotification);
    }
}

void OmniChordEditor::paint (Graphics& g)
{
    g.fillAll (kBg);
    g.setColour (Colour (0xffe8a33d));
    g.setFont (Font (26.0f, Font::bold));
    g.drawText ("OmniChord FL", 16, 6, 300, 36, Justification::centredLeft);
    g.setColour (Colours::white.withAlpha (0.55f));
    g.setFont (13.0f);
    g.drawText ("Chords: A-P / Q-M / W-! | Arp: row 1-0 or numpad | MIDI: C3-B5 chords, C6+ arp",
                300, 6, 484, 36, Justification::centredRight);

    g.setColour (kPanel);
    g.fillRoundedRectangle (getLocalBounds().toFloat().withTop (356.0f).withBottom (540.0f).reduced (10.0f, 0.0f), 10.0f);
    g.setColour (Colours::white.withAlpha (0.75f));
    g.setFont (Font (14.0f, Font::bold));
    g.drawText ("CHORDS", 24, 358, 200, 20, Justification::centredLeft);
    g.drawText ("ARP", 424, 358, 200, 20, Justification::centredLeft);
}

void OmniChordEditor::resized()
{
    auto r = getLocalBounds();
    r.removeFromTop (46);
    grid.setBounds (r.removeFromTop (200).reduced (8, 0));
    r.removeFromTop (8);
    plate.setBounds (r.removeFromTop (92).reduced (8, 0));

    // panneau de réglages
    auto chords = Rectangle<int> (20, 380, 380, 156);
    const int kw = 76;
    Knob* ck[] = { &chordLevel, &chordAttack, &chordRelease, &chordCutoff, &chordDetune };
    for (int i = 0; i < 5; ++i) ck[i]->place ({ chords.getX() + i * kw, chords.getY(), kw, 120 });
    holdBtn.setBounds (chords.getX() + 4, chords.getY() + 124, 90, 26);

    auto arp = Rectangle<int> (420, 380, 370, 156);
    Knob* ak[] = { &arpLevel, &arpDecay, &arpTone, &arpOctave, &arpRange };
    for (int i = 0; i < 5; ++i) ak[i]->place ({ arp.getX() + i * 74, arp.getY(), 74, 120 });
    autoBtn.setBounds (arp.getX() + 4, arp.getY() + 124, 90, 26);
    rateBox.setBounds (arp.getX() + 104, arp.getY() + 124, 80, 26);
    patternBox.setBounds (arp.getX() + 194, arp.getY() + 124, 100, 26);

    // barre du bas
    auto bar = Rectangle<int> (10, 552, 780, 56);
    recBtn.setBounds (bar.removeFromLeft (150).reduced (4));
    folderBtn.setBounds (bar.removeFromLeft (110).reduced (4));
    dragHandle.setBounds (bar.removeFromRight (400).reduced (4));
    status.setBounds (bar.reduced (6, 0));
}
