#include "PluginEditor.h"

namespace
{
juce::Font makeFont(float size, bool bold = false, bool mono = false)
{
    auto opts = juce::FontOptions(size);
    if (mono)
        opts = opts.withName(juce::Font::getDefaultMonospacedFontName());
    if (bold)
        opts = opts.withStyle("Bold");
    return juce::Font(opts);
}

const char* getModuleShortName(int modId)
{
    switch (modId)
    {
        case LayerDSP::Eq:      return "EQ";
        case LayerDSP::DeHarsh: return "DE-HARSH";
        case LayerDSP::Comp:    return "COMP";
        case LayerDSP::Sat:     return "SAT";
        case LayerDSP::Chorus:  return "CHORUS";
        case LayerDSP::Delay:   return "DELAY";
        case LayerDSP::Reverb:  return "REVERB";
        case LayerDSP::Pitch:   return "PITCH";
        default:                return "FX";
    }
}
} // namespace

//==============================================================================
AREsserLookAndFeel::AREsserLookAndFeel()
{
    setColour(juce::PopupMenu::backgroundColourId, juce::Colour(0xff121316));
    setColour(juce::PopupMenu::textColourId, juce::Colour(0xffe4e4e7));
    setColour(juce::PopupMenu::highlightedBackgroundColourId, juce::Colour(0xff27272a));
    setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xff050507));
    setColour(juce::ComboBox::textColourId, juce::Colour(0xffe4e4e7));
    setColour(juce::ComboBox::outlineColourId, juce::Colour(0xff3f3f46));
}

void AREsserLookAndFeel::drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                                          float sliderPosProportional, float rotaryStartAngle,
                                          float rotaryEndAngle, juce::Slider& slider)
{
    const float boundsSize = static_cast<float>(juce::jmin(width, height));
    const float cx = x + width * 0.5f;
    const float cy = y + height * 0.5f;
    const float radius = boundsSize * 0.42f;
    const float toAngle = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);

    juce::Colour accent(0xff4ade80);
    if (slider.getProperties().contains("accent"))
        accent = juce::Colour(static_cast<juce::uint32>(static_cast<juce::int64>(slider.getProperties()["accent"])));

    // Track arc
    juce::Path bgArc;
    bgArc.addCentredArc(cx, cy, radius, radius, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
    g.setColour(juce::Colour(0xff27272a));
    g.strokePath(bgArc, juce::PathStrokeType(2.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    if (sliderPosProportional > 0.001f)
    {
        juce::Path valArc;
        valArc.addCentredArc(cx, cy, radius, radius, 0.0f, rotaryStartAngle, toAngle, true);
        g.setColour(accent);
        g.strokePath(valArc, juce::PathStrokeType(2.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    // Metallic knob body
    const float capR = radius * 0.72f;
    juce::ColourGradient capGrad(juce::Colour(0xff3f3f46), cx, cy - capR,
                                 juce::Colour(0xff09090b), cx, cy + capR, false);
    g.setGradientFill(capGrad);
    g.fillEllipse(cx - capR, cy - capR, capR * 2.0f, capR * 2.0f);

    g.setColour(juce::Colour(0xff52525b));
    g.drawEllipse(cx - capR, cy - capR, capR * 2.0f, capR * 2.0f, 1.0f);

    // Indicator needle
    juce::Path p;
    const float pointerLen = capR * 0.65f;
    const float pointerThick = 2.0f;
    p.addRoundedRectangle(-pointerThick * 0.5f, -capR + 2.0f, pointerThick, pointerLen, 1.0f);
    p.applyTransform(juce::AffineTransform::rotation(toAngle).translated(cx, cy));
    g.setColour(accent);
    g.fillPath(p);
}

void AREsserLookAndFeel::drawLinearSlider(juce::Graphics& g, int x, int y, int width, int height,
                                          float sliderPos, float /*minSliderPos*/, float /*maxSliderPos*/,
                                          juce::Slider::SliderStyle style, juce::Slider& slider)
{
    juce::Colour accent(0xff4ade80);
    if (slider.getProperties().contains("accent"))
        accent = juce::Colour(static_cast<juce::uint32>(static_cast<juce::int64>(slider.getProperties()["accent"])));

    if (style == juce::Slider::LinearHorizontal)
    {
        const float trackY = y + height * 0.5f - 2.0f;
        g.setColour(juce::Colour(0xff09090b));
        g.fillRoundedRectangle(static_cast<float>(x), trackY, static_cast<float>(width), 4.0f, 2.0f);
        g.setColour(juce::Colour(0xff27272a));
        g.drawRoundedRectangle(static_cast<float>(x), trackY, static_cast<float>(width), 4.0f, 2.0f, 1.0f);

        const float fillW = juce::jmax(0.0f, sliderPos - static_cast<float>(x));
        g.setColour(accent.withAlpha(0.75f));
        g.fillRoundedRectangle(static_cast<float>(x), trackY, fillW, 4.0f, 2.0f);

        g.setColour(accent);
        g.fillEllipse(sliderPos - 4.5f, y + height * 0.5f - 4.5f, 9.0f, 9.0f);
        return;
    }

    if (style == juce::Slider::LinearVertical)
    {
        const float capW = static_cast<float>(juce::jmin(width, 48));
        const float capH = 18.0f;
        const float capX = x + (width - capW) * 0.5f;
        const float capY = juce::jlimit(static_cast<float>(y), static_cast<float>(y + height - capH), sliderPos - capH * 0.5f);

        // Metallic fader cap
        juce::ColourGradient capGrad(juce::Colour(0xff3f3f46), capX, capY,
                                     juce::Colour(0xff18181b), capX, capY + capH, false);
        g.setGradientFill(capGrad);
        g.fillRoundedRectangle(capX, capY, capW, capH, 3.0f);

        g.setColour(juce::Colour(0xff71717a));
        g.drawRoundedRectangle(capX, capY, capW, capH, 3.0f, 1.0f);

        // Inset digital readout screen on cap
        const float scrW = capW - 8.0f;
        const float scrH = capH - 5.0f;
        g.setColour(juce::Colours::black);
        g.fillRoundedRectangle(capX + 4.0f, capY + 2.5f, scrW, scrH, 1.5f);
        g.setColour(juce::Colour(0xff3f3f46));
        g.drawRoundedRectangle(capX + 4.0f, capY + 2.5f, scrW, scrH, 1.5f, 0.8f);

        const double v = slider.getValue();
        juce::String txt = (v > 0.05 ? "+" : "") + juce::String(v, 1);
        g.setColour(juce::Colour(0xfff4f4f5));
        g.setFont(makeFont(8.5f, true, true));
        g.drawText(txt, static_cast<int>(capX + 4.0f), static_cast<int>(capY + 2.5f),
                   static_cast<int>(scrW), static_cast<int>(scrH), juce::Justification::centred, false);
    }
}

void AREsserLookAndFeel::drawButtonBackground(juce::Graphics& g, juce::Button& button,
                                              const juce::Colour& backgroundColour,
                                              bool shouldDrawButtonAsHighlighted,
                                              bool shouldDrawButtonAsDown)
{
    auto bounds = button.getLocalBounds().toFloat().reduced(0.5f);
    auto col = backgroundColour;
    if (shouldDrawButtonAsDown) col = col.brighter(0.18f);
    else if (shouldDrawButtonAsHighlighted) col = col.brighter(0.08f);

    g.setColour(col);
    g.fillRoundedRectangle(bounds, 3.0f);

    juce::Colour border(0xff3f3f46);
    if (button.getProperties().contains("borderCol"))
        border = juce::Colour(static_cast<juce::uint32>(static_cast<juce::int64>(button.getProperties()["borderCol"])));
    g.setColour(border);
    g.drawRoundedRectangle(bounds, 3.0f, 1.0f);
}

void AREsserLookAndFeel::drawComboBox(juce::Graphics& g, int width, int height, bool /*isButtonDown*/,
                                      int /*buttonX*/, int /*buttonY*/, int /*buttonW*/, int /*buttonH*/,
                                      juce::ComboBox& box)
{
    auto bounds = juce::Rectangle<float>(0.5f, 0.5f, width - 1.0f, height - 1.0f);
    g.setColour(box.findColour(juce::ComboBox::backgroundColourId));
    g.fillRoundedRectangle(bounds, 3.0f);
    g.setColour(box.findColour(juce::ComboBox::outlineColourId));
    g.drawRoundedRectangle(bounds, 3.0f, 1.0f);

    juce::Path arrow;
    const float ax = width - 11.0f;
    const float ay = height * 0.5f - 1.5f;
    arrow.addTriangle(ax - 3.0f, ay, ax + 3.0f, ay, ax, ay + 3.5f);
    g.setColour(juce::Colour(0xffa1a1aa));
    g.fillPath(arrow);
}

//==============================================================================
KnobWithReadout::KnobWithReadout(const juce::String& labelText, const juce::String& unitText,
                                 int decimalsCount, juce::Colour accentCol)
    : label(labelText), unit(unitText), decimals(decimalsCount), accent(accentCol)
{
    slider.setSliderStyle(juce::Slider::RotaryVerticalDrag);
    slider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    slider.getProperties().set("accent", static_cast<juce::int64>(accent.getARGB()));
    addAndMakeVisible(slider);

    readout.setJustificationType(juce::Justification::centred);
    readout.setFont(makeFont(9.0f, true, true));
    readout.setColour(juce::Label::textColourId, juce::Colour(0xffe4e4e7));
    readout.setColour(juce::Label::backgroundColourId, juce::Colours::black);
    readout.setColour(juce::Label::outlineColourId, juce::Colour(0xff27272a));
    addAndMakeVisible(readout);

    slider.onValueChange = [this]()
    {
        juce::String txt = juce::String(slider.getValue(), decimals);
        if (unit.isNotEmpty())
            txt << " " << unit;
        readout.setText(txt, juce::dontSendNotification);
    };
}

void KnobWithReadout::resized()
{
    auto r = getLocalBounds();
    r.removeFromTop(11);
    readout.setBounds(r.removeFromBottom(15).reduced(2, 0));
    slider.setBounds(r);
}

void KnobWithReadout::paint(juce::Graphics& g)
{
    g.setColour(juce::Colour(0xffa1a1aa));
    g.setFont(makeFont(8.2f, true, false));
    g.drawText(label, 0, 0, getWidth(), 11, juce::Justification::centred, false);
}

//==============================================================================
WaveformSpectrumDisplay::WaveformSpectrumDisplay(AREsserAudioProcessor& p)
    : processor(p)
{
    fftWorkspace.assign(2 * AREsserAudioProcessor::kFftSize, 0.0f);
    inSpecDb.assign(AREsserAudioProcessor::kFftSize / 2, -66.0f);
    sibSpecDb.assign(AREsserAudioProcessor::kFftSize / 2, -66.0f);
    bodySpecDb.assign(AREsserAudioProcessor::kFftSize / 2, -66.0f);

    addAndMakeVisible(waveBtn);
    addAndMakeVisible(specBtn);

    auto styleToggle = [this](juce::TextButton& b, bool active)
    {
        b.setColour(juce::TextButton::buttonColourId, active ? juce::Colour(0xff27272a) : juce::Colours::black);
        b.setColour(juce::TextButton::textColourOffId, active ? juce::Colour(0xfff4f4f5) : juce::Colour(0xff71717a));
    };

    styleToggle(waveBtn, true);
    styleToggle(specBtn, false);

    waveBtn.onClick = [this, styleToggle]()
    {
        spectrumMode = false;
        styleToggle(waveBtn, true);
        styleToggle(specBtn, false);
        repaint();
    };
    specBtn.onClick = [this, styleToggle]()
    {
        spectrumMode = true;
        styleToggle(waveBtn, false);
        styleToggle(specBtn, true);
        repaint();
    };

    startTimerHz(60);
}

void WaveformSpectrumDisplay::resized()
{
    auto topBar = getLocalBounds().removeFromTop(22).reduced(6, 2);
    specBtn.setBounds(topBar.removeFromRight(62));
    topBar.removeFromRight(4);
    waveBtn.setBounds(topBar.removeFromRight(68));
}

void WaveformSpectrumDisplay::timerCallback()
{
    if (spectrumMode)
    {
        const int wIdx = processor.specWriteIdx.load(std::memory_order_acquire);
        computeFft(processor.specInRing, wIdx, inSpecDb);
        computeFft(processor.specSibRing, wIdx, sibSpecDb);
        computeFft(processor.specBodyRing, wIdx, bodySpecDb);
    }
    repaint();
}

void WaveformSpectrumDisplay::computeFft(const std::array<float, AREsserAudioProcessor::kFftSize>& ring,
                                         int writeIdx, std::vector<float>& outDb)
{
    constexpr int N = AREsserAudioProcessor::kFftSize;
    std::fill(fftWorkspace.begin(), fftWorkspace.end(), 0.0f);
    for (int i = 0; i < N; ++i)
        fftWorkspace[i] = ring[(writeIdx + i) % N];

    window.multiplyWithWindowingTable(fftWorkspace.data(), N);
    fft.performFrequencyOnlyForwardTransform(fftWorkspace.data(), true);

    const float scale = 1.0f / (N * 0.5f);
    for (int b = 0; b < N / 2; ++b)
    {
        const float mag = fftWorkspace[b] * scale;
        const float db = juce::jlimit(-66.0f, 0.0f, 20.0f * std::log10(std::max(1e-5f, mag)));
        outDb[b] = outDb[b] * 0.6f + db * 0.4f;
    }
}

float WaveformSpectrumDisplay::freqToX(float freq, float width) const noexcept
{
    const float logMin = std::log10(20.0f);
    const float logMax = std::log10(20000.0f);
    const float clamped = juce::jlimit(20.0f, 20000.0f, freq);
    return ((std::log10(clamped) - logMin) / (logMax - logMin)) * width;
}

float WaveformSpectrumDisplay::xToFreq(float x, float width) const noexcept
{
    const float logMin = std::log10(20.0f);
    const float logMax = std::log10(20000.0f);
    const float norm = juce::jlimit(0.0f, 1.0f, x / std::max(1.0f, width));
    return std::pow(10.0f, logMin + norm * (logMax - logMin));
}

float WaveformSpectrumDisplay::dbToY(float db, float height) const noexcept
{
    const float norm = (db + 66.0f) / 66.0f;
    return height - juce::jlimit(0.0f, 1.0f, norm) * height;
}

float WaveformSpectrumDisplay::yToDb(float y, float height) const noexcept
{
    const float norm = 1.0f - juce::jlimit(0.0f, 1.0f, y / std::max(1.0f, height));
    return -66.0f + norm * 66.0f;
}

float WaveformSpectrumDisplay::ampToWaveNorm(float amp) noexcept
{
    if (amp <= 1e-4f) return 0.0f;
    const float db = 20.0f * std::log10(amp);
    return juce::jlimit(0.0f, 1.0f, (db + 60.0f) / 60.0f);
}

void WaveformSpectrumDisplay::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    g.setColour(juce::Colour(0xff07080a));
    g.fillRoundedRectangle(bounds, 6.0f);

    // Top bar background + Legend
    auto topBar = bounds.removeFromTop(22.0f);
    g.setColour(juce::Colour(0xff09090b));
    g.fillRoundedRectangle(topBar, 6.0f);
    g.setColour(juce::Colour(0xff18181b));
    g.drawLine(0.0f, 22.0f, bounds.getWidth(), 22.0f, 1.0f);

    g.setFont(makeFont(9.5f, true, true));
    g.setColour(juce::Colour(0xff84cc16));
    g.fillEllipse(10.0f, 8.0f, 6.0f, 6.0f);
    g.drawText("SIBILANCE", 20, 3, 66, 16, juce::Justification::centredLeft, false);

    g.setColour(juce::Colour(0xfffbbf24));
    g.fillEllipse(94.0f, 8.0f, 6.0f, 6.0f);
    g.drawText("BODY", 104, 3, 44, 16, juce::Justification::centredLeft, false);

    g.setColour(juce::Colour(0xfffb7185));
    g.fillEllipse(154.0f, 8.0f, 6.0f, 6.0f);
    g.drawText("DETECTED", 164, 3, 66, 16, juce::Justification::centredLeft, false);

    g.setColour(juce::Colour(0xff71717a));
    g.setFont(makeFont(9.0f, false, true));
    g.drawText(spectrumMode ? "Arrastra nodos (Rango) y linea ambar (Threshold)"
                            : "Arrastra la linea ambar para ajustar Threshold",
               238, 3, 480, 16, juce::Justification::centredLeft, false);

    const float w = bounds.getWidth();
    const float h = bounds.getHeight();
    const float oy = topBar.getBottom();

    const float threshDb = processor.apvts.getRawParameterValue("threshold")->load();
    const float minFreqHz = processor.apvts.getRawParameterValue("minFreq")->load();
    const float maxFreqHz = processor.apvts.getRawParameterValue("maxFreq")->load();

    g.saveState();
    g.reduceClipRegion(0, static_cast<int>(oy), static_cast<int>(w), static_cast<int>(h));

    if (!spectrumMode)
    {
        const float midY = oy + h * 0.5f;
        const float maxHalfH = h * 0.5f - 4.0f;

        g.setColour(juce::Colour(0xff3f3f46).withAlpha(0.5f));
        g.drawHorizontalLine(static_cast<int>(midY), 0.0f, w);

        g.setFont(makeFont(9.0f, false, true));
        for (int dbRef : { -12, -24, -36 })
        {
            const float norm = (dbRef + 60.0f) / 60.0f;
            const float dy = norm * maxHalfH;
            g.setColour(juce::Colour(0xff3f3f46).withAlpha(0.25f));
            g.drawHorizontalLine(static_cast<int>(midY - dy), 0.0f, w);
            g.drawHorizontalLine(static_cast<int>(midY + dy), 0.0f, w);
            g.setColour(juce::Colour(0xff52525b));
            g.drawText(juce::String(dbRef), 4, static_cast<int>(midY - dy - 11), 28, 10, juce::Justification::left, false);

        }

        constexpr int count = AREsserAudioProcessor::kWaveHistorySize;
        const int writeIdx = processor.waveWriteIdx.load(std::memory_order_acquire);
        const float colW = w / static_cast<float>(count);
        const float barW = juce::jmax(1.5f, colW - 0.5f);

        for (int i = 0; i < count; ++i)
        {
            const auto& slice = processor.waveRing[(writeIdx + i) % count];
            const float x = i * colW;

            const float inN = ampToWaveNorm(slice.inAmp);
            if (inN > 0.01f)
            {
                const float ih = inN * maxHalfH;
                g.setColour(juce::Colour(0xffa1a1aa).withAlpha(0.2f));
                g.fillRect(x, midY - ih, barW, ih * 2.0f);
            }

            const float bodyN = ampToWaveNorm(slice.bodyAmp);
            if (bodyN > 0.01f)
            {
                const float bh = bodyN * maxHalfH;
                g.setColour(juce::Colour(0xfff59e0b).withAlpha(0.85f));
                g.fillRect(x, midY - bh, barW, bh * 2.0f);
            }

            const float rawSibN = ampToWaveNorm(slice.rawSibAmp);
            if (rawSibN > 0.04f)
            {
                const float rsh = rawSibN * maxHalfH;
                g.setColour(juce::Colour(0xfff43f5e).withAlpha(0.32f));
                g.fillRect(x, midY - rsh, barW, rsh * 2.0f);
            }

            const float sibN = ampToWaveNorm(slice.sibAmp);
            if (sibN > 0.02f)
            {
                const float sh = sibN * maxHalfH;
                g.setColour(juce::Colour(0xff84cc16));
                g.fillRect(x, midY - sh, barW, sh * 2.0f);
            }
        }

        const float threshNorm = juce::jlimit(0.0f, 1.0f, (threshDb + 60.0f) / 60.0f);
        const float threshOff = threshNorm * maxHalfH;
        const float dashes[2] = { 4.0f, 3.0f };
        g.setColour(juce::Colour(0xfffbbf24).withAlpha(0.85f));
        g.drawDashedLine(juce::Line<float>(0.0f, midY - threshOff, w, midY - threshOff), dashes, 2, 1.2f);
        g.drawDashedLine(juce::Line<float>(0.0f, midY + threshOff, w, midY + threshOff), dashes, 2, 1.2f);
        g.fillEllipse(w - 16.0f, midY - threshOff - 4.0f, 8.0f, 8.0f);
    }
    else
    {
        g.setFont(makeFont(9.0f, false, true));
        for (float gf : { 30.0f, 50.0f, 100.0f, 200.0f, 500.0f, 1000.0f, 2000.0f, 4000.0f, 8000.0f, 16000.0f })
        {
            const float x = freqToX(gf, w);
            g.setColour(juce::Colour(0xff3f3f46).withAlpha(0.38f));
            g.drawVerticalLine(static_cast<int>(x), oy, oy + h);
            g.setColour(juce::Colour(0xff71717a));
            juce::String lbl = gf >= 1000.0f ? juce::String(static_cast<int>(gf / 1000.0f)) + "k"
                                             : juce::String(static_cast<int>(gf));
            g.drawText(lbl, static_cast<int>(x + 3), static_cast<int>(oy + h - 13), 26, 11, juce::Justification::left, false);
        }

        for (float gd : { -12.0f, -24.0f, -36.0f, -48.0f, -60.0f })
        {
            const float y = oy + dbToY(gd, h);
            g.setColour(juce::Colour(0xff3f3f46).withAlpha(0.32f));
            g.drawHorizontalLine(static_cast<int>(y), 0.0f, w);
            g.setColour(juce::Colour(0xff52525b));
            g.drawText(juce::String(static_cast<int>(gd)), 4, static_cast<int>(y - 11), 28, 10, juce::Justification::left, false);
        }

        const float xMin = freqToX(minFreqHz, w);
        const float xMax = freqToX(maxFreqHz, w);
        g.setColour(juce::Colour(0xff10b981).withAlpha(0.08f));
        g.fillRect(xMin, oy, juce::jmax(2.0f, xMax - xMin), h);

        const float sr = static_cast<float>(processor.currentSampleRate.load(std::memory_order_relaxed));
        const float nyquist = sr * 0.5f;
        const float binHz = nyquist / static_cast<float>(inSpecDb.size());

        auto buildSpecPath = [&](const std::vector<float>& spec, juce::Path& path, bool closed)
        {
            if (closed) path.startNewSubPath(0.0f, oy + h);
            for (int px = 0; px <= static_cast<int>(w); px += 2)
            {
                const float f = xToFreq(static_cast<float>(px), w);
                const int bin = juce::jlimit(0, static_cast<int>(spec.size()) - 1, static_cast<int>(std::round(f / binHz)));
                const float y = oy + dbToY(spec[bin], h);
                if (px == 0 && !closed) path.startNewSubPath(static_cast<float>(px), y);
                else path.lineTo(static_cast<float>(px), y);
            }
            if (closed)
            {
                path.lineTo(w, oy + h);
                path.closeSubPath();
            }
        };

        juce::Path inPath, bodyPath, sibFillPath, sibStrokePath;
        buildSpecPath(inSpecDb, inPath, false);
        buildSpecPath(bodySpecDb, bodyPath, false);
        buildSpecPath(sibSpecDb, sibFillPath, true);
        buildSpecPath(sibSpecDb, sibStrokePath, false);

        g.setColour(juce::Colour(0xffa1a1aa).withAlpha(0.32f));
        g.strokePath(inPath, juce::PathStrokeType(1.0f));

        g.setColour(juce::Colour(0xfff59e0b));
        g.strokePath(bodyPath, juce::PathStrokeType(1.6f));

        juce::ColourGradient sibGrad(juce::Colour(0xff84cc16).withAlpha(0.45f), 0.0f, oy,
                                     juce::Colour(0xff10b981).withAlpha(0.04f), 0.0f, oy + h, false);
        g.setGradientFill(sibGrad);
        g.fillPath(sibFillPath);

        g.setColour(juce::Colour(0xff84cc16));
        g.strokePath(sibStrokePath, juce::PathStrokeType(1.8f));

        const float dashes[2] = { 4.0f, 3.0f };
        g.setColour(juce::Colour(0xff4ade80).withAlpha(0.75f));
        g.drawDashedLine(juce::Line<float>(xMin, oy, xMin, oy + h), dashes, 2, 1.2f);
        g.drawDashedLine(juce::Line<float>(xMax, oy, xMax, oy + h), dashes, 2, 1.2f);

        const float yThresh = oy + dbToY(threshDb, h);
        g.setColour(juce::Colour(0xfffbbf24).withAlpha(0.85f));
        g.drawDashedLine(juce::Line<float>(xMin, yThresh, xMax, yThresh), dashes, 2, 1.2f);

        g.setColour(juce::Colour(0xff4ade80));
        g.fillEllipse(xMin - 4.5f, oy + 10.0f, 9.0f, 9.0f);
        g.fillEllipse(xMax - 4.5f, oy + 10.0f, 9.0f, 9.0f);
        g.setColour(juce::Colour(0xfffbbf24));
        g.fillEllipse((xMin + xMax) * 0.5f - 4.5f, yThresh - 4.5f, 9.0f, 9.0f);
    }

    g.restoreState();

    g.setColour(juce::Colour(0xff27272a));
    g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(0.5f), 6.0f, 1.0f);
}

void WaveformSpectrumDisplay::mouseDown(const juce::MouseEvent& e)
{
    const float oy = 22.0f;
    const float w = static_cast<float>(getWidth());
    const float h = static_cast<float>(getHeight()) - oy;
    const float x = static_cast<float>(e.x);
    const float y = static_cast<float>(e.y) - oy;
    if (y < 0.0f) return;

    if (!spectrumMode)
    {
        dragTarget = DragTarget::Threshold;
        if (auto* p = processor.apvts.getParameter("threshold"))
        {
            p->beginChangeGesture();
            const float midY = h * 0.5f;
            const float distNorm = juce::jlimit(0.0f, 1.0f, std::abs(y - midY) / std::max(1.0f, midY - 4.0f));
            p->setValueNotifyingHost(p->convertTo0to1(-60.0f + distNorm * 60.0f));
        }
        return;
    }

    const float minF = processor.apvts.getRawParameterValue("minFreq")->load();
    const float maxF = processor.apvts.getRawParameterValue("maxFreq")->load();
    const float thresh = processor.apvts.getRawParameterValue("threshold")->load();
    const float xMin = freqToX(minF, w);
    const float xMax = freqToX(maxF, w);
    const float yThresh = dbToY(thresh, h);

    if (std::abs(x - xMin) < 14.0f && std::abs(x - xMin) <= std::abs(x - xMax))
        dragTarget = DragTarget::MinFreq;
    else if (std::abs(x - xMax) < 14.0f)
        dragTarget = DragTarget::MaxFreq;
    else if (std::abs(y - yThresh) < 18.0f || (x > xMin && x < xMax))
        dragTarget = DragTarget::Threshold;

    if (dragTarget == DragTarget::MinFreq) { if (auto* p = processor.apvts.getParameter("minFreq")) p->beginChangeGesture(); }
    else if (dragTarget == DragTarget::MaxFreq) { if (auto* p = processor.apvts.getParameter("maxFreq")) p->beginChangeGesture(); }
    else if (dragTarget == DragTarget::Threshold) { if (auto* p = processor.apvts.getParameter("threshold")) p->beginChangeGesture(); }
}

void WaveformSpectrumDisplay::mouseDrag(const juce::MouseEvent& e)
{
    if (dragTarget == DragTarget::None) return;
    const float oy = 22.0f;
    const float w = static_cast<float>(getWidth());
    const float h = static_cast<float>(getHeight()) - oy;
    const float x = static_cast<float>(e.x);
    const float y = static_cast<float>(e.y) - oy;

    if (dragTarget == DragTarget::Threshold)
    {
        if (auto* p = processor.apvts.getParameter("threshold"))
        {
            float db = 0.0f;
            if (!spectrumMode)
            {
                const float midY = h * 0.5f;
                const float distNorm = juce::jlimit(0.0f, 1.0f, std::abs(y - midY) / std::max(1.0f, midY - 4.0f));
                db = -60.0f + distNorm * 60.0f;
            }
            else
            {
                db = juce::jlimit(-60.0f, 0.0f, yToDb(y, h));
            }
            p->setValueNotifyingHost(p->convertTo0to1(db));
        }
    }
    else if (dragTarget == DragTarget::MinFreq)
    {
        const float maxF = processor.apvts.getRawParameterValue("maxFreq")->load();
        const float f = juce::jlimit(1200.0f, maxF - 400.0f, xToFreq(x, w));
        if (auto* p = processor.apvts.getParameter("minFreq"))
            p->setValueNotifyingHost(p->convertTo0to1(f));
    }
    else if (dragTarget == DragTarget::MaxFreq)
    {
        const float minF = processor.apvts.getRawParameterValue("minFreq")->load();
        const float f = juce::jlimit(minF + 400.0f, 19500.0f, xToFreq(x, w));
        if (auto* p = processor.apvts.getParameter("maxFreq"))
            p->setValueNotifyingHost(p->convertTo0to1(f));
    }
}

void WaveformSpectrumDisplay::mouseUp(const juce::MouseEvent&)
{
    if (dragTarget == DragTarget::MinFreq) { if (auto* p = processor.apvts.getParameter("minFreq")) p->endChangeGesture(); }
    else if (dragTarget == DragTarget::MaxFreq) { if (auto* p = processor.apvts.getParameter("maxFreq")) p->endChangeGesture(); }
    else if (dragTarget == DragTarget::Threshold) { if (auto* p = processor.apvts.getParameter("threshold")) p->endChangeGesture(); }
    dragTarget = DragTarget::None;
}

//==============================================================================
AREsserMainView::AREsserMainView(AREsserAudioProcessor& p)
    : processor(p), display(p)
{
    setLookAndFeel(&lnf);

    // Top bar
    bypassBtn.setClickingTogglesState(true);
    addAndMakeVisible(bypassBtn);
    bypassAtt = std::make_unique<ButtonAtt>(processor.apvts, "bypass", bypassBtn);
    bypassBtn.onClick = [this]()
    {
        const bool byp = bypassBtn.getToggleState();
        bypassBtn.setButtonText(byp ? "BYPASSED" : "ACTIVE");
    };

    addAndMakeVisible(slotABtn);
    addAndMakeVisible(slotBBtn);
    slotABtn.onClick = [this]() { processor.setActiveABSlot(0); rebuildFxModuleControls(); repaint(); };
    slotBBtn.onClick = [this]() { processor.setActiveABSlot(1); rebuildFxModuleControls(); repaint(); };

    for (int i = 0; i < processor.getNumPrograms(); ++i)
        presetBox.addItem(processor.getProgramName(i), i + 1);
    presetBox.setSelectedId(processor.getCurrentProgram() + 1, juce::dontSendNotification);
    presetBox.onChange = [this]()
    {
        const int idx = presetBox.getSelectedId() - 1;
        if (idx >= 0)
        {
            processor.setCurrentProgram(idx);
            refreshFxSlotButtons();
            updateListenButtons();
            repaint();
        }
    };
    addAndMakeVisible(presetBox);

    addAndMakeVisible(resetPresetBtn);
    resetPresetBtn.onClick = [this]()
    {
        const int idx = juce::jmax(0, presetBox.getSelectedId() - 1);
        processor.setCurrentProgram(idx);
        refreshFxSlotButtons();
        updateListenButtons();
        repaint();
    };

    for (int i = 0; i < 4; ++i)
    {
        addAndMakeVisible(listenBtns[i]);
        listenBtns[i].onClick = [this, i]()
        {
            if (auto* param = processor.apvts.getParameter("listenMode"))
                param->setValueNotifyingHost(param->convertTo0to1(static_cast<float>(i)));
            updateListenButtons();
        };
    }

    inGainSlider.setSliderStyle(juce::Slider::LinearHorizontal);
    inGainSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    inGainSlider.getProperties().set("accent", static_cast<juce::int64>(0xfffbbf24));
    addAndMakeVisible(inGainSlider);
    inGainAtt = std::make_unique<SliderAtt>(processor.apvts, "inputGain", inGainSlider);

    mixSlider.setSliderStyle(juce::Slider::LinearHorizontal);
    mixSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    mixSlider.getProperties().set("accent", static_cast<juce::int64>(0xff4ade80));
    addAndMakeVisible(mixSlider);
    mixAtt = std::make_unique<SliderAtt>(processor.apvts, "mix", mixSlider);

    limiterBtn.setClickingTogglesState(true);
    addAndMakeVisible(limiterBtn);
    limiterAtt = std::make_unique<ButtonAtt>(processor.apvts, "limiter", limiterBtn);

    // Graphic display
    addAndMakeVisible(display);

    // Detection knobs
    const juce::Colour emerald(0xff4ade80);
    const juce::Colour amber(0xfffbbf24);
    const juce::Colour zinc(0xffd4d4d8);

    threshKnob = std::make_unique<KnobWithReadout>("THRESHOLD", "dB", 1, amber);
    sensKnob = std::make_unique<KnobWithReadout>("SENSITIVITY", "%", 0, emerald);
    minFreqKnob = std::make_unique<KnobWithReadout>("MIN FREQ", "Hz", 0, emerald);
    maxFreqKnob = std::make_unique<KnobWithReadout>("MAX FREQ", "Hz", 0, emerald);
    smoothKnob = std::make_unique<KnobWithReadout>("SMOOTH", "ms", 0, zinc);

    for (auto* k : { threshKnob.get(), sensKnob.get(), minFreqKnob.get(), maxFreqKnob.get(), smoothKnob.get() })
        addAndMakeVisible(k);

    threshAtt = std::make_unique<SliderAtt>(processor.apvts, "threshold", threshKnob->slider);
    sensAtt = std::make_unique<SliderAtt>(processor.apvts, "sensitivity", sensKnob->slider);
    minFreqAtt = std::make_unique<SliderAtt>(processor.apvts, "minFreq", minFreqKnob->slider);
    maxFreqAtt = std::make_unique<SliderAtt>(processor.apvts, "maxFreq", maxFreqKnob->slider);
    smoothAtt = std::make_unique<SliderAtt>(processor.apvts, "smoothMs", smoothKnob->slider);

    adaptBtn.setClickingTogglesState(true);
    addAndMakeVisible(adaptBtn);
    adaptAtt = std::make_unique<ButtonAtt>(processor.apvts, "adaptive", adaptBtn);
    adaptBtn.onClick = [this]() { adaptBtn.setButtonText(adaptBtn.getToggleState() ? "ON" : "OFF"); };

    // Channels
    auto setupFader = [&](juce::Slider& sl, juce::Colour col)
    {
        sl.setSliderStyle(juce::Slider::LinearVertical);
        sl.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        sl.getProperties().set("accent", static_cast<juce::int64>(col.getARGB()));
        addAndMakeVisible(sl);
    };

    sibSoloBtn.setClickingTogglesState(true);
    sibMuteBtn.setClickingTogglesState(true);
    bodySoloBtn.setClickingTogglesState(true);
    bodyMuteBtn.setClickingTogglesState(true);
    addAndMakeVisible(sibSoloBtn); addAndMakeVisible(sibMuteBtn);
    addAndMakeVisible(bodySoloBtn); addAndMakeVisible(bodyMuteBtn);
    sibSoloAtt = std::make_unique<ButtonAtt>(processor.apvts, "sib_solo", sibSoloBtn);
    sibMuteAtt = std::make_unique<ButtonAtt>(processor.apvts, "sib_mute", sibMuteBtn);
    bodySoloAtt = std::make_unique<ButtonAtt>(processor.apvts, "body_solo", bodySoloBtn);
    bodyMuteAtt = std::make_unique<ButtonAtt>(processor.apvts, "body_mute", bodyMuteBtn);

    setupFader(sibGainSlider, emerald);
    setupFader(bodyGainSlider, amber);
    setupFader(outGainSlider, amber);
    sibGainAtt = std::make_unique<SliderAtt>(processor.apvts, "sib_gain", sibGainSlider);
    bodyGainAtt = std::make_unique<SliderAtt>(processor.apvts, "body_gain", bodyGainSlider);
    outGainAtt = std::make_unique<SliderAtt>(processor.apvts, "outputGain", outGainSlider);

    sibWidthSlider.setSliderStyle(juce::Slider::LinearHorizontal);
    sibWidthSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    sibWidthSlider.getProperties().set("accent", static_cast<juce::int64>(emerald.getARGB()));
    addAndMakeVisible(sibWidthSlider);
    sibWidthAtt = std::make_unique<SliderAtt>(processor.apvts, "sib_width", sibWidthSlider);

    bodyWidthSlider.setSliderStyle(juce::Slider::LinearHorizontal);
    bodyWidthSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    bodyWidthSlider.getProperties().set("accent", static_cast<juce::int64>(amber.getARGB()));
    addAndMakeVisible(bodyWidthSlider);
    bodyWidthAtt = std::make_unique<SliderAtt>(processor.apvts, "body_width", bodyWidthSlider);

    // FX Rack
    addAndMakeVisible(sibFxTabBtn);
    addAndMakeVisible(bodyFxTabBtn);
    addAndMakeVisible(moveLeftBtn);
    addAndMakeVisible(moveRightBtn);
    addAndMakeVisible(activeModPowerBtn);

    sibFxTabBtn.onClick = [this]() { activeFxIsSib = true; rebuildFxModuleControls(); };
    bodyFxTabBtn.onClick = [this]() { activeFxIsSib = false; rebuildFxModuleControls(); };
    moveLeftBtn.onClick = [this]() { processor.moveFxModule(activeFxIsSib, selectedFxMod, -1); refreshFxSlotButtons(); resized(); };
    moveRightBtn.onClick = [this]() { processor.moveFxModule(activeFxIsSib, selectedFxMod, 1); refreshFxSlotButtons(); resized(); };

    for (int i = 0; i < 8; ++i)
    {
        addAndMakeVisible(fxSlotSelectBtns[i]);
        addAndMakeVisible(fxSlotPowerBtns[i]);
        fxSlotPowerBtns[i].setButtonText("•");
        fxSlotPowerBtns[i].setClickingTogglesState(true);
    }

    satModeBox.addItem("TUBE", 1);
    satModeBox.addItem("TAPE", 2);
    satModeBox.addItem("CRISP", 3);
    addChildComponent(satModeBox);

    delayPingPongBtn.setClickingTogglesState(true);
    addChildComponent(delayPingPongBtn);

    activeModPowerBtn.setClickingTogglesState(true);

    updateListenButtons();
    rebuildFxModuleControls();
    startTimerHz(30);
}

void AREsserMainView::updateListenButtons()
{
    const int cur = static_cast<int>(std::round(processor.apvts.getRawParameterValue("listenMode")->load()));
    for (int i = 0; i < 4; ++i)
    {
        const bool active = (i == cur);
        juce::Colour bg(0xff09090b);
        juce::Colour fg(0xff71717a);
        if (active)
        {
            if (i == 1) { bg = juce::Colour(0xff064e3b); fg = juce::Colour(0xff6ee7b7); }
            else if (i == 2) { bg = juce::Colour(0xff78350f); fg = juce::Colour(0xfffcd34d); }
            else if (i == 3) { bg = juce::Colour(0xff881337); fg = juce::Colour(0xfffda4af); }
            else { bg = juce::Colour(0xff3f3f46); fg = juce::Colours::white; }
        }
        listenBtns[i].setColour(juce::TextButton::buttonColourId, bg);
        listenBtns[i].setColour(juce::TextButton::textColourOffId, fg);
    }
}

void AREsserMainView::refreshFxSlotButtons()
{
    const auto& order = activeFxIsSib ? processor.sibOrder : processor.bodyOrder;
    const juce::String prefix = activeFxIsSib ? "sib_" : "body_";
    const juce::Colour accent = activeFxIsSib ? juce::Colour(0xff4ade80) : juce::Colour(0xfffbbf24);

    sibFxTabBtn.setColour(juce::TextButton::buttonColourId, activeFxIsSib ? juce::Colour(0xff064e3b) : juce::Colour(0xff09090b));
    sibFxTabBtn.setColour(juce::TextButton::textColourOffId, activeFxIsSib ? juce::Colour(0xff6ee7b7) : juce::Colour(0xffa1a1aa));
    bodyFxTabBtn.setColour(juce::TextButton::buttonColourId, !activeFxIsSib ? juce::Colour(0xff78350f) : juce::Colour(0xff09090b));
    bodyFxTabBtn.setColour(juce::TextButton::textColourOffId, !activeFxIsSib ? juce::Colour(0xfffcd34d) : juce::Colour(0xffa1a1aa));

    const char* powerIds[8] = { "eq_on", "dh_on", "comp_on", "sat_on", "cho_on", "dly_on", "rev_on", "pit_on" };

    for (int slot = 0; slot < 8; ++slot)
    {
        const int modId = order[slot].load(std::memory_order_relaxed);
        const bool isSelected = (modId == selectedFxMod);
        const bool isOn = processor.apvts.getRawParameterValue(prefix + powerIds[modId])->load() >= 0.5f;

        fxSlotSelectBtns[slot].setButtonText(getModuleShortName(modId));
        fxSlotSelectBtns[slot].setColour(juce::TextButton::buttonColourId,
                                         isSelected ? juce::Colour(0xff27272a) : juce::Colour(0xff09090b));
        fxSlotSelectBtns[slot].setColour(juce::TextButton::textColourOffId,
                                         isOn ? juce::Colour(0xfff4f4f5) : juce::Colour(0xff71717a));
        fxSlotSelectBtns[slot].getProperties().set("borderCol",
            static_cast<juce::int64>(isSelected ? accent.withAlpha(0.75f).getARGB() : 0xff27272a));

        fxSlotSelectBtns[slot].onClick = [this, modId]()
        {
            selectedFxMod = modId;
            rebuildFxModuleControls();
        };

        fxSlotPowerBtns[slot].setToggleState(isOn, juce::dontSendNotification);
        fxSlotPowerBtns[slot].setColour(juce::TextButton::buttonColourId,
                                        isOn ? accent.withAlpha(0.25f) : juce::Colour(0xff18181b));
        fxSlotPowerBtns[slot].setColour(juce::TextButton::textColourOnId, accent);
        fxSlotPowerBtns[slot].setColour(juce::TextButton::textColourOffId, juce::Colour(0xff52525b));

        fxSlotPowerBtns[slot].onClick = [this, prefix, modId, powerIds]()
        {
            if (auto* param = processor.apvts.getParameter(prefix + powerIds[modId]))
            {
                const bool cur = param->getValue() >= 0.5f;
                param->setValueNotifyingHost(cur ? 0.0f : 1.0f);
            }
            refreshFxSlotButtons();
            repaint();
        };
    }
}

void AREsserMainView::rebuildFxModuleControls()
{
    fxComboAtts.clear();
    fxButtonAtts.clear();
    fxSliderAtts.clear();
    fxKnobs.clear();
    satModeBox.setVisible(false);
    delayPingPongBtn.setVisible(false);

    const juce::String prefix = activeFxIsSib ? "sib_" : "body_";
    const juce::Colour accent = activeFxIsSib ? juce::Colour(0xff4ade80) : juce::Colour(0xfffbbf24);
    const juce::Colour rose(0xfffb7185);

    const char* powerIds[8] = { "eq_on", "dh_on", "comp_on", "sat_on", "cho_on", "dly_on", "rev_on", "pit_on" };
    fxButtonAtts.push_back(std::make_unique<ButtonAtt>(processor.apvts, prefix + powerIds[selectedFxMod], activeModPowerBtn));

    auto addKnob = [&](const juce::String& lbl, const juce::String& paramId, const juce::String& unit, int dec, juce::Colour col)
    {
        auto k = std::make_unique<KnobWithReadout>(lbl, unit, dec, col);
        addAndMakeVisible(*k);
        fxSliderAtts.push_back(std::make_unique<SliderAtt>(processor.apvts, prefix + paramId, k->slider));
        fxKnobs.push_back(std::move(k));
    };

    if (selectedFxMod == LayerDSP::Eq)
    {
        addKnob("LOW", "eq_low", "dB", 1, accent);
        addKnob("MID FREQ", "eq_midFreq", "Hz", 0, accent);
        addKnob("MID GAIN", "eq_midGain", "dB", 1, accent);
        addKnob("HIGH", "eq_high", "dB", 1, accent);
        addKnob("TILT", "eq_tilt", "dB", 1, accent);
    }
    else if (selectedFxMod == LayerDSP::DeHarsh)
    {
        addKnob("FREQ", "dh_freq", "Hz", 0, accent);
        addKnob("DEPTH", "dh_depth", "%", 0, rose);
        addKnob("Q", "dh_q", "", 1, accent);
    }
    else if (selectedFxMod == LayerDSP::Comp)
    {
        addKnob("THRESH", "comp_thresh", "dB", 1, accent);
        addKnob("RATIO", "comp_ratio", ":1", 1, accent);
        addKnob("ATTACK", "comp_att", "ms", 1, accent);
        addKnob("RELEASE", "comp_rel", "ms", 0, accent);
        addKnob("MAKEUP", "comp_makeup", "dB", 1, accent);
    }
    else if (selectedFxMod == LayerDSP::Sat)
    {
        satModeBox.setVisible(true);
        fxComboAtts.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
            processor.apvts, prefix + "sat_mode", satModeBox));
        addKnob("DRIVE", "sat_drive", "%", 0, accent);
        addKnob("TONE", "sat_tone", "", 0, accent);
        addKnob("MIX", "sat_mix", "%", 0, accent);
    }
    else if (selectedFxMod == LayerDSP::Chorus)
    {
        addKnob("RATE", "cho_rate", "Hz", 1, accent);
        addKnob("DEPTH", "cho_depth", "%", 0, accent);
        addKnob("MIX", "cho_mix", "%", 0, accent);
    }
    else if (selectedFxMod == LayerDSP::Delay)
    {
        addKnob("TIME", "dly_time", "ms", 0, accent);
        addKnob("FEEDBACK", "dly_fb", "%", 0, accent);
        addKnob("HI-CUT", "dly_hicut", "Hz", 0, accent);
        delayPingPongBtn.setVisible(true);
        fxButtonAtts.push_back(std::make_unique<ButtonAtt>(processor.apvts, prefix + "dly_pp", delayPingPongBtn));
        addKnob("MIX", "dly_mix", "%", 0, accent);
    }
    else if (selectedFxMod == LayerDSP::Reverb)
    {
        addKnob("SIZE", "rev_size", "%", 0, accent);
        addKnob("DAMP", "rev_damp", "%", 0, accent);
        addKnob("PRE-DLY", "rev_predly", "ms", 0, accent);
        addKnob("MIX", "rev_mix", "%", 0, accent);
    }
    else if (selectedFxMod == LayerDSP::Pitch)
    {
        addKnob("SEMITONES", "pit_semi", "st", 0, accent);
        addKnob("FINE", "pit_cents", "ct", 0, accent);
        addKnob("MIX", "pit_mix", "%", 0, accent);
    }

    refreshFxSlotButtons();
    resized();
    repaint();
}

void AREsserMainView::timerCallback()
{
    const float sibDb = processor.meterSibOutDb.load(std::memory_order_relaxed);
    const float bodyDb = processor.meterBodyOutDb.load(std::memory_order_relaxed);
    const float targetSib = juce::jlimit(0.0f, 1.0f, (sibDb + 60.0f) / 60.0f);
    const float targetBody = juce::jlimit(0.0f, 1.0f, (bodyDb + 60.0f) / 60.0f);

    sibMeterNorm = std::max(targetSib, sibMeterNorm * 0.86f);
    bodyMeterNorm = std::max(targetBody, bodyMeterNorm * 0.86f);

    const float pL = processor.meterOutPeakL.load(std::memory_order_relaxed);
    const float pR = processor.meterOutPeakR.load(std::memory_order_relaxed);
    outMeterL = std::max(pL, outMeterL * 0.86f);
    outMeterR = std::max(pR, outMeterR * 0.86f);
    outDbTextL = outMeterL > 1e-4f ? juce::String(20.0f * std::log10(outMeterL), 1) : "-inf";
    outDbTextR = outMeterR > 1e-4f ? juce::String(20.0f * std::log10(outMeterR), 1) : "-inf";

    const float rawSep = processor.meterSepRatio.load(std::memory_order_relaxed);
    sepMeterRatio = std::max(rawSep, sepMeterRatio * 0.88f);

    compGrDb = activeFxIsSib ? processor.meterSibGrDb.load(std::memory_order_relaxed)
                             : processor.meterBodyGrDb.load(std::memory_order_relaxed);

    // Sync active button states visually
    const bool byp = bypassBtn.getToggleState();
    bypassBtn.setButtonText(byp ? "BYPASSED" : "ACTIVE");
    bypassBtn.setColour(juce::TextButton::buttonColourId, byp ? juce::Colour(0xff4c0519) : juce::Colour(0xff064e3b));
    bypassBtn.setColour(juce::TextButton::textColourOffId, byp ? juce::Colour(0xfffda4af) : juce::Colour(0xff6ee7b7));
    bypassBtn.setColour(juce::TextButton::textColourOnId, byp ? juce::Colour(0xfffda4af) : juce::Colour(0xff6ee7b7));

    const bool isA = processor.getActiveABSlot() == 0;
    slotABtn.setColour(juce::TextButton::buttonColourId, isA ? juce::Colour(0xff3f3f46) : juce::Colours::black);
    slotBBtn.setColour(juce::TextButton::buttonColourId, !isA ? juce::Colour(0xff3f3f46) : juce::Colours::black);

    const bool lim = limiterBtn.getToggleState();
    limiterBtn.setColour(juce::TextButton::buttonColourId, lim ? juce::Colour(0xff451a03) : juce::Colour(0xff18181b));
    limiterBtn.setColour(juce::TextButton::textColourOnId, juce::Colour(0xfffcd34d));
    limiterBtn.setColour(juce::TextButton::textColourOffId, juce::Colour(0xff71717a));

    const bool adp = adaptBtn.getToggleState();
    adaptBtn.setButtonText(adp ? "ON" : "OFF");
    adaptBtn.setColour(juce::TextButton::buttonColourId, adp ? juce::Colour(0xff064e3b) : juce::Colour(0xff18181b));
    adaptBtn.setColour(juce::TextButton::textColourOnId, juce::Colour(0xff6ee7b7));
    adaptBtn.setColour(juce::TextButton::textColourOffId, juce::Colour(0xff71717a));

    const bool modOn = activeModPowerBtn.getToggleState();
    activeModPowerBtn.setButtonText(modOn ? "ON" : "BYPASSED");
    const juce::Colour tabCol = activeFxIsSib ? juce::Colour(0xff6ee7b7) : juce::Colour(0xfffcd34d);
    activeModPowerBtn.setColour(juce::TextButton::buttonColourId,
                                modOn ? (activeFxIsSib ? juce::Colour(0xff064e3b) : juce::Colour(0xff78350f))
                                      : juce::Colour(0xff18181b));
    activeModPowerBtn.setColour(juce::TextButton::textColourOnId, tabCol);
    activeModPowerBtn.setColour(juce::TextButton::textColourOffId, juce::Colour(0xff71717a));

    const bool ppOn = delayPingPongBtn.getToggleState();
    delayPingPongBtn.setButtonText(ppOn ? "PP: ON" : "PP: OFF");
    delayPingPongBtn.setColour(juce::TextButton::buttonColourId, ppOn ? juce::Colour(0xff064e3b) : juce::Colour(0xff18181b));
    delayPingPongBtn.setColour(juce::TextButton::textColourOnId, juce::Colour(0xff6ee7b7));
    delayPingPongBtn.setColour(juce::TextButton::textColourOffId, juce::Colour(0xff71717a));

    sibSoloBtn.setColour(juce::TextButton::buttonColourId, sibSoloBtn.getToggleState() ? juce::Colour(0xff78350f) : juce::Colour(0xff18181b));
    sibSoloBtn.setColour(juce::TextButton::textColourOnId, juce::Colour(0xfffde68a));
    sibMuteBtn.setColour(juce::TextButton::buttonColourId, sibMuteBtn.getToggleState() ? juce::Colour(0xff881337) : juce::Colour(0xff18181b));
    sibMuteBtn.setColour(juce::TextButton::textColourOnId, juce::Colour(0xfffecdd3));

    bodySoloBtn.setColour(juce::TextButton::buttonColourId, bodySoloBtn.getToggleState() ? juce::Colour(0xff78350f) : juce::Colour(0xff18181b));
    bodySoloBtn.setColour(juce::TextButton::textColourOnId, juce::Colour(0xfffde68a));
    bodyMuteBtn.setColour(juce::TextButton::buttonColourId, bodyMuteBtn.getToggleState() ? juce::Colour(0xff881337) : juce::Colour(0xff18181b));
    bodyMuteBtn.setColour(juce::TextButton::textColourOnId, juce::Colour(0xfffecdd3));

    updateListenButtons();
    refreshFxSlotButtons();
    repaint();
}

void AREsserMainView::resized()
{
    // Fixed 920 x 520 logical coordinate grid
    // Top bar: y = 10..42
    bypassBtn.setBounds(18, 15, 62, 22);
    slotABtn.setBounds(86, 15, 22, 22);
    slotBBtn.setBounds(109, 15, 22, 22);
    presetBox.setBounds(137, 15, 168, 22);
    resetPresetBtn.setBounds(310, 15, 34, 22);

    for (int i = 0; i < 4; ++i)
        listenBtns[i].setBounds(390 + i * 44, 15, 42, 22);

    inGainSlider.setBounds(624, 16, 62, 20);
    mixSlider.setBounds(748, 16, 62, 20);
    limiterBtn.setBounds(856, 15, 46, 22);

    // Top Card: y = 48..224
    display.setBounds(18, 54, 884, 110);

    // Detection knobs: y = 169..220
    threshKnob->setBounds(148, 168, 66, 52);
    sensKnob->setBounds(268, 168, 66, 52);
    minFreqKnob->setBounds(388, 168, 66, 52);
    maxFreqKnob->setBounds(508, 168, 66, 52);
    smoothKnob->setBounds(628, 168, 66, 52);
    adaptBtn.setBounds(768, 186, 48, 22);

    // Lower Row: y = 230..456
    // Channels Card: x = 10..226
    sibSoloBtn.setBounds(34, 250, 26, 16);
    sibMuteBtn.setBounds(62, 250, 26, 16);
    sibGainSlider.setBounds(38, 270, 48, 134);
    sibWidthSlider.setBounds(48, 434, 54, 14);

    bodySoloBtn.setBounds(142, 250, 26, 16);
    bodyMuteBtn.setBounds(170, 250, 26, 16);
    bodyGainSlider.setBounds(146, 270, 48, 134);
    bodyWidthSlider.setBounds(156, 434, 54, 14);

    // FX Rack Card: x = 234..768
    sibFxTabBtn.setBounds(244, 238, 92, 20);
    bodyFxTabBtn.setBounds(340, 238, 74, 20);
    moveLeftBtn.setBounds(712, 238, 20, 20);
    moveRightBtn.setBounds(736, 238, 20, 20);

    // 8 Slot Pills (2 rows x 4 cols)
    for (int s = 0; s < 8; ++s)
    {
        const int row = s / 4;
        const int col = s % 4;
        const int sx = 244 + col * 129;
        const int sy = 266 + row * 25;
        fxSlotSelectBtns[s].setBounds(sx, sy, 102, 21);
        fxSlotPowerBtns[s].setBounds(sx + 104, sy, 20, 21);
    }

    // Active Module Detail Box: x = 244..758, y = 320..448
    activeModPowerBtn.setBounds(692, 325, 58, 18);

    const int nKnobs = static_cast<int>(fxKnobs.size());
    const bool showMode = satModeBox.isVisible();
    const bool showPP = delayPingPongBtn.isVisible();
    const bool showGr = (selectedFxMod == LayerDSP::Comp);

    const int areaX = 250;
    const int areaW = showGr ? 452 : 500;
    const int totalItems = nKnobs + (showMode || showPP ? 1 : 0);
    if (totalItems > 0)
    {
        const int slotW = areaW / totalItems;
        int curIdx = 0;

        if (showMode)
        {
            satModeBox.setBounds(areaX + curIdx * slotW + (slotW - 72) / 2, 384, 72, 22);
            curIdx++;
        }

        for (int i = 0; i < nKnobs; ++i)
        {
            if (showPP && i == 3)
            {
                delayPingPongBtn.setBounds(areaX + curIdx * slotW + (slotW - 62) / 2, 384, 62, 22);
                curIdx++;
            }
            const int kx = areaX + curIdx * slotW + (slotW - 68) / 2;
            fxKnobs[i]->setBounds(kx, 360, 68, 66);
            curIdx++;
        }
    }

    // Output Card: x = 776..910
    outGainSlider.setBounds(826, 266, 56, 152);
}

void AREsserMainView::paint(juce::Graphics& g)
{
    // Main Plugin Chassis (#1c1e22 -> #141518 -> #0e0f11)
    juce::ColourGradient chassisGrad(juce::Colour(0xff1c1e22), 0.0f, 0.0f,
                                     juce::Colour(0xff0e0f11), 0.0f, static_cast<float>(getHeight()), false);
    chassisGrad.addColour(0.5, juce::Colour(0xff141518));
    g.setGradientFill(chassisGrad);
    g.fillRoundedRectangle(getLocalBounds().toFloat(), 10.0f);

    g.setColour(juce::Colour(0xff27272a));
    g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(0.5f), 10.0f, 1.0f);

    auto drawModuleBay = [&](float x, float y, float w, float h)
    {
        juce::ColourGradient grad(juce::Colour(0xff1f2126), x, y, juce::Colour(0xff121316), x, y + h, false);
        g.setGradientFill(grad);
        g.fillRoundedRectangle(x, y, w, h, 8.0f);
        g.setColour(juce::Colour(0xff27272a));
        g.drawRoundedRectangle(x, y, w, h, 8.0f, 1.0f);
    };

    // 1. Top Bar
    g.setColour(juce::Colour(0xff121316));
    g.fillRoundedRectangle(10.0f, 10.0f, 900.0f, 32.0f, 6.0f);
    g.setColour(juce::Colour(0xff27272a));
    g.drawRoundedRectangle(10.0f, 10.0f, 900.0f, 32.0f, 6.0f, 1.0f);

    g.setFont(makeFont(9.0f, true, true));
    g.setColour(juce::Colour(0xffa1a1aa));
    g.drawText("IN", 602, 16, 20, 20, juce::Justification::centredRight, false);
    const float inDb = processor.apvts.getRawParameterValue("inputGain")->load();
    g.setColour(juce::Colour(0xffe4e4e7));
    g.drawText((inDb > 0.05f ? "+" : "") + juce::String(inDb, 1), 688, 16, 32, 20, juce::Justification::centredLeft, false);
    g.setColour(juce::Colour(0xffa1a1aa));
    g.drawText("MIX", 722, 16, 24, 20, juce::Justification::centredRight, false);
    const int mixVal = static_cast<int>(std::round(processor.apvts.getRawParameterValue("mix")->load()));
    g.setColour(juce::Colour(0xffe4e4e7));
    g.drawText(juce::String(mixVal) + "%", 812, 16, 36, 20, juce::Justification::centredLeft, false);

    // 2. Analyzer + Detection Bay
    drawModuleBay(10.0f, 48.0f, 900.0f, 176.0f);
    g.setFont(makeFont(9.0f, true, false));
    g.setColour(juce::Colour(0xffd4d4d8));
    g.drawText("DETECTION", 20, 178, 96, 12, juce::Justification::left, false);

    // Separation activity bar
    g.setColour(juce::Colours::black);
    g.fillRoundedRectangle(20.0f, 195.0f, 96.0f, 6.0f, 2.0f);
    g.setColour(juce::Colour(0xff27272a));
    g.drawRoundedRectangle(20.0f, 195.0f, 96.0f, 6.0f, 2.0f, 1.0f);
    if (sepMeterRatio > 0.01f)
    {
        juce::ColourGradient sepGrad(juce::Colour(0xff10b981), 20.0f, 195.0f,
                                     juce::Colour(0xfffde047), 116.0f, 195.0f, false);
        g.setGradientFill(sepGrad);
        g.fillRoundedRectangle(21.0f, 196.0f, 94.0f * juce::jlimit(0.0f, 1.0f, sepMeterRatio), 4.0f, 1.5f);
    }

    g.setFont(makeFont(8.2f, true, false));
    g.setColour(juce::Colour(0xffa1a1aa));
    g.drawText("ADAPT", 768, 172, 48, 12, juce::Justification::centred, false);

    // 3. Lower Left Channels Bay
    drawModuleBay(10.0f, 230.0f, 216.0f, 226.0f);
    g.setColour(juce::Colour(0xff27272a));
    g.drawVerticalLine(118, 240.0f, 446.0f);

    auto drawChannelDecor = [&](int cx, const juce::String& title, juce::Colour accent, float meterNorm,
                                float gainDb, int widthPct)
    {
        g.setFont(makeFont(9.2f, true, false));
        g.setColour(accent);
        g.drawText(title, cx - 42, 235, 84, 13, juce::Justification::centred, false);

        // Track & Meter behind slider
        const float trX = static_cast<float>(cx - 7);
        const float trY = 276.0f;
        const float trW = 14.0f;
        const float trH = 122.0f;
        g.setColour(juce::Colours::black);
        g.fillRoundedRectangle(trX, trY, trW, trH, 2.0f);
        g.setColour(juce::Colour(0xff27272a));
        g.drawRoundedRectangle(trX, trY, trW, trH, 2.0f, 1.0f);

        if (meterNorm > 0.005f)
        {
            const float mh = (trH - 4.0f) * meterNorm;
            juce::ColourGradient mg(accent.darker(0.2f), trX, trY + trH,
                                    juce::Colour(0xfffde047), trX, trY, false);
            g.setGradientFill(mg);
            g.fillRect(trX + 2.0f, trY + trH - 2.0f - mh, trW - 4.0f, mh);
        }

        // Scale ticks
        g.setFont(makeFont(7.8f, false, true));
        const char* ticks[8] = { "+12", "+6", "0", "-6", "-12", "-24", "-36", "-48" };
        for (int t = 0; t < 8; ++t)
        {
            const float ty = trY + (trH / 7.0f) * t;
            g.setColour(juce::Colour(0xff3f3f46));
            g.drawHorizontalLine(static_cast<int>(ty), trX + trW + 3.0f, trX + trW + 7.0f);
            g.setColour(juce::Colour(0xff71717a));
            g.drawText(ticks[t], static_cast<int>(trX + trW + 9), static_cast<int>(ty - 5), 24, 10, juce::Justification::left, false);
        }

        // Digital Gain Readout
        g.setColour(juce::Colours::black);
        g.fillRoundedRectangle(static_cast<float>(cx - 28), 410.0f, 56.0f, 18.0f, 2.0f);
        g.setColour(juce::Colour(0xff3f3f46));
        g.drawRoundedRectangle(static_cast<float>(cx - 28), 410.0f, 56.0f, 18.0f, 2.0f, 1.0f);
        g.setFont(makeFont(9.0f, true, true));
        g.setColour(accent);
        g.drawText((gainDb > 0.05f ? "+" : "") + juce::String(gainDb, 1) + " dB",
                   cx - 28, 410, 56, 18, juce::Justification::centred, false);

        // Width label
        g.setFont(makeFont(8.2f, false, true));
        g.setColour(juce::Colour(0xffa1a1aa));
        g.drawText("W:" + juce::String(widthPct) + "%", cx - 44, 434, 34, 14, juce::Justification::left, false);
    };

    const float sibGainVal = processor.apvts.getRawParameterValue("sib_gain")->load();
    const int sibWidthVal = static_cast<int>(std::round(processor.apvts.getRawParameterValue("sib_width")->load()));
    drawChannelDecor(64, "SIBILANCE", juce::Colour(0xff6ee7b7), sibMeterNorm, sibGainVal, sibWidthVal);

    const float bodyGainVal = processor.apvts.getRawParameterValue("body_gain")->load();
    const int bodyWidthVal = static_cast<int>(std::round(processor.apvts.getRawParameterValue("body_width")->load()));
    drawChannelDecor(172, "BODY", juce::Colour(0xfffcd34d), bodyMeterNorm, bodyGainVal, bodyWidthVal);

    // 4. Center FX Rack Bay
    drawModuleBay(234.0f, 230.0f, 534.0f, 226.0f);
    g.setFont(makeFont(8.5f, false, true));
    g.setColour(juce::Colour(0xffa1a1aa));
    g.drawText("ORDEN:", 664, 238, 44, 20, juce::Justification::centredRight, false);

    // Active Module Detail Box
    g.setColour(juce::Colours::black.withAlpha(0.55f));
    g.fillRoundedRectangle(244.0f, 320.0f, 514.0f, 128.0f, 6.0f);
    g.setColour(juce::Colour(0xff27272a));
    g.drawRoundedRectangle(244.0f, 320.0f, 514.0f, 128.0f, 6.0f, 1.0f);
    g.drawHorizontalLine(348, 250.0f, 752.0f);

    g.setFont(makeFont(10.0f, true, false));
    g.setColour(juce::Colour(0xffe4e4e7));
    g.drawText(getModuleShortName(selectedFxMod), 252, 325, 84, 18, juce::Justification::left, false);
    g.setFont(makeFont(9.0f, false, true));
    g.setColour(juce::Colour(0xff71717a));
    g.drawText(activeFxIsSib ? "(Sibilance)" : "(Body)", 334, 325, 90, 18, juce::Justification::left, false);

    // Compressor Live GR Meter
    if (selectedFxMod == LayerDSP::Comp)
    {
        g.setColour(juce::Colour(0xff27272a));
        g.drawVerticalLine(708, 355.0f, 442.0f);

        g.setFont(makeFont(8.5f, true, false));
        g.setColour(juce::Colour(0xfffb7185));
        g.drawText("GR", 714, 354, 34, 12, juce::Justification::centred, false);

        g.setColour(juce::Colours::black);
        g.fillRoundedRectangle(725.0f, 368.0f, 12.0f, 58.0f, 2.0f);
        g.setColour(juce::Colour(0xff27272a));
        g.drawRoundedRectangle(725.0f, 368.0f, 12.0f, 58.0f, 2.0f, 1.0f);

        const float grNorm = juce::jlimit(0.0f, 1.0f, std::abs(compGrDb) / 24.0f);
        if (grNorm > 0.005f)
        {
            juce::ColourGradient grGrad(juce::Colour(0xfff43f5e), 725.0f, 368.0f,
                                        juce::Colour(0xff991b1b), 725.0f, 426.0f, false);
            g.setGradientFill(grGrad);
            g.fillRect(727.0f, 370.0f, 8.0f, 54.0f * grNorm);
        }

        g.setFont(makeFont(8.5f, true, true));
        g.setColour(juce::Colour(0xfffda4af));
        g.drawText(compGrDb <= -0.05f ? juce::String(compGrDb, 1) : "0.0",
                   712, 428, 38, 14, juce::Justification::centred, false);
    }

    // 5. Output Bay
    drawModuleBay(776.0f, 230.0f, 134.0f, 226.0f);
    g.setColour(juce::Colour(0xff7f1d1d));
    g.fillRoundedRectangle(788.0f, 241.0f, 12.0f, 6.0f, 3.0f);
    g.fillRoundedRectangle(886.0f, 241.0f, 12.0f, 6.0f, 3.0f);

    g.setFont(makeFont(10.0f, true, false));
    g.setColour(juce::Colour(0xffe4e4e7));
    g.drawText("OUTPUT", 802, 236, 82, 16, juce::Justification::centred, false);

    // Output Dual Meters & Ticks
    const float outTrY = 274.0f;
    const float outTrH = 136.0f;
    g.setFont(makeFont(7.8f, false, true));
    const char* outTicks[8] = { "+12", "+6", "0", "-6", "-12", "-24", "-36", "-48" };
    for (int t = 0; t < 8; ++t)
    {
        const float ty = outTrY + (outTrH / 7.0f) * t;
        g.setColour(juce::Colour(0xff71717a));
        g.drawText(outTicks[t], 784, static_cast<int>(ty - 5), 24, 10, juce::Justification::right, false);
        g.setColour(juce::Colour(0xff3f3f46));
        g.drawHorizontalLine(static_cast<int>(ty), 810.0f, 814.0f);
    }

    auto drawOutMeter = [&](float mx, float norm)
    {
        g.setColour(juce::Colours::black);
        g.fillRoundedRectangle(mx, outTrY, 10.0f, outTrH, 2.0f);
        g.setColour(juce::Colour(0xff27272a));
        g.drawRoundedRectangle(mx, outTrY, 10.0f, outTrH, 2.0f, 1.0f);
        if (norm > 0.005f)
        {
            const float mh = (outTrH - 4.0f) * juce::jlimit(0.0f, 1.0f, norm);
            juce::ColourGradient og(juce::Colour(0xffd97706), mx, outTrY + outTrH,

                                    juce::Colour(0xfffde047), mx, outTrY, false);
            g.setGradientFill(og);
            g.fillRect(mx + 1.5f, outTrY + outTrH - 2.0f - mh, 7.0f, mh);
        }
    };
    drawOutMeter(838.0f, outMeterL);
    drawOutMeter(860.0f, outMeterR);

    // Output L/R Readouts
    auto drawOutBox = [&](float bx, const juce::String& txt)
    {
        g.setColour(juce::Colours::black);
        g.fillRoundedRectangle(bx, 428.0f, 50.0f, 18.0f, 2.0f);
        g.setColour(juce::Colour(0xff3f3f46));
        g.drawRoundedRectangle(bx, 428.0f, 50.0f, 18.0f, 2.0f, 1.0f);
        g.setFont(makeFont(9.0f, true, true));
        g.setColour(juce::Colour(0xfffde68a));
        g.drawText(txt, static_cast<int>(bx), 428, 50, 18, juce::Justification::centred, false);
    };
    drawOutBox(790.0f, outDbTextL);
    drawOutBox(846.0f, outDbTextR);

    // 6. Branding Footer (Vertical Stack, +20% Larger)
    const float midX = getWidth() * 0.5f;
    g.setFont(makeFont(17.0f, true, true));
    g.setColour(juce::Colour(0xffe4e4e7));
    g.drawText("A  |  R", 0, 460, getWidth(), 18, juce::Justification::centred, false);

    juce::ColourGradient line1Grad(juce::Colours::transparentBlack, midX - 115.0f, 480.0f,
                                   juce::Colours::transparentBlack, midX + 115.0f, 480.0f, false);
    line1Grad.addColour(0.5, juce::Colour(0xff52525b));
    g.setGradientFill(line1Grad);
    g.fillRect(midX - 115.0f, 480.0f, 230.0f, 1.0f);

    g.setFont(makeFont(14.5f, true, false));
    g.setColour(juce::Colour(0xffa1a1aa));
    g.drawText("A R - E S S E R", 0, 482, getWidth(), 16, juce::Justification::centred, false);

    juce::ColourGradient line2Grad(juce::Colours::transparentBlack, midX - 86.0f, 500.0f,
                                   juce::Colours::transparentBlack, midX + 86.0f, 500.0f, false);
    line2Grad.addColour(0.5, juce::Colour(0xff3f3f46));
    g.setGradientFill(line2Grad);
    g.fillRect(midX - 86.0f, 500.0f, 172.0f, 1.0f);

    g.setFont(makeFont(12.0f, false, true));
    g.setColour(juce::Colour(0xff71717a));
    g.drawText("Sonart.dB", 0, 502, getWidth(), 14, juce::Justification::centred, false);
}

//==============================================================================
AREsserAudioProcessorEditor::AREsserAudioProcessorEditor(AREsserAudioProcessor& p)
    : AudioProcessorEditor(&p),
      audioProcessor(p),
      mainView(p),
      resizeGrip(this, &constrainer)
{
    addAndMakeVisible(mainView);
    addAndMakeVisible(resizeGrip);

    constrainer.setFixedAspectRatio(920.0 / 520.0);
    constrainer.setSizeLimits(644, 364, 1472, 832);
    setResizable(true, true);
    setResizeLimits(644, 364, 1472, 832);

    setSize(920, 520);
}

void AREsserAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff0e0f11));
}

void AREsserAudioProcessorEditor::resized()
{
    mainView.setBounds(0, 0, 920, 520);
    const float sx = static_cast<float>(getWidth()) / 920.0f;
    const float sy = static_cast<float>(getHeight()) / 520.0f;
    mainView.setTransform(juce::AffineTransform::scale(sx, sy));

    resizeGrip.setBounds(getWidth() - 18, getHeight() - 18, 18, 18);
    resizeGrip.toFront(false);
}
