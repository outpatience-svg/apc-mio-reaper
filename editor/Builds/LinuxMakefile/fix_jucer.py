import re

# Read the .jucer file
with open('APCKey25Editor.jucer', 'r') as f:
    content = f.read()

# Find where to insert the new files (after MainComponent.cpp)
# Look for the MainComponent.cpp entry
pattern = r'(<FILE id="[^"]+" name="MainComponent\.cpp" compile="1" resource="0"\s+file="Source/MainComponent\.cpp"/>\s*)'

# Create the new file entries
new_entries = '''      <FILE id="metronomeH" name="MetronomeEditor.h" compile="0" resource="0" file="Source/MetronomeEditor.h"/>
      <FILE id="metronomeCpp" name="MetronomeEditor.cpp" compile="1" resource="0" file="Source/MetronomeEditor.cpp"/>
'''

# Insert after MainComponent.cpp
if re.search(pattern, content):
    new_content = re.sub(pattern, r'\1' + new_entries, content)
    
    # Write back
    with open('APCKey25Editor.jucer', 'w') as f:
        f.write(new_content)
    
    print("Added MetronomeEditor files to .jucer file")
else:
    print("Could not find MainComponent.cpp entry. Trying alternative approach...")
    # Try a simpler approach - just append before the closing </MAINGROUP>
    if '</MAINGROUP>' in content:
        new_content = content.replace('</MAINGROUP>', new_entries + '    </MAINGROUP>')
        with open('APCKey25Editor.jucer', 'w') as f:
            f.write(new_content)
        print("Added MetronomeEditor files before closing MAINGROUP tag")
    else:
        print("Could not find MAINGROUP tag either")
