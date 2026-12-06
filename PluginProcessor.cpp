#include "PluginProcessor.h"
#include "PluginEditor.h"

using APVTS = juce::AudioProcessorValueTreeState;
using Range = juce::NormalisableRange<float>;

static std::unique_ptr<juce::AudioParameterFloat> mkFloat (const juce::String& id, const juce::String& name,
                                                            float lo, float hi, float def, float skewMid = 0.0f)
{
    Range r (lo, hi);
    if (skewMid > 0.0f) r.setSkewForCentre (skewMid);
    return std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { id, 1 }, name, r, def);
}

static std::unique_ptr<juce::AudioParameterInt> mkInt (const juce::String& id, const juce::String& name,
                                                        int lo, int hi, int def)
{
    return std::make_unique<juce::AudioParameterInt> (juce::ParameterID { id, 1 }, name, lo, hi, def);
}

static std::unique_ptr<juce::AudioParameterChoice> mkChoice (const juce::String& id, const juce::String& name,
                                                              const juce::StringArray& items, int def)
{
    return std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { id, 1 }, name, items, def);
}

APVTS::ParameterLayout FreeWaveProcessor::createLayout()
{
    APVTS::ParameterLayout l;

    for (const juce::String o : { "a", "b" })
    {
        const juce::String N = o.toUpperCase();
        l.add (mkFloat (o + "_wt",    "Osc " + N + " WT Pos", 0.0f, 1.0f, 0.0f));
        l.add (mkFloat (o + "_level", "Osc " + N + " Level",  0.0f, 1.0f, o == "a" ? 0.7f : 0.0f));
        l.add (mkInt   (o + "_oct",   "Osc " + N + " Octave", -3, 3, 0));
        l.add (mkInt   (o + "_semi",  "Osc " + N + " Semi",  -12, 12, 0));
        l.add (mkFloat (o + "_fine",  "Osc " + N + " Fine",  -100.0f, 100.0f, 0.0f));
        l.add (mkInt   (o + "_uni",   "Osc " + N + " Unison", 1, 7, 1));
        l.add (mkFloat (o + "_det",   "Osc " + N + " Detune", 0.0f, 1.0f, 0.25f));
    }

    l.add (mkFloat  ("sub_level",   "Sub Level",   0.0f, 1.0f, 0.0f));
    l.add (mkChoice ("sub_shape",   "Sub Shape",   { "Sine", "Square" }, 0));
    l.add (mkChoice ("sub_oct",     "Sub Octave",  { "-2", "-1", "0" }, 1));
    l.add (mkFloat  ("noise_level", "Noise Level", 0.0f, 1.0f, 0.0f));

    l.add (mkChoice ("f_type",   "Filter Type", { "Low-pass", "High-pass", "Band-pass" }, 0));
    l.add (mkFloat  ("f_cut",    "Cutoff",    20.0f, 20000.0f, 8000.0f, 1000.0f));
    l.add (mkFloat  ("f_res",    "Resonance", 0.0f, 1.0f, 0.2f));
    l.add (mkFloat  ("f_drive",  "Drive",     0.0f, 1.0f, 0.0f));
    l.add (mkFloat  ("f_env",    "Env Amount", -1.0f, 1.0f, 0.0f));

    for (const juce::String e : { "amp", "flt" })
    {
        const juce::String N = (e == "amp") ? "Amp " : "Filter ";
        const bool amp = (e == "amp");
        l.add (mkFloat (e + "_a", N + "Attack",  0.001f, 5.0f, 0.005f, 0.3f));
        l.add (mkFloat (e + "_d", N + "Decay",   0.001f, 5.0f, amp ? 0.2f : 0.3f, 0.5f));
        l.add (mkFloat (e + "_s", N + "Sustain", 0.0f, 1.0f, amp ? 0.8f : 0.4f));
        l.add (mkFloat (e + "_r", N + "Release", 0.001f, 8.0f, 0.25f, 0.6f));
    }

    for (const juce::String k : { "l1", "l2" })
    {
        const juce::String N = (k == "l1") ? "LFO 1 " : "LFO 2 ";
        l.add (mkFloat  (k + "_rate",  N + "Rate",  0.05f, 30.0f, 2.0f, 3.0f));
        l.add (mkFloat  (k + "_depth", N + "Depth", 0.0f, 1.0f, 0.0f));
        l.add (mkChoice (k + "_shape", N + "Shape", { "Sine", "Triangle", "Saw", "Square" }, 0));
        l.add (mkChoice (k + "_dest",  N + "Target", { "Off", "Pitch", "Cutoff", "WT A", "WT B", "Amp" }, 0));
    }

    l.add (mkFloat ("master",   "Master",      0.0f, 1.0f, 0.5f));
    l.add (mkFloat ("fx_mix",   "Reverb Mix",  0.0f, 1.0f, 0.0f));
    l.add (mkFloat ("fx_size",  "Reverb Size", 0.0f, 1.0f, 0.5f));

    return l;
}

FreeWaveProcessor::FreeWaveProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", createLayout())
{
}

bool FreeWaveProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void FreeWaveProcessor::prepareToPlay (double sampleRate, int)
{
    for (auto& v : voices) v.prepare (sampleRate);
    reverb.setSampleRate (sampleRate);
    reverb.reset();
}

void FreeWaveProcessor::updateParams()
{
    for (int o = 0; o < 2; ++o)
    {
        const char* p = (o == 0) ? "a_" : "b_";
        auto id = [&] (const char* s) { return juce::String (p) + s; };
        auto& d = params.osc[o];
        d.wt     = apvts.getRawParameterValue (id ("wt"))->load();
        d.level  = apvts.getRawParameterValue (id ("level"))->load();
        d.oct    = (int) apvts.getRawParameterValue (id ("oct"))->load();
        d.semi   = (int) apvts.getRawParameterValue (id ("semi"))->load();
        d.fine   = apvts.getRawParameterValue (id ("fine"))->load();
        d.uni    = (int) apvts.getRawParameterValue (id ("uni"))->load();
        d.detune = apvts.getRawParameterValue (id ("det"))->load();
    }

    params.subLevel   = raw ("sub_level");
    params.subShape   = (int) raw ("sub_shape");
    params.subOct     = (int) raw ("sub_oct") - 2;
    params.noiseLevel = raw ("noise_level");

    params.fType   = (int) raw ("f_type");
    params.cutoff  = raw ("f_cut");
    params.res     = raw ("f_res");
    params.drive   = raw ("f_drive");
    params.fEnvAmt = raw ("f_env");

    params.ampEnv = { raw ("amp_a"), raw ("amp_d"), raw ("amp_s"), raw ("amp_r") };
    params.fltEnv = { raw ("flt_a"), raw ("flt_d"), raw ("flt_s"), raw ("flt_r") };

    for (int k = 0; k < 2; ++k)
    {
        const char* p = (k == 0) ? "l1_" : "l2_";
        auto id = [&] (const char* s) { return juce::String (p) + s; };
        params.lfo[k].rate  = apvts.getRawParameterValue (id ("rate"))->load();
        params.lfo[k].depth = apvts.getRawParameterValue (id ("depth"))->load();
        params.lfo[k].shape = (int) apvts.getRawParameterValue (id ("shape"))->load();
        params.lfo[k].dest  = (int) apvts.getRawParameterValue (id ("dest"))->load();
    }

    params.master = raw ("master");

    const float size = raw ("fx_size"), mix = raw ("fx_mix");
    juce::Reverb::Parameters rp;
    rp.roomSize = size;
    rp.damping = 0.5f;
    rp.wetLevel = mix * 0.5f;
    rp.dryLevel = 1.0f - mix * 0.4f;
    rp.width = 1.0f;
    reverb.setParameters (rp);
}

void FreeWaveProcessor::handleMidi (const juce::MidiMessage& m)
{
    if (m.isNoteOn())
    {
        SynthVoice* target = nullptr;
        for (auto& v : voices)
            if (! v.isActive()) { target = &v; break; }
        if (target == nullptr)
        {
            target = &voices[0];
            for (auto& v : voices)
                if (v.age < target->age) target = &v;
        }
        target->noteOn (m.getNoteNumber(), m.getFloatVelocity(), params, ++ageCounter);
    }
    else if (m.isNoteOff())
    {
        for (auto& v : voices)
            if (v.isActive() && v.held && v.note == m.getNoteNumber())
            {
                if (sustainDown) v.pendingRelease = true;
                else v.noteOff();
            }
    }
    else if (m.isPitchWheel())
    {
        params.pitchBend = ((float) m.getPitchWheelValue() - 8192.0f) / 8192.0f * 2.0f;
    }
    else if (m.isController() && m.getControllerNumber() == 64)
    {
        sustainDown = m.getControllerValue() >= 64;
        if (! sustainDown)
            for (auto& v : voices)
                if (v.isActive() && v.pendingRelease) { v.pendingRelease = false; v.noteOff(); }
    }
    else if (m.isAllNotesOff() || m.isAllSoundOff())
    {
        for (auto& v : voices) if (v.isActive()) v.noteOff();
    }
}

void FreeWaveProcessor::renderVoices (juce::AudioBuffer<float>& buf, int start, int num)
{
    if (num <= 0) return;
    float* L = buf.getWritePointer (0) + start;
    float* R = buf.getWritePointer (1) + start;
    for (auto& v : voices)
        if (v.isActive())
            v.render (L, R, num, params, bank);
}

void FreeWaveProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();
    updateParams();

    int pos = 0;
    for (const auto meta : midi)
    {
        const int evPos = juce::jlimit (pos, buffer.getNumSamples(), meta.samplePosition);
        renderVoices (buffer, pos, evPos - pos);
        handleMidi (meta.getMessage());
        pos = evPos;
    }
    renderVoices (buffer, pos, buffer.getNumSamples() - pos);

    reverb.processStereo (buffer.getWritePointer (0), buffer.getWritePointer (1), buffer.getNumSamples());

    // chống vọt mức: giới hạn mềm cuối chuỗi
    for (int ch = 0; ch < 2; ++ch)
    {
        float* d = buffer.getWritePointer (ch);
        for (int i = 0; i < buffer.getNumSamples(); ++i)
            d[i] = std::tanh (d[i]);
    }
}

juce::AudioProcessorEditor* FreeWaveProcessor::createEditor() { return new FreeWaveEditor (*this); }

void FreeWaveProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void FreeWaveProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new FreeWaveProcessor(); }
