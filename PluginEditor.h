#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "Theme.h"

using APVTS = juce::AudioProcessorValueTreeState;

// Một núm xoay có nhãn, gắn trực tiếp với tham số.
class Knob : public juce::Component
{
public:
    Knob (APVTS& s, const juce::String& id, const juce::String& text, const juce::String& suffix = {})
    {
        slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 64, 14);
        slider.setTextValueSuffix (suffix);
        slider.setNumDecimalPlacesToDisplay (2);
        label.setText (text, juce::dontSendNotification);
        label.setJustificationType (juce::Justification::centred);
        label.setColour (juce::Label::textColourId, Theme::textDim);
        label.setFont (juce::Font (juce::FontOptions (12.0f)));
        addAndMakeVisible (slider);
        addAndMakeVisible (label);
        attach = std::make_unique<APVTS::SliderAttachment> (s, id, slider);
    }

    void resized() override
    {
        auto r = getLocalBounds();
        label.setBounds (r.removeFromTop (14));
        slider.setBounds (r);
    }

    juce::Slider slider;
private:
    juce::Label label;
    std::unique_ptr<APVTS::SliderAttachment> attach;
};

// Hộp chọn (combo) có nhãn.
class Choice : public juce::Component
{
public:
    Choice (APVTS& s, const juce::String& id, const juce::String& text)
    {
        if (auto* p = dynamic_cast<juce::AudioParameterChoice*> (s.getParameter (id)))
            box.addItemList (p->choices, 1);
        label.setText (text, juce::dontSendNotification);
        label.setColour (juce::Label::textColourId, Theme::textDim);
        label.setFont (juce::Font (juce::FontOptions (12.0f)));
        addAndMakeVisible (box);
        addAndMakeVisible (label);
        attach = std::make_unique<APVTS::ComboBoxAttachment> (s, id, box);
    }

    void resized() override
    {
        auto r = getLocalBounds();
        label.setBounds (r.removeFromTop (14));
        box.setBounds (r.reduced (2, 1));
    }

private:
    juce::ComboBox box;
    juce::Label label;
    std::unique_ptr<APVTS::ComboBoxAttachment> attach;
};

// Hiển thị dạng sóng tại vị trí WT hiện tại.
class WaveView : public juce::Component, private juce::Timer
{
public:
    WaveView (FreeWaveProcessor& p, const juce::String& id) : proc (p), paramId (id) { startTimerHz (30); }
    void paint (juce::Graphics& g) override;

private:
    void timerCallback() override { repaint(); }
    FreeWaveProcessor& proc;
    juce::String paramId;
};

class FreeWaveEditor : public juce::AudioProcessorEditor
{
public:
    explicit FreeWaveEditor (FreeWaveProcessor&);
    ~FreeWaveEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    struct Panel { juce::String title; juce::Rectangle<int> area; };
    std::vector<Panel> panels;

    FreeWaveProcessor& proc;
    FWLookAndFeel laf;

    WaveView waveA, waveB;
    Knob aWt, aLevel, aOct, aSemi, aFine, aUni, aDet;
    Knob bWt, bLevel, bOct, bSemi, bFine, bUni, bDet;

    Choice fType;
    Knob fCut, fRes, fDrive, fEnv;

    Knob ampA, ampD, ampS, ampR;
    Knob fltA, fltD, fltS, fltR;

    Choice l1Shape, l1Dest, l2Shape, l2Dest;
    Knob l1Rate, l1Depth, l2Rate, l2Depth;

    Knob subLevel, noiseLevel, master, fxMix, fxSize;
    Choice subShape, subOct;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (FreeWaveEditor)
};
