#include "SimpleBeatSceneEditor.h"

SimpleBeatSceneEditor::SimpleBeatSceneEditor()
{
    // Initialize with a default "Knight Rider" style pattern
    // Beat 1: Only pad 32 RED (leftmost)
    // Beat 2: Only pad 34 RED (middle-left)
    // Beat 3: Only pad 36 RED (middle-right)
    // Beat 4: Only pad 38 RED (rightmost)
    
    clearPattern(); // Start with all OFF
    
    // Set the Knight Rider pattern
    beatScenes[0][0] = 5; // Beat 1, Pad 32 = RED
    beatScenes[1][2] = 5; // Beat 2, Pad 34 = RED
    beatScenes[2][4] = 5; // Beat 3, Pad 36 = RED  
    beatScenes[3][6] = 5; // Beat 4, Pad 38 = RED
    
    setSize(BEATS_PER_BAR * (BEAT_BLOCK_WIDTH + BEAT_SPACING) + BEAT_SPACING,
            50 + PADS_PER_BEAT * (PAD_SIZE + PAD_SPACING) + 30);
}

void SimpleBeatSceneEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colours::black);
    
    // Draw title
    g.setColour(juce::Colours::white);
    g.setFont(16.0f);
    g.drawText("Metronome Beat Scenes (Top Row: Pads 32-39)", 
               0, 0, getWidth(), 40, 
               juce::Justification::centred);
    
    // Draw subtitle
    g.setFont(12.0f);
    g.drawText("Each beat = complete scene for all 8 pads", 
               0, 30, getWidth(), 20,
               juce::Justification::centred);
    
    // Draw each beat scene
    for (int beat = 0; beat < BEATS_PER_BAR; beat++)
    {
        int beatX = BEAT_SPACING + beat * (BEAT_BLOCK_WIDTH + BEAT_SPACING);
        int beatY = 60;
        
        // Draw beat header
        g.setColour(juce::Colours::white);
        g.setFont(14.0f);
        juce::String beatLabel = "Beat " + juce::String(beat + 1);
        
        // Add color indicator for default pattern
        if (beat == 0)
            beatLabel += " (Red)";
        else if (beat == 1)
            beatLabel += " (Green)";
        else if (beat == 2)
            beatLabel += " (Orange)";
        else if (beat == 3)
            beatLabel += " (Green)";
        
        g.drawText(beatLabel, 
                  beatX, beatY - 25, BEAT_BLOCK_WIDTH, 20,
                  juce::Justification::centred);
        
        // Draw the 8 pads for this beat (pads 32-39)
        for (int pad = 0; pad < PADS_PER_BEAT; pad++)
        {
            int padY = beatY + pad * (PAD_SIZE + PAD_SPACING);
            
            juce::Rectangle<int> padRect(beatX, padY, PAD_SIZE, PAD_SIZE);
            
            // Get velocity for this beat+pad
            uint8_t velocity = beatScenes[beat][pad];
            juce::Colour padColour = getColourForVelocity(velocity);
            
            g.setColour(padColour);
            g.fillRect(padRect);
            
            // Draw border
            g.setColour(juce::Colours::white.withAlpha(0.5f));
            g.drawRect(padRect, 1);
            
            // Draw pad number (APC note number 32-39)
            int noteNumber = 32 + pad;
            g.setColour(juce::Colours::white);
            g.setFont(9.0f);
            g.drawText(juce::String(noteNumber), 
                      padRect, 
                      juce::Justification::centred);
            
            // Draw velocity value if pad is on
            if (velocity > 0)
            {
                g.setFont(8.0f);
                g.drawText("v" + juce::String(velocity),
                          padRect.getX(), padRect.getBottom() - 10,
                          padRect.getWidth(), 10,
                          juce::Justification::centred);
            }
        }
    }
    
    // Draw legend at bottom
    int legendY = 60 + PADS_PER_BEAT * (PAD_SIZE + PAD_SPACING) + 10;
    
    // Color legend
    g.setFont(12.0f);
    int legendX = 20;
    int colorBoxSize = 15;
    
    // OFF
    g.setColour(offColour);
    g.fillRect(legendX, legendY, colorBoxSize, colorBoxSize);
    g.setColour(juce::Colours::white);
    g.drawText("OFF (0)", legendX + colorBoxSize + 5, legendY, 60, colorBoxSize, 
               juce::Justification::centredLeft);
    
    // RED
    legendX += 100;
    g.setColour(redColour);
    g.fillRect(legendX, legendY, colorBoxSize, colorBoxSize);
    g.setColour(juce::Colours::white);
    g.drawText("RED (5)", legendX + colorBoxSize + 5, legendY, 60, colorBoxSize,
               juce::Justification::centredLeft);
    
    // ORANGE
    legendX += 100;
    g.setColour(orangeColour);
    g.fillRect(legendX, legendY, colorBoxSize, colorBoxSize);
    g.setColour(juce::Colours::white);
    g.drawText("ORANGE (9)", legendX + colorBoxSize + 5, legendY, 70, colorBoxSize,
               juce::Justification::centredLeft);
    
    // GREEN
    legendX += 120;
    g.setColour(greenColour);
    g.fillRect(legendX, legendY, colorBoxSize, colorBoxSize);
    g.setColour(juce::Colours::white);
    g.drawText("GREEN (21)", legendX + colorBoxSize + 5, legendY, 70, colorBoxSize,
               juce::Justification::centredLeft);
    
    // Instructions
    g.setColour(juce::Colours::lightgrey);
    g.setFont(11.0f);
    g.drawText("Click pads to cycle colors | Clear button resets all to OFF",
               0, legendY + 25, getWidth(), 20,
               juce::Justification::centred);
}

void SimpleBeatSceneEditor::resized()
{
    // Component size is fixed
}

void SimpleBeatSceneEditor::mouseDown(const juce::MouseEvent& event)
{
    int x = event.x;
    int y = event.y;
    
    // Check if click is within beat scenes area
    int scenesYStart = 60;
    int scenesYEnd = scenesYStart + PADS_PER_BEAT * (PAD_SIZE + PAD_SPACING);
    
    if (y >= scenesYStart && y < scenesYEnd)
    {
        // Determine which beat column
        for (int beat = 0; beat < BEATS_PER_BAR; beat++)
        {
            int beatX = BEAT_SPACING + beat * (BEAT_BLOCK_WIDTH + BEAT_SPACING);
            int beatXEnd = beatX + BEAT_BLOCK_WIDTH;
            
            if (x >= beatX && x < beatXEnd)
            {
                // Determine which pad row
                int relativeY = y - scenesYStart;
                int padRow = relativeY / (PAD_SIZE + PAD_SPACING);
                
                if (padRow >= 0 && padRow < PADS_PER_BEAT)
                {
                    // Cycle through states for this pad
                    uint8_t currentVel = beatScenes[beat][padRow];
                    uint8_t newVel;
                    
                    switch (currentVel)
                    {
                        case 0:   newVel = 5; break;   // OFF → RED
                        case 5:   newVel = 9; break;   // RED → ORANGE
                        case 9:   newVel = 21; break;  // ORANGE → GREEN
                        case 21:  newVel = 0; break;   // GREEN → OFF
                        default:  newVel = 0; break;   // Unknown → OFF
                    }
                    
                    // Update the beat scene
                    beatScenes[beat][padRow] = newVel;
                    
                    // Trigger repaint
                    repaint();
                    
                    // Notify listeners
                    sendChangeMessage();
                    
                    break;
                }
            }
        }
    }
}

void SimpleBeatSceneEditor::loadPattern(const MetronomePattern& pattern)
{
    patternToBeatScenes(pattern);
    repaint();
    sendChangeMessage();
}

MetronomePattern SimpleBeatSceneEditor::getCurrentPattern() const
{
    MetronomePattern pattern;
    pattern.numerator = timeSigNumerator;
    pattern.denominator = timeSigDenominator;
    pattern.name = "Beat Scene Pattern";
    
    beatScenesToPattern(pattern);
    return pattern;
}

void SimpleBeatSceneEditor::setTimeSignature(int numerator, int denominator)
{
    timeSigNumerator = numerator;
    timeSigDenominator = denominator;
    
    // For now, only handle 4/4
    // TODO: Handle other time signatures
    if (numerator == 4 && denominator == 4)
    {
        repaint();
        sendChangeMessage();
    }
}

void SimpleBeatSceneEditor::clearPattern()
{
    // Set all pads to OFF
    for (int beat = 0; beat < BEATS_PER_BAR; beat++)
    {
        for (int pad = 0; pad < PADS_PER_BEAT; pad++)
        {
            beatScenes[beat][pad] = 0;
        }
    }
    repaint();
    sendChangeMessage();
}

uint8_t SimpleBeatSceneEditor::getPadVelocity(int beat, int padIndex) const
{
    if (beat >= 0 && beat < BEATS_PER_BAR && padIndex >= 0 && padIndex < PADS_PER_BEAT)
    {
        return beatScenes[beat][padIndex];
    }
    return 0;
}

void SimpleBeatSceneEditor::beatScenesToPattern(MetronomePattern& pattern) const
{
    // Convert our 4×8 beat scenes to the 16-step pattern format
    // Each beat needs to generate 4 time steps (16th notes)
    // We need to decide: How do 8 pad states map to 4 time steps?
    
    // SIMPLE MAPPING: Each pad lights for 2 consecutive 16th notes
    // Pad 0 (32) = steps 0-1, Pad 1 (33) = steps 0-1 (same time?!)
    // Actually that doesn't make sense...
    
    // BETTER: Let's assume each pad represents a different MIDI note
    // and all 8 can play simultaneously. So all 8 pads light for
    // the entire duration of the beat (all 4 steps).
    
    for (int beat = 0; beat < 4; beat++)
    {
        for (int step = 0; step < 4; step++) // 4 steps per beat
        {
            int patternStep = beat * 4 + step;
            
            // For now, mark the step as active if ANY pad in this beat is on
            bool anyPadOn = false;
            for (int pad = 0; pad < 8; pad++)
            {
                if (beatScenes[beat][pad] > 0)
                {
                    anyPadOn = true;
                    break;
                }
            }
            
            pattern.beats[patternStep] = anyPadOn;
            
            // Set accent to first non-zero velocity we find
            // In playback, we'll need to send ALL pad messages for the beat
            pattern.accents[patternStep] = anyPadOn ? 21 : 0; // Default to green
        }
    }
    
    // TODO: We need a better data structure that stores all 8 pad velocities
    // for each beat, not just one accent value per step.
}

void SimpleBeatSceneEditor::patternToBeatScenes(const MetronomePattern& pattern)
{
    // For now, just clear and use defaults
    // TODO: Implement proper conversion when we have the right data structure
    clearPattern();
}

juce::Colour SimpleBeatSceneEditor::getColourForVelocity(uint8_t velocity) const
{
    switch (velocity)
    {
        case 5:   return redColour;     // Red
        case 9:   return orangeColour;  // Orange
        case 21:  return greenColour;   // Green
        default:  return offColour;     // Off (or unknown)
    }
}
