#!/usr/bin/env python3
"""Check stable parameter layout, Warm filter routing and release documentation."""
from pathlib import Path
import re
root=Path(__file__).resolve().parents[1]
def read(path): return (root/path).read_text(encoding="utf-8")
params=read("Source/GeneratedParameters.h")
rows=re.findall(r'^\s*\{\s*(\d+),\s*"slider\d+".*?\},$',params,re.M)
assert [int(n) for n in rows] == list(range(1,488))
page=read("Source/GeneratedPages.h").split("page2ParameterIds[] = {",1)[1].split("};",1)[0]
for source,first in zip(("L1","L2","Noise"),(473,478,483)):
    for i,name in enumerate(("LP","BP","HP")):
        label=f"Warm {name} {source}"
        assert f'{{ {first+i}, "slider{first+i}", "{label}", "{label}", 0.0f, 1.0f, 1.0f, 0.0f, "Off|On" }}' in params
    for i,name,values in ((3,"Cutoff","0.0f, 2047.0f, 1.0f, 1200.0f"),(4,"Resonance","0.0f, 15.0f, 0.1f, 0.0f")):
        label=f"Warm {name} {source}"
        assert f'{{ {first+i}, "slider{first+i}", "{label}", "{label}", {values}, "" }}' in params
    assert ", ".join(f'"slider{n}"' for n in range(first,first+5)) in page
engine=read("Source/SynthEngine.cpp")
assert "if (mask == 0)\n                processLocalFilter" in engine
assert engine.count("if (! enabled || p.warmMask[sourceIndex] != 0)") == 2
assert "processSourceWarm (routedLayer1Left, routedLayer1Right, 0)" in engine
assert "processSourceWarm (routedLayer2Left, routedLayer2Right, 1)" in engine
assert "processSourceWarm (voiceLeft, voiceRight, 2)" in engine
assert "descriptor.sliderNumber < 465" in read("Source/PluginProcessor.cpp")
assert "VERSION 0.99.70" in read("CMakeLists.txt")
assert 'ljunoVersion = "0.99.70"' in read("Source/PluginEditor.cpp")
assert 'ljunoReleaseDate = "22 December 2026"' in read("Source/PluginEditor.cpp")
help=read("Help/LJuno116Help.html")
for lang in ("en","it","es","pt","fr","ru","zh","ja"):
    block=help.split(f'<article class="manual" id="{lang}"',1)[1].split("</article>",1)[0]
    new=block.split('aria-label="Release 0.99.70"',1)[1].split("</section>",1)[0]
    for term in ("Warm LP","Warm BP","Warm HP","Warm Cutoff","Warm Resonance","Filter Routing","2047","1200","Alt+D","Parameter Locks"):
        assert term in new,(lang,term)
    assert "0.99.70" in block.split("<h3>About</h3>",1)[1]
    assert 'aria-label="Release 0.99.69"' in block
manuals=list((root/"Doc").glob("ljuno-116-*.html"))
assert len(manuals)==6
for file in manuals:
    assert 'id="release-09970"' in file.read_text(encoding="utf-8"),file
assert "LJunoWarmFilterCore" in read("CMakeLists.txt")
assert "LJunoWarmFilterHost" in read("CMakeLists.txt")
assert '"^LJunoWarmFilter"' in read("Tools/build-windows.ps1")
print("OK Warm filters: stable parameter layout, defaults, source routing, metadata and documentation")
