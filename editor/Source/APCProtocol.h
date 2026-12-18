#pragma once
#include <cstdint>  // For uint8_t type
#include <JuceHeader.h>

// IMPORTANT: Play (0x5B) and Record (0x5D) buttons do NOT have
// controllable LEDs despite what the PDF suggests. or Testing shows
// they don't respond to any MIDI messages.

namespace APCProtocol
{
    // ==================== PAD MATRIX (5x8 grid) ====================
    constexpr int NUM_PAD_ROWS = 5;
    constexpr int NUM_PAD_COLS = 8;
    constexpr int TOTAL_PADS = NUM_PAD_ROWS * NUM_PAD_COLS;

    // Pad note numbers (hex values from the PDF)
    constexpr uint8_t PAD_NOTE_NUMBERS[NUM_PAD_ROWS][NUM_PAD_COLS] = {
        {0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07}, // Row 0 (bottom)
        {0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F}, // Row 1
        {0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17}, // Row 2
        {0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F}, // Row 3
        {0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27}  // Row 4 (top)
    };

    // ==================== LED BEHAVIOR CODES ====================
    // MIDI Channel (in status byte) determines behavior
    enum LEDBehavior : uint8_t
    {
        BEHAVIOR_OFF         = 0x80,  // Note Off message

        // Solid brightness levels (Channels 0-6)
        BEHAVIOR_10_PERCENT  = 0x90,
        BEHAVIOR_25_PERCENT  = 0x91,
        BEHAVIOR_50_PERCENT  = 0x92,
        BEHAVIOR_65_PERCENT  = 0x93,
        BEHAVIOR_75_PERCENT  = 0x94,
        BEHAVIOR_90_PERCENT  = 0x95,
        BEHAVIOR_100_PERCENT = 0x96, // Channel 6 -> 100% brightness

        // Pulsing behaviors (sync to clock)
        BEHAVIOR_PULSE_16TH  = 0x97,
        BEHAVIOR_PULSE_8TH   = 0x98,
        BEHAVIOR_PULSE_QUARTER = 0x99,
        BEHAVIOR_PULSE_HALF  = 0x9A,

        // Blinking behaviors
        BEHAVIOR_BLINK_24TH  = 0x9B,
        BEHAVIOR_BLINK_16TH  = 0x9C,
        BEHAVIOR_BLINK_8TH   = 0x9D,
        BEHAVIOR_BLINK_QUARTER = 0x9E,
        BEHAVIOR_BLINK_HALF  = 0x9F
    };

    // ==================== COMMON COLOR VELOCITIES ====================
    // From the PDF's velocity table (pages 4-5)
    enum ColorVelocity : uint8_t
    {
        COLOR_OFF   = 0,
        COLOR_RED   = 5,
        COLOR_ORANGE = 9,
        COLOR_YELLOW = 13,
        COLOR_GREEN = 21,
        COLOR_BLUE  = 45,
        COLOR_WHITE = 3
    };
}

// =============== UI BUTTON CONSTANTS (Single-Color LEDs) ===============
// Note numbers for the 20 control buttons (from PDF page 2)
namespace UIButtonNotes {
    constexpr uint8_t TRACK_1    = 0x40;
    constexpr uint8_t TRACK_2    = 0x41;
    constexpr uint8_t TRACK_3    = 0x42;
    constexpr uint8_t TRACK_4    = 0x43;
    constexpr uint8_t TRACK_5    = 0x44;
    constexpr uint8_t TRACK_6    = 0x45;
    constexpr uint8_t TRACK_7    = 0x46;
    constexpr uint8_t TRACK_8    = 0x47;
    constexpr uint8_t STOP_ALL   = 0x51;
    constexpr uint8_t SCENE_1    = 0x52;
    constexpr uint8_t SCENE_2    = 0x53;
    constexpr uint8_t SCENE_3    = 0x54;
    constexpr uint8_t SCENE_4    = 0x55;
    constexpr uint8_t SCENE_5    = 0x56;
    constexpr uint8_t PLAY       = 0x5B;
    constexpr uint8_t RECORD     = 0x5D;
    // Note: The PDF lists 16 specific buttons. The remaining 4 are likely
    // device control buttons (Bank Left/Right, etc.) which may not have LEDs.
}

// Single-LED command constants (from PDF page 6)
namespace SingleLED {
    constexpr uint8_t CMD_NOTE_ON = 0x90; // MIDI Channel 0 for single LEDs
    constexpr uint8_t LED_OFF     = 0x00;
    constexpr uint8_t LED_ON      = 0x01; // Any value 0x01-0x7F turns it on
    constexpr uint8_t LED_BLINK   = 0x02;
}

// ==================== METRONOME STRUCTURES ====================

struct BeatScene
{
    // Velocities for all possible pads (5 rows × 8 columns = 40 pads)
    // Index calculation: padIndex = row * 8 + col
    // where row 0 = bottom (row 0 in APC), row 4 = top (row 4 in APC)
    uint8_t padVelocities[40]{0};
    
    // Duration in steps (16th notes) - usually 4 for quarter note beats
    int durationSteps{4};
};

// ==================== NOTE DURATION ENUM ====================
enum StepsPerBeat : uint8_t {
    Steps_1 = 1,   // Quarter notes
    Steps_2 = 2,   // Eighth notes
    Steps_3 = 3,   // Triplet eighths  
    Steps_4 = 4    // Sixteenth notes
};

struct MetronomePattern {
    int numerator;           // Time signature numerator (e.g., 4 for 4/4)
    int denominator;         // Time signature denominator (e.g., 4 for 4/4)
    StepsPerBeat stepsPerBeat = Steps_1;  // Steps per beat
    juce::Array<BeatScene> beatScenes; // Flattened: index = (beat * stepsPerBeat) + step
    juce::String name;

    // Helper method to calculate total steps in a measure
    int getTotalSteps() const {
        return numerator * static_cast<int>(stepsPerBeat);
    }

    // Helper to get scene for specific beat and step
    BeatScene& getScene(int beat, int step) {
        return beatScenes.getReference(beat * static_cast<int>(stepsPerBeat) + step);
    }

    const BeatScene& getScene(int beat, int step) const {
        return beatScenes.getReference(beat * static_cast<int>(stepsPerBeat) + step);
    }
    
    // === SERIALIZATION METHODS ===
    
    // Convert to binary data
    juce::MemoryBlock toBinaryData() const {
        juce::MemoryBlock data;
        juce::MemoryOutputStream stream(data, false);
        
        // Header: "APCM" magic number + version
        stream.writeString("APCM");
        stream.writeInt(1);  // Version
        
        // Basic data
        stream.writeInt(numerator);
        stream.writeInt(denominator);
        stream.writeByte(static_cast<uint8_t>(stepsPerBeat));
        
        // Name
        stream.writeString(name);
        
        // Beat scenes
        stream.writeInt(beatScenes.size());
        for (const auto& scene : beatScenes) {
            // Write all 40 pad velocities
            stream.write(scene.padVelocities, sizeof(scene.padVelocities));
            stream.writeInt(scene.durationSteps);
        }
        
        return data;
    }
    
    // Load from binary data
    bool fromBinaryData(const juce::MemoryBlock& data) {
        juce::MemoryInputStream stream(data, false);
        
        // Check magic number
        if (stream.readString() != "APCM") return false;
        
        int version = stream.readInt();
        if (version != 1) return false;  // Only support version 1
        
        // Basic data
        numerator = stream.readInt();
        denominator = stream.readInt();
        stepsPerBeat = static_cast<StepsPerBeat>(stream.readByte());
        
        // Name
        name = stream.readString();
        
        // Beat scenes
        int numScenes = stream.readInt();
        beatScenes.clear();
        beatScenes.ensureStorageAllocated(numScenes);
        
        for (int i = 0; i < numScenes; i++) {
            BeatScene scene;
            stream.read(scene.padVelocities, sizeof(scene.padVelocities));
            scene.durationSteps = stream.readInt();
            beatScenes.add(scene);
        }
        
        return true;
    }
    
    // Convert to MIDI file (for export)
    juce::MidiFile toMidiFile(double bpm = 120.0) const {
        juce::MidiFile midiFile;
        juce::MidiMessageSequence track;
        
        // Set tempo
        int microsecondsPerQuarterNote = static_cast<int>(60000000.0 / bpm);
        track.addEvent(juce::MidiMessage::tempoMetaEvent(microsecondsPerQuarterNote));
        
        // Time signature
        track.addEvent(juce::MidiMessage::timeSignatureMetaEvent(numerator, denominator));
        
        // Calculate ticks per quarter note (standard: 960)
        const int ticksPerQuarterNote = 960;
        const double secondsPerTick = 60.0 / (bpm * ticksPerQuarterNote);
        
        // Add note events for each beat scene
        for (int sceneIndex = 0; sceneIndex < beatScenes.size(); sceneIndex++) {
            const auto& scene = beatScenes[sceneIndex];
            
            // Calculate time in ticks
            // Each scene is a STEP, not a BEAT
        double ticksPerStep = ticksPerQuarterNote / static_cast<double>(stepsPerBeat);
        int startTick = static_cast<int>(sceneIndex * ticksPerStep);
        
        // Note Off happens one STEP later, not one BEAT
        int endTick = startTick + static_cast<int>(ticksPerStep);
        
            for (int padIndex = 0; padIndex < 40; padIndex++) {
                if (scene.padVelocities[padIndex] > 0) {
                    int row = padIndex / 8;
                    int col = padIndex % 8;
                    uint8_t noteNumber = APCProtocol::PAD_NOTE_NUMBERS[4 - row][col];
                    uint8_t velocity = scene.padVelocities[padIndex];
                    
                    // Note On (Channel 7 for colors)
                    track.addEvent(juce::MidiMessage::noteOn(7, noteNumber, (juce::uint8)velocity),
                                  startTick);
                    
        // In toMidiFile() method, line 239:
        track.addEvent(juce::MidiMessage::noteOn(1, noteNumber, (juce::uint8)1),
              endTick);  // Not startTick + ticksPerQuarterNote
                }
            }
        }
        
        midiFile.addTrack(track);
        midiFile.setTicksPerQuarterNote(ticksPerQuarterNote);
        return midiFile;
    }
};


struct TimelineCue
{
    int bar{1};           // Bar number (1-indexed)
    int step{0};          // Step within bar (0-15 for 16th notes)
    int padX{0};          // Grid X position (0-7)
    int padY{0};          // Grid Y position (0-4)
    uint8_t color{21};    // Color velocity (default green)
    juce::String label;   // Optional text label
};

struct TimelineSequence
{
    MetronomePattern metronome;
    juce::Array<TimelineCue> cues;
    int loopStartBar{1};
    int loopEndBar{4};
    juce::String title{"Untitled Sequence"};
};