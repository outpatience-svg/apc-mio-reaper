#pragma once

#include <JuceHeader.h>
#include "APCProtocol.h"

class MetronomePlayer : public juce::Timer
{
public:
    MetronomePlayer(juce::MidiOutput* midiOutput);
    
    // Pattern control
    void setPattern(const MetronomePattern& pattern);
    void clearPattern();
    
    // Transport control
    void play();
    void stop();
    void togglePlayPause();
    
    // Tempo control (BPM)
    void setTempo(double bpm);
    double getTempo() const;
    
    // State
    bool isPlaying() const;
    int getCurrentBar() const;
    int getCurrentStep() const;
    
    // Callback for UI updates
    std::function<void(int bar, int step)> onBeatCallback;
    
private:
    void timerCallback() override;
    void sendBeatScene(const BeatScene& scene);
    void advancePlayback();
    
    juce::MidiOutput* midiOutput;
    MetronomePattern currentPattern;
    
    // Playback state
    bool playing = false;
    double bpm = 120.0;
    int currentBar = 0;
    int currentStep = 0;
    juce::int64 lastBeatTime = 0;
    
    // Timing
    double msPerBeat = 500.0; // 120 BPM = 500ms per beat
    double msPerStep = 125.0; // 1/16 note at 120 BPM
};
