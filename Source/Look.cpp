#include "Look.h"
#include "BinaryData.h"

//==============================================================================
namespace
{
juce::Typeface::Ptr load (const char* data, int size)
{
    return juce::Typeface::createSystemTypefaceFor (data, (size_t) size);
}

juce::Typeface::Ptr bodyTypeface (bool bold)
{
    static const auto regular  = load (BinaryData::PretendardRegular_otf, BinaryData::PretendardRegular_otfSize);
    static const auto semiBold = load (BinaryData::PretendardSemiBold_otf, BinaryData::PretendardSemiBold_otfSize);
    return bold ? semiBold : regular;
}

juce::Typeface::Ptr monoTypeface (bool medium)
{
    static const auto regular = load (BinaryData::JetBrainsMonoRegular_ttf, BinaryData::JetBrainsMonoRegular_ttfSize);
    static const auto med     = load (BinaryData::JetBrainsMonoMedium_ttf, BinaryData::JetBrainsMonoMedium_ttfSize);
    return medium ? med : regular;
}
} // namespace

juce::Font ui::font (float height, bool bold)
{
    return juce::Font (juce::FontOptions (bodyTypeface (bold)).withHeight (height));
}

juce::Font ui::mono (float height, bool medium)
{
    return juce::Font (juce::FontOptions (monoTypeface (medium)).withHeight (height));
}

void ui::setButtonIcon (juce::Button& button, const char* lucideName)
{
    button.getProperties().set ("icon", juce::String (lucideName));
}

//==============================================================================
const juce::Drawable* Look::icon (const juce::String& name, juce::Colour colour)
{
    const auto key = name + "#" + colour.toString();

    if (const auto found = icons.find (key); found != icons.end())
        return found->second.get();

    static const std::map<juce::String, std::pair<const char*, int>> table =
    {
        { "activity",           { BinaryData::activity_svg,           BinaryData::activity_svgSize } },
        { "archive",            { BinaryData::archive_svg,            BinaryData::archive_svgSize } },
        { "audio-lines",        { BinaryData::audiolines_svg,         BinaryData::audiolines_svgSize } },
        { "drum",               { BinaryData::drum_svg,               BinaryData::drum_svgSize } },
        { "folder-open",        { BinaryData::folderopen_svg,         BinaryData::folderopen_svgSize } },
        { "gauge",              { BinaryData::gauge_svg,              BinaryData::gauge_svgSize } },
        { "history",            { BinaryData::history_svg,            BinaryData::history_svgSize } },
        { "languages",          { BinaryData::languages_svg,          BinaryData::languages_svgSize } },
        { "layout-grid",        { BinaryData::layoutgrid_svg,         BinaryData::layoutgrid_svgSize } },
        { "music",              { BinaryData::music_svg,              BinaryData::music_svgSize } },
        { "settings",           { BinaryData::settings_svg,           BinaryData::settings_svgSize } },
        { "sliders-horizontal", { BinaryData::slidershorizontal_svg,  BinaryData::slidershorizontal_svgSize } },
        { "timer",              { BinaryData::timer_svg,              BinaryData::timer_svgSize } },
        { "volume-2",           { BinaryData::volume2_svg,            BinaryData::volume2_svgSize } },
    };

    const auto found = table.find (name);

    if (found == table.end())
        return nullptr;

    // Lucide는 선 색이 currentColor라 원하는 색으로 바꿔 읽는다
    const auto svg = juce::String::createStringFromData (found->second.first, found->second.second)
                         .replace ("currentColor", "#" + colour.toDisplayString (false));

    std::unique_ptr<juce::Drawable> drawable;

    if (const auto xml = juce::parseXML (svg))
        drawable = juce::Drawable::createFromSVG (*xml);

    return icons.emplace (key, std::move (drawable)).first->second.get();
}

//==============================================================================
Look::Look()
    : juce::LookAndFeel_V4 (ColourScheme { ui::bg,          // windowBackground
                                           ui::control,     // widgetBackground
                                           ui::surface,     // menuBackground
                                           ui::outline,     // outline
                                           ui::text,        // defaultText
                                           ui::controlHi,   // defaultFill
                                           ui::text,        // highlightedText
                                           ui::controlHi,   // highlightedFill
                                           ui::text })      // menuText
{
    setDefaultSansSerifTypeface (bodyTypeface (false));

    setColour (juce::ResizableWindow::backgroundColourId, ui::bg);

    setColour (juce::TextButton::buttonColourId, ui::control);
    setColour (juce::TextButton::buttonOnColourId, ui::accentBg);
    setColour (juce::TextButton::textColourOffId, ui::text);
    setColour (juce::TextButton::textColourOnId, ui::accent);

    setColour (juce::ComboBox::backgroundColourId, ui::inset);
    setColour (juce::ComboBox::textColourId, ui::text);
    setColour (juce::ComboBox::outlineColourId, ui::outline);
    setColour (juce::ComboBox::arrowColourId, ui::textDim);

    setColour (juce::PopupMenu::backgroundColourId, ui::surface);
    setColour (juce::PopupMenu::textColourId, ui::text);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, ui::controlHi);
    setColour (juce::PopupMenu::highlightedTextColourId, ui::text);

    setColour (juce::Label::textColourId, ui::text);

    setColour (juce::TooltipWindow::backgroundColourId, juce::Colour (0xff23262d));
    setColour (juce::TooltipWindow::textColourId, ui::text);
    setColour (juce::TooltipWindow::outlineColourId, ui::outline);

    setColour (juce::ListBox::backgroundColourId, ui::track);
    setColour (juce::ListBox::outlineColourId, ui::outline);
    setColour (juce::ScrollBar::thumbColourId, juce::Colour (0xff3d434d));

    setColour (juce::ToggleButton::textColourId, ui::text);
    setColour (juce::ToggleButton::tickColourId, ui::accent);
    setColour (juce::ToggleButton::tickDisabledColourId, ui::textDim);

    setColour (juce::AlertWindow::backgroundColourId, ui::surface);
    setColour (juce::AlertWindow::textColourId, ui::text);
    setColour (juce::AlertWindow::outlineColourId, ui::outline);
}

juce::Font Look::getTextButtonFont (juce::TextButton&, int) { return ui::font (14.5f); }
juce::Font Look::getComboBoxFont (juce::ComboBox&)          { return ui::font (14.5f); }
juce::Font Look::getPopupMenuFont()                         { return ui::font (14.5f); }

//==============================================================================
void Look::drawButtonBackground (juce::Graphics& g, juce::Button& button, const juce::Colour& backgroundColour,
                                 bool highlighted, bool down)
{
    const auto bounds = button.getLocalBounds().toFloat().reduced (0.5f);
    auto colour = backgroundColour;

    if (! button.isEnabled())
        colour = colour.withMultipliedAlpha (0.45f);
    else if (down)
        colour = colour.brighter (0.12f);
    else if (highlighted)
        colour = colour.brighter (0.06f);

    g.setColour (colour);
    g.fillRoundedRectangle (bounds, 5.0f);

    g.setColour ((button.getToggleState() ? ui::accentLine : ui::outline)
                     .withMultipliedAlpha (button.isEnabled() ? 1.0f : 0.5f));
    g.drawRoundedRectangle (bounds, 5.0f, 1.0f);
}

void Look::drawButtonText (juce::Graphics& g, juce::TextButton& button, bool, bool)
{
    const auto font = getTextButtonFont (button, button.getHeight());
    const auto colour = button.findColour (button.getToggleState() ? juce::TextButton::textColourOnId
                                                                   : juce::TextButton::textColourOffId)
                            .withMultipliedAlpha (button.isEnabled() ? 1.0f : 0.45f);
    g.setFont (font);
    g.setColour (colour);

    const auto name = button.getProperties().getWithDefault ("icon", juce::String()).toString();
    const auto area = button.getLocalBounds();

    if (name.isEmpty())
    {
        g.drawText (button.getButtonText(), area, juce::Justification::centred, false);
        return;
    }

    const float iconSize = 15.0f, gap = 7.0f;
    const float textWidth = juce::GlyphArrangement::getStringWidth (font, button.getButtonText());
    const float left = juce::jmax ((float) area.getX() + 6.0f,
                                   (float) area.getCentreX() - (iconSize + gap + textWidth) * 0.5f);

    if (const auto* drawable = icon (name, colour))
        drawable->drawWithin (g, { left, (float) area.getCentreY() - iconSize * 0.5f, iconSize, iconSize },
                              juce::RectanglePlacement::centred, 1.0f);

    g.drawText (button.getButtonText(),
                juce::Rectangle<float> (left + iconSize + gap, (float) area.getY(),
                                        (float) area.getRight() - (left + iconSize + gap) - 4.0f, (float) area.getHeight()),
                juce::Justification::centredLeft, false);
}

void Look::drawComboBox (juce::Graphics& g, int width, int height, bool, int, int, int, int, juce::ComboBox& box)
{
    const auto bounds = juce::Rectangle<float> (0.0f, 0.0f, (float) width, (float) height).reduced (0.5f);
    const float alpha = box.isEnabled() ? 1.0f : 0.5f;

    g.setColour (box.findColour (juce::ComboBox::backgroundColourId).withMultipliedAlpha (alpha));
    g.fillRoundedRectangle (bounds, 5.0f);
    g.setColour (ui::outline.withMultipliedAlpha (alpha));
    g.drawRoundedRectangle (bounds, 5.0f, 1.0f);

    const float cx = (float) width - 18.0f, cy = (float) height * 0.5f;
    juce::Path arrow;
    arrow.startNewSubPath (cx - 4.5f, cy - 2.2f);
    arrow.lineTo (cx, cy + 2.6f);
    arrow.lineTo (cx + 4.5f, cy - 2.2f);

    g.setColour (ui::textDim.withMultipliedAlpha (alpha));
    g.strokePath (arrow, juce::PathStrokeType (1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

void Look::positionComboBoxText (juce::ComboBox& box, juce::Label& label)
{
    label.setBounds (12, 1, box.getWidth() - 42, box.getHeight() - 2);
    label.setFont (getComboBoxFont (box));
}

//==============================================================================
int Look::getSliderThumbRadius (juce::Slider&) { return 9; }

void Look::drawLinearSlider (juce::Graphics& g, int x, int y, int width, int height,
                             float sliderPos, float minSliderPos, float maxSliderPos,
                             juce::Slider::SliderStyle style, juce::Slider& slider)
{
    if (style != juce::Slider::LinearHorizontal)
    {
        LookAndFeel_V4::drawLinearSlider (g, x, y, width, height, sliderPos, minSliderPos, maxSliderPos, style, slider);
        return;
    }

    const float cy = (float) y + (float) height * 0.5f;
    const juce::Rectangle<float> track ((float) x, cy - 2.5f, (float) width, 5.0f);

    g.setColour (ui::track);
    g.fillRoundedRectangle (track, 2.5f);

    const bool bipolar = (bool) slider.getProperties().getWithDefault ("bipolar", false);

    if (bipolar)
    {
        // 가운데(0)에서 손잡이까지 칠하고, 0 자리에 작은 눈금을 둔다.
        const float zeroX = (float) slider.getPositionOfValue (0.0);
        const float from = juce::jmin (zeroX, sliderPos), to = juce::jmax (zeroX, sliderPos);

        if (to - from > 1.0f)
        {
            g.setColour (slider.isEnabled() ? ui::accent : ui::textDim);
            g.fillRect (juce::Rectangle<float> (from, track.getY(), to - from, track.getHeight()));
        }

        g.setColour (ui::textDim);
        g.fillRect (zeroX - 1.0f, cy - 8.0f, 2.0f, 16.0f);
    }
    else if (sliderPos > track.getX() + 1.0f)
    {
        g.setColour (slider.isEnabled() ? ui::accent : ui::textDim);
        g.fillRoundedRectangle (track.withRight (sliderPos), 2.5f);
    }

    juce::Rectangle<float> thumb (0.0f, 0.0f, 14.0f, 24.0f);
    thumb.setCentre (sliderPos, cy);

    g.setColour (slider.isMouseOverOrDragging() ? juce::Colours::white : ui::text);
    g.fillRoundedRectangle (thumb, 4.0f);
    g.setColour (ui::bg.withAlpha (0.55f));
    g.fillRect (sliderPos - 0.75f, cy - 5.0f, 1.5f, 10.0f);
}

void Look::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                             float pos, float startAngle, float endAngle, juce::Slider& slider)
{
    const auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height).reduced (3.0f);
    const auto centre = bounds.getCentre();
    const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f - 1.5f;
    const float angle = startAngle + pos * (endAngle - startAngle);
    const juce::PathStrokeType stroke (2.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);

    juce::Path arc;
    arc.addCentredArc (centre.x, centre.y, radius, radius, 0.0f, startAngle, endAngle, true);
    g.setColour (ui::track);
    g.strokePath (arc, stroke);

    const bool bipolar = (bool) slider.getProperties().getWithDefault ("bipolar", false);
    const float from = bipolar ? (startAngle + endAngle) * 0.5f : startAngle;

    if (std::abs (angle - from) > 0.02f)
    {
        juce::Path value;
        value.addCentredArc (centre.x, centre.y, radius, radius, 0.0f, juce::jmin (from, angle), juce::jmax (from, angle), true);
        g.setColour (ui::accent);
        g.strokePath (value, stroke);
    }

    const float body = radius - 5.5f;
    g.setColour (slider.isMouseOverOrDragging() ? ui::controlHi : ui::control);
    g.fillEllipse (centre.x - body, centre.y - body, body * 2.0f, body * 2.0f);
    g.setColour (ui::outline);
    g.drawEllipse (centre.x - body, centre.y - body, body * 2.0f, body * 2.0f, 1.0f);

    const auto tip = centre.getPointOnCircumference (body - 2.5f, angle);
    const auto inner = centre.getPointOnCircumference (body * 0.35f, angle);
    g.setColour (ui::text);
    g.drawLine ({ inner, tip }, 2.0f);
}
