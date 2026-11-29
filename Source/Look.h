#pragma once

#include <JuceHeader.h>

// 화면 전체에서 쓰는 색·글꼴·아이콘.
// 색은 "거의 검정 배경 + 미묘한 패널 + 주황 포인트 하나"로 절제한다(DAW들처럼).
namespace ui
{
inline const juce::Colour bg        { 0xff0f1013 };   // 창 바탕
inline const juce::Colour surface   { 0xff17181d };   // 메뉴·보조 창
inline const juce::Colour inset     { 0xff14161a };   // 콤보 같은 '파인' 입력 자리
inline const juce::Colour control   { 0xff1b1d22 };   // 버튼
inline const juce::Colour controlHi { 0xff262932 };
inline const juce::Colour line      { 0xff1e2127 };   // 구역을 나누는 헤어라인
inline const juce::Colour outline   { 0xff2a2e36 };   // 컨트롤 테두리(아주 미묘하게)
inline const juce::Colour track     { 0xff0a0b0d };   // 웨이브폼·슬라이더 바닥
inline const juce::Colour text      { 0xffe7e9ec };
inline const juce::Colour textDim   { 0xff8e949e };
inline const juce::Colour accent    { 0xffe9a43f };
inline const juce::Colour onAccent  { 0xff1d1404 };
inline const juce::Colour accentBg  { 0xff26200f };   // 켜진 토글의 바탕(주황을 어둡게 깐 것)
inline const juce::Colour accentLine{ 0xff5e4a20 };   // 켜진 토글의 테두리
inline const juce::Colour green     { 0xff53c27d };
inline const juce::Colour red       { 0xffe5484d };

juce::Font font (float height, bool bold = false);    // 본문: Pretendard(앱에 내장, 설치 불필요)
juce::Font mono (float height, bool medium = false);  // 시간·BPM 같은 숫자: JetBrains Mono(내장)

// 버튼 글자 왼쪽에 작은 아이콘(assets/icons의 Lucide 이름: "folder-open" 등)을 단다. Look이 그린다.
void setButtonIcon (juce::Button&, const char* lucideName);

// 하는 일에 따라 단추 모양을 달리한다(Look이 그린다).
enum class ButtonKind
{
    plain,     // 보통: 네모
    pill,      // 알약: 켜고 끄는 연습 도구, 소리 확인(패드 치기)
    soft,      // 주황 틴트: 그 줄의 주된 일(다듬기)
    ghost,     // 테두리 없는 흰 단추: 가끔 쓰는 일(폴더·설정)
    icon,      // 아이콘만, 테두리 없음(이름 변경)
    danger,    // 아이콘만, 올리면 빨강(삭제)
    round      // 동그란 아이콘 단추(들어보기)
};

void setButtonKind (juce::Button&, ButtonKind);
}

// Windows 제목 표시줄을 어두운 색으로 바꾼다(Platform.cpp).
void setDarkTitleBar (void* nativeWindowHandle);

//==============================================================================
class Look final : public juce::LookAndFeel_V4
{
public:
    Look();

    juce::Font getTextButtonFont (juce::TextButton&, int buttonHeight) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    juce::Font getPopupMenuFont() override;

    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour& backgroundColour,
                               bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&,
                         bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;

    void drawComboBox (juce::Graphics&, int width, int height, bool isButtonDown,
                       int buttonX, int buttonY, int buttonW, int buttonH, juce::ComboBox&) override;
    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;

    int getSliderThumbRadius (juce::Slider&) override;
    void drawLinearSlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPos, float minSliderPos, float maxSliderPos,
                           juce::Slider::SliderStyle, juce::Slider&) override;
    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPosProportional, float rotaryStartAngle, float rotaryEndAngle,
                           juce::Slider&) override;

private:
    // 아이콘은 SVG를 한 번만 읽고, 색마다 복사해 캐시한다.
    const juce::Drawable* icon (const juce::String& name, juce::Colour);
    std::map<juce::String, std::unique_ptr<juce::Drawable>> icons;
};
