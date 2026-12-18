#pragma once
#include <JuceHeader.h>
#include "APCProtocol.h"
#include "DynamicBeatSceneEditor.h"
#include "MetronomePlayer.h"

// Forward declaration
class APCLEDController;

class MainComponent : public juce::Component,
                      public juce::Button::Listener,
                      public juce::ComboBox::Listener,
		      public juce::Slider::Listener 
{
public:
    MainComponent();
    ~MainComponent() override;
    void updateUIFromPattern(const MetronomePattern& pattern);
    // JUCE Component overrides
    void paint (juce::Graphics&) override;
    void resized() override;

    // Button listener
    void buttonClicked (juce::Button* button) override;

    // ComboBox listener
    void comboBoxChanged (juce::ComboBox* comboBox) override;
    void sliderValueChanged(juce::Slider* slider) override;
    void exportMidiFile();
    
    // Clipboard operations
    void copySelection();
    void pasteSelection(int targetBeat, int targetStep);
    void deleteSelection();
    void selectAllInCurrentBeatStep();
    
private:
    // =============== UI Components ===============
    juce::TextButton refreshButton;
    juce::TextButton testButton;
    juce::TextButton clearAllButton;
    juce::ComboBox midiDeviceSelector;
    juce::Label statusLabel;
    juce::TextButton exportMidiButton;
    // Active colour selector
    juce::TextButton activeColorButton;
    // =============== Metronome UI Components ===============
    DynamicBeatSceneEditor metronomeEditor;
    juce::TextButton loadMetronomeButton {"Load Metronome"};
    juce::TextButton saveMetronomeButton {"Save Metronome"};
    juce::TextButton clearMetronomeButton {"Clear Pattern"};
    juce::ComboBox timeSigComboBox;
    juce::ComboBox stepsPerBeatComboBox;  // Steps per beat selector (1-4)

    // =============== MIDI ===============
    std::unique_ptr<juce::MidiOutput> midiOutput;
    std::unique_ptr<APCLEDController> ledController;

    // =============== Helper Methods ===============
    void refreshMIDIDevices();
    void connectToSelectedDevice();
    void lightAllButtons();
    void sendTestMessage();
    void clearAllLEDs();
    void debugALSASystem();
    
    // Metronome handler methods
    void loadMetronomeFile();
    void saveMetronomeFile();
    void updateTimeSignature();
    void updateStepsPerBeat();  // Handle steps per beat changes
    void updateActiveColorButton();

    // =============== Playback Methods ===============
    void startPlayback();
    void stopPlayback();
    void updatePlaybackDisplay(int bar, int step);
    

    // =============== State ===============
    juce::Array<juce::Colour> padColors;
    std::unique_ptr<juce::FileChooser> fileChooser;

    // Metronome player
    std::unique_ptr<MetronomePlayer> metronomePlayer;
    
    // Playback controls
    juce::TextButton playButton;
    juce::TextButton stopButton;
    juce::Slider tempoSlider;
    juce::Label tempoLabel;
    
    // Playback state display
    juce::Label playbackStatusLabel;
    juce::Label barStepLabel;

    // NEW: Color helper
    juce::Colour velocityToColor(uint8_t velocity);

    juce::Viewport metronomeViewport;

    // Row allocation
    juce::ComboBox metronomeRowsComboBox;
    int metronomeRows = 2;  // Default: 2 rows for metronome
    
        // Keyboard handling
    bool keyPressed(const juce::KeyPress& key) override;
    bool keyStateChanged(bool isKeyDown) override { return false; } // Optional
    
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MainComponent)
};
