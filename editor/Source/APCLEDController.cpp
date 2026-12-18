#include "APCLEDController.h"

void APCLEDController::setMidiOutput (juce::MidiOutput* outputDevice)
{
    midiOutput = outputDevice;
}

bool APCLEDController::isConnected() const
{
    return midiOutput != nullptr;
}

void APCLEDController::sendRawMessage (uint8_t byte1, uint8_t byte2, uint8_t byte3)
{
    if (midiOutput != nullptr)
    {
        juce::MidiMessage message = juce::MidiMessage::noteOn((byte1 & 0x0F) + 1, byte2, (juce::uint8)byte3);
        midiOutput->sendMessageNow(message);
    }
}

void APCLEDController::sendPadMessage (int column, int row, 
                                       uint8_t velocity, 
                                       uint8_t behavior)
{
    // Validate grid position
    if (column < 0 || column >= APCProtocol::NUM_PAD_COLS ||
        row < 0 || row >= APCProtocol::NUM_PAD_ROWS)
    {
        // Position is invalid, do nothing
        return;
    }
    
    uint8_t noteNumber = APCProtocol::PAD_NOTE_NUMBERS[row][column];
    sendRawMessage (behavior, noteNumber, velocity);
}

void APCLEDController::sendPadOff (int column, int row)
{
    // Send a note-off message (velocity is 0)
    sendPadMessage (column, row, 0, APCProtocol::BEHAVIOR_OFF);
}