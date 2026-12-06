#pragma once

#include "PluginProcessor.h"
#include <array>
#include <memory>
#include <vector>

class AREsserLookAndFeel : public juce::LookAndFeel_V4
{
public:
    AREsserLookAndFeel();

    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPosProportional, float rotaryStartAngle,
                          float rotaryEndAngle, juce::Slider& slider) override;

    void drawLinearSlider(juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPos, float minSliderPos, float maxSliderPos,
                          juce::Slider::SliderStyle style, juce::Slider& slider) override;

    void drawButtonBackground(juce::Graphics& g, juce::Button& button,
                              const juce::Colour& backgroundColour,
                              bool shouldDrawButtonAsHighlighted,
                              bool shouldDrawButtonAsDown) override;

    void drawComboBox(juce::Graphics& g, int width, int height, bool isButtonDown,
                      int buttonX, int buttonY, int buttonW, int buttonH,
                      juce::ComboBox& box) override;
};

class KnobWithReadout : public juce::Component
{
public:
    KnobWithReadout(const juce::String& labelText, const juce::String& unitText,
                    int decimalsCount, juce::Colour accentCol);

    void resized() override;
    void paint(juce::Graphics& g) override;

    juce::Slider slider;

private:
    juce::String label;
    juce::String unit;
    int decimals = 1;
    juce::Colour accent;
    juce::Label readout;
};

class WaveformSpectrumDisplay : public juce::Component, private juce::Timer
{
public:
    explicit WaveformSpectrumDisplay(AREsserAudioProcessor& p);
    ~WaveformSpectrumDisplay() override { stopTimer(); }

    void paint(juce::Graphics& g) override;
    void resized() override;
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;
    void mouseUp(const juce::MouseEvent& e) override;

private:
    void timerCallback() override;
    void computeFft(const std::array<float, AREsserAudioProcessor::kFftSize>& ring,
                    int writeIdx, std::vector<float>& outDb);

    float freqToX(float freq, float width) const noexcept;
    float xToFreq(float x, float width) const noexcept;
    float dbToY(float db, float height) const noexcept;
    float yToDb(float y, float height) const noexcept;
    static float ampToWaveNorm(float amp) noexcept;

    AREsserAudioProcessor& processor;
    bool spectrumMode = false;
    juce::TextButton waveBtn { "WAVEFORM" };
    juce::TextButton specBtn { "SPECTRUM" };

    enum class DragTarget { None, Threshold, MinFreq, MaxFreq };
    DragTarget dragTarget = DragTarget::None;

    juce::dsp::FFT fft { 11 }; // 2048 points
    juce::dsp::WindowingFunction<float> window { 2048, juce::dsp::WindowingFunction<float>::hann };
    std::vector<float> fftWorkspace;
    std::vector<float> inSpecDb, sibSpecDb, bodySpecDb;
};

class AREsserMainView : public juce::Component, private juce::Timer
{
public:
    explicit AREsserMainView(AREsserAudioProcessor& p);
    ~AREsserMainView() override { stopTimer(); }

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    void timerCallback() override;
    void rebuildFxModuleControls();
    void refreshFxSlotButtons();
    void updateListenButtons();

    AREsserAudioProcessor& processor;
    AREsserLookAndFeel lnf;

    // Top bar
    juce::TextButton bypassBtn { "ACTIVE" };
    juce::TextButton slotABtn { "A" };
    juce::TextButton slotBBtn { "B" };
    juce::ComboBox presetBox;
    juce::TextButton resetPresetBtn { "RST" };

    std::array<juce::TextButton, 4> listenBtns {
        juce::TextButton("MIX"), juce::TextButton("SIB"),
        juce::TextButton("BODY"), juce::TextButton("DELTA")
    };

    juce::Slider inGainSlider;
    juce::Slider mixSlider;
    juce::TextButton limiterBtn { "LIMIT" };

    // Graphic display
    WaveformSpectrumDisplay display;

    // Detection section
    std::unique_ptr<KnobWithReadout> threshKnob, sensKnob, minFreqKnob, maxFreqKnob, smoothKnob;
    juce::TextButton adaptBtn { "ON" };
    float sepMeterRatio = 0.0f;

    // Parallel channels
    juce::TextButton sibSoloBtn { "S" }, sibMuteBtn { "M" };
    juce::Slider sibGainSlider, sibWidthSlider;
    juce::TextButton bodySoloBtn { "S" }, bodyMuteBtn { "M" };
    juce::Slider bodyGainSlider, bodyWidthSlider;
    float sibMeterNorm = 0.0f, bodyMeterNorm = 0.0f;

    // FX Rack
    bool activeFxIsSib = true;
    int selectedFxMod = LayerDSP::Comp;
    juce::TextButton sibFxTabBtn { "SIBILANCE FX" };
    juce::TextButton bodyFxTabBtn { "BODY FX" };
    juce::TextButton moveLeftBtn { "<" };
    juce::TextButton moveRightBtn { ">" };

    std::array<juce::TextButton, 8> fxSlotSelectBtns;
    std::array<juce::TextButton, 8> fxSlotPowerBtns;
    juce::TextButton activeModPowerBtn { "ON" };

    // Active FX module controls (dynamically bound to APVTS for current layer & module)
    std::vector<std::unique_ptr<KnobWithReadout>> fxKnobs;
    juce::ComboBox satModeBox;
    juce::TextButton delayPingPongBtn { "ON" };
    float compGrDb = 0.0f;

    // Output section
    juce::Slider outGainSlider;
    float outMeterL = 0.0f, outMeterR = 0.0f;
    juce::String outDbTextL { "-inf" }, outDbTextR { "-inf" };

    // Permanent APVTS attachments (declared AFTER components!)
    using SliderAtt = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAtt = juce::AudioProcessorValueTreeState::ButtonAttachment;

    std::unique_ptr<ButtonAtt> bypassAtt, limiterAtt, adaptAtt;
    std::unique_ptr<ButtonAtt> sibSoloAtt, sibMuteAtt, bodySoloAtt, bodyMuteAtt;
    std::unique_ptr<SliderAtt> inGainAtt, mixAtt, outGainAtt;
    std::unique_ptr<SliderAtt> threshAtt, sensAtt, minFreqAtt, maxFreqAtt, smoothAtt;
    std::unique_ptr<SliderAtt> sibGainAtt, sibWidthAtt, bodyGainAtt, bodyWidthAtt;

    // Dynamic FX attachments
    std::vector<std::unique_ptr<SliderAtt>> fxSliderAtts;
    std::vector<std::unique_ptr<ButtonAtt>> fxButtonAtts;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment>> fxComboAtts;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AREsserMainView)
};

class ARResizeGrip : public juce::ResizableCornerComponent
{
public:
    ARResizeGrip(juce::Component* componentToResize, juce::ComponentBoundsConstrainer* constrainer)
        : juce::ResizableCornerComponent(componentToResize, constrainer) {}

    void paint(juce::Graphics& g) override
    {
        const float w = static_cast<float>(getWidth());
        const float h = static_cast<float>(getHeight());
        g.setColour(juce::Colour(0xffa1a1aa).withAlpha(0.75f));
        g.drawLine(w - 11.0f, h - 2.0f, w - 2.0f, h - 11.0f, 1.3f);
        g.drawLine(w - 7.0f, h - 2.0f, w - 2.0f, h - 7.0f, 1.3f);
        g.drawLine(w - 3.5f, h - 2.0f, w - 2.0f, h - 3.5f, 1.3f);
    }
};

class AREsserAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit AREsserAudioProcessorEditor(AREsserAudioProcessor&);
    ~AREsserAudioProcessorEditor() override = default;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    AREsserAudioProcessor& audioProcessor;
    AREsserMainView mainView;
    juce::ComponentBoundsConstrainer constrainer;
    ARResizeGrip resizeGrip;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AREsserAudioProcessorEditor)
};
