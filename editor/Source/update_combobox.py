import sys

# Read the file
with open('MainComponent.cpp', 'r') as f:
    lines = f.readlines()

# Find the comboBoxChanged method
for i, line in enumerate(lines):
    if 'void MainComponent::comboBoxChanged' in line:
        combo_start = i
        break

# Find the end of comboBoxChanged
brace_count = 0
for i in range(combo_start, len(lines)):
    if '{' in lines[i]:
        brace_count += 1
    if '}' in lines[i]:
        brace_count -= 1
        if brace_count == 0:
            combo_end = i
            break

# Create the updated comboBoxChanged method
updated_combo = '''void MainComponent::comboBoxChanged (juce::ComboBox* comboBox)
{
    if (comboBox == &midiDeviceSelector) {
        connectToSelectedDevice();
    }
    else if (comboBox == &timeSigComboBox) {
        updateTimeSignature();
    }
}
'''

# Replace the old comboBoxChanged method
lines[combo_start:combo_end+1] = [updated_combo]

# Write back to file
with open('MainComponent.cpp', 'w') as f:
    f.writelines(lines)

print(f"Updated comboBoxChanged() method from line {combo_start} to {combo_end}")
