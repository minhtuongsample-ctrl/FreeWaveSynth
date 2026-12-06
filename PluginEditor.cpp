#include "PluginEditor.h"

void WaveView::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (Theme::background);
    g.fillRoundedRectangle (r, 4.0f);
    g.setColour (Theme::panelEdge);
    g.drawRoundedRectangle (r.reduced (0.5f), 4.0f, 1.0f);

    const float wt = proc.apvts.getRawParameterValue (paramId)->load();
    const auto& bank = proc.getBank();
    const float fpos = juce::jlimit (0.0f, 1.0f, wt) * (float) (WavetableBank::numFrames - 1);
    const int f0 = (int) fpos;
    const int f1 = juce::jmin (f0 + 1, WavetableBank::numFrames - 1);
    const float ft = fpos - (float) f0;
    const float* a = bank.get (0, f0);
    const float* b = bank.get (0, f1);

    juce::Path p;
    const int pts = 160;
    auto in = r.reduced (4.0f, 5.0f);
    for (int i = 0; i <= pts; ++i)
    {
        const int idx = juce::jmin (WavetableBank::tableSize - 1, i * WavetableBank::tableSize / pts);
        const float v = a[idx] + ft * (b[idx] - a[idx]);
        const float x = in.getX() + in.getWidth() * (float) i / (float) pts;
        const float y = in.getCentreY() - v * in.getHeight() * 0.5f;
        if (i == 0) p.startNewSubPath (x, y); else p.lineTo (x, y);
    }
    g.setColour (Theme::accent2);
    g.strokePath (p, juce::PathStrokeType (1.8f));
}

FreeWaveEditor::FreeWaveEditor (FreeWaveProcessor& p)
    : AudioProcessorEditor (&p), proc (p),
      waveA (p, "a_wt"), waveB (p, "b_wt"),
      aWt (p.apvts, "a_wt", "WT Pos"), aLevel (p.apvts, "a_level", "Level"),
      aOct (p.apvts, "a_oct", "Octave"), aSemi (p.apvts, "a_semi", "Semi"),
      aFine (p.apvts, "a_fine", "Fine", " ct"), aUni (p.apvts, "a_uni", "Unison"),
      aDet (p.apvts, "a_det", "Detune"),
      bWt (p.apvts, "b_wt", "WT Pos"), bLevel (p.apvts, "b_level", "Level"),
      bOct (p.apvts, "b_oct", "Octave"), bSemi (p.apvts, "b_semi", "Semi"),
      bFine (p.apvts, "b_fine", "Fine", " ct"), bUni (p.apvts, "b_uni", "Unison"),
      bDet (p.apvts, "b_det", "Detune"),
      fType (p.apvts, "f_type", "Type"),
      fCut (p.apvts, "f_cut", "Cutoff", " Hz"), fRes (p.apvts, "f_res", "Reso"),
      fDrive (p.apvts, "f_drive", "Drive"), fEnv (p.apvts, "f_env", "Env Amt"),
      ampA (p.apvts, "amp_a", "Attack", " s"), ampD (p.apvts, "amp_d", "Decay", " s"),
      ampS (p.apvts, "amp_s", "Sustain"), ampR (p.apvts, "amp_r", "Release", " s"),
      fltA (p.apvts, "flt_a", "Attack", " s"), fltD (p.apvts, "flt_d", "Decay", " s"),
      fltS (p.apvts, "flt_s", "Sustain"), fltR (p.apvts, "flt_r", "Release", " s"),
      l1Shape (p.apvts, "l1_shape", "Shape"), l1Dest (p.apvts, "l1_dest", "Target"),
      l2Shape (p.apvts, "l2_shape", "Shape"), l2Dest (p.apvts, "l2_dest", "Target"),
      l1Rate (p.apvts, "l1_rate", "Rate", " Hz"), l1Depth (p.apvts, "l1_depth", "Depth"),
      l2Rate (p.apvts, "l2_rate", "Rate", " Hz"), l2Depth (p.apvts, "l2_depth", "Depth"),
      subLevel (p.apvts, "sub_level", "Sub"), noiseLevel (p.apvts, "noise_level", "Noise"),
      master (p.apvts, "master", "Master"), fxMix (p.apvts, "fx_mix", "Reverb"),
      fxSize (p.apvts, "fx_size", "Size"),
      subShape (p.apvts, "sub_shape", "Sub Shape"), subOct (p.apvts, "sub_oct", "Sub Oct")
{
    setLookAndFeel (&laf);

    for (Component* c : std::initializer_list<Component*> {
             &waveA, &waveB,
             &aWt, &aLevel, &aOct, &aSemi, &aFine, &aUni, &aDet,
             &bWt, &bLevel, &bOct, &bSemi, &bFine, &bUni, &bDet,
             &fType, &fCut, &fRes, &fDrive, &fEnv,
             &ampA, &ampD, &ampS, &ampR, &fltA, &fltD, &fltS, &fltR,
             &l1Shape, &l1Dest, &l2Shape, &l2Dest, &l1Rate, &l1Depth, &l2Rate, &l2Depth,
             &subLevel, &noiseLevel, &master, &fxMix, &fxSize, &subShape, &subOct })
        addAndMakeVisible (c);

    setSize (1000, 600);
}

FreeWaveEditor::~FreeWaveEditor() { setLookAndFeel (nullptr); }

void FreeWaveEditor::paint (juce::Graphics& g)
{
    g.fillAll (Theme::background);

    g.setColour (Theme::accent);
    g.setFont (juce::FontOptions (22.0f, juce::Font::bold));
    g.drawText (JucePlugin_Name, 16, 8, 400, 28, juce::Justification::centredLeft);
    g.setColour (Theme::textDim);
    g.setFont (juce::FontOptions (12.0f));
    g.drawText ("free wavetable synth", 16, 8, 400, 28, juce::Justification::centredRight);

    for (auto& pn : panels)
    {
        g.setColour (Theme::panel);
        g.fillRoundedRectangle (pn.area.toFloat(), 8.0f);
        g.setColour (Theme::panelEdge);
        g.drawRoundedRectangle (pn.area.toFloat().reduced (0.5f), 8.0f, 1.0f);
        g.setColour (Theme::accent2);
        g.setFont (juce::FontOptions (12.5f, juce::Font::bold));
        g.drawText (pn.title, pn.area.getX() + 12, pn.area.getY() + 6, 200, 16, juce::Justification::centredLeft);
    }
}

static void placeGrid (juce::Rectangle<int> area, std::initializer_list<juce::Component*> items, int cols)
{
    const int rows = ((int) items.size() + cols - 1) / cols;
    const int cw = area.getWidth() / cols;
    const int ch = area.getHeight() / juce::jmax (1, rows);
    int i = 0;
    for (auto* c : items)
    {
        c->setBounds (area.getX() + (i % cols) * cw, area.getY() + (i / cols) * ch, cw, ch);
        ++i;
    }
}

void FreeWaveEditor::resized()
{
    panels.clear();
    const int m = 8;
    auto r = getLocalBounds().reduced (m);
    r.removeFromTop (34);

    // ---- Hàng 1 (nguồn âm -> lọc): OSC A | OSC B | SUB/NOISE | FILTER ----------
    auto row1 = r.removeFromTop (230);
    auto aArea = row1.removeFromLeft (290);  row1.removeFromLeft (m);
    auto bArea = row1.removeFromLeft (290);  row1.removeFromLeft (m);
    auto sArea = row1.removeFromLeft (150);  row1.removeFromLeft (m);
    auto fArea = row1;

    panels.push_back ({ "OSC A", aArea });
    panels.push_back ({ "OSC B", bArea });
    panels.push_back ({ "SUB / NOISE", sArea });
    panels.push_back ({ "FILTER", fArea });

    auto oscLayout = [] (juce::Rectangle<int> a, WaveView& w, std::initializer_list<juce::Component*> k)
    {
        a.removeFromTop (24);
        a = a.reduced (8, 0);
        w.setBounds (a.removeFromTop (54).reduced (0, 2));
        placeGrid (a.reduced (0, 4), k, 4);
    };
    oscLayout (aArea, waveA, { &aWt, &aLevel, &aOct, &aSemi, &aFine, &aUni, &aDet });
    oscLayout (bArea, waveB, { &bWt, &bLevel, &bOct, &bSemi, &bFine, &bUni, &bDet });

    {
        auto a = sArea; a.removeFromTop (26); a = a.reduced (8, 2);
        subShape.setBounds (a.removeFromTop (40));
        subOct.setBounds (a.removeFromTop (40));
        placeGrid (a, { &subLevel, &noiseLevel }, 2);
    }
    {
        auto a = fArea; a.removeFromTop (28); a = a.reduced (8, 0);
        fType.setBounds (a.removeFromTop (40));
        placeGrid (a, { &fCut, &fRes, &fDrive, &fEnv }, 2);
    }

    r.removeFromTop (m);

    // ---- Hàng 2 (điều khiển): AMP ENV | MOD ENV | LFO 1 | LFO 2 ------------------
    auto row2 = r.removeFromTop (170);
    const int w4 = (row2.getWidth() - 3 * m) / 4;
    auto e1 = row2.removeFromLeft (w4); row2.removeFromLeft (m);
    auto e2 = row2.removeFromLeft (w4); row2.removeFromLeft (m);
    auto l1 = row2.removeFromLeft (w4); row2.removeFromLeft (m);
    auto l2 = row2;

    panels.push_back ({ "AMP ENV", e1 });
    panels.push_back ({ "MOD ENV", e2 });
    panels.push_back ({ "LFO 1", l1 });
    panels.push_back ({ "LFO 2", l2 });

    // ADSR xếp thành 1 hàng ngang
    for (Knob* k : std::initializer_list<Knob*> { &ampA, &ampD, &ampS, &ampR, &fltA, &fltD, &fltS, &fltR })
        k->slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 50, 14);

    auto envLayout = [] (juce::Rectangle<int> a, std::initializer_list<juce::Component*> k)
    {
        a.removeFromTop (30);
        placeGrid (a.reduced (6, 8), k, 4);
    };
    envLayout (e1, { &ampA, &ampD, &ampS, &ampR });
    envLayout (e2, { &fltA, &fltD, &fltS, &fltR });

    auto lfoLayout = [] (juce::Rectangle<int> a, Choice& shape, Choice& dest, Knob& rate, Knob& depth)
    {
        a.removeFromTop (26);
        a = a.reduced (6, 2);
        auto top = a.removeFromTop (38);
        shape.setBounds (top.removeFromLeft (top.getWidth() / 2));
        dest.setBounds (top);
        placeGrid (a, { &rate, &depth }, 2);
    };
    lfoLayout (l1, l1Shape, l1Dest, l1Rate, l1Depth);
    lfoLayout (l2, l2Shape, l2Dest, l2Rate, l2Depth);

    r.removeFromTop (m);

    // ---- Hàng 3 (hiệu ứng + tổng): FX | MASTER ----------------------------------
    auto row3 = r.removeFromTop (116);
    auto mArea = row3.removeFromRight (130);
    row3.removeFromRight (m);
    auto xArea = row3;

    panels.push_back ({ "FX", xArea });
    panels.push_back ({ "MASTER", mArea });

    {
        auto a = xArea; a.removeFromTop (24); a = a.reduced (8, 0);
        placeGrid (a.removeFromLeft (200), { &fxMix, &fxSize }, 2);
    }
    {
        auto a = mArea; a.removeFromTop (24); a = a.reduced (8, 0);
        master.setBounds (a);
    }

    repaint();
}
