#include "MainComponent.h"

// このファイルの中だけで使う定数や関数は、無名名前空間で囲む
namespace
{
//==============================================================================
// SVGのひな形。{...} の部分を、フレームごとに計算した値で置き換えてからパースする
const char* const waveSvgTemplate = R"svg(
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
    <path id="wave" d="{WAVE_PATH}" fill="none" stroke-linecap="round" stroke-linejoin="round"/>
  </defs>
  <g mask="url(#fadeEdges)">
    <use href="#wave" stroke="{GLOW_COLOUR}" stroke-width="28" stroke-opacity="0.04"/>
    <use href="#wave" stroke="{GLOW_COLOUR}" stroke-width="22" stroke-opacity="0.05"/>
    <use href="#wave" stroke="{GLOW_COLOUR}" stroke-width="17" stroke-opacity="0.07"/>
    <use href="#wave" stroke="{GLOW_COLOUR}" stroke-width="12" stroke-opacity="0.10"/>
    <use href="#wave" stroke="{GLOW_COLOUR}" stroke-width="8"  stroke-opacity="0.15"/>
    <use href="#wave" stroke="{GLOW_COLOUR}" stroke-width="5"  stroke-opacity="0.25"/>
    <use href="#wave" stroke="{CORE_COLOUR}" stroke-width="2.5"/>
  </g>
</svg>
)svg";

// 周波数（50Hz〜5000Hz）を、0.0〜1.0 の「音の高さ」に変換する
// 人の耳は周波数の「比」で音の高さを感じるので、対数を使って変換する
float frequencyToPitch (float frequencyHz)
{
    const float pitch = std::log (frequencyHz / 50.0f) / std::log (5000.0f / 50.0f);
    return juce::jlimit (0.0f, 1.0f, pitch);
}

// SVG の stop-color などに書ける "#rrggbb" 形式の文字列にする
juce::String toSvgColour (juce::Colour colour)
{
    return "#" + colour.toDisplayString (false);
}

// 音の高さ・音量・波の位相から、1フレームぶんの SVG 文字列を組み立てる
juce::String createWaveSvg (float pitch, float level, double wavePhase)
{
    // 色相（0.0〜1.0 で色の種類を表す）：低い音は赤（0.0）、高い音は青紫（0.75）
    // 光の部分は鮮やかに、芯の線は白に近い淡い色にする
    const float hue = 0.75f * pitch;
    const auto glowColour = juce::Colour::fromHSV (hue, 0.6f, 0.95f, 1.0f);
    const auto coreColour = juce::Colour::fromHSV (hue, 0.2f, 0.95f, 1.0f);

    // 画面に描く波の周期数：低い音は1周期、高い音は8周期
    const double cycles = 1.0 + 7.0 * pitch;

    // 波の振幅：音量（0.0〜0.5）に合わせて 10〜100
    const double amplitude = 10.0 + 180.0 * level;

    // 波形を、短い直線をつないだ折れ線（"M x,y L x,y L x,y ..."）として書き出す
    const double twoPi = juce::MathConstants<double>::twoPi;
    const int numPoints = 200;
    juce::String wavePath;

    for (int i = 0; i <= numPoints; ++i)
    {
        const double t = (double) i / (double) numPoints;   // 左端 0.0 〜 右端 1.0
        const double x = 20.0 + 360.0 * t;
        const double y = 120.0 - amplitude * std::sin (twoPi * cycles * t - wavePhase);

        wavePath << (i == 0 ? "M" : " L") << juce::String (x, 1) << "," << juce::String (y, 1);
    }

    // ひな形の {...} を、計算した値に置き換えた SVG 文字列を返す
    // replace() は一致した箇所をすべて置き換えるので、6本の <use> にある {GLOW_COLOUR} も一度にまとめて置き換わる
    // replace() は元の文字列を変更せず、置き換えた新しい文字列を返すので、このように続けて呼び出せる
    return juce::String (waveSvgTemplate)
        .replace ("{GLOW_COLOUR}", toSvgColour (glowColour))
        .replace ("{CORE_COLOUR}", toSvgColour (coreColour))
        .replace ("{WAVE_PATH}",   wavePath);
}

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

    // 画面のリフレッシュごとに updateWave() を呼び出してもらう
    // 引数の timestampSec は、次のフレームが表示される時刻（秒）
    vblankAttachment = juce::VBlankAttachment (this, [this] (double timestampSec) {
        updateWave (timestampSec);
    });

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
void MainComponent::updateWave (double timestampSec)
{
    // 前のフレームからの経過時間 [秒]。最初のフレームでは 0 にする
    const double elapsed = (lastFrameTime < 0.0) ? 0.0 : timestampSec - lastFrameTime;
    lastFrameTime = timestampSec;

    // スライダーで設定された値を読み出す
    const float pitch = frequencyToPitch (frequency.load());
    const float currentLevel = level.load();

    // 波を横に流す。高い音ほど速く流す（1秒あたり 0.5〜2 周期ぶん）
    // 経過時間ぶんだけ位相を進めて 2π で巻き戻す考え方は、Step 2 のオーディオ処理と同じ
    const double twoPi = juce::MathConstants<double>::twoPi;
    const double cyclesPerSecond = 0.5 + 1.5 * pitch;
    wavePhase = std::fmod (wavePhase + twoPi * cyclesPerSecond * elapsed, twoPi);

    // SVG文字列を組み立て直してパースし、描画オブジェクト（Drawable）を作り直す
    waveDrawable = juce::Drawable::createFromSVGString (createWaveSvg (pitch, currentLevel, wavePhase));

    // SVGの描画領域だけを再描画するよう依頼する（実際の描画は paint() で行われる）
    repaint (waveArea);
}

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
