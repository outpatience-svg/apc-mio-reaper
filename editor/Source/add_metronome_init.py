import sys

# Read the file
with open('MainComponent.cpp', 'r') as f:
    lines = f.readlines()

# Find the setSize line
for i, line in enumerate(lines):
    if 'setSize (1000, 600);' in line:
        set_size_line = i
        break

# Create the metronome initialization code
metronome_code = '''    // =============== Metronome UI Initialization ===============
    
    // Metronome editor component
    addAndMakeVisible(metronomeEditor);
    
    // Load metronome button
    addAndMakeVisible(loadMetronomeButton);
    loadMetronomeButton.addListener(this);
    
    // Save metronome button
    addAndMakeVisible(saveMetronomeButton);
    saveMetronomeButton.addListener(this);
    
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
    
    // Set initial time signature in editor
    metronomeEditor.setTimeSignature(4, 4);

'''

# Insert the metronome code before setSize
lines.insert(set_size_line, metronome_code)

# Write back to file
with open('MainComponent.cpp', 'w') as f:
    f.writelines(lines)

print(f"Added metronome initialization before line {set_size_line + 1}")
