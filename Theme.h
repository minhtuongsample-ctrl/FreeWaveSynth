#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

// Toàn bộ màu giao diện nằm ở đây. Muốn đổi màu chỉ cần sửa file này.
namespace Theme
{
    inline const juce::Colour background { 0xFF12141A };
    inline const juce::Colour panel      { 0xFF1C2029 };
    inline const juce::Colour panelEdge  { 0xFF2C3240 };
    inline const juce::Colour track      { 0xFF343B4A };
    inline const juce::Colour knobBody   { 0xFF262B37 };
    inline const juce::Colour accent     { 0xFFFFB454 };   // hổ phách
    inline const juce::Colour accent2    { 0xFF4FD1C5 };   // xanh ngọc
    inline const juce::Colour text       { 0xFFE6E9F0 };
    inline const juce::Colour textDim    { 0xFF8B93A5 };
}

class FWLookAndFeel : public juce::LookAndFeel_V4
{
public:
    FWLookAndFeel()
    {
        setColour (juce::ComboBox::backgroundColourId, Theme::knobBody);
        setColour (juce::ComboBox::textColourId, Theme::text);
        setColour (juce::ComboBox::outlineColourId, Theme::panelEdge);
        setColour (juce::ComboBox::arrowColourId, Theme::accent);
        setColour (juce::PopupMenu::backgroundColourId, Theme::panel);
        setColour (juce::PopupMenu::textColourId, Theme::text);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, Theme::accent);
        setColour (juce::PopupMenu::highlightedTextColourId, Theme::background);
        setColour (juce::Slider::textBoxTextColourId, Theme::textDim);
        setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        setColour (juce::Label::textColourId, Theme::text);
    }

    void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                           float startAngle, float endAngle, juce::Slider& slider) override
    {
        auto b = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (5.0f);
        const float r = juce::jmin (b.getWidth(), b.getHeight()) * 0.5f;
        const auto c = b.getCentre();
        const float angle = startAngle + pos * (endAngle - startAngle);

        juce::Path bg;
        bg.addCentredArc (c.x, c.y, r, r, 0.0f, startAngle, endAngle, true);
        g.setColour (Theme::track);
        g.strokePath (bg, juce::PathStrokeType (3.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // nếu có điểm giữa (vd -1..1) thì vẽ cung từ giữa ra
        float from = startAngle;
        const auto range = slider.getRange();
        if (range.getStart() < 0.0 && range.getEnd() > 0.0)
            from = startAngle + (float) slider.valueToProportionOfLength (0.0) * (endAngle - startAngle);

        juce::Path val;
        val.addCentredArc (c.x, c.y, r, r, 0.0f, juce::jmin (from, angle), juce::jmax (from, angle), true);
        g.setColour (slider.isEnabled() ? Theme::accent : Theme::textDim);
        g.strokePath (val, juce::PathStrokeType (3.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        const float br = r * 0.68f;
        g.setColour (Theme::knobBody);
        g.fillEllipse (c.x - br, c.y - br, br * 2.0f, br * 2.0f);
        g.setColour (Theme::panelEdge);
        g.drawEllipse (c.x - br, c.y - br, br * 2.0f, br * 2.0f, 1.0f);

        juce::Path p;
        p.startNewSubPath (0.0f, -br * 0.35f);
        p.lineTo (0.0f, -br * 0.92f);
        g.setColour (Theme::text);
        g.strokePath (p, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded),
                      juce::AffineTransform::rotation (angle).translated (c.x, c.y));
    }
};
