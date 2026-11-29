#pragma once

#include <JuceHeader.h>
#include "Common.h"
#include "Look.h"

// 여러 창에서 같이 쓰는 작은 부품들.

inline void styleButton (juce::Button& button, const juce::String& tooltip = {})
{
    button.setMouseClickGrabsKeyboardFocus (false);
    button.setWantsKeyboardFocus (false);

    if (tooltip.isNotEmpty())
        button.setTooltip (tooltip);
}

inline void styleLabel (juce::Label& label, float size, juce::Colour colour)
{
    label.setFont (ui::font (size));
    label.setColour (juce::Label::textColourId, colour);
    label.setMinimumHorizontalScale (1.0f);
    label.setInterceptsMouseClicks (false, false);
    label.setBorderSize ({ 0, 0, 0, 0 });
}

//==============================================================================
// 드럼 소리 다듬기 프리셋(믹서와 녹음 다듬기 창이 같이 쓴다). 0 = 원래대로. 순서는 저음·중음·고음·드라이브·컴프·리버브.
struct TonePreset
{
    float low = 0.0f, mid = 0.0f, high = 0.0f, drive = 0.0f, comp = 0.0f, reverb = 0.0f;
};

inline TonePreset tonePresetValues (int id)
{
    switch (id)
    {
        case 1:  return { 1.5f, -0.5f, 1.0f, 0.10f, 0.50f, 0.04f };   // 펀치
        case 2:  return { 3.5f, -2.0f, 1.0f, 0.25f, 0.35f, 0.05f };   // 두껍게
        case 3:  return { 0.0f, -1.5f, 4.0f, 0.10f, 0.25f, 0.08f };   // 밝게
        case 4:  return { 0.0f, 0.0f, 1.5f, 0.05f, 0.20f, 0.40f };    // 공간감
        default: return {};
    }
}

// 노브 하나 + 이름 + 현재 값. 가운데 값(0)이면 효과가 없다.
class ToneKnob final : public juce::Component
{
public:
    ToneKnob (const juce::String& nameToUse, bool isBipolar, std::atomic<float>& targetToUse, const juce::String& tooltip)
        : name (nameToUse), bipolar (isBipolar), target (targetToUse)
    {
        slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
        slider.setMouseClickGrabsKeyboardFocus (false);
        slider.setWantsKeyboardFocus (false);

        if (bipolar)
        {
            slider.setRange (-12.0, 12.0, 0.5);
            slider.getProperties().set ("bipolar", true);
        }
        else
        {
            slider.setRange (0.0, 100.0, 1.0);
        }

        slider.setDoubleClickReturnValue (true, 0.0);
        slider.setTooltip (tooltip + K (" 더블클릭하면 고른 프리셋 값(없으면 0)으로 돌아갑니다."));
        refresh();

        slider.onValueChange = [this]
        {
            target = (float) (bipolar ? slider.getValue() : slider.getValue() / 100.0);
            repaint();

            if (onChange != nullptr)
                onChange();
        };

        addAndMakeVisible (slider);
    }

    std::function<void()> onChange;

    void refresh()
    {
        slider.setValue (bipolar ? (double) target.load() : std::round ((double) target.load() * 100.0), juce::dontSendNotification);
        repaint();
    }

    // 더블클릭하면 돌아갈 값(고른 프리셋의 값, 없으면 0). target과 같은 단위(EQ는 dB, 나머지는 0~1)
    void setDefault (float value)
    {
        slider.setDoubleClickReturnValue (true, bipolar ? (double) value : std::round ((double) value * 100.0));
    }

    void resized() override
    {
        slider.setBounds (0, 0, getHeight(), getHeight());
    }

    void paint (juce::Graphics& g) override
    {
        const int textX = getHeight() + 8;
        const int centre = getHeight() / 2;
        const double value = slider.getValue();

        g.setFont (ui::font (15.0f));
        g.setColour (ui::text);
        g.drawText (name, textX, centre - 20, getWidth() - textX, 20, juce::Justification::centredLeft);

        juce::String valueText ("0");

        if (value != 0.0)
            valueText = bipolar ? (value > 0.0 ? "+" : "") + juce::String (value, 1) : juce::String (juce::roundToInt (value));

        g.setFont (ui::font (13.5f));
        g.setColour (value != 0.0 ? ui::accent : ui::textDim);
        g.drawText (valueText, textX, centre + 1, getWidth() - textX, 18, juce::Justification::centredLeft);
    }

private:
    juce::String name;
    bool bipolar;
    std::atomic<float>& target;
    juce::Slider slider;
};

//==============================================================================
// 아이콘 + 글자 버튼 (재생, 처음으로, 녹음).
class IconButton final : public juce::Button
{
public:
    enum class Icon { play, pause, rewind, record, stop };

    IconButton() : juce::Button ({}) { styleButton (*this); }

    void setContent (Icon newIcon, const juce::String& newText, bool emphasised = false)
    {
        if (icon == newIcon && text == newText && strong == emphasised)
            return;

        icon = newIcon;
        text = newText;
        strong = emphasised;
        repaint();
    }

    void paintButton (juce::Graphics& g, bool highlighted, bool down) override
    {
        const auto bounds = getLocalBounds().toFloat().reduced (0.5f);
        const float alpha = isEnabled() ? 1.0f : 0.45f;
        auto fill = strong ? ui::red : ui::control;

        if (! isEnabled())
            fill = fill.withMultipliedAlpha (0.45f);
        else if (down)
            fill = fill.brighter (0.16f);
        else if (highlighted)
            fill = fill.brighter (0.08f);

        g.setColour (fill);
        g.fillRoundedRectangle (bounds, 5.0f);

        if (! strong)
        {
            g.setColour (ui::outline.withMultipliedAlpha (isEnabled() ? 1.0f : 0.5f));
            g.drawRoundedRectangle (bounds, 5.0f, 1.0f);
        }

        const auto font = ui::font (14.5f);
        const float textWidth = juce::GlyphArrangement::getStringWidth (font, text);
        const float iconWidth = 12.0f, gap = 8.0f;
        const float left = bounds.getCentreX() - (iconWidth + gap + textWidth) * 0.5f;
        const float cy = bounds.getCentreY();
        const auto contentColour = (strong ? juce::Colours::white : ui::text).withMultipliedAlpha (alpha);

        g.setColour (icon == Icon::record && ! strong ? ui::red.withMultipliedAlpha (alpha) : contentColour);
        g.fillPath (makeIcon (icon, left + iconWidth * 0.5f, cy));

        g.setColour (contentColour);
        g.setFont (font);
        g.drawText (text, juce::Rectangle<float> (left + iconWidth + gap, bounds.getY(), textWidth + 6.0f, bounds.getHeight()),
                    juce::Justification::centredLeft, false);
    }

private:
    static juce::Path makeIcon (Icon icon, float cx, float cy)
    {
        juce::Path p;

        switch (icon)
        {
            case Icon::play:
                p.addTriangle (cx - 4.5f, cy - 6.0f, cx - 4.5f, cy + 6.0f, cx + 6.0f, cy);
                break;

            case Icon::pause:
                p.addRectangle (cx - 5.0f, cy - 6.0f, 3.6f, 12.0f);
                p.addRectangle (cx + 1.4f, cy - 6.0f, 3.6f, 12.0f);
                break;

            case Icon::rewind:
                p.addRectangle (cx - 6.0f, cy - 6.0f, 2.6f, 12.0f);
                p.addTriangle (cx + 6.0f, cy - 6.0f, cx + 6.0f, cy + 6.0f, cx - 2.6f, cy);
                break;

            case Icon::record:
                p.addEllipse (cx - 5.5f, cy - 5.5f, 11.0f, 11.0f);
                break;

            case Icon::stop:
                p.addRoundedRectangle (cx - 5.0f, cy - 5.0f, 10.0f, 10.0f, 1.5f);
                break;
        }

        return p;
    }

    Icon icon = Icon::play;
    juce::String text;
    bool strong = false;
};

//==============================================================================
// 플러그인 창·설정 창·녹음 다듬기 창에 쓰는 보조 창. 닫기를 누르면 숨기고 onClose를 부른다.
class ToolWindow final : public juce::DocumentWindow
{
public:
    ToolWindow (const juce::String& title, juce::Component* contentToOwn, bool canResize)
        : juce::DocumentWindow (title, ui::surface, juce::DocumentWindow::closeButton | juce::DocumentWindow::minimiseButton)
    {
        setUsingNativeTitleBar (true);
        setContentOwned (contentToOwn, true);
        setResizable (canResize, false);

        if (auto* peer = getPeer())
            setDarkTitleBar (peer->getNativeHandle());
    }

    std::function<void()> onClose;

    void closeButtonPressed() override
    {
        setVisible (false);

        if (onClose != nullptr)
            onClose();
    }
};
