#include "MetronomePlayer.h"

MetronomePlayer::MetronomePlayer(juce::MidiOutput* midiOutputPtr)
    : midiOutput(midiOutputPtr)
{
    // Default pattern: 4/4, empty
    currentPattern.numerator = 4;
    currentPattern.denominator = 4;
    currentPattern.stepsPerBeat = Steps_1;  // Default to quarter notes
    currentPattern.name = "Empty";
    
    // Calculate initial timing
    setTempo(120.0);
}

void MetronomePlayer::setPattern(const MetronomePattern& pattern)
{
    stop();
    currentPattern = pattern;
    setTempo(bpm); // Recalculate timing
    currentBar = 0;
    currentStep = 0;
}

void MetronomePlayer::clearPattern()
{
    stop();
    currentPattern.beatScenes.clear();
    currentBar = 0;
    currentStep = 0;
}

void MetronomePlayer::play()
{
    if (playing || currentPattern.beatScenes.isEmpty()) return;
    
    playing = true;
    lastBeatTime = juce::Time::getMillisecondCounter();
    
    // Start timer based on note duration
    int intervalMs = static_cast<int>(msPerStep);
    startTimer(intervalMs);
    
    // Send first beat immediately
    if (currentStep < currentPattern.beatScenes.size()) {
        sendBeatScene(currentPattern.beatScenes[currentStep]);
    }
}

void MetronomePlayer::stop()
{
    if (!playing) return;
    
    stopTimer();
    playing = false;
    
    // Turn off ALL 40 metronome LEDs (not just top row)
    if (midiOutput) {
        for (int row = 0; row < APCProtocol::NUM_PAD_ROWS; row++) {
            for (int col = 0; col < APCProtocol::NUM_PAD_COLS; col++) {
                uint8_t noteNumber = APCProtocol::PAD_NOTE_NUMBERS[4 - row][col];
                // Use Channel 1, Velocity 1 for OFF (per Reaper)
                juce::MidiMessage msg = juce::MidiMessage::noteOn(1, noteNumber, (juce::uint8)1);
                midiOutput->sendMessageNow(msg);
            }
        }
    }
    
    currentBar = 0;
    currentStep = 0;
}

void MetronomePlayer::togglePlayPause()
{
    if (playing) stop();
    else play();
}

void MetronomePlayer::setTempo(double newBpm)
{
    bpm = juce::jlimit(40.0, 240.0, newBpm);
    
    // Calculate ms per scene based on steps per beat
    double msPerBeat = 60000.0 / bpm;
    msPerStep = msPerBeat / currentPattern.stepsPerBeat;
    
    if (playing) {
        stopTimer();
        startTimer(static_cast<int>(msPerStep));
    }
}

double MetronomePlayer::getTempo() const
{
    return bpm;
}

bool MetronomePlayer::isPlaying() const
{
    return playing;
}

int MetronomePlayer::getCurrentBar() const
{
    return currentBar;
}

int MetronomePlayer::getCurrentStep() const
{
    return currentStep;
}

void MetronomePlayer::timerCallback()
{
    advancePlayback();
}

void MetronomePlayer::advancePlayback()
{
    if (!playing || currentPattern.beatScenes.isEmpty()) return;
    
    // Move to next step
    currentStep++;

    // Check if we've completed a bar
    int stepsPerBar = currentPattern.numerator * 
                  static_cast<int>(currentPattern.stepsPerBeat);
    if (currentStep >= stepsPerBar) {
        currentStep = 0;
        currentBar++;
    }
    
    // Loop if we have pattern data
    int patternIndex = currentStep % currentPattern.beatScenes.size();
    
    // Send the beat scene
    sendBeatScene(currentPattern.beatScenes[patternIndex]);
    
    // Notify UI
    if (onBeatCallback) {
        onBeatCallback(currentBar, currentStep);
    }
}

void MetronomePlayer::sendBeatScene(const BeatScene& scene)
{
    if (!midiOutput) return;

    // Clear ALL 40 pads first - Send Note On with velocity 0 on CHANNEL 7
    for (int row = 0; row < APCProtocol::NUM_PAD_ROWS; row++) {
        for (int col = 0; col < APCProtocol::NUM_PAD_COLS; col++) {
            uint8_t noteNumber = APCProtocol::PAD_NOTE_NUMBERS[4 - row][col];  // INVERTED!
            // Note On with velocity 0 on CHANNEL 7
            juce::MidiMessage turnOffMsg = juce::MidiMessage::noteOn(7, noteNumber, (juce::uint8)0);
            midiOutput->sendMessageNow(turnOffMsg);
        }
    }

    // Light pads according to scene
    for (int padIndex = 0; padIndex < 40; padIndex++) {
        if (scene.padVelocities[padIndex] > 0) {
            int row = padIndex / 8;
            int col = padIndex % 8;
            uint8_t noteNumber = APCProtocol::PAD_NOTE_NUMBERS[4 - row][col];  // INVERTED!
            uint8_t velocity = scene.padVelocities[padIndex];
            
            // Note On on CHANNEL 7
            juce::MidiMessage noteOnMsg = juce::MidiMessage::noteOn(7, noteNumber, velocity);
            midiOutput->sendMessageNow(noteOnMsg);
        }
    }
}