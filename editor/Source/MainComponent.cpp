#include <dlfcn.h>  // For dlopen, dlerror
#include <iomanip>  // For std::setw, std::setfill
#include <iostream> // For std::cout

#include "MainComponent.h"
#include "APCLEDController.h"

MainComponent::MainComponent()
{
    // Configure the test button
    addAndMakeVisible (testButton);
    testButton.setButtonText ("Test MIDI");
    testButton.addListener (this);
    
    // Configure the device selector
    addAndMakeVisible (midiDeviceSelector);
    midiDeviceSelector.setTextWhenNothingSelected ("No MIDI Outputs");
    midiDeviceSelector.addListener (this);
    
    // Configure the refresh button
    addAndMakeVisible (refreshButton);
    refreshButton.setButtonText ("Refresh MIDI");
    refreshButton.addListener (this);

    // Configure the clear button 
    addAndMakeVisible(clearAllButton);
    clearAllButton.setButtonText("Clear All");
    clearAllButton.addListener(this);
    
    // Configure the status label
    addAndMakeVisible (statusLabel);
    statusLabel.setText ("Connect your APC Key 25 and click 'Refresh MIDI'", 
                         juce::dontSendNotification);
    
    // Initialize pad color array
    padColors.resize (APCProtocol::TOTAL_PADS);
    
    // NEW: Check JUCE ALSA compilation
    std::cout << "\n=== JUCE Configuration Diagnostics ===" << std::endl;
    
    #if JUCE_ALSA
    std::cout << "✓ JUCE_ALSA is ENABLED at compile time" << std::endl;
    #else
    std::cout << "✗ JUCE_ALSA is DISABLED at compile time!" << std::endl;
    std::cout << "   This is why no MIDI devices are detected." << std::endl;
    #endif
    
    #if JUCE_JACK
    std::cout << "✓ JUCE_JACK is ENABLED" << std::endl;
    #else
    std::cout << "✗ JUCE_JACK is DISABLED" << std::endl;
    #endif
    
    std::cout << "===================================" << std::endl;
    
    // NEW: Run ALSA system diagnostics
    debugALSASystem();
    
    // Set the initial window size
    // =============== Metronome UI Initialization ===============
    
    // Metronome editor inside a viewport for scrolling
    metronomeEditor.updateSize();  // <-- ADD THIS LINE: Force initial size
    addAndMakeVisible(metronomeViewport);
    metronomeViewport.setViewedComponent(&metronomeEditor, true);
    metronomeViewport.setScrollBarsShown(true, true);
    metronomeEditor.setWantsKeyboardFocus(true);
    metronomeEditor.setMouseClickGrabsKeyboardFocus(true);
    
    // Load metronome button
    addAndMakeVisible(loadMetronomeButton);
    loadMetronomeButton.addListener(this);
    
    // Save metronome button
    addAndMakeVisible(saveMetronomeButton);
    saveMetronomeButton.addListener(this);

    // Export MIDI button
    addAndMakeVisible(exportMidiButton);
    exportMidiButton.setButtonText("Export 1 Bar MIDI");
    exportMidiButton.addListener(this);

    // Active colour button
    addAndMakeVisible(activeColorButton);
    activeColorButton.addListener(this);
    updateActiveColorButton();
    
    // Clear pattern button
    addAndMakeVisible(clearMetronomeButton);
    clearMetronomeButton.addListener(this);
    
    // Time signature selector
    addAndMakeVisible(timeSigComboBox);
    timeSigComboBox.addListener(this);
    timeSigComboBox.addItem("4/4", 1);
    timeSigComboBox.addItem("3/4", 2);
    timeSigComboBox.addItem("6/8", 3);
    timeSigComboBox.addItem("2/4", 4);
    timeSigComboBox.setSelectedId(1); // Default to 4/4

    timeSigComboBox.setSelectedId(1); // Default to 4/4

    // Steps per beat selector
    addAndMakeVisible(stepsPerBeatComboBox);          // ← ADD THIS LINE
    stepsPerBeatComboBox.addListener(this);           // ← ADD THIS LINE
    stepsPerBeatComboBox.addItem("1 step/beat", 1);     // Steps_1 = Quarter notes
    stepsPerBeatComboBox.addItem("2 steps/beat", 2);    // Steps_2 = Eighth notes
    stepsPerBeatComboBox.addItem("3 steps/beat", 3);    // Steps_3 = Triplet eighths
    stepsPerBeatComboBox.addItem("4 steps/beat", 4);    // Steps_4 = Sixteenth notes
    stepsPerBeatComboBox.setSelectedId(1); // Default to 1 step/beat (quarter notes)

    // Set initial time signature in editor
    metronomeEditor.setTimeSignature(4, 4);

    setSize (1000, 600);

    // Metronome rows selector (0-5 rows for metronome, rest for general pads)
    addAndMakeVisible(metronomeRowsComboBox);
    metronomeRowsComboBox.addListener(this);
    metronomeRowsComboBox.addItem("0 rows (all general)", 1);
    metronomeRowsComboBox.addItem("1 row", 2);
    metronomeRowsComboBox.addItem("2 rows", 3);  // Default
    metronomeRowsComboBox.addItem("3 rows", 4);
    metronomeRowsComboBox.addItem("4 rows", 5);
    metronomeRowsComboBox.addItem("5 rows (all metronome)", 6);
    metronomeRowsComboBox.setSelectedId(3); // Default to 2 rows
    
    // Row allocation
    juce::ComboBox metronomeRowsComboBox;
    int metronomeRows = 2;  // Default: 2 rows for metronome    
    
 // =============== Playback Controls Initialization ===============
    
    // Create metronome player (will be initialized after midiOutput exists)
    metronomePlayer = nullptr;
    
    // Play button
    addAndMakeVisible(playButton);
    playButton.setButtonText("Play");
    playButton.addListener(this);
    playButton.setColour(juce::TextButton::buttonColourId, juce::Colours::green);
    
    // Stop button
    addAndMakeVisible(stopButton);
    stopButton.setButtonText("Stop");
    stopButton.addListener(this);
    stopButton.setColour(juce::TextButton::buttonColourId, juce::Colours::red);
    
    // Tempo slider (40-240 BPM)
    addAndMakeVisible(tempoSlider);
    tempoSlider.setRange(40.0, 240.0, 1.0);
    tempoSlider.setValue(120.0);
    tempoSlider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 60, 24);
    tempoSlider.addListener(this);
    
    // Tempo label
    addAndMakeVisible(tempoLabel);
    tempoLabel.setText("Tempo (BPM):", juce::dontSendNotification);

    
    // Playback status
    addAndMakeVisible(playbackStatusLabel);
    playbackStatusLabel.setText("Stopped", juce::dontSendNotification);
    
    // Bar/Step display
    addAndMakeVisible(barStepLabel);
    barStepLabel.setText("Bar: 0, Step: 0", juce::dontSendNotification);
    
    // ... rest of constructor ...
    
    setSize(1000, 700);  // Increased height for new controls
    
        // Enable keyboard focus for this component
    setWantsKeyboardFocus(true);
    setFocusContainerType(juce::Component::FocusContainerType::keyboardFocusContainer);
    
    // Also ensure metronome editor can receive focus
    metronomeEditor.setWantsKeyboardFocus(true);
    
}

MainComponent::~MainComponent()
{
    // Stop playback before cleanup
    if (metronomePlayer) {
        metronomePlayer->stop();
    }
    
    // Clean up listeners
    refreshButton.removeListener (this);
    testButton.removeListener (this);
    midiDeviceSelector.removeListener (this);
    clearAllButton.removeListener (this);
    
    // Playback controls
    playButton.removeListener (this);
    stopButton.removeListener (this);
    tempoSlider.removeListener (this);
    
    // Metronome controls
    loadMetronomeButton.removeListener (this);
    saveMetronomeButton.removeListener (this);
    clearMetronomeButton.removeListener (this);
    timeSigComboBox.removeListener (this);
    stepsPerBeatComboBox.removeListener(this);

    activeColorButton.removeListener(this);
}

void MainComponent::debugALSASystem()
{
    std::cout << "\n=== ALSA System Diagnostics ===" << std::endl;
    
    // 1. Check if we can load ALSA library
    void* alsaLib = dlopen("libasound.so.2", RTLD_LAZY);
    if (alsaLib) {
        std::cout << "✓ ALSA library (libasound.so.2) is loadable" << std::endl;
        dlclose(alsaLib);
    } else {
        std::cout << "✗ Cannot load ALSA library: " << dlerror() << std::endl;
    }
    
    // 2. Check /dev/snd directory
    std::cout << "\nChecking /dev/snd MIDI devices:" << std::endl;
    system("ls -la /dev/snd/ | grep -E 'midi|seq'");
    
    // 3. Run aconnect to verify device exists
    std::cout << "\nRunning aconnect -l:" << std::endl;
    system("aconnect -l 2>/dev/null | head -20");
    
    // 4. Check user permissions
    std::cout << "\nUser/group info:" << std::endl;
    system("id");
    system("groups | grep -o audio");
    
    std::cout << "===================================" << std::endl;
}

void MainComponent::paint (juce::Graphics& g)
{
    // Fill background
    g.fillAll (juce::Colour (0xff1e1e1e));
    
}

void MainComponent::resized()
{
    auto area = getLocalBounds().reduced(10);

    auto topArea = area.removeFromTop(40);
    midiDeviceSelector.setBounds(topArea.removeFromLeft(300).reduced(2));
    refreshButton.setBounds(topArea.removeFromLeft(100).reduced(2));
    testButton.setBounds(topArea.removeFromLeft(100).reduced(2));
    clearAllButton.setBounds(topArea.removeFromLeft(100).reduced(2));

    area.removeFromTop(10);
    statusLabel.setBounds(area.removeFromTop(24).reduced(2));

// =============== Playback Controls Area ===============
auto playbackArea = area.removeFromTop(50);
playbackArea = playbackArea.reduced(5);

int buttonWidth = 80;

// Play/Stop buttons
playButton.setBounds(playbackArea.removeFromLeft(buttonWidth).reduced(2));
stopButton.setBounds(playbackArea.removeFromLeft(buttonWidth).reduced(2));

playbackArea.removeFromLeft(10);  // Spacer

// Tempo label (positioned BEFORE slider)
int labelWidth = 80;
tempoLabel.setBounds(playbackArea.removeFromLeft(labelWidth).reduced(2));

// Tempo slider (after label)
int sliderWidth = 200;
tempoSlider.setBounds(playbackArea.removeFromLeft(sliderWidth).reduced(2));

playbackArea.removeFromLeft(10);  // Spacer

    // =============== Metronome UI Layout ===============
    // Keep bottom 50px for future use
    auto metronomeArea = area.withTrimmedBottom(50);
    int controlWidth = 140;  // Space for right-side controls + margins
    int viewportWidth = metronomeArea.getWidth() - controlWidth;
    viewportWidth = juce::jmax(500, viewportWidth);  // Don't go below 500px

    metronomeViewport.setBounds(metronomeArea.removeFromLeft(viewportWidth).reduced(5));
    
    // Metronome controls on the right
    auto controlArea = metronomeArea.reduced(5);
    int buttonHeight = 30;
    int yPos = controlArea.getY();
    
    loadMetronomeButton.setBounds(controlArea.getX(), yPos, 120, buttonHeight);
    yPos += buttonHeight + 5;
    
    saveMetronomeButton.setBounds(controlArea.getX(), yPos, 120, buttonHeight);
    yPos += buttonHeight + 5;
    
    clearMetronomeButton.setBounds(controlArea.getX(), yPos, 120, buttonHeight);
    yPos += buttonHeight + 10;
    
    timeSigComboBox.setBounds(controlArea.getX(), yPos, 120, buttonHeight);
    yPos += buttonHeight + 5;
    
    stepsPerBeatComboBox.setBounds(controlArea.getX(), yPos, 120, buttonHeight);
    // After stepsPerBeatComboBox positioning:
    yPos += buttonHeight + 10;  // Extra spacing
    // Export MIDI button
    exportMidiButton.setBounds(controlArea.getX(), yPos, 120, buttonHeight);
    yPos += buttonHeight + 5;  // Move down for next control
    
    // Metronome rows selector
    metronomeRowsComboBox.setBounds(controlArea.getX(), yPos, 120, buttonHeight);
    yPos += buttonHeight + 5;
    
    // Active colour button
    activeColorButton.setBounds(controlArea.getX(), yPos, 120, buttonHeight);
    yPos += buttonHeight + 5;
}


void MainComponent::buttonClicked (juce::Button* button)
{
    if (button == &refreshButton)
    {
        refreshMIDIDevices();
    }
    else if (button == &testButton)
    {
        sendTestMessage();
    }
    else if (button == &clearAllButton)
    {
        clearAllLEDs();
    }

    else if (button == &playButton) {
        if (metronomePlayer && metronomePlayer->isPlaying()) {
            stopPlayback();
        } else {
            startPlayback();
        }
    }
    else if (button == &stopButton) {
        stopPlayback();
    }

    // Metronome button handlers
    else if (button == &loadMetronomeButton)
    {
        loadMetronomeFile();
    }
    else if (button == &saveMetronomeButton)
    {
        saveMetronomeFile();
    }
    else if (button == &clearMetronomeButton)
    {
        metronomeEditor.clearPattern();
    }
    else if (button == &exportMidiButton)
{
    exportMidiFile();
}
    else if (button == &activeColorButton)
{
    // Cycle through colours: RED → ORANGE → GREEN → YELLOW → BLUE → RED
    uint8_t current = metronomeEditor.getActiveColor();
    uint8_t next;
    switch (current) {
        case 5:  next = 9;  break;   // RED → ORANGE
        case 9:  next = 21; break;   // ORANGE → GREEN
        case 21: next = 13; break;   // GREEN → YELLOW
        case 13: next = 45; break;   // YELLOW → BLUE
        case 45: next = 5;  break;   // BLUE → RED
        default: next = 5;  break;
    }
    metronomeEditor.setActiveColor(next);
    updateActiveColorButton();
}
}

void MainComponent::refreshMIDIDevices()
{
    midiDeviceSelector.clear();
    
    std::cout << "\n=== Refreshing MIDI Devices ===" << std::endl;
    
    auto devices = juce::MidiOutput::getAvailableDevices();
    std::cout << "Found " << devices.size() << " device(s)" << std::endl;
    
    if (devices.isEmpty()) {
        statusLabel.setText("No MIDI devices found", juce::dontSendNotification);
        std::cout << "No devices detected" << std::endl;
        return;
    }
    
    int itemId = 1;
    int autoSelectId = -1;
    
    for (const auto& device : devices) {
        midiDeviceSelector.addItem(device.name, itemId);
        std::cout << "  [" << itemId << "] " << device.name 
                  << " (ID: " << device.identifier << ")" << std::endl;
        
    // Auto-select the APC control port (contains "APC" and ends with " C")
    if (device.name.contains("APC") && device.name.endsWith(" C")) {
    autoSelectId = itemId;
    std::cout << "    ^ Auto-selecting (APC control port)" << std::endl;
    break;  // Stop after finding the first control port
}
        
        itemId++;
    }
    
    if (autoSelectId > 0) {
        midiDeviceSelector.setSelectedId(autoSelectId);
        std::cout << "Auto-selected ID: " << autoSelectId << std::endl;
        // The comboBoxChanged event will trigger connectToSelectedDevice()
    } else if (midiDeviceSelector.getNumItems() > 0) {
        // Select first item if no APC found
        midiDeviceSelector.setSelectedId(1);
    }
    
    statusLabel.setText("Found " + juce::String(devices.size()) + 
                       " device(s)" + (autoSelectId > 0 ? " - APC auto-selected!" : ""), 
                       juce::dontSendNotification);
    std::cout << "=============================" << std::endl;
}

void MainComponent::connectToSelectedDevice()
{
    std::cout << "=== connectToSelectedDevice() CALLED ===" << std::endl;

    std::cout << "DEBUG: connectToSelectedDevice() ENTERED" << std::endl;

    if (midiOutput) {
        midiOutput = nullptr; // Close previous
    }
    
    auto selectedId = midiDeviceSelector.getSelectedId();
    if (selectedId == 0) return;
    
    std::cout << "\n=== Connecting to Selected Device ===" << std::endl;
    
    // Get all devices to find the selected one
    auto devices = juce::MidiOutput::getAvailableDevices();
    
    if (selectedId > 0 && selectedId <= devices.size()) {
        auto selectedDevice = devices[selectedId - 1]; // IDs start at 1
        
        std::cout << "Selected: " << selectedDevice.name << std::endl;
        std::cout << "Identifier: " << selectedDevice.identifier << std::endl;
        
        try {
            // Use JUCE's identifier
            midiOutput = juce::MidiOutput::openDevice(selectedDevice.identifier);
            
            if (midiOutput) {
                std::cout << "✓ SUCCESS: Connected to " << selectedDevice.name << std::endl;
                metronomeEditor.setMidiOutput(midiOutput.get());
                statusLabel.setText("Connected: " + selectedDevice.name, 
                                   juce::dontSendNotification);
                

                
                // Update visual
                padColors.set(0, juce::Colours::red);
                repaint();
            } else {
                std::cout << "✗ FAILED: Could not open " << selectedDevice.name << std::endl;
                statusLabel.setText("Failed to connect", juce::dontSendNotification);
            }
        } catch (const std::exception& e) {
            std::cout << "EXCEPTION: " << e.what() << std::endl;
            statusLabel.setText("Error: " + juce::String(e.what()), 
                               juce::dontSendNotification);
        }
    } else {
        std::cout << "Invalid selection ID: " << selectedId << std::endl;
        statusLabel.setText("Invalid device selection", juce::dontSendNotification);
    }
}
void MainComponent::sendTestMessage()
{
    // This now lights EVERYTHING: 40 pads + 16 UI buttons
    lightAllButtons();
}
void MainComponent::lightAllButtons()
{
    if (!midiOutput) {
        statusLabel.setText("Not connected!", juce::dontSendNotification);
        return;
    }

    std::cout << "[TEST] Random colors on all 40 pads + UI buttons..." << std::endl;

    // --- PART 1: Random colors for 40 RGB PAD LEDs ---
    juce::Random random;
    
    for (int row = 0; row < APCProtocol::NUM_PAD_ROWS; ++row)
    {
        for (int col = 0; col < APCProtocol::NUM_PAD_COLS; ++col)
        {
            uint8_t noteNumber = APCProtocol::PAD_NOTE_NUMBERS[row][col];
            
            // Random velocity (color) from valid range
            // Skip 0 (off), 1-3 (grays), focus on vibrant colors 4-127
            uint8_t randomColor = static_cast<uint8_t>(random.nextInt({4, 127}));
            
            // Channel 7 (0x96) = Solid, 100% brightness
            juce::MidiMessage padMsg = juce::MidiMessage::noteOn(7, noteNumber, randomColor);
            midiOutput->sendMessageNow(padMsg);
            
            // Update visual display (approximate color for UI)
            int padIndex = row * APCProtocol::NUM_PAD_COLS + col;
            padColors.set(padIndex, velocityToColor(randomColor));
        }
    }

    // --- PART 2: Light up UI buttons ---
    const uint8_t uiButtons[] = {
        UIButtonNotes::TRACK_1, UIButtonNotes::TRACK_2, UIButtonNotes::TRACK_3, UIButtonNotes::TRACK_4,
        UIButtonNotes::TRACK_5, UIButtonNotes::TRACK_6, UIButtonNotes::TRACK_7, UIButtonNotes::TRACK_8,
        UIButtonNotes::SCENE_1, UIButtonNotes::SCENE_2, UIButtonNotes::SCENE_3,
        UIButtonNotes::SCENE_4, UIButtonNotes::SCENE_5
    };

    for (uint8_t buttonNote : uiButtons)
    {
        juce::MidiMessage buttonMsg = juce::MidiMessage::noteOn(1, buttonNote, (juce::uint8)SingleLED::LED_ON);
        midiOutput->sendMessageNow(buttonMsg);
    }

    // Update UI
    repaint();
    statusLabel.setText("Test: Random colors on all pads", juce::dontSendNotification);
    std::cout << "[OK] Random colors sent." << std::endl;
}

void MainComponent::stopPlayback()
{
    if (metronomePlayer && metronomePlayer->isPlaying()) {
        metronomePlayer->stop();
        playbackStatusLabel.setText("Stopped", juce::dontSendNotification);
        playButton.setButtonText("Play");
        updatePlaybackDisplay(0, 0);
        statusLabel.setText("Playback stopped", juce::dontSendNotification);
    }
}

void MainComponent::updatePlaybackDisplay(int bar, int step)
{
    // Update display on UI thread
    juce::MessageManager::callAsync([this, bar, step]() {
        barStepLabel.setText("Bar: " + juce::String(bar) + 
                            ", Step: " + juce::String(step), 
                            juce::dontSendNotification);
    });
}

// =============== Metronome Handler Methods ===============
void MainComponent::comboBoxChanged(juce::ComboBox* comboBox)
{
    if (comboBox == &midiDeviceSelector)
    {
        connectToSelectedDevice();
        return;
    }
    else if (comboBox == &timeSigComboBox)
    {
        updateTimeSignature();
    }
    else if (comboBox == &stepsPerBeatComboBox)
    {
        updateStepsPerBeat();
    }
    else if (comboBox == &metronomeRowsComboBox)
    {
        int selectedId = metronomeRowsComboBox.getSelectedId();
        metronomeRows = selectedId - 1;
        metronomeEditor.setMetronomeRows(metronomeRows);
        DBG("Metronome rows set to: " << metronomeRows);
    }
}

void MainComponent::saveMetronomeFile()
{
    fileChooser = std::make_unique<juce::FileChooser>(
        "Save Metronome Pattern",
        juce::File::getSpecialLocation(juce::File::userHomeDirectory),
        "*.apcmetro",
        true
    );
    
    fileChooser->launchAsync(juce::FileBrowserComponent::saveMode,
                            [this](const juce::FileChooser& chooser)
    {
        auto result = chooser.getResult();
        if (result.getFullPathName().isNotEmpty())
        {
            // Ensure .apcmetro extension
            juce::File fileToSave = result;
            if (!fileToSave.hasFileExtension(".apcmetro")) {
                fileToSave = fileToSave.withFileExtension(".apcmetro");
            }
            
            auto pattern = metronomeEditor.getCurrentPattern();
            pattern.name = fileToSave.getFileNameWithoutExtension();
            juce::MemoryBlock data = pattern.toBinaryData();
            
            if (fileToSave.replaceWithData(data.getData(), data.getSize())) {
                statusLabel.setText("Saved: " + fileToSave.getFileName(), 
                                   juce::dontSendNotification);
                std::cout << "Saved metronome file: " << fileToSave.getFullPathName() 
                          << " (" << data.getSize() << " bytes)" << std::endl;
            } else {
                statusLabel.setText("Save failed!", juce::dontSendNotification);
            }
        }
    });
}

void MainComponent::updateUIFromPattern(const MetronomePattern& pattern)
{
    // Update time signature combo
    if (pattern.numerator == 4 && pattern.denominator == 4)
        timeSigComboBox.setSelectedId(1);
    else if (pattern.numerator == 3 && pattern.denominator == 4)
        timeSigComboBox.setSelectedId(2);
    else if (pattern.numerator == 6 && pattern.denominator == 8)
        timeSigComboBox.setSelectedId(3);
    else if (pattern.numerator == 2 && pattern.denominator == 4)
        timeSigComboBox.setSelectedId(4);
    
    // Update steps per beat combo
    stepsPerBeatComboBox.setSelectedId(static_cast<int>(pattern.stepsPerBeat));
    
    // Trigger updates
    updateTimeSignature();
    updateStepsPerBeat();
}


void MainComponent::loadMetronomeFile()
{
    fileChooser = std::make_unique<juce::FileChooser>(
        "Load Metronome Pattern",
        juce::File::getSpecialLocation(juce::File::userHomeDirectory),
        "*.apcmetro",
        true
    );

    fileChooser->launchAsync(juce::FileBrowserComponent::openMode,
        [this](const juce::FileChooser& chooser)
    {
        auto result = chooser.getResult();
        if (result.getFullPathName().isNotEmpty())
        {
            juce::MemoryBlock data;
            if (result.loadFileAsData(data))
            {
                MetronomePattern pattern;
                if (pattern.fromBinaryData(data))
                {
                    metronomeEditor.loadPattern(pattern);
                    statusLabel.setText("Loaded: " + result.getFileName(),
                                       juce::dontSendNotification);
                    std::cout << "Loaded metronome file: " << result.getFullPathName() 
                              << " (" << data.getSize() << " bytes)" << std::endl;
                    
                    // Update UI to match loaded pattern
                    updateUIFromPattern(pattern);
                }
                else
                {
                    statusLabel.setText("Invalid file format!", juce::dontSendNotification);
                }
            }
            else
            {
                statusLabel.setText("Could not read file!", juce::dontSendNotification);
            }
        }
    });
}



void MainComponent::updateTimeSignature()
{
    int selectedId = timeSigComboBox.getSelectedId();
    
    switch (selectedId)
    {
        case 1: // 4/4
            metronomeEditor.setTimeSignature(4, 4);
            break;
        case 2: // 3/4
            metronomeEditor.setTimeSignature(3, 4);
            break;
        case 3: // 6/8
            metronomeEditor.setTimeSignature(6, 8);
            break;
        case 4: // 2/4
            metronomeEditor.setTimeSignature(2, 4);
            break;
        default:
            metronomeEditor.setTimeSignature(4, 4);
            break;
    }
    
    std::cout << "Time signature changed to selection ID: " << selectedId << std::endl;
}

// Update the existing comboBoxChanged method to handle timeSigComboBox

// =============== Note Duration Handler ===============

void MainComponent::updateStepsPerBeat()  // Renamed from updateNoteDuration
{
    int selectedId = stepsPerBeatComboBox.getSelectedId();
    StepsPerBeat steps = Steps_1;  // Default to quarter notes
    
    switch (selectedId) {
        case 1: steps = Steps_1; break;   // Quarter notes
        case 2: steps = Steps_2; break;   // Eighth notes
        case 3: steps = Steps_3; break;   // Triplet eighths
        case 4: steps = Steps_4; break;   // Sixteenth notes
        default: steps = Steps_1; break;
    }
    
    // Update the editor
    metronomeEditor.setStepsPerBeat(steps);
    
    std::cout << "[Main] Steps per beat changed (ID: " << selectedId << " = " << static_cast<int>(steps) << " steps/beat)" << std::endl;
}

void MainComponent::sliderValueChanged(juce::Slider* slider)
{
    if (slider == &tempoSlider) {
        double tempo = tempoSlider.getValue();
        if (metronomePlayer) {
            metronomePlayer->setTempo(tempo);
        }
        statusLabel.setText("Tempo: " + juce::String(tempo, 0) + " BPM", 
                           juce::dontSendNotification);
    }
}

void MainComponent::updateActiveColorButton()
{
    uint8_t vel = metronomeEditor.getActiveColor();
    juce::String name;
    juce::Colour col;
    switch (vel) {
        case 5:  name = "Colour: Red";    col = juce::Colours::red;    break;
        case 9:  name = "Colour: Orange"; col = juce::Colour(255, 165, 0); break;
        case 13: name = "Colour: Yellow"; col = juce::Colours::yellow;  break;
        case 21: name = "Colour: Green";  col = juce::Colours::green;   break;
        case 45: name = "Colour: Blue";   col = juce::Colours::blue;    break;
        default: name = "Colour: Red";    col = juce::Colours::red;     break;
    }
    activeColorButton.setButtonText(name);
    activeColorButton.setColour(juce::TextButton::buttonColourId, col);
}

juce::Colour MainComponent::velocityToColor(uint8_t velocity)
{
    // Simple approximation - maps common velocity values to colors
    if (velocity == APCProtocol::COLOR_RED) return juce::Colours::red;
    if (velocity == APCProtocol::COLOR_ORANGE) return juce::Colour::fromRGB(255, 165, 0);
    if (velocity == APCProtocol::COLOR_YELLOW) return juce::Colours::yellow;
    if (velocity == APCProtocol::COLOR_GREEN) return juce::Colours::green;
    if (velocity == APCProtocol::COLOR_BLUE) return juce::Colours::blue;
    if (velocity == APCProtocol::COLOR_WHITE) return juce::Colours::white;
    
    // Default to a hue based on velocity
    float hue = static_cast<float>(velocity) / 127.0f;
    return juce::Colour::fromHSV(hue, 0.8f, 0.9f, 1.0f);
}


void MainComponent::clearAllLEDs()
{
    std::cout << "\n=== Clearing ALL LEDs (Pads + UI) ===" << std::endl;

    if (!midiOutput) {
        statusLabel.setText("Not connected!", juce::dontSendNotification);
        return;
    }
    
    // PART 1: Clear all 40 pads using Channel 1, Velocity 1 (OFF command per Reaper)
    for (int row = 0; row < APCProtocol::NUM_PAD_ROWS; row++) {
        for (int col = 0; col < APCProtocol::NUM_PAD_COLS; col++) {
            uint8_t noteNumber = APCProtocol::PAD_NOTE_NUMBERS[4 - row][col]; // Flipped!
            // Channel 1, Velocity 1 for OFF (matches Reaper's OFF events)
            juce::MidiMessage msg = juce::MidiMessage::noteOn(1, noteNumber, (juce::uint8)1);
            midiOutput->sendMessageNow(msg);
            
            // Debug
            std::cout << "[CLEAR] APC note: 0x" << std::hex << (int)noteNumber 
                      << " (ch=1, vel=1)" << std::dec << std::endl;
        }
    }
    
    // PART 2: Clear all UI buttons (already uses Channel 1, Velocity 0 - keep as is)
    const uint8_t uiButtons[] = {
        UIButtonNotes::TRACK_1, UIButtonNotes::TRACK_2, UIButtonNotes::TRACK_3, UIButtonNotes::TRACK_4,
        UIButtonNotes::TRACK_5, UIButtonNotes::TRACK_6, UIButtonNotes::TRACK_7, UIButtonNotes::TRACK_8,
        UIButtonNotes::SCENE_1, UIButtonNotes::SCENE_2, UIButtonNotes::SCENE_3,
        UIButtonNotes::SCENE_4, UIButtonNotes::SCENE_5
    };
    
    for (uint8_t buttonNote : uiButtons) {
        juce::MidiMessage buttonMsg = juce::MidiMessage::noteOn(1, buttonNote, (juce::uint8)0x00);
        midiOutput->sendMessageNow(buttonMsg);
    }
    
    // Clear visual display
    for (int i = 0; i < padColors.size(); i++) {
        padColors.set(i, juce::Colours::black);
    }
    repaint();
    
    statusLabel.setText("All LEDs cleared (40 pads + 13 UI)", juce::dontSendNotification);
    std::cout << "Cleared 40 pads + 13 UI buttons" << std::endl;
}




void MainComponent::startPlayback()
{
    if (!midiOutput) {
        statusLabel.setText("Not connected!", juce::dontSendNotification);
        return;
    }
    
    // Initialize player if needed
    if (!metronomePlayer) {
        metronomePlayer = std::make_unique<MetronomePlayer>(midiOutput.get());
        
        // Set up beat callback for UI updates
        metronomePlayer->onBeatCallback = [this](int bar, int step) {
            updatePlaybackDisplay(bar, step);
        };
    }
    
    // Get pattern from editor
    MetronomePattern pattern = metronomeEditor.getCurrentPattern();
    if (pattern.beatScenes.isEmpty()) {
        statusLabel.setText("No pattern to play!", juce::dontSendNotification);
        return;
    }
    
    metronomePlayer->setPattern(pattern);
    
    // Set tempo from slider
    double tempo = tempoSlider.getValue();
    metronomePlayer->setTempo(tempo);
    
    // Start playback
    metronomePlayer->play();
    
    playbackStatusLabel.setText("Playing", juce::dontSendNotification);
    playButton.setButtonText("Pause");
    statusLabel.setText("Playing at " + juce::String(tempo, 0) + " BPM", 
                       juce::dontSendNotification);
}

void MainComponent::exportMidiFile()
{
    fileChooser = std::make_unique<juce::FileChooser>(
        "Export MIDI File (1 Bar)",
        juce::File::getSpecialLocation(juce::File::userHomeDirectory),
        "*.mid",
        true
    );
    
    fileChooser->launchAsync(juce::FileBrowserComponent::saveMode,
        [this](const juce::FileChooser& chooser)
    {
        auto result = chooser.getResult();
        if (result.getFullPathName().isNotEmpty())
        {
            // Ensure .mid extension
            juce::File fileToSave = result;
            if (!fileToSave.hasFileExtension(".mid")) {
                fileToSave = fileToSave.withFileExtension(".mid");
            }
            
            // Get pattern and convert to MIDI
            auto pattern = metronomeEditor.getCurrentPattern();
            juce::MidiFile midiFile = pattern.toMidiFile(120.0); // Default 120 BPM
            
            // Write to file
            juce::FileOutputStream output(fileToSave);
            if (output.openedOk()) {
                midiFile.writeTo(output);
                statusLabel.setText("Exported: " + fileToSave.getFileName(),
                                   juce::dontSendNotification);
                std::cout << "Exported MIDI file: " << fileToSave.getFullPathName() << std::endl;
            } else {
                statusLabel.setText("Export failed!", juce::dontSendNotification);
            }
        }
    });
}

bool MainComponent::keyPressed(const juce::KeyPress& key)
{
    std::cout << "[KEY Main] " << key.getTextDescription() 
              << ", Ctrl: " << (key.getModifiers().isCtrlDown() ? "Y" : "N")
              << ", KeyCode: " << key.getKeyCode()
              << " (forwarding to editor)" << std::endl;
    
    // The editor handles its own shortcuts when it has focus
    // We return false to let the event bubble
    return false;
}