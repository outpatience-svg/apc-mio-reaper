#include "MetronomeEditor.h"

MetronomeEditor::MetronomeEditor()
{
    // Initialize with 4/4 time, 16 steps per bar
    beats.resize(PADS_PER_BAR);
    clearPattern();
    
    // Set default 4/4 pattern with strong beats (based on user's working pattern)
    for (int i = 0; i < PADS_PER_BAR; i += 4)
    {
        beats.set(i, true); // Quarter note beats
    }
    
    setSize(500, 100);
}

void MetronomeEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colours::black);
    
    // Draw grid background
    g.setColour(juce::Colours::darkgrey);
    for (int i = 0; i <= PADS_PER_BAR; i++)
    {
        int x = i * (PAD_SIZE + PAD_SPACING);
        g.drawVerticalLine(x, 0, (float)getHeight());
    }
    
    // Draw pads/beats
    for (int i = 0; i < PADS_PER_BAR; i++)
    {
        juce::Rectangle<int> padRect(i * (PAD_SIZE + PAD_SPACING),
                                     0,
                                     PAD_SIZE,
                                     PAD_SIZE);
        
        // Determine pad color based on beat position
        juce::Colour padColour = inactiveBeatColour;
        
        if (beats[i])
        {
            // Determine which beat in the measure (0, 4, 8, 12 are quarter note starts)
            int beatInBar = i / 4; // 0, 1, 2, or 3
            
            switch (beatInBar)
            {
                case 0: // Beat 1 - Red
                    padColour = beat1Colour;
                    break;
                case 1: // Beat 2 - Green
                    padColour = beat2Colour;
                    break;
                case 2: // Beat 3 - Orange
                    padColour = beat3Colour;
                    break;
                case 3: // Beat 4 - Green
                    padColour = beat4Colour;
                    break;
                default:
                    padColour = beat2Colour; // Fallback
            }
        }
        
        g.setColour(padColour);
        g.fillRect(padRect);
        
        // Draw border
        g.setColour(juce::Colours::white.withAlpha(0.3f));
        g.drawRect(padRect, 1);
        
        // Draw beat number
        g.setColour(juce::Colours::white);
        g.setFont(12.0f);
        g.drawText(juce::String(i + 1),
                   padRect,
                   juce::Justification::centred,
                   false);
    }
    
    // Draw bar lines (every 4 beats in 4/4)
    g.setColour(barLineColour);
    for (int bar = 0; bar <= timeSigNumerator; bar++)
    {
        int x = bar * 4 * (PAD_SIZE + PAD_SPACING);
        g.drawVerticalLine(x, 0, (float)getHeight());
    }
    
    // Draw time signature label
    g.setColour(juce::Colours::white);
    g.setFont(14.0f);
    g.drawText(juce::String(timeSigNumerator) + "/" + juce::String(timeSigDenominator),
               0, PAD_SIZE + 5, 50, 20,
               juce::Justification::centredLeft,
               false);
}

void MetronomeEditor::resized()
{
    // Component size is fixed based on grid
}

void MetronomeEditor::mouseDown(const juce::MouseEvent& event)
{
    // Calculate which pad was clicked
    int padIndex = event.x / (PAD_SIZE + PAD_SPACING);
    
    if (padIndex >= 0 && padIndex < PADS_PER_BAR)
    {
        // Toggle the beat state
        beats.set(padIndex, !beats[padIndex]);
        
        // Trigger repaint
        repaint();
        
        // Notify listeners that pattern changed
        sendChangeMessage();
    }
}

void MetronomeEditor::loadPattern(const MetronomePattern& pattern)
{
    // Update time signature
    timeSigNumerator = pattern.numerator;
    timeSigDenominator = pattern.denominator;
    
    // Calculate steps per bar based on denominator
    int stepsPerBar = (pattern.numerator * 16) / pattern.denominator;
    beats.resize(stepsPerBar);
    
    // Load beat pattern
    for (int i = 0; i < stepsPerBar && i < 16; i++)
    {
        beats.set(i, pattern.beats[i]);
    }
    
    repaint();
    sendChangeMessage();
}

MetronomePattern MetronomeEditor::getCurrentPattern() const
{
    MetronomePattern pattern;
    
    pattern.numerator = timeSigNumerator;
    pattern.denominator = timeSigDenominator;
    
    // Fill beat pattern
    for (int i = 0; i < beats.size() && i < 16; i++)
    {
        pattern.beats[i] = beats[i];
        
        // Set accent based on beat position (matching your working sequence)
        if (beats[i])
        {
            int beatInBar = i / 4; // Which quarter note (0, 1, 2, 3)
            
            switch (beatInBar)
            {
                case 0: // Beat 1
                    pattern.accents[i] = 5;   // Red
                    break;
                case 1: // Beat 2
                    pattern.accents[i] = 21;  // Green
                    break;
                case 2: // Beat 3
                    pattern.accents[i] = 9;   // Orange
                    break;
                case 3: // Beat 4
                    pattern.accents[i] = 21;  // Green
                    break;
                default:
                    pattern.accents[i] = 21;  // Default to green
            }
        }
        else
        {
            pattern.accents[i] = 0; // Off
        }
    }
    
    return pattern;
}

void MetronomeEditor::setTimeSignature(int numerator, int denominator)
{
    timeSigNumerator = numerator;
    timeSigDenominator = denominator;
    
    // Adjust grid for new time signature
    // For 4/4: 16 steps, for 3/4: 12 steps, etc.
    int newSteps = (numerator * 16) / denominator;
    beats.resize(newSteps);
    
    // Reset pattern for new time signature
    clearPattern();
    
    // Auto-set quarter note beats for the new signature
    int stepsPerBeat = 16 / denominator;
    for (int i = 0; i < newSteps; i += stepsPerBeat)
    {
        beats.set(i, true);
    }
    
    repaint();
    sendChangeMessage();
}

void MetronomeEditor::clearPattern()
{
    for (int i = 0; i < beats.size(); i++)
    {
        beats.set(i, false);
    }
    repaint();
    sendChangeMessage();
}
