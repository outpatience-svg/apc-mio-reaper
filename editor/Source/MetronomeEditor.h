#pragma once

#include <JuceHeader.h>
#include "APCProtocol.h"

class MetronomeEditor : public juce::Component,
                        public juce::ChangeBroadcaster
{
public:
    MetronomeEditor();
    ~MetronomeEditor() override = default;

    void paint(juce::Graphics& g) override;
    void resized() override;

    void mouseDown(const juce::MouseEvent& event) override;

    // Load an existing pattern for editing
    void loadPattern(const MetronomePattern& pattern);

    // Get the current edited pattern
    MetronomePattern getCurrentPattern() const;

    // Set time signature (numerator/denominator)
    void setTimeSignature(int numerator, int denominator);

    // Clear all beats
    void clearPattern();

private:
    // Internal representation of beats (true = active beat)
    juce::Array<bool> beats;

    // Time signature
    int timeSigNumerator{4};
    int timeSigDenominator{4};

    // Grid dimensions
    static constexpr int PADS_PER_BAR = 16; // 16th note resolution
    static constexpr int PAD_SIZE = 30;
    static constexpr int PAD_SPACING = 2;

    // Colors based on your working sequence
    juce::Colour beat1Colour{juce::Colours::red};      // Velocity 5
    juce::Colour beat2Colour{juce::Colours::green};    // Velocity 21  
    juce::Colour beat3Colour{juce::Colour::fromRGB(255, 165, 0)}; // Orange - Velocity 9
    juce::Colour beat4Colour{juce::Colours::green};    // Velocity 21
    juce::Colour inactiveBeatColour{juce::Colours::darkgrey};
    juce::Colour barLineColour{juce::Colours::white};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MetronomeEditor)
};
