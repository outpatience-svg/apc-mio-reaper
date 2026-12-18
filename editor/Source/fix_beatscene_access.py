import re
import sys

with open('DynamicBeatSceneEditor.cpp', 'r') as f:
    content = f.read()

# Fix .getReference(x).set(y, z) patterns
pattern1 = r'currentPattern\.beatScenes\.getReference\((\d+)\)\.set\((\d+),\s*(\d+)\)'
def repl1(match):
    beat = match.group(1)
    pad = match.group(2)
    value = match.group(3)
    return f'currentPattern.beatScenes.getReference({beat}).padVelocities[{pad}] = {value}'

content = re.sub(pattern1, repl1, content)

# Fix other .set() calls (from mouseDown and clearPattern)
pattern2 = r'currentPattern\.beatScenes\.getReference\(([a-zA-Z0-9_]+)\)\.set\(([a-zA-Z0-9_]+),\s*([a-zA-Z0-9_]+)\)'
def repl2(match):
    beat = match.group(1)
    pad = match.group(2)
    value = match.group(3)
    return f'currentPattern.beatScenes.getReference({beat}).padVelocities[{pad}] = {value}'

content = re.sub(pattern2, repl2, content)

with open('DynamicBeatSceneEditor.cpp', 'w') as f:
    f.write(content)

print("Fixed BeatScene array access")
