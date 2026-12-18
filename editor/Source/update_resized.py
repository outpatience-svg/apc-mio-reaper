import sys

# Read the file
with open('MainComponent.cpp', 'r') as f:
    lines = f.readlines()

# Find the resized method
for i, line in enumerate(lines):
    if 'void MainComponent::resized()' in line:
        resized_start = i
        break

# Find the end of the resized method (look for the next closing brace at indentation level 0)
brace_count = 0
for i in range(resized_start, len(lines)):
    if '{' in lines[i]:
        brace_count += 1
    if '}' in lines[i]:
        brace_count -= 1
        if brace_count == 0:
            resized_end = i
            break

# Create the updated resized method
updated_resized = '''void MainComponent::resized()
{
    auto area = getLocalBounds().reduced(10);

    auto topArea = area.removeFromTop(40);
    midiDeviceSelector.setBounds(topArea.removeFromLeft(300).reduced(2));
    refreshButton.setBounds(topArea.removeFromLeft(100).reduced(2));
    testButton.setBounds(topArea.removeFromLeft(100).reduced(2));
    clearAllButton.setBounds(topArea.removeFromLeft(100).reduced(2));

    area.removeFromTop(10);
    statusLabel.setBounds(area.removeFromTop(24).reduced(2));
    
    // =============== Metronome UI Layout ===============
    auto metronomeArea = area.removeFromTop(150);
    
    // Metronome editor takes most of the space
    metronomeEditor.setBounds(metronomeArea.removeFromLeft(600).reduced(5));
    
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
}

'''

# Replace the old resized method with the new one
lines[resized_start:resized_end+1] = [updated_resized]

# Write back to file
with open('MainComponent.cpp', 'w') as f:
    f.writelines(lines)

print(f"Updated resized() method from line {resized_start} to {resized_end}")
