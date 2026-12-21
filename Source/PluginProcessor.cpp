#include "PluginProcessor.h"
#include "PluginEditor.h"

VoxFXProcessor::VoxFXProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", createLayout())
{
}

juce::StringArray VoxFXProcessor::keyNames()
{
    return { "Cromatica", "Do / La m", "Do# / La# m", "Re / Si m", "Re# / Do m", "Mi / Do# m",
             "Fa / Re m", "Fa# / Re# m", "Sol / Mi m", "Sol# / Fa m", "La / Fa# m",
             "La# / Sol m", "Si / Sol# m" };
}

juce::AudioProcessorValueTreeState::ParameterLayout VoxFXProcessor::createLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;

    auto add = [&p] (const char* id, const char* name, float lo, float hi, float def, float step, float centre = 0.0f)
    {
        juce::NormalisableRange<float> range (lo, hi, step);
        if (centre > 0.0f)
            range.setSkewForCentre (centre);
        p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { id, 1 }, name, range, def));
    };

    add ("inGain",    "Input Gain",      -24.0f,   24.0f,   0.0f, 0.1f);
    add ("gate",      "Noise Gate",      -80.0f,    0.0f, -80.0f, 1.0f);
    add ("lowCut",    "Low Cut",          20.0f,  400.0f,  80.0f, 1.0f, 100.0f);
    add ("deess",     "De-esser",          0.0f,  100.0f,   0.0f, 1.0f);
    add ("comp",      "Compressor",        0.0f,  100.0f,   0.0f, 1.0f);
    add ("tuneAmt",   "Autotune Amount",   0.0f,  100.0f,   0.0f, 1.0f);
    add ("tuneSpeed", "Autotune Speed",    0.0f,  100.0f,  80.0f, 1.0f);
    add ("pitch",     "Pitch",           -12.0f,   12.0f,   0.0f, 0.1f);
    add ("formant",   "Formant",          -7.0f,    7.0f,   0.0f, 0.1f);
    add ("robotAmt",  "Robot Amount",      0.0f,  100.0f,   0.0f, 1.0f);
    add ("robotFreq", "Robot Freq",       20.0f,  400.0f,  70.0f, 1.0f, 100.0f);
    add ("drive",     "Drive",             0.0f,  100.0f,   0.0f, 1.0f);
    add ("chorus",    "Chorus",            0.0f,  100.0f,   0.0f, 1.0f);
    add ("doubler",   "Doubler",           0.0f,  100.0f,   0.0f, 1.0f);
    add ("delayTime", "Delay Time",       20.0f, 1000.0f, 250.0f, 1.0f, 250.0f);
    add ("delayFb",   "Delay Feedback",    0.0f,   90.0f,  35.0f, 1.0f);
    add ("delayMix",  "Delay Mix",         0.0f,  100.0f,   0.0f, 1.0f);
    add ("revSize",   "Reverb Size",       0.0f,  100.0f,  50.0f, 1.0f);
    add ("revMix",    "Reverb Mix",        0.0f,  100.0f,   0.0f, 1.0f);
    add ("mix",       "Dry/Wet",           0.0f,  100.0f, 100.0f, 1.0f);
    add ("outGain",   "Output Gain",     -24.0f,   24.0f,   0.0f, 0.1f);

    p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "tuneKey", 1 }, "Autotune Key", keyNames(), 0));
    p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "pitchMode", 1 }, "Pitch Engine",
                                                               juce::StringArray { "Alta calidad", "Baja latencia" }, 0));
    p.push_back (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "radio", 1 }, "Radio", false));
    p.push_back (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "bypass", 1 }, "Bypass", false));

    return { p.begin(), p.end() };
}

bool VoxFXProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto in  = layouts.getMainInputChannelSet();
    const auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo()
        && (in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo());
}

float VoxFXProcessor::nearestScaleNote (float midi, int keyIndex) const
{
    if (keyIndex <= 0)
        return std::round (midi);

    static constexpr bool major[12] = { true, false, true, false, true, true, false, true, false, true, false, true };
    const int root = keyIndex - 1;
    float best = std::round (midi), bestDist = 1.0e9f;

    for (int n = (int) std::floor (midi) - 3; n <= (int) std::floor (midi) + 4; ++n)
    {
        const int pc = ((n - root) % 12 + 12) % 12;
        const float dist = std::abs ((float) n - midi);
        if (major[pc] && dist < bestDist)
        {
            bestDist = dist;
            best = (float) n;
        }
    }
    return best;
}

void VoxFXProcessor::handleAsyncUpdate()
{
    setLatencySamples (pendingLatency.load());
}

void VoxFXProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sr = sampleRate;
    juce::dsp::ProcessSpec spec { sampleRate, (juce::uint32) samplesPerBlock, 2 };

    for (int ch = 0; ch < 2; ++ch)
    {
        psola[ch].prepare (sampleRate);
        shifters[ch].prepare (sampleRate);
        deEssers[ch].prepare (sampleRate);
        dblShift[ch].prepare (sampleRate);
        dblDelay[ch].prepare (sampleRate, 0.05);
        delays[ch].prepare (sampleRate);
        dryAlign[ch].prepare (psola[ch].getLatency());
    }
    robotPhase = 0.0f;

    detector.prepare (sampleRate);
    tuneCorrection = tuneTarget = 0.0f;
    detectedMidi = targetMidi = -1.0f;

    lastHighQuality = param ("pitchMode") < 0.5f;
    setLatencySamples (lastHighQuality ? psola[0].getLatency() : 0);

    lowCut.prepare (spec);
    lowCutFreq = -1.0f;

    gate.prepare (spec);
    gate.setRatio (8.0f);
    gate.setAttack (1.0f);
    gate.setRelease (120.0f);

    comp.prepare (spec);
    comp.setRatio (4.0f);
    comp.setAttack (5.0f);
    comp.setRelease (120.0f);

    radioHP.prepare (spec);
    radioLP.prepare (spec);
    *radioHP.state = *juce::dsp::IIR::Coefficients<float>::makeHighPass (sampleRate, 450.0f, 0.9f);
    *radioLP.state = *juce::dsp::IIR::Coefficients<float>::makeLowPass  (sampleRate, 3200.0f, 1.1f);

    chorus.prepare (spec);
    chorus.setRate (1.3f);
    chorus.setDepth (0.35f);
    chorus.setCentreDelay (8.0f);
    chorus.setFeedback (0.15f);
    chorus.setMix (0.0f);

    reverb.prepare (spec);
    reverb.reset();

    dry.setSize (2, samplesPerBlock);

    auto init = [sampleRate] (juce::SmoothedValue<float>& s, float value, double seconds = 0.05)
    {
        s.reset (sampleRate, seconds);
        s.setCurrentAndTargetValue (value);
    };

    const bool bypassed = param ("bypass") > 0.5f;
    init (inS,        juce::Decibels::decibelsToGain (param ("inGain")));
    init (outS,       juce::Decibels::decibelsToGain (param ("outGain")));
    init (semiS,      param ("pitch"));
    init (formantS,   param ("formant"));
    init (pitchMixS,  0.0f);
    init (robotS,     param ("robotAmt") * 0.01f);
    init (robotFreqS, param ("robotFreq"));
    init (driveS,     param ("drive") * 0.01f);
    init (doublerS,   param ("doubler") * 0.01f);
    init (delayTimeS, param ("delayTime") * 0.001f * (float) sampleRate, 0.3);
    init (delayFbS,   param ("delayFb") * 0.01f);
    init (delayMixS,  param ("delayMix") * 0.01f);
    init (mixS,       bypassed ? 0.0f : param ("mix") * 0.01f);
    init (makeupS,    juce::Decibels::decibelsToGain (param ("comp") * 0.15f));
}

void VoxFXProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();

    for (int ch = getTotalNumInputChannels(); ch < getTotalNumOutputChannels(); ++ch)
        buffer.clear (ch, 0, n);

    if (buffer.getNumChannels() < 2)
        return;

    // Microfono mono en entrada estereo: duplicar el canal izquierdo
    if (buffer.getMagnitude (1, 0, n) < 1.0e-6f)
        buffer.copyFrom (1, 0, buffer, 0, 0, n);

    dry.setSize (2, n, false, false, true);
    dry.copyFrom (0, 0, buffer, 0, 0, n);
    dry.copyFrom (1, 0, buffer, 1, 0, n);

    // ---- Objetivos de parametros ----
    const float semis       = param ("pitch");
    const float formantSemi = param ("formant");
    const float tuneAmt     = param ("tuneAmt") * 0.01f;
    const float speed       = param ("tuneSpeed") * 0.01f;
    const int   key         = (int) param ("tuneKey");
    const float compAmt     = param ("comp");
    const float deessAmt    = param ("deess") * 0.01f;
    const bool  bypassed    = param ("bypass") > 0.5f;
    const bool  highQuality = param ("pitchMode") < 0.5f;

    if (highQuality != lastHighQuality)
    {
        lastHighQuality = highQuality;
        pendingLatency = highQuality ? psola[0].getLatency() : 0;
        triggerAsyncUpdate();
    }
    const int dryDelay = highQuality ? psola[0].getLatency() : 0;

    const bool pitchActive = std::abs (semis) > 0.05f || tuneAmt > 0.001f
                          || (highQuality && std::abs (formantSemi) > 0.05f);

    inS.setTargetValue (juce::Decibels::decibelsToGain (param ("inGain")));
    outS.setTargetValue (juce::Decibels::decibelsToGain (param ("outGain")));
    semiS.setTargetValue (semis);
    formantS.setTargetValue (formantSemi);
    pitchMixS.setTargetValue (pitchActive ? 1.0f : 0.0f);
    robotS.setTargetValue (param ("robotAmt") * 0.01f);
    robotFreqS.setTargetValue (param ("robotFreq"));
    driveS.setTargetValue (param ("drive") * 0.01f);
    doublerS.setTargetValue (param ("doubler") * 0.01f);
    delayTimeS.setTargetValue (param ("delayTime") * 0.001f * (float) sr);
    delayFbS.setTargetValue (param ("delayFb") * 0.01f);
    delayMixS.setTargetValue (param ("delayMix") * 0.01f);
    mixS.setTargetValue (bypassed ? 0.0f : param ("mix") * 0.01f);
    makeupS.setTargetValue (juce::Decibels::decibelsToGain (compAmt * 0.15f));

    auto* L = buffer.getWritePointer (0);
    auto* R = buffer.getWritePointer (1);
    float* chans[2] = { L, R };

    juce::dsp::AudioBlock<float> block (buffer);
    juce::dsp::ProcessContextReplacing<float> ctx (block);

    // ---- Etapa 1: ganancia de entrada ----
    float peakIn = 0.0f;
    for (int i = 0; i < n; ++i)
    {
        const float g = inS.getNextValue();
        L[i] *= g;
        R[i] *= g;
        peakIn = juce::jmax (peakIn, std::abs (L[i]), std::abs (R[i]));
    }

    // ---- Etapa 2: low cut, gate, compresor ----
    const float lc = param ("lowCut");
    if (std::abs (lc - lowCutFreq) > 0.5f)
    {
        *lowCut.state = *juce::dsp::IIR::Coefficients<float>::makeHighPass (sr, lc, 0.707f);
        lowCutFreq = lc;
    }
    lowCut.process (ctx);

    const float gateDb = param ("gate");
    if (gateDb > -79.5f)
    {
        gate.setThreshold (gateDb);
        gate.process (ctx);
    }

    if (compAmt > 0.5f)
    {
        const float before = buffer.getRMSLevel (0, 0, n);
        comp.setThreshold (-compAmt * 0.4f);
        comp.process (ctx);
        const float after = buffer.getRMSLevel (0, 0, n);
        gainReductionDb.store (before > 1.0e-5f ? juce::Decibels::gainToDecibels (after / before) : 0.0f);
    }
    else
    {
        gainReductionDb.store (0.0f);
    }

    // ---- Etapa 3: de-esser, autotune + pitch/formantes, robot, drive, doblador ----
    const float tau  = 0.2f * (1.0f - speed) * (1.0f - speed) + 0.0008f;
    const float coef = std::exp (-1.0f / (tau * (float) sr));
    const float dblTimeL = 0.013f * (float) sr, dblTimeR = 0.021f * (float) sr;

    for (int i = 0; i < n; ++i)
    {
        const float makeup = makeupS.getNextValue();
        L[i] = deEssers[0].process (L[i] * makeup, deessAmt);
        R[i] = deEssers[1].process (R[i] * makeup, deessAmt);

        const float semi = semiS.getNextValue();
        const float fmt  = formantS.getNextValue();

        if (detector.push ((L[i] + R[i]) * 0.5f))
        {
            const float f = detector.getFrequency();
            if (f > 0.0f)
            {
                psola[0].setPeriod (sr / f);
                psola[1].setPeriod (sr / f);

                const float midi    = 69.0f + 12.0f * std::log2 (f / 440.0f);
                const float shifted = midi + semi;
                const float target  = nearestScaleNote (shifted, key);
                tuneTarget = juce::jlimit (-2.0f, 2.0f, target - shifted);
                detectedMidi.store (midi);
                targetMidi.store (target);
            }
            else
            {
                detectedMidi.store (-1.0f);
                targetMidi.store (-1.0f);
            }
        }

        tuneCorrection = tuneTarget + coef * (tuneCorrection - tuneTarget);

        const float ratio   = std::pow (2.0f, (semi + tuneAmt * tuneCorrection) / 12.0f);
        const float fRatio  = std::pow (2.0f, fmt / 12.0f);
        const float pMix    = pitchMixS.getNextValue();
        const float rAmt    = robotS.getNextValue();
        const float rFreq   = robotFreqS.getNextValue();
        const float drv     = driveS.getNextValue();
        const float dbl     = doublerS.getNextValue();

        robotPhase += juce::MathConstants<float>::twoPi * rFreq / (float) sr;
        if (robotPhase > juce::MathConstants<float>::twoPi)
            robotPhase -= juce::MathConstants<float>::twoPi;
        const float carrier = std::sin (robotPhase);

        for (int ch = 0; ch < 2; ++ch)
        {
            float x = chans[ch][i];

            if (highQuality)
            {
                const auto o = psola[ch].process (x, ratio, fRatio);
                x = o.dry + pMix * (o.wet - o.dry);
            }
            else
            {
                const float shifted = shifters[ch].process (x, ratio);
                x = x + pMix * (shifted - x);
            }

            if (rAmt > 0.0001f)
                x = x * (1.0f - rAmt) + (x * carrier * 1.6f) * rAmt;

            if (drv > 0.0001f)
            {
                const float k = 1.0f + drv * 25.0f;
                x = x * (1.0f - drv) + std::tanh (k * x) * 0.45f * drv;
            }

            chans[ch][i] = x;
        }

        // Doblador: dos copias levemente desafinadas y retrasadas, abiertas en estereo
        const float mono = 0.5f * (L[i] + R[i]);
        const float vL = dblDelay[0].process (dblShift[0].process (mono, 1.0065f), dblTimeL, 0.0f);
        const float vR = dblDelay[1].process (dblShift[1].process (mono, 0.9935f), dblTimeR, 0.0f);
        L[i] += vL * dbl * 0.7f;
        R[i] += vR * dbl * 0.7f;
    }

    // ---- Etapa 4: radio (pasabanda) ----
    if (param ("radio") > 0.5f)
    {
        radioHP.process (ctx);
        radioLP.process (ctx);
        buffer.applyGain (1.8f);
    }

    // ---- Etapa 5: chorus ----
    chorus.setMix (param ("chorus") * 0.01f * 0.6f);
    chorus.process (ctx);

    // ---- Etapa 6: delay ----
    for (int i = 0; i < n; ++i)
    {
        const float t  = delayTimeS.getNextValue();
        const float fb = delayFbS.getNextValue();
        const float dm = delayMixS.getNextValue();
        for (int ch = 0; ch < 2; ++ch)
        {
            const float x = chans[ch][i];
            const float y = delays[ch].process (x, t * (ch == 0 ? 1.0f : 1.07f), fb);
            chans[ch][i] = x + y * dm;
        }
    }

    // ---- Etapa 7: reverb ----
    const float revMix = param ("revMix") * 0.01f;
    juce::dsp::Reverb::Parameters rp;
    rp.roomSize   = param ("revSize") * 0.01f;
    rp.damping    = 0.45f;
    rp.wetLevel   = revMix * 0.8f;
    rp.dryLevel   = 1.0f - revMix * 0.5f;
    rp.width      = 1.0f;
    rp.freezeMode = 0.0f;
    reverb.setParameters (rp);
    if (revMix > 0.0001f)
        reverb.process (ctx);

    // ---- Etapa 8: dry/wet (+ bypass) alineado con la latencia, y limitador ----
    const float* dL = dry.getReadPointer (0);
    const float* dR = dry.getReadPointer (1);
    float peakOut = 0.0f;

    for (int i = 0; i < n; ++i)
    {
        const float m = mixS.getNextValue();
        const float g = outS.getNextValue();
        const float drL = dryAlign[0].process (dL[i], dryDelay);
        const float drR = dryAlign[1].process (dR[i], dryDelay);
        float l = (drL * (1.0f - m) + L[i] * m) * g;
        float r = (drR * (1.0f - m) + R[i] * m) * g;

        if (std::abs (l) > 0.9f) l = std::copysign (0.9f + 0.1f * std::tanh ((std::abs (l) - 0.9f) * 10.0f), l);
        if (std::abs (r) > 0.9f) r = std::copysign (0.9f + 0.1f * std::tanh ((std::abs (r) - 0.9f) * 10.0f), r);

        L[i] = l;
        R[i] = r;
        peakOut = juce::jmax (peakOut, std::abs (l), std::abs (r));
    }

    levelIn.store (peakIn);
    levelOut.store (peakOut);
}

juce::AudioProcessorEditor* VoxFXProcessor::createEditor()
{
    return new VoxFXEditor (*this);
}

void VoxFXProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void VoxFXProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new VoxFXProcessor();
}
