#include "MainComponent.h"

//==============================================================================
MainComponent::MainComponent()
{
    // 周波数スライダー：50Hz〜5000Hz。低い周波数側を細かく操作できるように目盛りを歪ませる
    frequencySlider.setRange (50.0, 5000.0, 1.0);
    frequencySlider.setSkewFactorFromMidPoint (500.0);
    frequencySlider.setTextValueSuffix (" Hz");
    frequencySlider.setValue (frequency.load(), juce::dontSendNotification);
    frequencySlider.onValueChange = [this] {
        frequency.store ((float) frequencySlider.getValue());
    };
    addAndMakeVisible (frequencySlider);

    frequencyLabel.setText ("Frequency", juce::dontSendNotification);
    frequencyLabel.attachToComponent (&frequencySlider, true);
    addAndMakeVisible (frequencyLabel);

    // 音量スライダー：0.0〜0.5。耳とスピーカーを守るため上限を控えめにしておく
    levelSlider.setRange (0.0, 0.5, 0.01);
    levelSlider.setValue (level.load(), juce::dontSendNotification);
    levelSlider.onValueChange = [this] {
        level.store ((float) levelSlider.getValue());
    };
    addAndMakeVisible (levelSlider);

    levelLabel.setText ("Level", juce::dontSendNotification);
    levelLabel.attachToComponent (&levelSlider, true);
    addAndMakeVisible (levelLabel);

    // Make sure you set the size of the component after
    // you add any child components.
    setSize (800, 600);

    // Some platforms require permissions to open input channels so request that here
    if (juce::RuntimePermissions::isRequired (juce::RuntimePermissions::recordAudio)
        && ! juce::RuntimePermissions::isGranted (juce::RuntimePermissions::recordAudio))
    {
        juce::RuntimePermissions::request (juce::RuntimePermissions::recordAudio,
                                           [&] (bool granted) { setAudioChannels (granted ? 2 : 0, 2); });
    }
    else
    {
        // Specify the number of input and output channels that we want to open
        setAudioChannels (2, 2);
    }
}

MainComponent::~MainComponent()
{
    // This shuts down the audio device and clears the audio source.
    shutdownAudio();
}

//==============================================================================
void MainComponent::prepareToPlay (int samplesPerBlockExpected, double sampleRate)
{
    juce::ignoreUnused (samplesPerBlockExpected);

    // オーディオデバイスが開始されるときに、サンプリングレートを覚えておく
    currentSampleRate = sampleRate;
    phase = 0.0;
}

void MainComponent::getNextAudioBlock (const juce::AudioSourceChannelInfo& bufferToFill)
{
    // まずバッファを無音で初期化する
    bufferToFill.clearActiveBufferRegion();

    // スライダーで設定された値を、このバッファの処理の最初に1回だけ読み出す
    const double currentFrequency = frequency.load();
    const float currentLevel = level.load();

    // 1サンプル進むごとに位相をどれだけ進めるか
    const double twoPi = juce::MathConstants<double>::twoPi;
    const double phaseDelta = twoPi * currentFrequency / currentSampleRate;

    auto* buffer = bufferToFill.buffer;

    for (int sample = 0; sample < bufferToFill.numSamples; ++sample)
    {
        const float value = (float) std::sin (phase) * currentLevel;

        // 全チャンネルに同じ値を書き込む
        for (int channel = 0; channel < buffer->getNumChannels(); ++channel)
        {
            buffer->setSample (channel, bufferToFill.startSample + sample, value);
        }

        // 位相を進める。2π を超えたら巻き戻して、値が大きくなり続けないようにする
        phase += phaseDelta;

        if (phase >= twoPi)
        {
            phase -= twoPi;
        }
    }
}

void MainComponent::releaseResources()
{
    // This will be called when the audio device stops, or when it is being
    // restarted due to a setting change.

    // For more details, see the help for AudioProcessor::releaseResources()
}

//==============================================================================
void MainComponent::paint (juce::Graphics& g)
{
    // (Our component is opaque, so we must completely fill the background with a solid colour)
    // 背景をグラファイト調の濃い灰色で塗りつぶす
    g.fillAll (juce::Colour (0xff3c3f44));
}

void MainComponent::resized()
{
    // ウィンドウの上から順に、スライダーを1行ずつ配置する
    // 左側の 100px はラベル（"Frequency", "Level"）のために空けておく
    auto area = getLocalBounds().reduced (20);
    const int labelWidth = 100;
    const int rowHeight = 40;

    frequencySlider.setBounds (area.removeFromTop (rowHeight).withTrimmedLeft (labelWidth));
    levelSlider.setBounds (area.removeFromTop (rowHeight).withTrimmedLeft (labelWidth));
}
