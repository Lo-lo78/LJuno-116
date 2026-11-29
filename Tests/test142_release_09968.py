from pathlib import Path
R=Path(__file__).resolve().parents[1]
def get(p): return (R/p).read_text(encoding='utf-8')
assert 'VERSION 0.99.68' in get('CMakeLists.txt')
assert 'ljunoVersion = "0.99.68"' in get('Source/PluginEditor.cpp')
assert 'ljunoReleaseDate = "29 November 2026"' in get('Source/PluginEditor.cpp')
assert 'name: LJuno-116-0.99.68-Keyboard-Theme-Edit-Shortcuts-Windows-VST3' in get('.github/workflows/build-windows.yml')
for lang in ('en','it','es','pt','fr','ru','zh','ja'):
    body=get('Help/LJuno116Help.html').split(f'<article class="manual" id="{lang}"',1)[1].split('</article>',1)[0]
    current=body.split('aria-label="Release 0.99.68"',1)[1].split('</section>',1)[0]
    for term in ('Ctrl+Alt+K','1234567890','QWERTYUIOP','ASDFGHJKL','ZXCVBNM','Edit Shortcuts','Alt+S','Disable selected','35','Keyboard','Standard','Home/End','Reset all'):
        assert term in current,(lang,term)
    assert '0.99.68' in body.split('<h3>About</h3>',1)[1]
    assert 'Release 0.99.67' in body and 'Release 0.99.66' in body
    assert 'TEST138 — Edit Shortcuts' not in body
for p in (R/'Doc').glob('ljuno-116-*.html'):
    s=p.read_text(encoding='utf-8')
    assert 'id="release-09968"' in s and 'id="release-09967"' in s,p
assert (R/'Doc/RELEASE_NOTES_0.99.68.md').is_file()
print('OK 0.99.68 metadata, eight localized Help sections, six HTML manuals and release history')
