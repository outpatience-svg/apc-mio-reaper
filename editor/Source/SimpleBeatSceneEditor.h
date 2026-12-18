#pragma once

#include <JuceHeader.h>
#include "APCProtocol.h"

class SimpleBeatSceneEditor : public juce::Component,
                              public juce::ChangeBroadcaster
{
public:
    SimpleBeatSceneEditor();
    ~SimpleBeatSceneEditor() override = default;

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
    
    // Get the velocity for a specific beat and pad (0-7)
    uint8_t getPadVelocity(int beat, int padIndex) const;
    
private:
    // Current pattern - 4 beats, each with 8 pad velocities
    uint8_t beatScenes[4][8]; // [beat][pad] = velocity (0=off, 5=red, 9=orange, 21=green)
    
    // Time signature
    int timeSigNumerator{4};
    int timeSigDenominator{4};
    
    // Display constants
    static constexpr int BEATS_PER_BAR = 4;
    static constexpr int PADS_PER_BEAT = 8;
    
    static constexpr int BEAT_BLOCK_WIDTH = 100;
    static constexpr int PAD_SIZE = 30;
    static constexpr int PAD_SPACING = 3;
    static constexpr int BEAT_SPACING = 20;
    
    // State colors
    juce::Colour offColour{juce::Colours::darkgrey};
    juce::Colour redColour{juce::Colours::red};        // Velocity 5
    juce::Colour greenColour{juce::Colours::green};    // Velocity 21
    juce::Colour orangeColour{juce::Colour::fromRGB(255, 165, 0)}; // Velocity 9
    
    // Convert between our beatScenes format and MetronomePattern
    void beatScenesToPattern(MetronomePattern& pattern) const;
    void patternToBeatScenes(const MetronomePattern& pattern);
    
    // Get color for velocity value
    juce::Colour getColourForVelocity(uint8_t velocity) const;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SimpleBeatSceneEditor)
};
