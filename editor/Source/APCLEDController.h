#pragma once
#include <JuceHeader.h>
#include "APCProtocol.h"

class APCLEDController
{
public:
    APCLEDController() = default;
    ~APCLEDController() = default;
    
    // Set the MIDI output device to use
    void setMidiOutput (juce::MidiOutput* outputDevice);
    
    // Check if connected to a device
    bool isConnected() const;
    
    // Core function: Send a MIDI message to control a pad
    void sendPadMessage (int column, int row, 
                         uint8_t velocity, 
                         uint8_t behavior = APCProtocol::BEHAVIOR_100_PERCENT);
    
    // Turn a specific pad off
    void sendPadOff (int column, int row);
    
private:
    // Helper to send a raw 3-byte MIDI message
    void sendRawMessage (uint8_t byte1, uint8_t byte2, uint8_t byte3);
    
    juce::MidiOutput* midiOutput = nullptr;
};