#include "MainComponent.h"

// このファイルの中だけで使う定数や関数は、無名名前空間で囲む
// 無名名前空間の中に書いたものは、他のソースファイルからは見えなくなる
namespace
{
//==============================================================================
// 画面に描画するSVG画像（波形）。ここでは文字列としてソースコードに埋め込んでいる
// 波形は <path> で1回だけ定義し、<use> で太さと不透明度を変えて重ね描きすることで、ぼかしたような光を表現する
// 左右の端は <mask> と線形グラデーションでフェードさせる
const char* const waveSvg = R"svg(
<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 400 240">
  <defs>
    <linearGradient id="fade" x1="0" y1="0" x2="1" y2="0">
      <stop offset="0"    stop-color="#000000"/>
      <stop offset="0.15" stop-color="#ffffff"/>
      <stop offset="0.85" stop-color="#ffffff"/>
      <stop offset="1"    stop-color="#000000"/>
    </linearGradient>
    <mask id="fadeEdges" maskUnits="userSpaceOnUse" x="0" y="0" width="400" height="240">
      <rect x="0" y="0" width="400" height="240" fill="url(#fade)"/>
    </mask>
    <path id="wave" d="M20,120 C50,20 80,20 110,120 S170,220 200,120 S260,20 290,120 S350,220 380,120"
          fill="none" stroke-linecap="round" stroke-linejoin="round"/>
  </defs>
  <g mask="url(#fadeEdges)">
    <use href="#wave" stroke="#6fa8dc" stroke-width="28" stroke-opacity="0.04"/>
    <use href="#wave" stroke="#6fa8dc" stroke-width="22" stroke-opacity="0.05"/>
    <use href="#wave" stroke="#6fa8dc" stroke-width="17" stroke-opacity="0.07"/>
    <use href="#wave" stroke="#6fa8dc" stroke-width="12" stroke-opacity="0.10"/>
    <use href="#wave" stroke="#6fa8dc" stroke-width="8"  stroke-opacity="0.15"/>
    <use href="#wave" stroke="#6fa8dc" stroke-width="5"  stroke-opacity="0.25"/>
    <use href="#wave" stroke="#cfe2f3" stroke-width="2.5"/>
  </g>
</svg>
)svg";

} // namespace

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

    // SVG文字列をパースして、描画オブジェクト（Drawable）を生成する
    waveDrawable = juce::Drawable::createFromSVGString (waveSvg);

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
    // 背景をグラファイト（黒鉛のような濃い灰色）で塗りつぶす
    g.fillAll (juce::Colour (0xff3c3f44));

    // SVGを、縦横比を保ったまま waveArea の中央に収まる大きさで描画する
    if (waveDrawable != nullptr)
    {
        waveDrawable->drawWithin (g, waveArea.toFloat(), juce::RectanglePlacement::centred, 1.0f);
    }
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

    // 残った領域をSVGの描画領域にする
    waveArea = area.reduced (20);
}
