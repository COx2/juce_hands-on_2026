#pragma once

#include <JuceHeader.h>

//==============================================================================
/*
    This component lives inside our window, and this is where you should put all
    your controls and content.
*/
class MainComponent  : public juce::AudioAppComponent
{
public:
    //==============================================================================
    MainComponent();
    ~MainComponent() override;

    //==============================================================================
    void prepareToPlay (int samplesPerBlockExpected, double sampleRate) override;
    void getNextAudioBlock (const juce::AudioSourceChannelInfo& bufferToFill) override;
    void releaseResources() override;

    //==============================================================================
    void paint (juce::Graphics& g) override;
    void resized() override;

private:
    //==============================================================================
    // オーディオデバイスのサンプリングレート（prepareToPlay で受け取る）
    double currentSampleRate = 48000.0;

    // サイン波の現在の位相（ラジアン）。バッファをまたいで保持する
    double phase = 0.0;

    // GUIスレッド（スライダー）とオーディオスレッド（getNextAudioBlock）の
    // 両方から読み書きする値は std::atomic にしておく
    std::atomic<float> frequency { 440.0f };
    std::atomic<float> level { 0.2f };

    // 画面に配置するGUI部品
    juce::Slider frequencySlider;
    juce::Label frequencyLabel;
    juce::Slider levelSlider;
    juce::Label levelLabel;

    // SVGから生成した描画オブジェクトと、それを描画する領域
    std::unique_ptr<juce::Drawable> waveDrawable;
    juce::Rectangle<int> waveArea;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MainComponent)
};
