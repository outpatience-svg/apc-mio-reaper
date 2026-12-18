#pragma once

#include <JuceHeader.h>
#include "APCProtocol.h"

class DynamicBeatSceneEditor : public juce::Component,
                               public juce::ChangeBroadcaster
{
public:
    DynamicBeatSceneEditor();
    ~DynamicBeatSceneEditor() override = default;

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
    
    // Get current time signature
    int getNumerator() const { return timeSigNumerator; }
    int getDenominator() const { return timeSigDenominator; }
    
    // Get current note duration
    StepsPerBeat getStepsPerBeat() const { return currentPattern.stepsPerBeat; }
    
    // Set note duration
    void setStepsPerBeat(StepsPerBeat steps);
    void updateSize();
    
    // metronome method
    void setMetronomeRows(int rows);
    int getTotalPadsPerBeat() const { return metronomeRows * PADS_PER_ROW; }
    int getMetronomeRows() const { return metronomeRows; }
    int getPadsPerBeat() const { return metronomeRows * PADS_PER_ROW; }
    
    // Set MIDI output for sending pad feedback
    void setMidiOutput(juce::MidiOutput* output) { midiOutput = output; }

    // Active colour for painting
    void setActiveColor(uint8_t velocity) { activeColor = velocity; repaint(); }
    uint8_t getActiveColor() const { return activeColor; }
    
    // Selection methods
    bool isPadSelected(int beat, int step, int padIndex) const;
    void selectPad(int beat, int step, int padIndex, bool extendSelection = false);
    void selectPadsInRectangle(const juce::Rectangle<int>& rect, bool extendSelection = false);
    void clearSelection();
    const juce::Array<int>& getSelectedPads() const { return currentSelection.padIndices; }

    void copySelection();
    void pasteSelection(int targetBeat, int targetStep);
    void deleteSelection();
    void selectAllInCurrentBeatStep();

    bool keyPressed(const juce::KeyPress& key) override;
    void focusGained(juce::Component::FocusChangeType cause) override;
    void focusLost(juce::Component::FocusChangeType cause) override;

        // Drag move functionality
    void mouseDrag(const juce::MouseEvent& event) override;
    void mouseUp(const juce::MouseEvent& event) override;
    
private:
    // Current pattern being edited
    MetronomePattern currentPattern;
    
    // Replace selectedPadIndices with:
    struct SelectionContext {
    int beat = -1;
    int step = -1;
    juce::Array<int> padIndices;
    };

    SelectionContext currentSelection;

    bool isDraggingSelection;
    bool isCopyDragging;  // NEW: For Ctrl+Shift drag to copy
    int dragStartBeat, dragStartStep;
    int dragOffsetRow, dragOffsetCol;
    juce::Point<int> dragStartMousePos;
    std::vector<std::tuple<int, int, int>> originalSelectionPositions; // (beat, step, padIndex)
    
    // Paint/erase drag state
    bool isPainting{false};
    bool isErasing{false};
    int lastPaintBeat{-1}, lastPaintStep{-1}, lastPaintPad{-1};

    // Active colour (default red)
    uint8_t activeColor{5};

    // In the private section, add:
    int lastClickedBeat;
    int lastClickedStep;
    int lastClickedRow;
    int lastClickedCol;
    

    // Clipboard for copy/paste operations
    struct ClipboardContent {
    int sourceBeat = -1;
    int sourceStep = -1;
    juce::Array<int> selectedIndices;  // Which pad indices were selected
    juce::Array<uint8_t> velocities;   // Their velocities
    
    bool isEmpty() const { return selectedIndices.isEmpty(); }
    void clear() { sourceBeat = -1; sourceStep = -1; selectedIndices.clear(); velocities.clear(); }
    };

    ClipboardContent clipboard;
    
    // Helper methods (private)
    void togglePadSelection(int beat, int step, int padIndex);  // Update signature!
    void selectRange(int beat, int step, int fromPad, int toPad);  // Update!
    void updateSelectionVisual();    
    // Time signature
    int timeSigNumerator{4};
    int timeSigDenominator{4};
    StepsPerBeat stepsPerBeat = Steps_1;  // Default to quarter notes
    juce::Array<BeatScene> beatScenes;

    // Metronome rows configuration
    int metronomeRows{1};
    static constexpr int PADS_PER_ROW = APCProtocol::NUM_PAD_COLS; // 8

    // MIDI output for sending pad feedback
    juce::MidiOutput* midiOutput = nullptr;

    // Display constants - 100% BIGGER VERSION
    static constexpr int PAD_SIZE = 50;           // Was 25 (2x bigger)
    static constexpr int PAD_SPACING = 6;         // Was 3 (2x bigger)
    static constexpr int BEAT_SPACING = 60;       // Was 30 (2x bigger)
    static constexpr int BEAT_BLOCK_WIDTH = 500;  // Was 250 (2x bigger, or calculate as 448)
    // State colors
    juce::Colour offColour{juce::Colours::darkgrey};
    juce::Colour redColour{juce::Colours::red};        // Velocity 5
    juce::Colour greenColour{juce::Colours::green};    // Velocity 21
    juce::Colour orangeColour{juce::Colour::fromRGB(255, 165, 0)}; // Velocity 9

    // =============== HELPER METHODS ===============
    bool getPadAtPosition(int x, int y, int& outBeat, int& outStep, int& outPadIndex);
    void updateGridSize();

    // Send MIDI message for a pad
    void sendPadMidiMessage(int row, int col, uint8_t velocity);
 
    // Initialize beatScenes array for current time signature
    void initializeBeatScenes();
    
    // Convert between our beatScenes format and MetronomePattern
    void beatScenesToPattern(MetronomePattern& pattern) const;
    void patternToBeatScenes(const MetronomePattern& pattern);
    
    // Get color for velocity value
    juce::Colour getColourForVelocity(uint8_t velocity) const;
    
    // Calculate component size based on time signature

    int getAPCPadNote(int row, int col) const {
        if (row >= 0 && row < APCProtocol::NUM_PAD_ROWS && 
        col >= 0 && col < APCProtocol::NUM_PAD_COLS) {
        return APCProtocol::PAD_NOTE_NUMBERS[row][col];
    }
    return 0;
}   

    void moveSelectedPads(int rowOffset, int colOffset);  
    void copySelectedPads(int rowOffset, int colOffset);


    
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DynamicBeatSceneEditor)
};
