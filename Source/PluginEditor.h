#pragma once
#include "PluginProcessor.h"

// Grille d'accords 3 x 12 (Majeur / Mineur / 7e) en cycle des quintes.
class ChordGrid : public juce::Component
{
public:
    explicit ChordGrid (juce::MidiKeyboardState& s) : state (s) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent& e) override { press (cellAt (e.getPosition())); }
    void mouseDrag (const juce::MouseEvent& e) override { press (cellAt (e.getPosition())); }
    void mouseUp (const juce::MouseEvent&) override { releaseCell(); }
    void keyDown (int idx);
    void keyUp (int idx);

private:
    int cellAt (juce::Point<int>) const;
    int noteFor (int idx) const;
    void press (int idx);
    void releaseCell();

    juce::MidiKeyboardState& state;
    int pressed = -1;
    bool kb[36] {};
};

// Plaque tactile (strumplate) : glisser pour jouer l'arpège.
class StrumPlate : public juce::Component, private juce::Timer
{
public:
    explicit StrumPlate (juce::MidiKeyboardState& s) : state (s) { startTimerHz (30); }
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent& e) override { slide (e.x); }
    void mouseDrag (const juce::MouseEvent& e) override { slide (e.x); }
    void mouseUp (const juce::MouseEvent&) override { lastIdx = -1; }
    void trigger (int k);

private:
    void timerCallback() override;
    int keyAt (int x) const;
    void slide (int x);

    juce::MidiKeyboardState& state;
    float flash[omni::kNumStrumKeys] {};
    int lastIdx = -1;
};

// Poignée pour glisser les derniers fichiers enregistrés vers FL Studio.
class DragHandle : public juce::Component
{
public:
    std::function<juce::StringArray()> getFiles;
    void paint (juce::Graphics&) override;
    void mouseDrag (const juce::MouseEvent& e) override;
};

class OmniChordEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit OmniChordEditor (OmniChordProcessor&);
    ~OmniChordEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    bool keyPressed (const juce::KeyPress&) override;
    bool keyStateChanged (bool isKeyDown) override;
    void focusLost (FocusChangeType) override;
    void mouseEnter (const juce::MouseEvent&) override { grabFocusIfNeeded(); }
    void mouseMove (const juce::MouseEvent&) override { grabFocusIfNeeded(); }
    void mouseDown (const juce::MouseEvent&) override { grabFocusIfNeeded(); }
    void parentHierarchyChanged() override { grabFocusIfNeeded(); }

private:
    void timerCallback() override;
    void releaseAllKeys();
    bool pollKeys();
    void grabFocusIfNeeded();
    void updateRecordUi();
    int tick = 0;
    bool kbTop[12] {};
    void togglePar (const char* id);

    bool kbChord[36] {};
    bool kbNum[16] {};

    struct Knob
    {
        juce::Slider slider { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow };
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
        void init (juce::Component& parent, juce::AudioProcessorValueTreeState& apvts,
                   const juce::String& id, const juce::String& name, const juce::String& suffix = {});
        void place (juce::Rectangle<int> r);
    };

    OmniChordProcessor& proc;

    ChordGrid grid;
    StrumPlate plate;
    DragHandle dragHandle;

    Knob chordLevel, chordAttack, chordRelease, chordCutoff, chordDetune;
    Knob arpLevel, arpDecay, arpTone, arpOctave, arpRange;

    juce::ComboBox rateBox, patternBox;
    juce::TextButton autoBtn { "AUTO ARP" }, holdBtn { "HOLD" };
    juce::TextButton recBtn { "REC STEMS" }, folderBtn { "Open folder" };
    juce::Label status;

    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> rateAtt, patternAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> autoAtt, holdAtt;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (OmniChordEditor)
};
