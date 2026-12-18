import sys

# Read the file
with open('MainComponent.cpp', 'r') as f:
    lines = f.readlines()

# Find the buttonClicked method
for i, line in enumerate(lines):
    if 'void MainComponent::buttonClicked' in line:
        button_start = i
        break

# Find the end of buttonClicked (look for the next closing brace at indentation level 0)
brace_count = 0
for i in range(button_start, len(lines)):
    if '{' in lines[i]:
        brace_count += 1
    if '}' in lines[i]:
        brace_count -= 1
        if brace_count == 0:
            button_end = i
            break

# Create the updated buttonClicked method
updated_buttonclicked = '''void MainComponent::buttonClicked (juce::Button* button)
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
}
'''

# Replace the old buttonClicked method with the new one
lines[button_start:button_end+1] = [updated_buttonclicked]

# Write back to file
with open('MainComponent.cpp', 'w') as f:
    f.writelines(lines)

print(f"Updated buttonClicked() method from line {button_start} to {button_end}")
