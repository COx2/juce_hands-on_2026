#include "MainComponent.h"

//==============================================================================
MainComponent::MainComponent()
{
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

    const double frequency = 440.0;   // 鳴らしたい周波数 [Hz]（ラの音）
    const float level = 0.2f;         // 音量（0.0〜1.0）

    // 1サンプル進むごとに位相をどれだけ進めるか
    const double twoPi = juce::MathConstants<double>::twoPi;
    const double phaseDelta = twoPi * frequency / currentSampleRate;

    auto* buffer = bufferToFill.buffer;

    for (int sample = 0; sample < bufferToFill.numSamples; ++sample)
    {
        const float value = (float) std::sin (phase) * level;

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

    // You can add your drawing code here!
}

void MainComponent::resized()
{
    // This is called when the MainContentComponent is resized.
    // If you add any child components, this is where you should
    // update their positions.
}
