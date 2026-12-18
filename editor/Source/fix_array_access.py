import re
import sys

with open('DynamicBeatSceneEditor.cpp', 'r') as f:
    content = f.read()

# Pattern: beatScenes.set(beat, pad, value)
pattern = r'beatScenes\.set\((\d+),\s*(\d+),\s*(\d+)\)'

def replacement(match):
    beat = match.group(1)
    pad = match.group(2)
    value = match.group(3)
    return f'beatScenes.getReference({beat}).set({pad}, {value})'

# Replace all occurrences
new_content = re.sub(pattern, replacement, content)

with open('DynamicBeatSceneEditor.cpp', 'w') as f:
    f.write(new_content)

print("Fixed array access patterns")
