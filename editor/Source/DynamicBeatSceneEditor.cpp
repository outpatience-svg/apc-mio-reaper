#include "DynamicBeatSceneEditor.h"
#include "APCProtocol.h"
#include <iostream>

DynamicBeatSceneEditor::DynamicBeatSceneEditor()
    : lastClickedBeat(-1), lastClickedStep(-1), lastClickedRow(-1), lastClickedCol(-1),
      isDraggingSelection(false), isCopyDragging(false),
      dragStartBeat(-1), dragStartStep(-1),
      dragOffsetRow(0), dragOffsetCol(0)
{
    // Initialize with default 4/4 pattern
    currentPattern.numerator = 4;
    currentPattern.denominator = 4;
    currentPattern.stepsPerBeat = Steps_1;  // Default to quarter notes
    currentPattern.name = "4/4 Default";
    
    // Initialize time signature variables
    timeSigNumerator = 4;
    timeSigDenominator = 4;
    
    // Initialize other member variables
    metronomeRows = 5;  // Default to 5 rows (40 pads)
    
    // Set up keyboard focus
    setWantsKeyboardFocus(true);
    setMouseClickGrabsKeyboardFocus(true);
    
    initializeBeatScenes();
    updateSize();
}

void DynamicBeatSceneEditor::paint(juce::Graphics& g)
{
    // Draw time signature
    g.setFont(14.0f);
    g.drawText(juce::String(timeSigNumerator) + "/" + juce::String(timeSigDenominator),
               10, 5, 50, 20, juce::Justification::centredLeft);
    
    int steps = static_cast<int>(currentPattern.stepsPerBeat);
    
    // Draw each beat scene
    for (int beat = 0; beat < timeSigNumerator; beat++)
    {
        int beatX = BEAT_SPACING + beat * (BEAT_BLOCK_WIDTH + BEAT_SPACING);
        int beatY = 40;

        // Draw beat header - position depends on number of steps
        int beatHeaderY = beatY - 20;
        if (static_cast<int>(currentPattern.stepsPerBeat) > 1) {
            beatHeaderY = beatY - 25; // Move beat header higher for multi-step
        }

        g.setColour(juce::Colours::white);
        g.setFont(12.0f);
        juce::String beatLabel = "Beat " + juce::String(beat + 1);
        g.drawText(beatLabel,
                  beatX, beatHeaderY, BEAT_BLOCK_WIDTH, 20,
                  juce::Justification::centred);

        // Draw steps for this beat
        for (int step = 0; step < steps; step++)
        {
            // Draw step label if we have multiple steps
            if (steps > 1)
            {
                g.setColour(juce::Colours::lightgrey);
                g.setFont(10.0f);
                juce::String stepLabel = "Step " + juce::String(step + 1);
                int stepLabelY = beatY + step * (metronomeRows * (PAD_SIZE + PAD_SPACING) + 10);
                
                // Make sure step label doesn't overlap with beat header
                if (step == 0) {
                    stepLabelY += 5; // Add extra space for first step
                }
                
                g.drawText(stepLabel,
                          beatX, stepLabelY - 15, BEAT_BLOCK_WIDTH, 15,
                          juce::Justification::centred);
            }
            
            // Draw the pads for this beat+step
            for (int pad = 0; pad < getPadsPerBeat(); pad++)
            {
                int row = pad / 8;  // Which metronome row (0 = top in GUI, bottom in APC after inversion)
                int col = pad % 8;  // Which column (0-7)
                
                int padX = beatX + col * (PAD_SIZE + PAD_SPACING);
                int padY = beatY + step * (metronomeRows * (PAD_SIZE + PAD_SPACING) + 10)
                           + row * (PAD_SIZE + PAD_SPACING);

                juce::Rectangle<int> padRect(padX, padY, PAD_SIZE, PAD_SIZE);

                // Get velocity for this beat+step+pad
                uint8_t velocity = 0;
                int sceneIndex = beat * steps + step;
                
                if (sceneIndex < currentPattern.beatScenes.size())
                {
                    velocity = currentPattern.beatScenes[sceneIndex].padVelocities[pad];
                }
                juce::Colour padColour = getColourForVelocity(velocity);

                g.setColour(padColour);
                g.fillRect(padRect);

                // Draw border
                g.setColour(juce::Colours::white.withAlpha(0.5f));
                g.drawRect(padRect, 1);

                // Draw pad number (APC note number) if space allows
                if (PAD_SIZE > 40)
                {
                    // FIXED: Use correct APC note number with row inversion
                    int noteNumber = APCProtocol::PAD_NOTE_NUMBERS[4 - row][col];
                    g.setColour(juce::Colours::white);
                    g.setFont(12.0f);
                    g.drawText(juce::String(noteNumber),
                              padRect,
                              juce::Justification::centred);
                }
                
                if (isPadSelected(beat, step, pad)) {
                    g.setColour(juce::Colours::yellow.withAlpha(0.3f));
                    g.fillRect(padRect.reduced(1));
                    
                    // Selection border
                    g.setColour(juce::Colours::yellow);
                    g.drawRect(padRect, 2);
                }
            }
        }
    }
    
    // Draw legend at bottom
    int legendY = 40 + steps * (metronomeRows * (PAD_SIZE + PAD_SPACING) + 10) + 10;
    
    g.setColour(juce::Colours::lightgrey);
    g.setFont(11.0f);
    
    // Line 1: Click instructions
    g.drawText("Left: Paint active colour | Right: Erase",
               0, legendY, getWidth(), 20,
               juce::Justification::centred);
    
    // Line 2: Drag instructions (NEW)
    g.drawText("Shift+Drag: Move | Ctrl+Shift+Drag: Copy",
               0, legendY + 15, getWidth(), 20,
               juce::Justification::centred);

    // Draw drag preview if dragging
    if ((isDraggingSelection || isCopyDragging) && !originalSelectionPositions.empty())
    {
        // Different colors for move vs copy
        juce::Colour previewFill = isCopyDragging ? 
            juce::Colours::cyan.withAlpha(0.3f) :        // Cyan for copy
            juce::Colours::yellow.withAlpha(0.4f);       // Yellow for move
        
        juce::Colour previewBorder = isCopyDragging ?
            juce::Colours::cyan :                        // Cyan border for copy
            juce::Colours::yellow;                       // Yellow border for move
        
        g.setColour(previewFill);
        
        for (const auto& original : originalSelectionPositions)
        {
            int origBeat, origStep, padIndex;
            std::tie(origBeat, origStep, padIndex) = original;
            
            // Only show preview for pads in current selection context
            if (origBeat == currentSelection.beat && origStep == currentSelection.step)
            {
                int row = padIndex / 8;
                int col = padIndex % 8;
                
                int newRow = row + dragOffsetRow;
                int newCol = col + dragOffsetCol;
                
                // Check bounds
                if (newRow >= 0 && newRow < metronomeRows && newCol >= 0 && newCol < 8)
                {
                    int beatX = BEAT_SPACING + origBeat * (BEAT_BLOCK_WIDTH + BEAT_SPACING);
                    int beatY = 40 + origStep * (metronomeRows * (PAD_SIZE + PAD_SPACING) + 10);
                    
                    int padX = beatX + newCol * (PAD_SIZE + PAD_SPACING);
                    int padY = beatY + newRow * (PAD_SIZE + PAD_SPACING);
                    
                    juce::Rectangle<int> previewRect(padX, padY, PAD_SIZE, PAD_SIZE);
                    
                    // Draw preview
                    g.fillRect(previewRect);
                    
                    // Draw border
                    g.setColour(previewBorder);
                    g.drawRect(previewRect, 2);
                    
                    // Draw "C" for copy or arrow for move
                    if (PAD_SIZE > 15)
                    {
                        g.setColour(juce::Colours::white);
                        g.setFont(10.0f);
                        juce::String symbol = isCopyDragging ? "C" : "→";
                        g.drawText(symbol, previewRect, juce::Justification::centred);
                    }
                }
            }
        }
    }
}

void DynamicBeatSceneEditor::resized()
{
    // Component size is fixed based on updateSize()
}

void DynamicBeatSceneEditor::mouseDown(const juce::MouseEvent& event)
{
    grabKeyboardFocus();

    // ===== CTRL+CLICK: TOGGLE SELECTION =====
    if (event.mods.isCommandDown())
    {
        int beat, step, padIndex;
        if (getPadAtPosition(event.x, event.y, beat, step, padIndex))
        {
            int sceneIndex = beat * static_cast<int>(currentPattern.stepsPerBeat) + step;
            if (sceneIndex < currentPattern.beatScenes.size())
            {
                selectPad(beat, step, padIndex, true);
            }
        }
        return;
    }

    // ===== RIGHT-CLICK: ERASE =====
    if (event.mods.isRightButtonDown())
    {
        int beat, step, padIndex;
        if (getPadAtPosition(event.x, event.y, beat, step, padIndex))
        {
            int sceneIndex = beat * static_cast<int>(currentPattern.stepsPerBeat) + step;
            if (sceneIndex < currentPattern.beatScenes.size())
            {
                currentPattern.beatScenes.getReference(sceneIndex).padVelocities[padIndex] = 0;
                isErasing = true;
                lastPaintBeat = beat;
                lastPaintStep = step;
                lastPaintPad = padIndex;
                repaint();
                sendChangeMessage();
            }
        }
        return;
    }

    // ===== SHIFT: DRAG MOVE/COPY =====
    bool isShift = event.mods.isShiftDown();
    bool isAlt = event.mods.isAltDown();

    if (isShift && !currentSelection.padIndices.isEmpty())
    {
        if (isAlt)
        {
            isCopyDragging = true;
            isDraggingSelection = false;
        }
        else
        {
            isDraggingSelection = true;
            isCopyDragging = false;
        }

        dragStartMousePos = event.getPosition();
        dragStartBeat = currentSelection.beat;
        dragStartStep = currentSelection.step;
        dragOffsetRow = 0;
        dragOffsetCol = 0;

        originalSelectionPositions.clear();
        for (int i = 0; i < currentSelection.padIndices.size(); i++)
        {
            int padIndex = currentSelection.padIndices[i];
            originalSelectionPositions.push_back(std::make_tuple(
                currentSelection.beat, currentSelection.step, padIndex));
        }
        return;
    }

    // ===== LEFT-CLICK: PAINT WITH ACTIVE COLOUR =====
    int beat, step, padIndex;
    if (getPadAtPosition(event.x, event.y, beat, step, padIndex))
    {
        lastClickedBeat = beat;
        lastClickedStep = step;
        lastClickedRow = padIndex / 8;
        lastClickedCol = padIndex % 8;

        int sceneIndex = beat * static_cast<int>(currentPattern.stepsPerBeat) + step;
        if (sceneIndex < currentPattern.beatScenes.size())
        {
            clearSelection();
            currentPattern.beatScenes.getReference(sceneIndex).padVelocities[padIndex] = activeColor;
            isPainting = true;
            lastPaintBeat = beat;
            lastPaintStep = step;
            lastPaintPad = padIndex;
            repaint();
            sendChangeMessage();
        }
    }
}

bool DynamicBeatSceneEditor::getPadAtPosition(int x, int y, int& outBeat, int& outStep, int& outPadIndex)
{
    int steps = static_cast<int>(currentPattern.stepsPerBeat);
    int scenesYStart = 40;
    int stepBlockHeight = metronomeRows * (PAD_SIZE + PAD_SPACING) + 10;
    int scenesYEnd = scenesYStart + steps * stepBlockHeight;

    if (y < scenesYStart || y >= scenesYEnd)
        return false;

    for (int beat = 0; beat < timeSigNumerator; beat++)
    {
        int beatX = BEAT_SPACING + beat * (BEAT_BLOCK_WIDTH + BEAT_SPACING);
        int beatXEnd = beatX + BEAT_BLOCK_WIDTH;

        if (x < beatX || x >= beatXEnd)
            continue;

        int relativeY = y - scenesYStart;
        int step = relativeY / stepBlockHeight;

        if (step < 0 || step >= steps)
            break;

        int yWithinStep = relativeY - (step * stepBlockHeight);
        int stepLabelAreaHeight = 15;
        if (step == 0 && steps > 1)
            stepLabelAreaHeight += 5;

        if (steps > 1 && yWithinStep < stepLabelAreaHeight)
            break;

        int yForGrid = yWithinStep - (steps > 1 ? stepLabelAreaHeight : 0);
        int row = yForGrid / (PAD_SIZE + PAD_SPACING);
        int col = (x - beatX) / (PAD_SIZE + PAD_SPACING);

        if (row < 0) row = 0;
        int padIndex = row * 8 + col;

        if (row >= 0 && row < metronomeRows && col >= 0 && col < 8 && padIndex < getPadsPerBeat())
        {
            outBeat = beat;
            outStep = step;
            outPadIndex = padIndex;
            return true;
        }
        break;
    }
    return false;
}

void DynamicBeatSceneEditor::loadPattern(const MetronomePattern& pattern)
{
    patternToBeatScenes(pattern);
    repaint();
    sendChangeMessage();
}

MetronomePattern DynamicBeatSceneEditor::getCurrentPattern() const
{
    return currentPattern;
}

void DynamicBeatSceneEditor::setTimeSignature(int numerator, int denominator)
{
    timeSigNumerator = numerator;
    timeSigDenominator = denominator;
    currentPattern.numerator = numerator;
    currentPattern.denominator = denominator;
    
    // Resize beatScenes array
    int totalScenesNeeded = numerator * static_cast<int>(currentPattern.stepsPerBeat);
    
    while (currentPattern.beatScenes.size() < totalScenesNeeded)
    {
        BeatScene newScene;
        currentPattern.beatScenes.add(newScene);
    }
    
    while (currentPattern.beatScenes.size() > totalScenesNeeded)
    {
        currentPattern.beatScenes.removeLast();
    }
    
    updateSize();
    repaint();
    sendChangeMessage();
}

void DynamicBeatSceneEditor::clearPattern()
{
    // Set all pads to OFF
    for (int beat = 0; beat < currentPattern.beatScenes.size(); beat++)
    {
        for (int pad = 0; pad < getPadsPerBeat(); pad++)
        {
            currentPattern.beatScenes.getReference(beat).padVelocities[pad] = 0;
        }
    }
    repaint();
    sendChangeMessage();
}

uint8_t DynamicBeatSceneEditor::getPadVelocity(int beat, int padIndex) const
{
    if (beat >= 0 && beat < currentPattern.beatScenes.size() && padIndex >= 0 && padIndex < getPadsPerBeat())
    {
        return currentPattern.beatScenes[beat].padVelocities[padIndex];
    }
    return 0;
}

void DynamicBeatSceneEditor::initializeBeatScenes()
{
    currentPattern.beatScenes.clear();
    
    // Create BeatScene for each beat
    for (int beat = 0; beat < timeSigNumerator; beat++)
    {
        BeatScene beatScene;
        
        // Initialize all pads to OFF
        for (int pad = 0; pad < getPadsPerBeat(); pad++)
        {
            beatScene.padVelocities[pad] = 0;
        }
        
        currentPattern.beatScenes.add(beatScene);
    }
    
    // Set a simple default pattern based on time signature
    if (timeSigNumerator == 4)
    {
        // 4/4: Knight Rider style
        if (currentPattern.beatScenes.size() > 0) currentPattern.beatScenes.getReference(0).padVelocities[0] = 5;
        if (currentPattern.beatScenes.size() > 1) currentPattern.beatScenes.getReference(1).padVelocities[2] = 5;
        if (currentPattern.beatScenes.size() > 2) currentPattern.beatScenes.getReference(2).padVelocities[4] = 5;
        if (currentPattern.beatScenes.size() > 3) currentPattern.beatScenes.getReference(3).padVelocities[6] = 5;
    }
    else if (timeSigNumerator == 3)
    {
        // 3/4: Simple pattern
        if (currentPattern.beatScenes.size() > 0) currentPattern.beatScenes.getReference(0).padVelocities[0] = 5;
        if (currentPattern.beatScenes.size() > 1) currentPattern.beatScenes.getReference(1).padVelocities[3] = 21;
        if (currentPattern.beatScenes.size() > 2) currentPattern.beatScenes.getReference(2).padVelocities[6] = 9;
    }
    else if (timeSigNumerator == 6 && timeSigDenominator == 8)
    {
        // 6/8: Two groups of three
        if (currentPattern.beatScenes.size() > 0) currentPattern.beatScenes.getReference(0).padVelocities[0] = 5;
        if (currentPattern.beatScenes.size() > 1) currentPattern.beatScenes.getReference(1).padVelocities[1] = 21;
        if (currentPattern.beatScenes.size() > 2) currentPattern.beatScenes.getReference(2).padVelocities[2] = 9;
        if (currentPattern.beatScenes.size() > 3) currentPattern.beatScenes.getReference(3).padVelocities[4] = 5;
        if (currentPattern.beatScenes.size() > 4) currentPattern.beatScenes.getReference(4).padVelocities[5] = 21;
        if (currentPattern.beatScenes.size() > 5) currentPattern.beatScenes.getReference(5).padVelocities[6] = 9;
    }
    else if (timeSigNumerator == 2)
    {
        // 2/4: Simple pattern
        if (currentPattern.beatScenes.size() > 0) currentPattern.beatScenes.getReference(0).padVelocities[0] = 5;
        if (currentPattern.beatScenes.size() > 1) currentPattern.beatScenes.getReference(1).padVelocities[7] = 21;
    }
}

void DynamicBeatSceneEditor::beatScenesToPattern(MetronomePattern& pattern) const
{
    pattern = currentPattern; // Simple copy for now
}

void DynamicBeatSceneEditor::patternToBeatScenes(const MetronomePattern& pattern)
{
    currentPattern = pattern;
    timeSigNumerator = pattern.numerator;
    timeSigDenominator = pattern.denominator;
    
    // Ensure beatScenes array is properly sized
    if (currentPattern.beatScenes.size() < timeSigNumerator)
    {
        initializeBeatScenes();
    }
}

juce::Colour DynamicBeatSceneEditor::getColourForVelocity(uint8_t velocity) const
{
    switch (velocity)
    {
        case 5:   return juce::Colours::red;     // Red
        case 9:   return juce::Colour(255, 165, 0);  // Orange
        case 21:  return juce::Colours::green;   // Green
        default:  return juce::Colour(50, 50, 50);   // Off (dark grey)
    }
}

void DynamicBeatSceneEditor::updateSize()
{
    // SCALE FACTOR: 2.0 = 100% bigger, 1.5 = 50% bigger, etc.
    static constexpr float CANVAS_SCALE = 2.0f;
    
    int width = BEAT_SPACING + timeSigNumerator * (BEAT_BLOCK_WIDTH + BEAT_SPACING);
    width = static_cast<int>(width * CANVAS_SCALE);

    // Calculate height based on steps per beat
    int steps = static_cast<int>(currentPattern.stepsPerBeat);
    int stepBlockHeight = metronomeRows * (PAD_SIZE + PAD_SPACING) + 20; // Pads + step label spacing

    int height = 45 // Increased from 40 for beat header spacing
             + steps * stepBlockHeight
             + 30; // Legend area
    height = static_cast<int>(height * CANVAS_SCALE);

    setSize(width, height);
}

void DynamicBeatSceneEditor::setStepsPerBeat(StepsPerBeat steps)
{
    currentPattern.stepsPerBeat = steps;
    
    // Resize beatScenes array to hold numerator × stepsPerBeat scenes
    int totalScenesNeeded = timeSigNumerator * static_cast<int>(steps);
    
    // If we need more scenes, add them
    while (currentPattern.beatScenes.size() < totalScenesNeeded)
    {
        BeatScene newScene;
        currentPattern.beatScenes.add(newScene);
    }
    
    // If we have too many scenes, truncate (but preserve existing data)
    while (currentPattern.beatScenes.size() > totalScenesNeeded)
    {
        currentPattern.beatScenes.removeLast();
    }
    
    updateSize();
    repaint();
    sendChangeMessage();
}

void DynamicBeatSceneEditor::setMetronomeRows(int rows)
{
    if (rows >= 0 && rows <= 5 && rows != metronomeRows)  // Assuming max 5 rows for 40 pads
    {
        metronomeRows = rows;
        
        // Resize all beat scenes if increasing rows
        if (rows > 0) {
            for (auto& beatScene : currentPattern.beatScenes)
            {
                // Zero out unused areas if reducing rows
                if (rows < 5) {  // Assuming max 5 rows
                    for (int r = rows; r < 5; r++) {
                        for (int c = 0; c < 8; c++) {
                            int idx = r * 8 + c;
                            if (idx < 40) {  // 40 pads total
                                beatScene.padVelocities[idx] = 0;
                            }
                        }
                    }
                }
            }
        }
        
        updateGridSize();
        repaint();
        updateSize();
        
        // Notify listeners (like MainComponent)
        sendChangeMessage();
    }
}

void DynamicBeatSceneEditor::updateGridSize()
{
    // Update internal layout calculations
    repaint();
    updateSize();
}

void DynamicBeatSceneEditor::sendPadMidiMessage(int row, int col, uint8_t velocity)
{
    if (midiOutput == nullptr)
        return;
    
    // 1. Get the correct APC pad note number from the protocol
    if (row < 0 || row >= APCProtocol::NUM_PAD_ROWS || 
        col < 0 || col >= APCProtocol::NUM_PAD_COLS)
        return;
    
    uint8_t noteNumber = APCProtocol::PAD_NOTE_NUMBERS[row][col];
    std::cout << "[MIDI] Sending: GUI row=" << row << ", col=" << col << " -> APC note=0x" << std::hex << (int)noteNumber << std::dec << " (APC row=" << (4-row) << ")" << std::endl;
    
    // 2. Map velocity to APC color (our velocities already match the enum)
    uint8_t colorVelocity = 0; // Default OFF
    
    if (velocity > 0)
    {
        // Our internal velocities match APCProtocol::ColorVelocity
        colorVelocity = velocity;
        
        // Create MIDI message with correct behavior (100% brightness)
        juce::MidiMessage msg = juce::MidiMessage(
            APCProtocol::BEHAVIOR_100_PERCENT, // Status byte: 0x96 = Note On, Channel 6 = 100% brightness
            noteNumber,
            colorVelocity
        );
        
        // Send the message
        midiOutput->sendMessageNow(msg);
    }
    else
    {
        // Send Note Off (velocity 0)
        juce::MidiMessage msg = juce::MidiMessage::noteOff(1, noteNumber);
        midiOutput->sendMessageNow(msg);
    }
}

bool DynamicBeatSceneEditor::isPadSelected(int beat, int step, int padIndex) const
{
    return (currentSelection.beat == beat && 
            currentSelection.step == step && 
            currentSelection.padIndices.contains(padIndex));
}

void DynamicBeatSceneEditor::selectPad(int beat, int step, int padIndex, bool extendSelection)
{
    if (!extendSelection || 
        currentSelection.beat != beat || 
        currentSelection.step != step) {
        // New context or clear
        clearSelection();
        currentSelection.beat = beat;
        currentSelection.step = step;
    }
    
    if (padIndex >= 0 && padIndex < getPadsPerBeat()) {
        if (isPadSelected(beat, step, padIndex)) {
            currentSelection.padIndices.removeFirstMatchingValue(padIndex);
        } else {
            currentSelection.padIndices.add(padIndex);
        }
        repaint();
    }
}

void DynamicBeatSceneEditor::selectPadsInRectangle(const juce::Rectangle<int>& rect, bool extendSelection)
{
    std::cout << "[SELECT] Rectangle selection: (" 
              << rect.getX() << ", " << rect.getY() << ") "
              << rect.getWidth() << "x" << rect.getHeight() << std::endl;
    
    // If not extending selection, clear existing selection
    if (!extendSelection)
    {
        clearSelection();
    }
    
    int steps = static_cast<int>(currentPattern.stepsPerBeat);
    int scenesYStart = 40;
    int stepBlockHeight = metronomeRows * (PAD_SIZE + PAD_SPACING) + 10; // Pads + step label spacing
    
    // Iterate through all beats
    for (int beat = 0; beat < timeSigNumerator; beat++)
    {
        int beatX = BEAT_SPACING + beat * (BEAT_BLOCK_WIDTH + BEAT_SPACING);
        
        // Iterate through all steps
        for (int step = 0; step < steps; step++)
        {
            int stepY = scenesYStart + step * stepBlockHeight; // +15 to skip step label area
            
            // Iterate through all pads in this beat-step
            for (int row = 0; row < metronomeRows; row++)
            {
                for (int col = 0; col < 8; col++)
                {
                    // Calculate pad rectangle in screen coordinates
                    int padX = beatX + col * (PAD_SIZE + PAD_SPACING);
                    int padY = stepY + row * (PAD_SIZE + PAD_SPACING);
                    juce::Rectangle<int> padRect(padX, padY, PAD_SIZE, PAD_SIZE);
                    
                    // Check if pad rectangle intersects with selection rectangle
                    if (rect.intersects(padRect))
                    {
                        int padIndex = row * 8 + col;
                        
                        // Set selection context if not already set
                        if (currentSelection.beat == -1)
                        {
                            currentSelection.beat = beat;
                            currentSelection.step = step;
                        }
                        
                        // Only select if in the same beat-step context
                        if (currentSelection.beat == beat && currentSelection.step == step)
                        {
                            if (!isPadSelected(beat, step, padIndex))
                            {
                                currentSelection.padIndices.add(padIndex);
                                std::cout << "[SELECT] Added pad: beat=" << beat 
                                          << ", step=" << step << ", index=" << padIndex 
                                          << " (row=" << row << ", col=" << col << ")" << std::endl;
                            }
                        }
                    }
                }
            }
        }
    }
    
    std::cout << "[SELECT] Total selected pads: " << currentSelection.padIndices.size() << std::endl;
    repaint();
}

void DynamicBeatSceneEditor::clearSelection()
{
    currentSelection.beat = -1;
    currentSelection.step = -1;
    currentSelection.padIndices.clear();
    repaint();
}

void DynamicBeatSceneEditor::copySelection()
{
    clipboard.clear();
    
    if (currentSelection.beat >= 0 && currentSelection.step >= 0) {
        clipboard.sourceBeat = currentSelection.beat;
        clipboard.sourceStep = currentSelection.step;
        
        int sceneIndex = currentSelection.beat * static_cast<int>(currentPattern.stepsPerBeat) + currentSelection.step;
        
        if (sceneIndex < currentPattern.beatScenes.size()) {
            const auto& scene = currentPattern.beatScenes[sceneIndex];
            
            for (int padIndex : currentSelection.padIndices) {
                if (padIndex >= 0 && padIndex < 40) {
                    clipboard.selectedIndices.add(padIndex);
                    clipboard.velocities.add(scene.padVelocities[padIndex]);
                }
            }
            
            std::cout << "[COPY] Copied " << clipboard.selectedIndices.size() 
                      << " pads from beat=" << currentSelection.beat 
                      << ", step=" << currentSelection.step << std::endl;
        }
    }
}

void DynamicBeatSceneEditor::pasteSelection(int targetBeat, int targetStep)
{
    if (clipboard.isEmpty()) return;
    
    int targetSceneIndex = targetBeat * static_cast<int>(currentPattern.stepsPerBeat) + targetStep;
    int sourceSceneIndex = clipboard.sourceBeat * static_cast<int>(currentPattern.stepsPerBeat) + clipboard.sourceStep;
    
    if (targetSceneIndex >= currentPattern.beatScenes.size()) return;
    
    auto& targetScene = currentPattern.beatScenes.getReference(targetSceneIndex);
    
    for (int i = 0; i < clipboard.selectedIndices.size(); i++) {
        int padIndex = clipboard.selectedIndices[i];
        if (padIndex >= 0 && padIndex < 40) {
            targetScene.padVelocities[padIndex] = clipboard.velocities[i];
        }
    }
    
    std::cout << "[PASTE] Pasted " << clipboard.selectedIndices.size() 
              << " pads to beat=" << targetBeat << ", step=" << targetStep << std::endl;
    
    repaint();
    sendChangeMessage();
}

void DynamicBeatSceneEditor::deleteSelection()
{
    if (currentSelection.beat >= 0 && currentSelection.step >= 0) {
        int sceneIndex = currentSelection.beat * static_cast<int>(currentPattern.stepsPerBeat) + currentSelection.step;
        
        if (sceneIndex < currentPattern.beatScenes.size()) {
            auto& scene = currentPattern.beatScenes.getReference(sceneIndex);
            
            for (int padIndex : currentSelection.padIndices) {
                if (padIndex >= 0 && padIndex < 40) {
                    scene.padVelocities[padIndex] = 0;
                }
            }
            
            std::cout << "[DELETE] Cleared " << currentSelection.padIndices.size() 
                      << " pads at beat=" << currentSelection.beat 
                      << ", step=" << currentSelection.step << std::endl;
            
            repaint();
            sendChangeMessage();
        }
    }
}

void DynamicBeatSceneEditor::selectAllInCurrentBeatStep()
{
    if (currentSelection.beat >= 0 && currentSelection.step >= 0) {
        currentSelection.padIndices.clear();
        
        for (int i = 0; i < getPadsPerBeat(); i++) {
            currentSelection.padIndices.add(i);
        }
        
        std::cout << "[SELECT ALL] Selected all " << getPadsPerBeat() 
                  << " pads at beat=" << currentSelection.beat 
                  << ", step=" << currentSelection.step << std::endl;
        
        repaint();
    }
}

void DynamicBeatSceneEditor::focusGained(juce::Component::FocusChangeType cause)
{
    std::cout << "[FOCUS] DynamicBeatSceneEditor gained focus!" << std::endl;
    repaint();
}

void DynamicBeatSceneEditor::focusLost(juce::Component::FocusChangeType cause)
{
    std::cout << "[FOCUS] DynamicBeatSceneEditor lost focus" << std::endl;
    repaint();
}

// Add this method at the end of the file, before the closing }
bool DynamicBeatSceneEditor::keyPressed(const juce::KeyPress& key)
{
    // Get raw modifier flags
    int rawFlags = key.getModifiers().getRawFlags();
    
    std::cout << "[MODIFIER DEBUG] Raw flags: " << rawFlags
              << ", isCtrlDown(): " << (key.getModifiers().isCtrlDown() ? "YES" : "NO")
              << ", isCommandDown(): " << (key.getModifiers().isCommandDown() ? "YES" : "NO")
              << ", KeyCode: " << key.getKeyCode() 
              << " ('" << (char)key.getKeyCode() << "')"
              << std::endl;
    
    // Check if ANY modifier is pressed (Ctrl OR Command)
    bool ctrlModifier = (rawFlags & juce::ModifierKeys::ctrlModifier) != 0;
    bool cmdModifier = (rawFlags & juce::ModifierKeys::commandModifier) != 0;
    bool anyModifier = ctrlModifier || cmdModifier;
    
    // Handle Ctrl/Command+C (Copy)
    if (anyModifier && (key.getKeyCode() == 'C' || key.getKeyCode() == 'c'))
    {
        std::cout << "[EDITOR] Modifier+C detected! Copying..." << std::endl;
        copySelection();
        return true;
    }
    
    // Handle Ctrl/Command+V (Paste)
    if (anyModifier && (key.getKeyCode() == 'V' || key.getKeyCode() == 'v'))
    {
        std::cout << "[EDITOR] Modifier+V detected! Pasting..." << std::endl;
        if (lastClickedBeat >= 0 && lastClickedStep >= 0)
        {
            pasteSelection(lastClickedBeat, lastClickedStep);
        }
        return true;
    }
    
    // Handle Ctrl/Command+A (Select All)
    if (anyModifier && (key.getKeyCode() == 'A' || key.getKeyCode() == 'a'))
    {
        std::cout << "[EDITOR] Modifier+A detected! Selecting all..." << std::endl;
        selectAllInCurrentBeatStep();
        return true;
    }
    
    // Handle Delete (already works)
    if (key.getKeyCode() == juce::KeyPress::deleteKey ||
        key.getKeyCode() == juce::KeyPress::backspaceKey)
    {
        std::cout << "[EDITOR] Delete detected!" << std::endl;
        deleteSelection();
        return true;
    }
    
    // Handle Escape to cancel drag
    if (key.getKeyCode() == juce::KeyPress::escapeKey)
    {
        if (isDraggingSelection || isCopyDragging)
        {
            std::cout << "[DRAG] Cancelled by Escape key" << std::endl;
            isDraggingSelection = false;
            isCopyDragging = false;
            originalSelectionPositions.clear();
            repaint();
            return true;
        }
    }
    
    return false;
}

void DynamicBeatSceneEditor::mouseDrag(const juce::MouseEvent& event)
{
    // ===== PAINT/ERASE DRAG =====
    if (isPainting || isErasing)
    {
        int beat, step, padIndex;
        if (getPadAtPosition(event.x, event.y, beat, step, padIndex))
        {
            if (beat != lastPaintBeat || step != lastPaintStep || padIndex != lastPaintPad)
            {
                lastPaintBeat = beat;
                lastPaintStep = step;
                lastPaintPad = padIndex;

                int sceneIndex = beat * static_cast<int>(currentPattern.stepsPerBeat) + step;
                if (sceneIndex < currentPattern.beatScenes.size())
                {
                    uint8_t newVel = isPainting ? activeColor : 0;
                    currentPattern.beatScenes.getReference(sceneIndex).padVelocities[padIndex] = newVel;
                    repaint();
                    sendChangeMessage();
                }
            }
        }
        return;
    }

    // ===== SELECTION DRAG (MOVE/COPY) =====
    if (isDraggingSelection || isCopyDragging)
    {
        // Calculate drag offset in grid units
        int dragDeltaX = event.x - dragStartMousePos.x;
        int dragDeltaY = event.y - dragStartMousePos.y;
        
        // Convert to grid cell offsets
        int newOffsetCol = dragDeltaX / (PAD_SIZE + PAD_SPACING);
        int newOffsetRow = dragDeltaY / (PAD_SIZE + PAD_SPACING);
        
        // Clamp to reasonable bounds
        if (newOffsetCol < -7) newOffsetCol = -7;
        if (newOffsetCol > 7) newOffsetCol = 7;
        if (newOffsetRow < -4) newOffsetRow = -4;
        if (newOffsetRow > 4) newOffsetRow = 4;
        
        // Check if any pad would go out of bounds
        bool outOfBounds = false;
        for (const auto& original : originalSelectionPositions)
        {
            int origBeat, origStep, padIndex;
            std::tie(origBeat, origStep, padIndex) = original;
            
            // Check if trying to move between different beat/steps
            if (origBeat != currentSelection.beat || origStep != currentSelection.step)
            {
                outOfBounds = true;
                break;
            }
            
            int row = padIndex / 8;
            int col = padIndex % 8;
            
            int newRow = row + newOffsetRow;
            int newCol = col + newOffsetCol;
            
            if (newRow < 0 || newRow >= metronomeRows || newCol < 0 || newCol >= 8)
            {
                outOfBounds = true;
                break;
            }
        }
        
        if (!outOfBounds && (newOffsetRow != dragOffsetRow || newOffsetCol != dragOffsetCol))
        {
            dragOffsetRow = newOffsetRow;
            dragOffsetCol = newOffsetCol;
            
            std::cout << "[DRAG] Offset: row=" << dragOffsetRow 
                      << ", col=" << dragOffsetCol 
                      << " (" << (isCopyDragging ? "COPY" : "MOVE") << ")" << std::endl;
            
            repaint();
        }
    }
    else
    {
        Component::mouseDrag(event);
    }
}

void DynamicBeatSceneEditor::mouseUp(const juce::MouseEvent& event)
{
    // ===== RESET PAINT/ERASE STATE =====
    isPainting = false;
    isErasing = false;
    lastPaintBeat = lastPaintStep = lastPaintPad = -1;

    // ===== SELECTION DRAG (MOVE/COPY) COMPLETION =====
    if (isDraggingSelection || isCopyDragging)
    {
        std::cout << "[DRAG] Completing " << (isCopyDragging ? "COPY" : "MOVE")
                  << " with offset: row=" << dragOffsetRow 
                  << ", col=" << dragOffsetCol << std::endl;
        
        if (dragOffsetRow != 0 || dragOffsetCol != 0)
        {
            if (isCopyDragging)
            {
                copySelectedPads(dragOffsetRow, dragOffsetCol);  // NEW METHOD
            }
            else
            {
                moveSelectedPads(dragOffsetRow, dragOffsetCol);  // Existing method
            }
        }
        
        // Reset drag state
        isDraggingSelection = false;
        isCopyDragging = false;
        originalSelectionPositions.clear();
        repaint();
    }
}

void DynamicBeatSceneEditor::moveSelectedPads(int rowOffset, int colOffset)
{
    if (currentSelection.padIndices.isEmpty() || (rowOffset == 0 && colOffset == 0)) 
        return;
    
    int beat = currentSelection.beat;
    int step = currentSelection.step;
    
    // Validate selection context
    if (beat < 0 || step < 0) 
    {
        std::cout << "[MOVE ERROR] Invalid selection context: beat=" << beat 
                  << ", step=" << step << std::endl;
        return;
    }
    
    int sceneIndex = beat * static_cast<int>(currentPattern.stepsPerBeat) + step;
    
    if (sceneIndex >= currentPattern.beatScenes.size()) 
    {
        std::cout << "[MOVE ERROR] Scene index out of bounds: " << sceneIndex 
                  << " >= " << currentPattern.beatScenes.size() << std::endl;
        return;
    }
    
    // Create a copy of selected pads with their velocities
    juce::Array<std::tuple<int, uint8_t>> padData; // padIndex, velocity
    
    for (int i = 0; i < currentSelection.padIndices.size(); i++)
    {
        int padIndex = currentSelection.padIndices[i];
        if (padIndex >= 0 && padIndex < getPadsPerBeat())
        {
            uint8_t velocity = currentPattern.beatScenes[sceneIndex].padVelocities[padIndex];
            padData.add(std::make_tuple(padIndex, velocity));
            
            // Clear original position
            currentPattern.beatScenes.getReference(sceneIndex).padVelocities[padIndex] = 0;
        }
    }
    
    // Clear selection (will rebuild)
    currentSelection.padIndices.clear();
    
    // Move to new positions
    for (const auto& data : padData)
    {
        int padIndex, velocity;
        std::tie(padIndex, velocity) = data;
        
        int row = padIndex / 8;
        int col = padIndex % 8;
        
        int newRow = row + rowOffset;
        int newCol = col + colOffset;
        
        // Check bounds
        if (newRow >= 0 && newRow < metronomeRows && newCol >= 0 && newCol < 8)
        {
            int newPadIndex = newRow * 8 + newCol;
            
            if (newPadIndex < getPadsPerBeat())
            {
                currentPattern.beatScenes.getReference(sceneIndex).padVelocities[newPadIndex] = velocity;
                
                // Add to selection
                currentSelection.padIndices.add(newPadIndex);
            }
        }
    }
    
    std::cout << "[MOVE] Moved " << padData.size() << " pads by row=" << rowOffset 
              << ", col=" << colOffset << " in beat=" << beat 
              << ", step=" << step << std::endl;
    sendChangeMessage(); // Notify listeners of change
    repaint();
}

void DynamicBeatSceneEditor::copySelectedPads(int rowOffset, int colOffset)
{
    if (currentSelection.padIndices.isEmpty() || (rowOffset == 0 && colOffset == 0)) 
        return;
    
    int beat = currentSelection.beat;
    int step = currentSelection.step;
    
    // Validate selection context
    if (beat < 0 || step < 0) 
    {
        std::cout << "[COPY DRAG ERROR] Invalid selection context" << std::endl;
        return;
    }
    
    int sceneIndex = beat * static_cast<int>(currentPattern.stepsPerBeat) + step;
    
    if (sceneIndex >= currentPattern.beatScenes.size()) 
    {
        std::cout << "[COPY DRAG ERROR] Scene index out of bounds" << std::endl;
        return;
    }
    
    // Copy selected pads to new positions (LEAVE originals intact)
    for (int i = 0; i < currentSelection.padIndices.size(); i++)
    {
        int padIndex = currentSelection.padIndices[i];
        if (padIndex >= 0 && padIndex < getPadsPerBeat())
        {
            uint8_t velocity = currentPattern.beatScenes[sceneIndex].padVelocities[padIndex];
            
            int row = padIndex / 8;
            int col = padIndex % 8;
            
            int newRow = row + rowOffset;
            int newCol = col + colOffset;
            
            // Check bounds
            if (newRow >= 0 && newRow < metronomeRows && newCol >= 0 && newCol < 8)
            {
                int newPadIndex = newRow * 8 + newCol;
                
                if (newPadIndex < getPadsPerBeat())
                {
                    // COPY to new position (don't clear original)
                    currentPattern.beatScenes.getReference(sceneIndex).padVelocities[newPadIndex] = velocity;
                    
                    // Optionally select the new copies
                    // selectPad(beat, step, newPadIndex, true);
                }
            }
        }
    }
    
    std::cout << "[COPY DRAG] Copied " << currentSelection.padIndices.size() 
              << " pads by row=" << rowOffset 
              << ", col=" << colOffset << " in beat=" << beat 
              << ", step=" << step << std::endl;
    sendChangeMessage();
    repaint();
}