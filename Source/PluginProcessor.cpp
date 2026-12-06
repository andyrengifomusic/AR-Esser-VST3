#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
void addLayerParams(std::vector<std::unique_ptr<juce::RangedAudioParameter>>& params,
                    const juce::String& prefix,
                    bool isSib)
{
    auto addFloat = [&](const juce::String& id, const juce::String& name,
                        float minV, float maxV, float step, float defV, float skew = 1.0f)
    {
        juce::NormalisableRange<float> range(minV, maxV, step);
        if (skew != 1.0f)
            range.setSkewForCentre(std::sqrt(minV * maxV));
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{ prefix + id, 1 }, name, range, defV));
    };

    auto addBool = [&](const juce::String& id, const juce::String& name, bool defV)
    {
        params.push_back(std::make_unique<juce::AudioParameterBool>(
            juce::ParameterID{ prefix + id, 1 }, name, defV));
    };

    const juce::String tag = isSib ? "Sib " : "Body ";

    addFloat("gain", tag + "Gain", -48.0f, 12.0f, 0.1f, isSib ? -6.0f : 0.0f);
    addBool("solo", tag + "Solo", false);
    addBool("mute", tag + "Mute", false);
    addFloat("pan", tag + "Pan", -100.0f, 100.0f, 1.0f, 0.0f);
    addFloat("width", tag + "Width", 0.0f, 200.0f, 1.0f, 100.0f);

    // EQ
    addBool("eq_on", tag + "EQ On", false);
    addFloat("eq_low", tag + "EQ Low", -12.0f, 12.0f, 0.1f, 0.0f);
    addFloat("eq_midFreq", tag + "EQ Mid Freq", 300.0f, 12000.0f, 10.0f, isSib ? 6500.0f : 1200.0f, 0.5f);
    addFloat("eq_midGain", tag + "EQ Mid Gain", -12.0f, 12.0f, 0.1f, 0.0f);
    addFloat("eq_high", tag + "EQ High", -12.0f, 12.0f, 0.1f, 0.0f);
    addFloat("eq_tilt", tag + "EQ Tilt", -6.0f, 6.0f, 0.1f, 0.0f);

    // De-Harsh
    addBool("dh_on", tag + "DeHarsh On", false);
    addFloat("dh_freq", tag + "DeHarsh Freq", 2000.0f, 14000.0f, 10.0f, isSib ? 7200.0f : 3800.0f, 0.5f);
    addFloat("dh_depth", tag + "DeHarsh Depth", 0.0f, 100.0f, 1.0f, 45.0f);
    addFloat("dh_q", tag + "DeHarsh Q", 0.5f, 8.0f, 0.1f, 2.2f);

    // Compressor
    addBool("comp_on", tag + "Comp On", false);
    addFloat("comp_thresh", tag + "Comp Thresh", -48.0f, 0.0f, 0.1f, isSib ? -22.0addFloat("comp_ratio", tag + "Comp Ratio", 1.0f, 20.0f, 0.1f, isSib ? 4.0f : 3.0f);
    addFloat("comp_att", tag + "Comp Attack", 0.5f, 80.0f, 0.1f, isSib ? 1.5f : 12.0f);
    addFloat("comp_rel", tag + "Comp Release", 10.0f, 450.0f, 1.0f, isSib ? 45.0f : 120.0f);
    addFloat("comp_makeup", tag + "Comp Makeup", -6.0f, 18.0f, 0.1f, 0.0f);

    // Saturation
    addBool("sat_on", tag + "Sat On", false);
    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{ prefix + "sat_mode", 1 },
        tag + "Sat Mode",
        juce::StringArray{ "TUBE", "TAPE", "CRISP" },
        isSib ? 1 : 0));
    addFloat("sat_drive", tag + "Sat Drive", 0.0f, 100.0f, 1.0f, isSib ? 25.0f : 20.0f);
    addFloat("sat_tone", tag + "Sat Tone", -100.0f, 100.0f, 1.0f, isSib ? -20.0f : 10.0f);
    addFloat("sat_mix", tag + "Sat Mix", 0.0f, 100.0f, 1.0f, 100.0f);

    // Chorus
    addBool("cho_on", tag + "Chorus On", false);
    addFloat("cho_rate", tag + "Chorus Rate", 0.1f, 6.0f, 0.05f, 1.2f);
    addFloat("cho_depth", tag + "Chorus Depth", 0.0f, 100.0f, 1.0f, 35.0f);
    addFloat("cho_mix", tag + "Chorus Mix", 0.0f, 100.0f, 1.0f, 30.0f);

    // Delay
    addBool("dly_on", tag + "Delay On", false);
    addFloat("dly_time", tag + "Delay Time", 20.0f, 900.0f, 1.0f, 240.0f);
    addFloat("dly_fb", tag + "Delay Feedback", 0.0f, 85.0f, 1.0f, 32.0f);
    addFloat("dly_hicut", tag + "Delay HiCut", 800.0f, 16000.0f, 10.0f, 6000.0f, 0.5f);
    addBool("dly_pp", tag + "Delay PingPong", true);
    addFloat("dly_mix", tag + "Delay Mix", 0.0f, 100.0f, 1.0f, 25.0f);

    // Reverb
    addBool("rev_on", tag + "Reverb On", false);
    addFloat("rev_size", tag + "Reverb Size", 0.0f, 100.0f, 1.0f, 55.0f);
    addFloat("rev_damp", tag + "Reverb Damp", 0.0f, 100.0f, 1.0f, 45.0f);
    addFloat("rev_predly", tag + "Reverb PreDelay", 0.0f, 120.0f, 1.0f, 18.0f);
    addFloat("rev_mix", tag + "Reverb Mix", 0.0f, 100.0f, 1.0f, 28.0f);

    // Pitch
    addBool("pit_on", tag + "Pitch On", false);
    addFloat("pit_semi", tag + "Pitch Semitones", -12.0f, 12.0f, 1.0f, 0.0f);
    addFloat("pit_cents", tag + "Pitch Cents", -50.0f, 50.0f, 1.0f, 0.0f);
    addFloat("pit_mix", tag + "Pitch Mix", 0.0f, 100.0f, 1.0f, 50.0f);
}
} // namespace

juce::AudioProcessorValueTreeState::ParameterLayout AREsserAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ "bypass", 1 }, "Bypass", false));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "inputGain", 1 }, "Input Gain",
        juce::NormalisableRange<float>(-18.0f, 18.0f, 0.1f), 0.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "outputGain", 1 }, "Output Gain",
        juce::NormalisableRange<float>(-48.0f, 12.0f, 0.1f), 0.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "mix", 1 }, "Mix",
        juce::NormalisableRange<float>(0.0f, 100.0f, 1.0f), 100.0f));
    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ "limiter", 1 }, "Limiter", true));
    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{ "listenMode", 1 }, "Listen Mode",
        juce::StringArray{ "MIX", "SIB", "BODY", "DELTA" }, 0));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "threshold", 1 }, "Threshold",
        juce::NormalisableRange<float>(-60.0f, 0.0f, 0.1f), -32.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "sensitivity", 1 }, "Sensitivity",
        juce::NormalisableRange<float>(0.0f, 100.0f, 1.0f), 68.0f));

    juce::NormalisableRange<float> minFreqRange(1200.0f, 10000.0f, 10.0f);
    minFreqRange.setSkewForCentre(std::sqrt(1200.0f * 10000.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "minFreq", 1 }, "Min Freq", minFreqRange, 3200.0f));

    juce::NormalisableRange<float> maxFreqRange(4000.0f, 19500.0f, 10.0f);
    maxFreqRange.setSkewForCentre(std::sqrt(4000.0f * 19500.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "maxFreq", 1 }, "Max Freq", maxFreqRange, 14500.0f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "smoothMs", 1 }, "Smooth",
        juce::NormalisableRange<float>(1.0f, 50.0f, 0.5f), 12.0f));
    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ "adaptive", 1 }, "Adaptive", true));

    addLayerParams(params, "sib_", true);
    addLayerParams(params, "body_", false);

    return { params.begin(), params.end() };
}

AREsser: AudioProcessor(BusesProperties()
                         .withInput("Input", juce::AudioChannelSet::stereo(), true)
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "PARAMETERS", createParameterLayout())
{
    initDefaultOrders();
    slotAState = captureSlotTree();
    slotBState = captureSlotTree();
}

void AREsserAudioProcessor::initDefaultOrders()
{
    const std::array<int, 8> defOrder = {
        LayerDSP::Eq, LayerDSP::DeHarsh, LayerDSP::Comp, LayerDSP::Sat,
        LayerDSP::Chorus, LayerDSP::Delay, LayerDSP::Reverb, LayerDSP::Pitch
    };
    for (int i = 0; i < 8; ++i)
    {
        sibOrder[i].store(defOrder[i], std::memory_order_relaxed);
        bodyOrder[i].store(defOrder[i], std::memory_order_relaxed);
    }
}

void AREsserAudioProcessor::moveFxModule(bool isSibilance, int modId, int delta)
{
    auto& arr = isSibilance ? sibOrder : bodyOrder;
    int idx = -1;
    for (int i = 0; i < 8; ++i)
    {
        if (arr[i].load(std::memory_order_relaxed) == modId)
        {
            idx = i;
            break;
        }
    }
    if (idx < 0) return;
    const int target = idx + delta;
    if (target < 0 || target >= 8) return;
    const int other = arr[target].load(std::memory_order_relaxed);
    arr[target].store(modId, std::memory_order_relaxed);
    arr[idx].store(other, std::memory_order_relaxed);
}

void AREsserAudioProcessor::prepareToPlay(double sampleRate, int /*samplesPerBlock*/)
{
    sr = sampleRate > 1000.0 ? sampleRate : 44100.0;
    currentSampleRate.store(sr, std::memory_order_relaxed);

    hpMin1.reset(); hpMin2.reset(); lpMin1.reset(); lpMin2.reset();
    lpMax1.reset(); lpMax2.reset(); hpMax1.reset(); hpMax2.reset();
    bodyLpRef.reset();
    lastMinFreq = -1.0f;
    lastMaxFreq = -1.0f;
    hfEnv = lfEnv = maskSmooth = zcrSmooth = 0.0f;
    prevSignL = 1;

    sibDsp.prepare(sr);
    bodyDsp.prepare(sr);

    waveSampleAccum = 0;
    waveAccIn = waveAccBody = waveAccSib = waveAccRawSib = 0.0f;
    std::fill(specInRing.begin(), specInRing.end(), 0.0f);
    std::fill(specSibRing.begin(), specSibRing.end(), 0.0f);
    std::fill(specBodyRing.begin(), specBodyRing.end(), 0.0f);
    specWriteIdx.store(0, std::memory_order_relaxed);
}

void AREsserAudioProcessor::releaseResources()
{
    sibDsp.reset();
    bodyDsp.reset();
}

bool AREsserAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto& mainIn = layouts.getMainInputChannelSet();
    const auto& mainOut = layouts.getMainOutputChannelSet();

    if (mainOut != juce::AudioChannelSet::mono() && mainOut != juce::AudioChannelSet::stereo())
        return false;

    if (mainIn != juce::AudioChannelSet::mono() && mainIn != juce::AudioChannelSet::stereo())
        return false;

    if (mainIn == juce::AudioChannelSet::stereo() && mainOut == juce::AudioChannelSet::mono())
        return false;

    return true;
}

void AREsserAudioProcessor::loadLayerFxFromAPVTS(const juce::String& prefix, LayerFxParams& out) const
{
    auto getF = [&](const juce::String& id) { return apvts.getRawParameterValue(prefix + id)->load(); };
    auto getB = [&](const juce::String& id) { return apvts.getRawParameterValue(prefix + id)->load() >= 0.5f; };

    out.eqOn = getB("eq_on");
    out.eqLow = getF("eq_low");
    out.eqMidFreq = getF("eq_midFreq");
    out.eqMidGain = getF("eq_midGain");
    out.eqHigh = getF("eq_high");
    out.eqTilt = getF("eq_tilt");

    out.dhOn = getB("dh_on");
    out.dhFreq = getF("dh_freq");
    out.dhDepth = getF("dh_depth");
    out.dhQ = getF("dh_q");

    out.compOn = getB("comp_on");
    out.compThresh = getF("comp_thresh");
    out.compRatio = getF("comp_ratio");
    out.compAttMs = getF("comp_att");
    out.compRelMs = getF("comp_rel");
    out.compMakeup = getF("comp_makeup");

    out.satOn = getB("sat_on");
    out.satMode = static_cast<int>(std::round(getF("sat_mode")));
    out.satDrive = getF("sat_drive");
    out.satTone = getF("sat_tone");
    out.satMix = getF("sat_mix");

    out.choOn = getB("cho_on");
    out.choRate = getF("cho_rate");
    out.choDepth = getF("cho_depth");
    out.choMix = getF("cho_mix");

    out.dlyOn = getB("dly_on");
    out.dlyTimeMs = getF("dly_time");
    out.dlyFb = getF("dly_fb");
    out.dlyHiCut = getF("dly_hicut");
    out.dlyPingPong = getB("dly_pp");
    out.dlyMix = getF("dly_mix");

    out.revOn = getB("rev_on");
    out.revSize = getF("rev_size");
    out.revDamp = getF("rev_damp");
    out.revPreDelayMs = getF("rev_predly");
    out.revMix = getF("rev_mix");

    out.pitOn = getB("pit_on");
    out.pitSemi = getF("pit_semi");
    out.pitCents = getF("pit_cents");
    out.pitMix = getF("pit_mix");
}

void AREsserAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& /*midiMessages*/)
{
    juce::ScopedNoDenormals noDenormals;

    const int numSamples = buffer.getNumSamples();
    const int numInCh = getTotalNumInputChannels();
    const int numOutCh = getTotalNumOutputChannels();
    if (numSamples <= 0 || numInCh <= 0 || numOutCh <= 0)
        return;

    for (int ch = numInCh; ch < numOutCh; ++ch)
        buffer.clear(ch, 0, numSamples);

    const bool bypass = apvts.getRawParameterValue("bypass")->load() >= 0.5f;
    const float inputGainDb = apvts.getRawParameterValue("inputGain")->load();
    const float outputGainDb = apvts.getRawParameterValue("outputGain")->load();
    const float wetMix = apvts.getRawParameterValue("mix")->load() * 0.01f;
    const bool limiterOn = apvts.getRawParameterValue("limiter")->load() >= 0.5f;
    const int listenMode = static_cast<int>(std::round(apvts.getRawParameterValue("listenMode")->load()));

    const float threshDb = apvts.getRawParameterValue("threshold")->load();
    const float sensNorm = apvts.getRawParameterValue("sensitivity")->load() * 0.01f;
    float minFreqHz = apvts.getRawParameterValue("minFreq")->load();
    float maxFreqHz = apvts.getRawParameterValue("maxFreq")->load();
    if (maxFreqHz < minFreqHz + 400.0f)
        maxFreqHz = minFreqHz + 400.0f;

    const float smoothMs = apvts.getRawParameterValue("smoothMs")->load();
    const bool adaptive = apvts.getRawParameterValue("adaptive")->load() >= 0.5f;

    const float sibGainDb = apvts.getRawParameterValue("sib_gain")->load();
    const bool sibSolo = apvts.getRawParameterValue("sib_solo")->load() >= 0.5f;
    const bool sibMute = apvts.getRawParameterValue("sib_mute")->load() >= 0.5f;
    const float sibPan = apvts.getRawParameterValue("sib_pan")->load();
    const float sibWidth = apvts.getRawParameterValue("sib_width")->load() * 0.01f;

    const float bodyGainDb = apvts.getRawParameterValue("body_gain")->load();
    const bool bodySolo = apvts.getRawParameterValue("body_solo")->load() >= 0.5f;
    const bool bodyMute = apvts.getRawParameterValue("body_mute")->load() >= 0.5f;
    const float bodyPan = apvts.getRawParameterValue("body_pan")->load();
    const float bodyWidth = apvts.getRawParameterValue("body_width")->load() * 0.01f;

    if (std::abs(minFreqHz - lastMinFreq) > 0.5f || std::abs(maxFreqHz - lastMaxFreq) > 0.5f)
    {
        hpMin1.setHighPass(sr, minFreqHz, 0.7071);
        hpMin2.setHighPass(sr, minFreqHz, 0.7071);
        lpMin1.setLowPass(sr, minFreqHz, 0.7071);
        lpMin2.setLowPass(sr, minFreqHz, 0.7071);

        lpMax1.setLowPass(sr, maxFreqHz, 0.7071);
        lpMax2.setLowPass(sr, maxFreqHz, 0.7071);
        hpMax1.setHighPass(sr, maxFreqHz, 0.7071);
        hpMax2.setHighPass(sr, maxFreqHz, 0.7071);

        bodyLpRef.setLowPass(sr, std::max(400.0, static_cast<double>(minFreqHz) * 0.55), 0.7071);
        lastMinFreq = minFreqHz;
        lastMaxFreq = maxFreqHz;
    }

    LayerFxParams sibFx, bodyFx;
    loadLayerFxFromAPVTS("sib_", sibFx);
    loadLayerFxFromAPVTS("body_", bodyFx);
    sibDsp.updateCoeffs(sibFx);
    bodyDsp.updateCoeffs(bodyFx);

    std::array<int, 8> curSibOrder {};
    std::array<int, 8> curBodyOrder {};
    for (int i = 0; i < 8; ++i)
    {
        curSibOrder[i] = sibOrder[i].load(std::memory_order_relaxed);
        curBodyOrder[i] = bodyOrder[i].load(std::memory_order_relaxed);
    }

    const float inGain = std::pow(10.0f, inputGainDb / 20.0f);
    const float outGain = std::pow(10.0f, outputGainDb / 20.0f);
    const float sibGain = std::pow(10.0f, sibGainDb / 20.0f);
    const float bodyGain = std::pow(10.0f, bodyGainDb / 20.0f);

    const float smoothAtt = std::exp(-1.0f / (std::max(0.5f, smoothMs * 0.35f) * 0.001f * static_cast<float>(sr)));
    const float smoothRel = std::exp(-1.0f / (std::max(1.0f, smoothMs * 1.4f) * 0.001f * static_cast<float>(sr)));
    const float fastAtt = std::exp(-1.0f / (1.0f * 0.001f * static_cast<float>(sr)));
    const float fastRel = std::exp(-1.0f / (25.0f * 0.001f * static_cast<float>(sr)));

    const bool anySolo = sibSolo || bodySolo;
    const bool sibActive = !sibMute && (!anySolo || sibSolo);
    const bool bodyActive = !bodyMute && (!anySolo || bodySolo);

    const float sibPanRad = ((sibPan + 100.0f) / 200.0f) * juce::MathConstants<float>::halfPi;
    const float sibPanL = std::cos(sibPanRad) * juce::MathConstants<float>::sqrt2;
    const float sibPanR = std::sin(sibPanRad) * juce::MathConstants<float>::sqrt2;

    const float bodyPanRad = ((bodyPan + 100.0f) / 200.0f) * juce::MathConstants<float>::halfPi;
    const float bodyPanL = std::cos(bodyPanRad) * juce::MathConstants<float>::sqrt2;
    const float bodyPanR = std::sin(bodyPanRad) * juce::MathConstants<float>::sqrt2;

    const float* inL = buffer.getReadPointer(0);
    const float* inR = numInCh > 1 ? buffer.getReadPointer(1) : buffer.getReadPointer(0);
    float* outL = buffer.getWritePointer(0);
    float* outR = numOutCh > 1 ? buffer.getWritePointer(1) : nullptr;

    float blockSibOut = 0.0f, blockBodyOut = 0.0f;
    float blockSibGr = 0.0f, blockBodyGr = 0.0f;
    float blockSepRatio = 0.0f;
    float blockOutPeakL = 0.0f, blockOutPeakR = 0.0f;

    const int waveStride = std::max(128, static_cast<int>(sr / 60.0));
    int sIdx = specWriteIdx.load(std::memory_order_relaxed);

    for (int i = 0; i < numSamples; ++i)
    {
        const float dryL = inL[i] * inGain;
        const float dryR = inR[i] * inGain;

        // LR4 phase-coherent 3-way split: lowBelowMin + sibBand + aboveMax = all-pass unity
        const float lowBelowMinL = lpMin2.processL(lpMin1.processL(dryL));
        const float lowBelowMinR = lpMin2.processR(lpMin1.processR(dryR));
        const float aboveMinL = hpMin2.processL(hpMin1.processL(dryL));
        const float aboveMinR = hpMin2.processR(hpMin1.processR(dryR));

        const float bandL = lpMax2.processL(lpMax1.processL(aboveMinL));
        const float bandR = lpMax2.processR(lpMax1.processR(aboveMinR));
        const float aboveMaxL = hpMax2.processL(hpMax1.processL(aboveMinL));
        const float aboveMaxR = hpMax2.processR(hpMax1.processR(aboveMinR));

        const float nonSibBaseL = lowBelowMinL + aboveMaxL;
        const float nonSibBaseR = lowBelowMinR + aboveMaxR;
        const float lowRef = bodyLpRef.processL((dryL + dryR) * 0.5f);

        const float hfMag = std::max(std::abs(bandL), std::abs(bandR));
        const float lfMag = std::abs(lowRef);

        hfEnv = hfMag > hfEnv ? fastAtt * hfEnv + (1.0f - fastAtt) * hfMag : fastRel * hfEnv + (1.0f - fastRel) * hfMag;
        lfEnv = lfMag > lfEnv ? fastAtt * lfEnv + (1.0f - fastAtt) * lfMag : fastRel * lfEnv + (1.0f - fastRel) * lfMag;

        const int signL = bandL >= 0.0f ? 1 : -1;
        const float zc = (signL != prevSignL) ? 1.0f : 0.0f;
        prevSignL = signL;
        zcrSmooth = 0.96f * zcrSmooth + 0.04f * zc;

        const float hfDb = 20.0f * std::log10(std::max(1e-6f, hfEnv));
        const float lfDb = 20.0f * std::log10(std::max(1e-6f, lfEnv));

        const float effThresh = adaptive
            ? threshDb + juce::jlimit(-10.0f, 10.0f, (lfDb + 26.0f) * 0.28f)
            : threshDb;

        const float overThresh = hfDb - effThresh;
        const float hfVsLf = (hfDb - lfDb) + (12.0f * sensNorm);
        const float zcrBoost = std::min(1.0f, zcrSmooth * 4.5f);

        float targetMask = 0.0f;
        if (overThresh > 0.0f)
        {
            const float levelConf = std::min(1.0f, overThresh / std::max(2.0f, 14.0f - sensNorm * 8.0f));
            const float spectralConf = juce::jlimit(0.0f, 1.0f, (hfVsLf + 4.0f) / 14.0f);
            const float tonalGate = 0.35f + 0.65f * zcrBoost;
            targetMask = std::min(1.0f, levelConf * spectralConf * tonalGate * (0.7f + 0.6f * sensNorm));
        }

        if (targetMask > maskSmooth)
            maskSmooth = smoothAtt * maskSmooth + (1.0f - smoothAtt) * targetMask;
        else
            maskSmooth = smoothRel * maskSmooth + (1.0f - smoothRel) * targetMask;

        const float rawSibL = bandL * maskSmooth;
        const float rawSibR = bandR * maskSmooth;
        const float rawBodyL = nonSibBaseL + bandL * (1.0f - maskSmooth);
        const float rawBodyR = nonSibBaseR + bandR * (1.0f - maskSmooth);

        float fxSibL = rawSibL, fxSibR = rawSibR;
        float fxBodyL = rawBodyL, fxBodyR = rawBodyR;
        sibDsp.processSample(fxSibL, fxSibR, sibFx, curSibOrder, i);
        bodyDsp.processSample(fxBodyL, fxBodyR, bodyFx, curBodyOrder, i);

        blockSibGr = std::min(blockSibGr, sibDsp.compGrDb);
        blockBodyGr = std::min(blockBodyGr, bodyDsp.compGrDb);
        blockSepRatio = std::max(blockSepRatio, maskSmooth);

        const float sMid = (fxSibL + fxSibR) * 0.5f;
        const float sSide = (fxSibL - fxSibR) * 0.5f * sibWidth;
        const float procSibL = (sMid + sSide) * sibGain * sibPanL;
        const float procSibR = (sMid - sSide) * sibGain * sibPanR;

        const float bMid = (fxBodyL + fxBodyR) * 0.5f;
        const float bSide = (fxBodyL - fxBodyR) * 0.5f * bodyWidth;
        const float procBodyL = (bMid + bSide) * bodyGain * bodyPanL;
        const float procBodyR = (bMid - bSide) * bodyGain * bodyPanR;

        const float curSibPeak = std::max(std::abs(procSibL), std::abs(procSibR));
        const float curBodyPeak = std::max(std::abs(procBodyL), std::abs(procBodyR));
        const float curRawSibPeak = std::max(std::abs(rawSibL), std::abs(rawSibR));
        const float curInPeak = std::max(std::abs(dryL), std::abs(dryR));

        blockSibOut = std::max(blockSibOut, sibActive ? curSibPeak : 0.0f);
        blockBodyOut = std::max(blockBodyOut, bodyActive ? curBodyPeak : 0.0f);

        // Push FFT ring samples
        specInRing[sIdx] = (dryL + dryR) * 0.5f;
        specSibRing[sIdx] = sibActive ? (procSibL + procSibR) * 0.5f : 0.0f;
        specBodyRing[sIdx] = bodyActive ? (procBodyL + procBodyR) * 0.5f : 0.0f;
        sIdx = (sIdx + 1) % kFftSize;

        // Accumulate waveform display slice
        waveAccIn = std::max(waveAccIn, curInPeak);
        waveAccBody = std::max(waveAccBody, bodyActive ? curBodyPeak : 0.0f);
        waveAccSib = std::max(waveAccSib, sibActive ? curSibPeak : 0.0f);
        waveAccRawSib = std::max(waveAccRawSib, curRawSibPeak);
        if (++waveSampleAccum >= waveStride)
        {
            const int wIdx = waveWriteIdx.load(std::memory_order_relaxed) % kWaveHistorySize;
            waveRing[wIdx] = { waveAccIn, waveAccBody, waveAccSib, waveAccRawSib };
            waveWriteIdx.store((wIdx + 1) % kWaveHistorySize, std::memory_order_release);
            waveSampleAccum = 0;
            waveAccIn = waveAccBody = waveAccSib = waveAccRawSib = 0.0f;
        }

        float finalL = 0.0f, finalR = 0.0f;
        if (bypass)
        {
            finalL = dryL;
            finalR = dryR;
        }
        else if (listenMode == 1)
        {
            finalL = procSibL;
            finalR = procSibR;
        }
        else if (listenMode == 2)
        {
            finalL = procBodyL;
            finalR = procBodyR;
        }
        else if (listenMode == 3)
        {
            const float wetL = (sibActive ? procSibL : 0.0f) + (bodyActive ? procBodyL : 0.0f);
            const float wetR = (sibActive ? procSibR : 0.0f) + (bodyActive ?finalL = dryL - wetL;
            finalR = dryR - wetR;
        }
        else
        {
            const float wetL = (sibActive ? procSibL : 0.0f) + (bodyActive ? procBodyL : 0.0f);
            const float wetR = (sibActive ? procSibR : 0.0f) + (bodyActive ? procBodyR : 0.0f);
            finalL = dryL * (1.0f - wetMix) + wetL * wetMix;
            finalR = dryR * (1.0f - wetMix) + wetR * wetMix;
        }

        finalL *= outGain;
        finalR *= outGain;

        if (limiterOn)
        {
            constexpr float ceiling = 0.9885f;
            if (std::abs(finalL) > ceiling)
                finalL = (finalL > 0.0f ? 1.0f : -1.0f) * (ceiling + 0.01f * std::tanh((std::abs(finalL) - ceiling) * 4.0f));
            if (std::abs(finalR) > ceiling)
                finalR = (finalR > 0.0f ? 1.0f : -1.0f) * (ceiling + 0.01f * std::tanh((std::abs(finalR) - ceiling) * 4.0f));
            finalL = juce::jlimit(-0.995f, 0.995f, finalL);
            finalR = juce::jlimit(-0.995f, 0.995f, finalR);
        }

        if (outR != nullptr)
        {
            outL[i] = finalL;
            outR[i] = finalR;
            blockOutPeakL = std::max(blockOutPeakL, std::abs(finalL));
            blockOutPeakR = std::max(blockOutPeakR, std::abs(finalR));
        }
        else
        {
            const float mono = (finalL + finalR) * 0.5f;
            outL[i] = mono;
            blockOutPeakL = std::max(blockOutPeakL, std::abs(mono));
            blockOutPeakR = blockOutPeakL;
        }
    }

    specWriteIdx.store(sIdx, std::memory_order_release);

    meterSibOutDb.store(20.0f * std::log10(blockSibOut)), std::memory_order_relaxed);(20.0f * std::log10(std::max(1e-5f, blockBodyOut)), std::memory_order_relaxed);
    meterSibGrDb.store(blockSibGr,meterBodyGrDb.store(blockBodyGr, std::memory_order_relaxed);
    meterSepRatio.store(blockSepRatio, std::memory_order_relaxed);
    meterOutPeakL.store(blockOutPeakL, std::memory_order_relaxed);
    meterOutPeakR.store(blockOutPeakR, std::memory_order_relaxed);
}

int AREsserAudioProcessor::getNumPrograms() { return 6; }

const juce::String AREsserAudioProcessor::getProgramName(int index)
{
    switch (index)
    {
        case 0: return "Transparent De-Ess";
        case 1: return "Warm & Silky Sibilance";
        case 2: return "Modern Pop Air + Glue";
        case 3: return "Aggressive Sibilance Tame";
        case 4: return "Wide Shimmer FX Ess";
        case 5: return "Dry Broadcast Focus";
        default: return "Transparent De-Ess";
    }
}

void AREsserAudioProcessor::setCurrentProgram(int index)
{
    currentProgramIdx = juce::jlimit(0, 5, index);

    auto setP = [&](const juce::String& id, float val)
    {
        if (auto* p = apvts.getParameter(id))
            p->setValueNotifyingHost(p->convertTo0to1(val));
    };

    // Reset all parameters to their default first
    for (auto* p : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*>(p))
            rp->setValueNotifyingHost(rp->getDefaultValue());

    initDefaultOrders();

    if (currentProgramIdx == 1) // Warm & Silky Sibilance
    {
        setP("threshold", -34.0f); setP("sensitivity", 74.0f); setP("sib_gain", -5.5f);
        setP("sib_dh_on", 1.0f); setP("sib_dh_freq", 7400.0f); setP("sib_dh_depth", 55.0f);
        setP("sib_sat_on", 1.0f); setP("sib_sat_mode", 1.0f); setP("sib_sat_drive", 32.0f); setP("sib_sat_tone", -35.0f);
        setP("sib_eq_on", 1.0f); setP("sib_eq_tilt", -2.5f);
    }
    else if (currentProgramIdx == 2) // Modern Pop Air + Glue
    {
        setP("threshold", -30.0f); setP("sensitivity", 70.0f); setP("sib_gain", -4.0f); setP("sib_width", 135.0f);
        setP("sib_comp_on", 1.0f); setP("sib_comp_thresh", -24.0f); setP("sib_comp_ratio", 5.0f);
        setP("sib_rev_on", 1.0f); setP("sib_rev_size", 45.0f); setP("sib_rev_mix", 22.0f);
        setP("body_comp_on", 1.0f); setP("body_comp_thresh", -20.0f); setP("body_comp_ratio", 3.2f); setP("body_comp_makeup", 2.0f);
        setP("body_eq_on", 1.0f); setP("body_eq_high", 2.0f);
    }
    else if (currentProgramIdx == 3) // Aggressive Sibilance Tame
    {
        setP("threshold", -38.0f); setP("sensitivity", 84.0f); setP("minFreq", 2600.0f); setP("maxFreq", 16000.0f);
        setP("sib_gain", -14.0f);
        setP("sib_comp_on", 1.0f); setP("sib_comp_thresh", -28.0f); setP("sib_comp_ratio", 8.0f); setP("sib_comp_att", 0.8f);
        setP("sib_dh_on", 1.0f); setP("sib_dh_depth", 70.0f);
    }
    else if (currentProgramIdx == 4) // Wide Shimmer FX Ess
    {
        setP("threshold", -33.0f); setP("sensitivity", 72.0f); setP("sib_gain", -2.0f); setP("sib_width", 170.0f);
        setP("sib_cho_on", 1.0f); setP("sib_cho_mix", 45.0f);
        setP("sib_dly_on", 1.0f); setP("sib_dly_time", 190.0f); setP("sib_dly_fb", 38.0f); setP("sib_dly_mix", 32.0f);
        setP("sib_rev_on", 1.0f); setP("sib_rev_size", 75.0f); setP("sib_rev_mix", 42.0f);
    }
    else if (currentProgramIdx == 5) // Dry Broadcast Focus
    {
        setP("threshold", -35.0f); setP("sensitivity", 78.0f); setP("sib_gain", -8.5f);
        setP("sib_dh_on", 1.0f); setP("sib_dh_depth", 50.0f);
        setP("body_eq_on", 1.0f); setP("body_eq_low", 1.5f); setP("body_eq_midFreq", 2800.0f); setP("body_eq_midGain", 1.2f);
        setP("body_comp_on", 1.0f); setP("body_comp_thresh", -22.0f); setP("body_comp_ratio", 3.5f); setP("body_comp_makeup", 2.5f);
    }
}

AREsserAudioProcessor::captureSlotTree() constts.copyState();
    juce::String sibStr, bodyStr;
    for (int i = 0; i < 8; ++i)
    {
        sibStr << sibOrder[i].load(std::memory_order_relaxed) << (i < 7 ? "," : "");
        bodyStr << bodyOrder[i].load(std::memory_order_relaxed) << (i < 7 ? "," : "");
    }
    tree.setProperty("sibOrder", sibStr, nullptr);
    tree.setProperty("bodyOrder", bodyStr, nullptr);
    return tree;
}

void AREsserAudioProcessor::restoreSlotTree(const juce::ValueTree& tree)
{
    if (!tree.isValid()) return;
    apvts.replaceState(tree.createCopy());

    auto parseOrder = [](const juce::String& str, std::array<std::atomic<int>, 8>& dest)
    {
        auto tokens = juce::StringArray::fromTokens(str, ",", "");
        if (tokens.size() == 8)
        {
            for (int i = 0; i < 8; ++i)
                dest[i].store(juce::jlimit(0, 7, tokens[i].getIntValue()), std::memory_order_relaxed);
        }
    };
    if (tree.hasProperty("sibOrder")) parseOrder(tree.getProperty("sibOrder").toString(), sibOrder);
    if (tree.hasProperty("bodyOrder")) parseOrder(tree.getProperty("bodyOrder").toString(), bodyOrder);
}

void AREsserAudioProcessor::setActiveABSlot(int slot)
{
    const int nextSlot = (slot == 1) ? 1 : 0;
    if (nextSlot == activeSlot) return;

    if (activeSlot == 0)
    {
        slotAState = captureSlotTree();
        restoreSlotTree(slotBState);
    }
    else
    {
        slotBState = captureSlotTree();
        restoreSlotTree(slotAState);
    }
    activeSlot = nextSlot;
}

void AREsserAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    if (activeSlot == 0) slotAState = captureSlotTree();
    else slotBState = captureSlotTree();

    juce::ValueTree root("AREsserState");
    root.setProperty("activeSlot", activeSlot, nullptr);
    root.setProperty("programIdx", currentProgramIdx, nullptr);

    auto slotACopy = slotAState.createCopy();
    slotACopy.setProperty("slotTag", "A", nullptr);
    auto slotBCopy = slotBState.createCopy();
    slotBCopy.setProperty("slotTag", "B", nullptr);

    root.appendChild(slotACopy, nullptr);
    root.appendChild(slotBCopy, nullptr);

    if (auto xml = root.createXml())
        copyXmlToBinary(*xml, destData);
}

void AREsserAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));
    if (xmlState == nullptr) return;

    auto root = juce::ValueTree::fromXml(*xmlState);
    if (!root.isValid()) return;

    if (root.hasType("AREsserState"))
    {
        activeSlot = static_cast<int>(root.getProperty("activeSlot", 0));
        currentProgramIdx = static_cast<int>(root.getProperty("programIdx", 0));

        if (root.getNumChildren() >= 2)
        {
            slotAState = root.getChild(0).createCopy();
            slotBState = root.getChild(1).createCopy();
            restoreSlotTree(activeSlot == 0 ? slotAState : slotBState);
        }
    }
    else if (root.hasType(apvts.state.getType()))
    {
        apvts.replaceState(root);
    }
}

juce::AudioProcessorEditor* AREsserAudio{
    return new AREsserAudioProcessorEditor(*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new AREsserAudioProcessor();
}
