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
    // 画面の更新（フレーム）ごとに呼び出され、SVG を作り直す
    void updateWave (double timestampSec);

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

    // アニメーションの状態。GUIスレッドだけが読み書きするので std::atomic にしなくてよい
    // 前のフレームの時刻 [秒]（-1 はまだフレームがないことを表す）
    double lastFrameTime = -1.0;
    // 波を横に流すための位相（ラジアン）
    double wavePhase = 0.0;

    // 画面のリフレッシュ（垂直同期）ごとにコールバックを呼び出すオブジェクト
    // コールバックが他のメンバー変数を使うので、それらより後ろ（先に破棄される位置）に置く
    juce::VBlankAttachment vblankAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MainComponent)
};
