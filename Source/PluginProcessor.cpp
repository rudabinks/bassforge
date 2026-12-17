#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace bf;

BassForgeProcessor::BassForgeProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", createLayout())
{
    WavetableBank::get(); // build tables up-front
    monoStack.reserve (128);
    monoVel.reserve (128);
}

bool BassForgeProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void BassForgeProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    for (auto& v : voices) v.prepare (sampleRate);
    ott.prepare (sampleRate, samplesPerBlock);
    reverb.setSampleRate (sampleRate);
    reverb.reset();
    monoStack.clear(); monoVel.clear();
    sp.sampleRate = (float) sampleRate;
}

void BassForgeProcessor::updateParams (int numSamples)
{
    const float sr = (float) getSampleRate();
    sp.sampleRate = sr;
    const char* pre[2] { "a", "b" };
    for (int o = 0; o < 2; ++o)
    {
        juce::String p (pre[o]);
        sp.wave[o] = pv (p + "Wave");
        sp.warpMode[o] = pi (p + "WarpMode");
        sp.warpAmt[o] = pv (p + "Warp");
        sp.pitchOff[o] = 12.f * pv (p + "Oct") + pv (p + "Semi") + pv (p + "Fine") / 100.f;
        sp.unison[o] = juce::jlimit (1, Voice::maxUnison, pi (p + "Unison"));
        sp.detune[o] = pv (p + "Detune");
        sp.level[o] = pv (p + "Level");
    }
    sp.subLevel = pv ("subLevel"); sp.subOct = pi ("subOct"); sp.subShape = pi ("subShape");
    sp.noise = pv ("noise"); sp.fm = pv ("fm");
    sp.fType = pi ("fType"); sp.cutoff = pv ("cutoff"); sp.reso = pv ("reso");
    sp.fDrive = pv ("fDrive"); sp.keyTrack = pv ("keyTrack"); sp.vowel = pv ("vowel");
    sp.dType = pi ("dType"); sp.drive = pv ("drive"); sp.dMix = pv ("dMix"); sp.distPost = pv ("distPost") > 0.5f;
    sp.ampEnv = { pv ("aA"), pv ("aD"), pv ("aS"), pv ("aR") };
    sp.modEnv = { pv ("mA"), pv ("mD"), pv ("mS"), pv ("mR") };
    sp.velSens = pv ("velSens");
    sp.mode = pi ("mode");
    sp.glide = pv ("glide");
    sp.bendRange = pv ("bend");
    for (int m = 0; m < 4; ++m) sp.macro[m] = pv ("macro" + juce::String (m + 1));
    sp.modWheel = modWheel; sp.pitchBend = pitchBend;
    for (int s = 0; s < numSlots; ++s)
    {
        sp.mSrc[s] = pi (slotId (s, "Src"));
        sp.mDst[s] = pi (slotId (s, "Dst"));
        sp.mAmt[s] = pv (slotId (s, "Amt"));
    }

    // Tempo / transport for synced LFOs
    double bpm = 140.0, ppq = 0.0;
    bool playing = false, havePpq = false;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            if (auto b = pos->getBpm()) bpm = *b;
            playing = pos->getIsPlaying();
            if (auto q = pos->getPpqPosition()) { ppq = *q; havePpq = true; }
        }

    for (int i = 0; i < 2; ++i)
    {
        juce::String p = "l" + juce::String (i + 1);
        sp.lfoShape[i] = pi (p + "Shape");
        sp.lfoRetrig[i] = pv (p + "Retrig") > 0.5f;
        const bool sync = pv (p + "Sync") > 0.5f;
        const float beats = divBeats[juce::jlimit (0, divNames.size() - 1, pi (p + "Div"))];
        const double hz = sync ? bpm / 60.0 / beats : (double) pv (p + "Rate");
        sp.lfoHz[i] = (float) hz;
        sp.lfoGlobalInc[i] = hz / sr;
        if (sync && playing && havePpq)
        {
            sp.lfoGlobalPhase[i] = ppq / beats;
            freeLfoPhase[i] = sp.lfoGlobalPhase[i];
        }
        else
        {
            sp.lfoGlobalPhase[i] = freeLfoPhase[i];
            freeLfoPhase[i] += hz / sr * numSamples;
            freeLfoPhase[i] -= std::floor (freeLfoPhase[i]);
        }
    }
}

void BassForgeProcessor::noteOn (int note, float vel)
{
    if (sp.mode == vPoly)
    {
        const int maxV = juce::jlimit (1, maxVoices, pi ("voices"));
        Voice* target = nullptr;
        for (int i = 0; i < maxV; ++i) if (voices[(size_t) i].isActive() && voices[(size_t) i].note == note) { target = &voices[(size_t) i]; break; }
        if (! target) for (int i = 0; i < maxV; ++i) if (! voices[(size_t) i].isActive()) { target = &voices[(size_t) i]; break; }
        if (! target)
        {   // steal: prefer released voices, then oldest
            for (int i = 0; i < maxV; ++i)
            {
                auto& v = voices[(size_t) i];
                if (! target || (! v.held && target->held) || (v.held == target->held && v.age < target->age)) target = &v;
            }
        }
        target->noteOn (note, vel, true, sp.glide > 0.0005f ? lastNote : -1.f, sp);
    }
    else
    {
        auto& v = voices[0];
        const bool legatoHeld = ! monoStack.empty() && v.isActive();
        monoStack.push_back (note); monoVel.push_back (vel);
        const bool retrig = (sp.mode == vMono) || ! legatoHeld;
        if (v.isActive() && ! retrig) v.setTarget (note);
        else v.noteOn (note, vel, true, sp.glide > 0.0005f ? lastNote : -1.f, sp);
    }
    lastNote = (float) note;
}

void BassForgeProcessor::noteOff (int note)
{
    if (sp.mode == vPoly)
    {
        for (auto& v : voices) if (v.isActive() && v.held && v.note == note) v.noteOff();
        return;
    }
    for (int i = (int) monoStack.size() - 1; i >= 0; --i)
        if (monoStack[(size_t) i] == note) { monoStack.erase (monoStack.begin() + i); monoVel.erase (monoVel.begin() + i); }
    auto& v = voices[0];
    if (monoStack.empty()) { if (v.held) v.noteOff(); }
    else if (v.note == note || ! v.held)
    {
        v.setTarget (monoStack.back());
        lastNote = (float) monoStack.back();
    }
}

void BassForgeProcessor::handleMidi (const juce::MidiMessage& m)
{
    if (m.isNoteOn()) noteOn (m.getNoteNumber(), m.getFloatVelocity());
    else if (m.isNoteOff()) noteOff (m.getNoteNumber());
    else if (m.isPitchWheel()) { pitchBend = (float) (m.getPitchWheelValue() - 8192) / 8192.f; sp.pitchBend = pitchBend; }
    else if (m.isController() && m.getControllerNumber() == 1) { modWheel = m.getControllerValue() / 127.f; sp.modWheel = modWheel; }
    else if (m.isAllNotesOff() || m.isAllSoundOff())
    {
        for (auto& v : voices) v.reset();
        monoStack.clear(); monoVel.clear();
    }
}

void BassForgeProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int numSamples = buffer.getNumSamples();
    buffer.clear();
    keyboardState.processNextMidiBuffer (midi, 0, numSamples, true);

    const int prevMode = sp.mode;
    updateParams (numSamples);
    if (prevMode != sp.mode) { for (auto& v : voices) if (v.isActive()) v.noteOff(); monoStack.clear(); monoVel.clear(); }

    float* L = buffer.getWritePointer (0);
    float* R = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : L;

    int pos = 0;
    auto renderTo = [&] (int end)
    {
        if (end > pos)
            for (auto& v : voices) v.render (L, R, pos, end - pos, sp);
        pos = end;
    };
    for (const auto meta : midi)
    {
        renderTo (juce::jlimit (0, numSamples, meta.samplePosition));
        handleMidi (meta.getMessage());
    }
    renderTo (numSamples);

    // Global FX
    ott.process (L, R, numSamples, pv ("ott"));

    const float revMix = pv ("revMix");
    if (revMix > 0.001f)
    {
        juce::Reverb::Parameters rp;
        rp.roomSize = 0.3f + 0.69f * pv ("revSize");
        rp.damping = 0.5f; rp.width = 1.f;
        rp.wetLevel = revMix * 0.6f; rp.dryLevel = 1.f - revMix * 0.4f;
        reverb.setParameters (rp);
        reverb.processStereo (L, R, numSamples);
    }

    const float gain = juce::Decibels::decibelsToGain (pv ("master"));
    const bool clip = pv ("clip") > 0.5f;
    float peak = 0.f;
    for (int i = 0; i < numSamples; ++i)
    {
        float l = dc[0].process (L[i]) * gain, r = dc[1].process (R[i]) * gain;
        if (clip) { l = softClip (l); r = softClip (r); }
        if (! std::isfinite (l)) l = 0.f;
        if (! std::isfinite (r)) r = 0.f;
        L[i] = l; if (R != L) R[i] = r;
        peak = std::max (peak, std::max (std::abs (l), std::abs (r)));
    }
    outputLevel.store (std::max (peak, outputLevel.load() * 0.85f));
}

// ---------------- Presets / state ----------------
void BassForgeProcessor::setParam (const juce::String& id, float realValue)
{
    if (auto* p = apvts.getParameter (id))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->convertTo0to1 (realValue));
        p->endChangeGesture();
    }
}

void BassForgeProcessor::setCurrentProgram (int index)
{
    const auto& presets = factoryPresets();
    if (index < 0 || index >= (int) presets.size()) return;
    currentProgram = index;
    for (auto* p : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (p))
            if (! rp->getParameterID().startsWith ("macro") && rp->getParameterID() != "master")
                rp->setValueNotifyingHost (rp->getDefaultValue());
    for (auto& [id, v] : presets[(size_t) index].values)
        setParam (id, v);
}

const juce::String BassForgeProcessor::getProgramName (int index)
{
    const auto& presets = factoryPresets();
    return juce::isPositiveAndBelow (index, (int) presets.size()) ? juce::String (presets[(size_t) index].name) : juce::String();
}

void BassForgeProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("program", currentProgram, nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, destData);
}

void BassForgeProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto vt = juce::ValueTree::fromXml (*xml);
            currentProgram = vt.getProperty ("program", 0);
            apvts.replaceState (vt);
        }
}

// ---------------- Variation tools ----------------
void BassForgeProcessor::randomize()
{
    juce::Random r;
    auto pick = [&r] (std::initializer_list<int> l) { return (float) *(l.begin() + r.nextInt ((int) l.size())); };
    auto rng = [&r] (float lo, float hi) { return lo + r.nextFloat() * (hi - lo); };
    auto chance = [&r] (float p) { return r.nextFloat() < p; };

    setParam ("aWave", chance (0.6f) ? (float) r.nextInt (8) : rng (0.f, 7.f));
    setParam ("aWarpMode", (float) r.nextInt (warpNames.size()));
    setParam ("aWarp", rng (0.f, 0.6f));
    setParam ("aOct", 0.f); setParam ("aSemi", 0.f); setParam ("aFine", rng (-10.f, 10.f));
    setParam ("aUnison", chance (0.3f) ? (float) (2 + r.nextInt (6)) : 1.f);
    setParam ("aDetune", rng (0.1f, 0.5f));
    setParam ("aLevel", rng (0.6f, 0.9f));

    const bool useB = chance (0.65f);
    setParam ("bWave", (float) r.nextInt (8));
    setParam ("bWarpMode", (float) r.nextInt (warpNames.size()));
    setParam ("bWarp", rng (0.f, 0.5f));
    setParam ("bOct", pick ({ -1, 0, 0, 1 }));
    setParam ("bSemi", pick ({ 0, 0, 0, 7, -5, 12 }));
    setParam ("bFine", rng (-15.f, 15.f));
    setParam ("bUnison", chance (0.25f) ? (float) (2 + r.nextInt (6)) : 1.f);
    setParam ("bLevel", useB ? rng (0.2f, 0.6f) : 0.f);

    setParam ("fm", chance (0.4f) ? rng (0.05f, 0.5f) : 0.f);
    setParam ("subLevel", rng (0.45f, 0.7f));
    setParam ("subOct", 0.f);
    setParam ("subShape", pick ({ 0, 0, 0, 2 }));
    setParam ("noise", chance (0.15f) ? rng (0.f, 0.15f) : 0.f);

    const int ft = (int) pick ({ fLP24, fLP24, fLP12, fBP, fFormant, fFormant, fCombP, fCombM, fNotch });
    setParam ("fType", (float) ft);
    setParam ("cutoff", std::exp (rng (std::log (150.f), std::log (4000.f))));
    setParam ("reso", rng (0.15f, 0.7f));
    setParam ("fDrive", chance (0.4f) ? rng (0.f, 0.5f) : 0.f);
    setParam ("vowel", rng (0.f, 4.f));

    setParam ("dType", pick ({ xSoft, xHard, xFold, xTube, xTube, xCrush, xDown, xRect }));
    setParam ("drive", rng (0.2f, 0.6f));
    setParam ("dMix", rng (0.6f, 1.f));
    setParam ("distPost", chance (0.5f) ? 1.f : 0.f);

    const std::initializer_list<int> divs { d1_4, d1_8, d1_8, d1_8T, d1_8T, d1_16, d1_16, d1_16T, d1_2, d1_8D, d1_4T };
    for (int i = 1; i <= 2; ++i)
    {
        juce::String p = "l" + juce::String (i);
        setParam (p + "Shape", (float) r.nextInt (lfoShapeNames.size()));
        setParam (p + "Sync", 1.f);
        setParam (p + "Div", pick (divs));
        setParam (p + "Retrig", 1.f);
    }
    setParam ("mD", rng (0.1f, 0.8f));
    setParam ("mS", chance (0.3f) ? rng (0.f, 0.5f) : 0.f);

    // Mod slots 1-4 (5-8 stay on macros)
    const std::initializer_list<int> dsts { tCutoff, tCutoff, tAWave, tAWarp, tBWave, tBWarp, tFM, tVowel, tDrive, tReso, tVolume, tAPitch };
    const int numMods = 2 + r.nextInt (3);
    for (int s = 0; s < 4; ++s)
    {
        if (s < numMods)
        {
            const int src = (int) pick ({ sLfo1, sLfo1, sLfo2, sLfo2, sModEnv });
            int dst = (int) pick (dsts);
            if (ft != fFormant && dst == tVowel) dst = tCutoff;
            float amt = rng (0.15f, 0.6f) * (chance (0.25f) ? -1.f : 1.f);
            if (dst == tAPitch) amt *= 0.25f;
            if (dst == tVolume) amt = -rng (0.5f, 1.f);
            setParam (slotId (s, "Src"), (float) src);
            setParam (slotId (s, "Dst"), (float) dst);
            setParam (slotId (s, "Amt"), amt);
        }
        else
        {
            setParam (slotId (s, "Src"), 0.f);
            setParam (slotId (s, "Dst"), 0.f);
            setParam (slotId (s, "Amt"), 0.f);
        }
    }
    setParam ("ott", rng (0.2f, 0.7f));
}

void BassForgeProcessor::mutate (float amount)
{
    juce::Random r;
    static const juce::StringArray skip { "master", "voices", "mode", "bend", "glide", "clip", "macro1", "macro2", "macro3",
                                          "macro4", "aOct", "bOct", "aSemi", "bSemi", "subOct", "l1Sync", "l2Sync",
                                          "aA", "aR", "revMix", "revSize", "velSens", "aS" };
    for (auto* p : getParameters())
    {
        auto* rp = dynamic_cast<juce::RangedAudioParameter*> (p);
        if (rp == nullptr || skip.contains (rp->getParameterID())) continue;
        const auto id = rp->getParameterID();
        const bool isSlotSrcDst = id.startsWith ("m") && (id.endsWith ("Src") || id.endsWith ("Dst"));
        if (isSlotSrcDst) continue;

        rp->beginChangeGesture();
        if (dynamic_cast<juce::AudioParameterChoice*> (rp) || dynamic_cast<juce::AudioParameterBool*> (rp))
        {
            if (r.nextFloat() < amount * 0.6f)
                rp->setValueNotifyingHost (r.nextFloat());
        }
        else
        {
            const float v = juce::jlimit (0.f, 1.f, rp->getValue() + (r.nextFloat() * 2.f - 1.f) * amount);
            rp->setValueNotifyingHost (v);
        }
        rp->endChangeGesture();
    }
}

juce::AudioProcessorEditor* BassForgeProcessor::createEditor() { return new BassForgeEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new BassForgeProcessor(); }
