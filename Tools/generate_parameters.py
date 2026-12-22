#!/usr/bin/env python3
"""Generate the stable C++ parameter catalogue from JSFX slider declarations."""

from __future__ import annotations

import pathlib
import re

ROOT = pathlib.Path(__file__).resolve().parents[1]
SOURCE = ROOT / "LJuno-116.jsfx"
EXTENSION_SOURCE = ROOT / "LJuno-116 Params.jsfx"
EXTENSION_SLIDER_OFFSET = 284
OUTPUT = ROOT / "Source" / "GeneratedParameters.h"
LUA_SOURCE = ROOT / "LJuno-116.lua"
PAGES_OUTPUT = ROOT / "Source" / "GeneratedPages.h"

SLIDER_RE = re.compile(
    r"^slider(?P<number>\d+):(?P<default>[-+0-9.eE]+)"
    r"<(?P<minimum>[-+0-9.eE]+),(?P<maximum>[-+0-9.eE]+),"
    r"(?P<step>[-+0-9.eE]+)(?:\{(?P<choices>[^}]*)\})?>"
    r"(?P<name>.+?)\s*$"
)

# Parameters already implemented directly in the VST3 after the original
# JSFX reached its slider ceiling. They remain part of the stable VST3 API
# even when an updated 256-slider JSFX reference does not repeat them.
VST_ONLY_DECLARATIONS = """
slider257:0<0,6,1{Off,SID Sequence,Ascending,Descending,Up and Down,Free Played Order,Random}>Layer 1 Arp 2 Pattern
slider258:16<0.125,128,0.125>Layer 1 Arp 2 Speed
slider259:0<0,4,1>Layer 1 Arp 2 Octaves Above
slider260:0<-4,0,1>Layer 1 Arp 2 Octaves Below
slider261:0<0,1,0.001>Layer 1 Arp 2 Glide
slider262:0<-4,4,0.01>Arp 2 Low Pass Movement
slider263:0<-4,4,0.01>Arp 2 High Pass Movement
slider264:0<-1,1,0.01>Arp 2 Stereo Movement
slider265:0<-1,1,0.01>Layer 1 Arp 2 Level Movement
slider266:0<-1,1,0.001>Layer 1 Arp 2 Pulse Width Movement
slider267:0<0,6,1{Off,SID Sequence,Ascending,Descending,Up and Down,Free Played Order,Random}>Layer 2 Arp 2 Pattern
slider268:16<0.125,128,0.125>Layer 2 Arp 2 Speed
slider269:0<0,4,1>Layer 2 Arp 2 Octaves Above
slider270:0<-4,0,1>Layer 2 Arp 2 Octaves Below
slider271:0<0,1,0.001>Layer 2 Arp 2 Glide
slider272:0<-1,1,0.01>Layer 2 Arp 2 Level Movement
slider273:0<-1,1,0.001>Layer 2 Arp 2 Pulse Width Movement
slider274:0<0,1,0.01>LFO1 Upper Squash
slider275:0<0,1,0.01>LFO1 Lower Squash
slider276:0<0,1,0.01>LFO2 Upper Squash
slider277:0<0,1,0.01>LFO2 Lower Squash
slider278:1<0,1,1{Off,On}>Layer 1 Arp 2 Pitch Movement
slider279:1<0,1,1{Off,On}>Layer 2 Arp 2 Pitch Movement
slider280:0<0,10,1{Classic Color,White,Pink,Brown,Radio Static,Radio Tuning,Radio Crackle,Biscot SID 6581,Amstrad CPC AY,8-Bit Metallic,Digital Dust}>Noise Type
slider281:0<-48,48,0.01>Noise Pitch
slider282:0<-48,48,0.01>LFO1 Noise Pitch
slider283:0<-48,48,0.01>LFO2 Noise Pitch
slider284:0<0,1,0.01>Noise Stereo
slider298:180<1,2000,1>Delay 2 Tape Glide
slider299:1<0.0625,20,0.0078125>Delay 2 Speed L
slider300:1.5<0.0625,20,0.0078125>Delay 2 Speed R
slider301:1<0,2,0.01>Delay 2 Feedback L
slider302:1<0,2,0.01>Delay 2 Feedback R
slider303:0.5<0,2,0.01>Delay 2 Tone L
slider304:0.5<0,2,0.01>Delay 2 Tone R
slider305:0.75<-1,1,0.01>Delay 2 Stereo Spread
slider306:20<0,100,0.1>Delay 2 Tape Drive
slider307:0.2<0.001,1.1,0.001>Delay 2 Time
slider308:6<0,10,1{Off,1/32,1/24,1/16,1/12,1/8,1/6,1/4,1/3,1/2,1/1}>Delay 2 Sync
slider309:0.25<0,1,0.01>Delay 2 Mix
slider310:0<0,1,1{Stereo,Mono}>Delay 2 Mode
slider311:0<-3,3,0.01>Delay 2 LFO1 Time Depth
slider312:0<-3,3,0.01>Delay 2 LFO2 Time Depth
slider336:0<-48,48,0.01>LFO1 Pitch L1
slider337:0<-48,48,0.01>LFO1 Pitch L2
slider338:0<-48,48,0.01>LFO2 Pitch L1
slider339:0<-48,48,0.01>LFO2 Pitch L2
slider340:0<-1,1,0.01>LFO1 Volume Noise
slider341:0<-1,1,0.01>LFO2 Volume Noise
slider342:0<-1,1,0.01>LFO1 Pan L1
slider343:0<-1,1,0.01>LFO1 Pan L2
slider344:0<-1,1,0.01>LFO1 Pan Noise
slider345:0<-1,1,0.01>LFO2 Pan L1
slider346:0<-1,1,0.01>LFO2 Pan L2
slider347:0<-1,1,0.01>LFO2 Pan Noise
slider348:0<-8,8,0.01>LFO1 LP L1
slider349:0<-8,8,0.01>LFO1 LP L2
slider350:0<-8,8,0.01>LFO1 LP Noise
slider351:0<-8,8,0.01>LFO2 LP L1
slider352:0<-8,8,0.01>LFO2 LP L2
slider353:0<-8,8,0.01>LFO2 LP Noise
slider354:0<-8,8,0.01>LFO1 HP L1
slider355:0<-8,8,0.01>LFO1 HP L2
slider356:0<-8,8,0.01>LFO1 HP Noise
slider357:0<-8,8,0.01>LFO2 HP L1
slider358:0<-8,8,0.01>LFO2 HP L2
slider359:0<-8,8,0.01>LFO2 HP Noise
slider360:0<-1,1,0.01>LFO1 PWM L1
slider361:0<-1,1,0.01>LFO1 PWM L2
slider362:0<-1,1,0.01>LFO2 PWM L1
slider363:0<-1,1,0.01>LFO2 PWM L2
slider364:0<0,1,1{Mono,Poly}>Sequencer Input Polyphony
slider365:0.4<0,1,0.001>Chorus Send L1
slider366:0.4<0,1,0.001>Chorus Send L2
slider367:0.4<0,1,0.001>Chorus Send Noise
slider368:0.25<0,1,0.001>Delay Send L1
slider369:0.25<0,1,0.001>Delay Send L2
slider370:0.25<0,1,0.001>Delay Send Noise
slider371:0.2<0,1,0.001>Reverb Send L1
slider372:0.2<0,1,0.001>Reverb Send L2
slider373:0.2<0,1,0.001>Reverb Send Noise
slider374:0<0,4,1{Off,3-4,5-6,7-8,9-10}>Layer 1 Aux Output
slider375:0<0,4,1{Off,3-4,5-6,7-8,9-10}>Layer 2 Aux Output
slider376:0<0,4,1{Off,3-4,5-6,7-8,9-10}>Noise Aux Output
slider377:0<0,4,1{Off,3-4,5-6,7-8,9-10}>FX Aux Output
slider378:0<0,16,1{Omni,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16}>Layer 1 MIDI Channel
slider379:0<0,16,1{Omni,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16}>Layer 2 MIDI Channel
slider380:0<0,16,1{Omni,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16}>Noise MIDI Channel
slider381:0<0,10,0.1>Portamento L1
slider382:0<0,10,0.1>Portamento L2
slider383:0<0,1.15,0.01>Velocity L1
slider384:0<0,1.15,0.01>Velocity L2
slider385:0<0,1.15,0.01>Velocity Noise
slider386:0<0,10,0.1>Portamento Noise
slider387:2<0,48,1>Pitch Bend Range L1
slider388:2<0,48,1>Pitch Bend Range L2
slider389:2<0,48,1>Pitch Bend Range Noise
slider390:0<0,2,1{Follow Global,Poly,Mono}>Layer 1 Voice Mode
slider391:0<0,2,1{Follow Global,Poly,Mono}>Layer 2 Voice Mode
slider392:0<0,2,1{Direct,Sequencer,LArp}>Layer 1 Note Source
slider393:0<0,2,1{Direct,Sequencer,LArp}>Layer 2 Note Source
slider394:0<0,2,1{Direct,Sequencer,LArp}>Noise Note Source
slider395:0<-1,1,0.01>Noise Pan
slider396:1<-1,1,0.01>Local LP Cutoff L1
slider397:0<0,1,0.01>Local LP Resonance L1
slider398:0<0,1,0.01>Local HP Cutoff L1
slider399:0<0,1,0.01>Local HP Resonance L1
slider400:1<-1,1,0.01>Local LP Cutoff L2
slider401:0<0,1,0.01>Local LP Resonance L2
slider402:0<0,1,0.01>Local HP Cutoff L2
slider403:0<0,1,0.01>Local HP Resonance L2
slider404:1<-1,1,0.01>Local LP Cutoff Noise
slider405:0<0,1,0.01>Local LP Resonance Noise
slider406:0<0,1,0.01>Local HP Cutoff Noise
slider407:0<0,1,0.01>Local HP Resonance Noise
slider408:0<0,1,1{12 dB,24 dB}>Local LP Slope L1
slider409:0<0,1,1{12 dB,24 dB}>Local LP Slope L2
slider410:0<0,1,1{12 dB,24 dB}>Local LP Slope Noise
slider411:0<0,1000,0.1>Noise Granulation
slider412:80<20,22000,1>EQ Low Shelf Freq
slider413:0<-36,36,0.1>EQ Low Shelf Gain
slider414:0.707<0.1,2,0.01>EQ Low Shelf Q
slider415:0.707<0.1,20,0.01>EQ Low Q
slider416:0.707<0.1,20,0.01>EQ LowMid Q
slider417:0.707<0.1,20,0.01>EQ Mid Q
slider418:0.707<0.1,20,0.01>EQ HighMid Q
slider419:0.707<0.1,2,0.01>EQ High Shelf Q
slider420:0<0,100,0.1>Degrade Amount
slider421:8<1,16,1>Degrade Bits
slider422:4<1,64,1>Degrade Hold
slider423:0<0,100,0.1>Degrade Jitter
slider424:0<0,9,1{Off,Valve Warm 2H,Triode Silk 2H,Tube Bloom 2H,Diode Edge 2H,Tape Soft 3H,Velvet 3H,Soft Clip 3H,Round Crunch 3H,Vintage Mix 2H 3H}>Saturation L1
slider425:0<0,9,1{Off,Valve Warm 2H,Triode Silk 2H,Tube Bloom 2H,Diode Edge 2H,Tape Soft 3H,Velvet 3H,Soft Clip 3H,Round Crunch 3H,Vintage Mix 2H 3H}>Saturation L2
slider426:0<0,9,1{Off,Valve Warm 2H,Triode Silk 2H,Tube Bloom 2H,Diode Edge 2H,Tape Soft 3H,Velvet 3H,Soft Clip 3H,Round Crunch 3H,Vintage Mix 2H 3H}>Saturation Noise
slider427:0<0,1,1{Pre Filter,Post Filter}>Saturation Position L1
slider428:0<0,1,1{Pre Filter,Post Filter}>Saturation Position L2
slider429:0<0,1,1{Pre Filter,Post Filter}>Saturation Position Noise
slider430:50<0,100,1>Saturation Amount L1
slider431:50<0,100,1>Saturation Amount L2
slider432:50<0,100,1>Saturation Amount Noise
slider433:0<0,12,1{Off,Soft Clip,Warm Tube,Tape Drive,Classic Overdrive,Hard Clip,Diode Crunch,Thick Fuzz,Wave Fold,Rectifier,Bit Crush,Sine Warp,Broken Radio}>FX Distortion Type
slider434:0<0,100,1>FX Distortion Amount
slider435:0<-100,100,1>FX Harmonics Even Odd
slider436:100<0,100,1>Keyboard Scale L1
slider437:100<0,100,1>Keyboard Scale L2
slider438:100<0,100,1>Keyboard Scale Noise
slider439:0<0,1,1{Mono,Poly}>LFO 1 Voice Mode
slider440:0<0,1,1{Mono,Poly}>LFO 2 Voice Mode
slider441:1<0,1,1{Off,On}>LFO 1 BPM Sync
slider442:1<0,1,1{Off,On}>LFO 2 BPM Sync
slider443:1<1,64,1>Pattern Layer 1
slider444:1<1,64,1>Pattern Layer 2
slider445:1<1,64,1>Pattern Noise
slider446:80<0,100,1>Reverb Room Size
slider447:10<0,100,1>Reverb FDN Damping
slider448:55<0,100,1>Reverb Tail Tone
slider449:0<-24,24,1>Reverb Gain (dB)
slider450:-80<-80,0,1>Reverb Gate Threshold
slider451:300<0,5000,1>Reverb Gate Decay
slider452:0<0,1,1{Mono,Poly}>Sequencer Input Polyphony L2
slider453:0<0,1,0.01>LFO1 Drift Amount
slider454:5<1,32,1>LFO1 Drift Cycle
slider455:0<0,2,1{Off,LFO 2,LFO 1}>LFO1 Lace Source
slider456:4<1,32,1>LFO1 Lace Rate
slider457:0<0,1,0.01>LFO1 Lace Mix
slider458:0<0,1,0.01>LFO2 Drift Amount
slider459:5<1,32,1>LFO2 Drift Cycle
slider460:0<0,2,1{Off,LFO 1,LFO 2}>LFO2 Lace Source
slider461:4<1,32,1>LFO2 Lace Rate
slider462:0<0,1,0.01>LFO2 Lace Mix
slider463:0<0,5,0.001>Hold
slider464:0<0,5,0.001>ADSR2 Hold
slider465:0.08<-4.2,4.2,0.01>HP Key Follow
slider466:0.68<0,1,0.01>BP Cutoff
slider467:0<-8,8,0.01>LFO1 BP L1
slider468:0<-8,8,0.01>LFO1 BP L2
slider469:0<-8,8,0.01>LFO1 BP Noise
slider470:0<-8,8,0.01>LFO2 BP L1
slider471:0<-8,8,0.01>LFO2 BP L2
slider472:0<-8,8,0.01>LFO2 BP Noise
slider473:0<0,1,1{Off,On}>Warm LP L1
slider474:0<0,1,1{Off,On}>Warm BP L1
slider475:0<0,1,1{Off,On}>Warm HP L1
slider476:1200<0,2047,1>Warm Cutoff L1
slider477:0<0,15,0.1>Warm Resonance L1
slider478:0<0,1,1{Off,On}>Warm LP L2
slider479:0<0,1,1{Off,On}>Warm BP L2
slider480:0<0,1,1{Off,On}>Warm HP L2
slider481:1200<0,2047,1>Warm Cutoff L2
slider482:0<0,15,0.1>Warm Resonance L2
slider483:0<0,1,1{Off,On}>Warm LP Noise
slider484:0<0,1,1{Off,On}>Warm BP Noise
slider485:0<0,1,1{Off,On}>Warm HP Noise
slider486:1200<0,2047,1>Warm Cutoff Noise
slider487:0<0,15,0.1>Warm Resonance Noise
""".strip().splitlines()

LUA_PARAMETER_ALIASES = {
    "LArp BPM Rate Pattern Shape": "LArp BPM Division Pattern",
    "LArp BPM Rate Pattern Cycle": "LArp BPM Division Pattern Speed",
}

# TEST93: accessible names only. The original slider IDs and internal JSFX names
# remain stable so old REAPER automation, patches, and banks are compatible.
# The target LFO determines the label (the opposite LFO is the modulator).
VST_DISPLAY_NAME_OVERRIDES = {
    364: "Input Polyphony L1",
    452: "Input Polyphony L2",
    47: "LFO 2 Cross Rate",  # LFO 1 -> LFO 2 frequency
    48: "LFO 1 Cross Rate",  # LFO 2 -> LFO 1 frequency
}

# The VST3 routing UI no longer exposes the historical disabled/direct state.
# Global Note Source now decides whether LArp is connected to the synth.
# Routing order is: Synth + generated MIDI, Synth + direct MIDI, MIDI only.
VST_PARAMETER_OVERRIDES = {
    # Fully unlocked six-band EQ ranges. Existing slider IDs are preserved so
    # historical presets keep their four bell bands and high shelf assignments.
    110: {"minimum": "20", "maximum": "22000"},
    111: {"minimum": "20", "maximum": "22000"},
    112: {"minimum": "20", "maximum": "22000"},
    113: {"minimum": "20", "maximum": "22000"},
    114: {"minimum": "-36", "maximum": "36"},
    115: {"minimum": "-36", "maximum": "36"},
    116: {"minimum": "-36", "maximum": "36"},
    117: {"minimum": "-36", "maximum": "36"},
    118: {"minimum": "20", "maximum": "22000"},
    119: {"minimum": "-36", "maximum": "36"},
    # VST3-only effect engine selectors. Values 0 and 1 preserve the historical
    # Off/On meanings; value 2 selects the LWS-7 engine.
    100: {
        "maximum": "2",
        "choices": "Off,Delay 1,Delay 2",
    },
    140: {
        "maximum": "6",
        "choices": "Off,Reverb 1,Reverb 2,Studio Room,Concert Hall,Plate,Cathedral",
    },
    202: {
        "maximum": "2",
        "choices": "Synth + MIDI,Synth Only,MIDI Only",
    },
}

LUA_PARAM_BINDING_RE = re.compile(
    r'select_param\(\s*"([^"]+)"\s*,\s*[^,\r\n]+,\s*[^,\r\n]+,'
    r'\s*[^,\r\n]+,\s*"([^"]+)"'
)
LUA_COMBO_BINDING_RE = re.compile(
    r'select_combo\(\s*"([^"]+)"\s*,\s*[^,\r\n]+,\s*[^,\r\n]+,'
    r'\s*"([^"]+)"'
)


def cpp_string(value: str) -> str:
    return value.replace("\\", "\\\\").replace('"', '\\"')


def cpp_float(value: str) -> str:
    rendered = format(float(value), ".9g")
    if "." not in rendered and "e" not in rendered.lower():
        rendered += ".0"
    return rendered + "f"


def lua_bindings(source: str) -> list[tuple[str, str]]:
    """Return (internal parameter name, user-facing label) in Lua table order."""
    matches = [
        (match.start(), match.group(1), match.group(2))
        for pattern in (LUA_PARAM_BINDING_RE, LUA_COMBO_BINDING_RE)
        for match in pattern.finditer(source)
    ]
    return [(internal, label) for _, internal, label in sorted(matches)]


def regenerate_from_bundled_headers() -> None:
    """Regenerate VST-only additions when the legacy JSFX/Lua references
    are absent from the distributed VST3 source archive (as in TEST86).

    In this mode the checked-in generated files are the *authoritative* base;
    never drop older parameter IDs or re-number their automation slots.
    """
    existing = OUTPUT.read_text(encoding="utf-8")
    existing_numbers = set(int(n) for n in re.findall(
        r'^\s*\{\s*(\d+),\s*"slider\d+"', existing, re.MULTILINE))
    additions = []
    for line in VST_ONLY_DECLARATIONS:
        match = SLIDER_RE.match(line)
        if match is None:
            raise RuntimeError(f"Invalid declaration: {line}")
        parameter = match.groupdict(default="")
        number = int(parameter["number"])
        if number in existing_numbers:
            continue
        choices = parameter["choices"].replace(",", "|")
        additions.append(
            '    { %d, "slider%03d", "%s", "%s", %s, %s, %s, %s, "%s" },'
            % (number, number, cpp_string(parameter["name"]),
               cpp_string(parameter["name"]), cpp_float(parameter["minimum"]),
               cpp_float(parameter["maximum"]), cpp_float(parameter["step"]),
               cpp_float(parameter["default"]), cpp_string(choices)))
    if additions:
        anchor = '\n};\n}\n'
        if existing.count(anchor) != 1:
            raise RuntimeError("Unexpected generated parameter header structure")
        existing = existing.replace(anchor, '\n' + '\n'.join(additions) + anchor)
        OUTPUT.write_text(existing, encoding="utf-8", newline="\n")

    pages = PAGES_OUTPUT.read_text(encoding="utf-8")
    for suffix, insert_names in (("Ids", ("slider424", "slider430", "slider427",
                                           "slider425", "slider431", "slider428",
                                           "slider426", "slider432", "slider429")),
                                 ("Names", ("Saturation L1", "Saturation Amount L1",
                                            "Saturation Position L1", "Saturation L2",
                                            "Saturation Amount L2", "Saturation Position L2",
                                            "Saturation Noise", "Saturation Amount Noise",
                                            "Saturation Position Noise"))):
        expr = rf'(?m)^inline constexpr const char\* page0Parameter{suffix}\[\] = \{{.*\}};'
        found = re.search(expr, pages)
        if found is None:
            raise RuntimeError("Unexpected OSC page structure")
        labels = re.findall(r'"([^"\n]+)"', found.group())
        anchor_label = 'slider050' if suffix == "Ids" else 'Noise Level'
        position = labels.index(anchor_label) + 1
        labels = [label for label in labels if label not in insert_names]
        labels[position:position] = list(insert_names)
        replacement = (f'inline constexpr const char* page0Parameter{suffix}[] = {{ '
                       + ', '.join(f'"{cpp_string(label)}"' for label in labels) + ' };')
        pages = pages[:found.start()] + replacement + pages[found.end():]
    # Three independently scaled note generators (0 = fixed C4, 100 = legacy tuning).
    for suffix, values in (("Ids", ("slider436", "slider437", "slider438")),
                           ("Names", ("Keyboard Scale L1", "Keyboard Scale L2",
                                      "Keyboard Scale Noise"))):
        pattern = rf'(?m)^inline constexpr const char\* page0Parameter{suffix}\[\] = \{{.*\}};'
        match = re.search(pattern, pages)
        if match is None:
            raise RuntimeError("Unexpected OSC page structure")
        labels = re.findall(r'"([^"\n]+)"', match.group())
        labels = [label for label in labels if label not in values]
        anchor = "slider012" if suffix == "Ids" else "Detune L2"
        labels[labels.index(anchor) + 1:labels.index(anchor) + 1] = list(values)
        replacement = (f'inline constexpr const char* page0Parameter{suffix}[] = {{ '
                       + ", ".join(f'"{cpp_string(label)}"' for label in labels) + " };")
        pages = pages[:match.start()] + replacement + pages[match.end():]
    # New global FX distortion precedes the Chorus in the FX parameter grid.
    for suffix, values in (("Ids", ("slider433", "slider434", "slider435")),
                           ("Names", ("FX Distortion Type", "FX Distortion Amount",
                                      "FX Harmonics Even Odd"))):
        pattern = rf'(?m)^inline constexpr const char\* page8Parameter{suffix}\[\] = \{{.*\}};'
        match = re.search(pattern, pages)
        if match is None:
            raise RuntimeError("Unexpected FX page structure")
        labels = re.findall(r'"([^"\n]+)"', match.group())
        labels = [label for label in labels if label not in values]
        labels[:0] = list(values)
        replacement = (f'inline constexpr const char* page8Parameter{suffix}[] = {{ '
                       + ', '.join(f'"{cpp_string(label)}"' for label in labels) + ' };')
        pages = pages[:match.start()] + replacement + pages[match.end():]
    for page_index, voice_id, voice_name, sync_id, sync_name, rate_id, rate_name in (
        (5, "slider439", "LFO 1 Voice Mode", "slider441", "LFO 1 BPM Sync", "slider026", "LFO1 Frequency"),
        (6, "slider440", "LFO 2 Voice Mode", "slider442", "LFO 2 BPM Sync", "slider036", "LFO2 Frequency"),
    ):
        for suffix, voice_value, sync_value, rate_value in (
            ("Ids", voice_id, sync_id, rate_id),
            ("Names", voice_name, sync_name, rate_name),
        ):
            pattern = rf'(?m)^inline constexpr const char\* page{page_index}Parameter{suffix}\[\] = \{{.*\}};'
            match = re.search(pattern, pages)
            if match is None:
                raise RuntimeError("Missing LFO page")
            values = re.findall(r'"([^"\n]+)"', match.group())
            # Reinsert consistently if regenerating an already modified header.
            values = [v for v in values if v != voice_value and v != sync_value]
            values.insert(1, voice_value)
            if rate_value not in values:
                raise RuntimeError("Missing LFO frequency anchor")
            values.insert(values.index(rate_value), sync_value)
            replacement = (f'inline constexpr const char* page{page_index}Parameter{suffix}[] = {{ '
                           + ', '.join(f'"{cpp_string(item)}"' for item in values) + ' };')
            pages = pages[:match.start()] + replacement + pages[match.end():]
    PAGES_OUTPUT.write_text(pages, encoding="utf-8", newline="\n")
    ensure_ahdsr_pages()
    ensure_linked_filter_pages()
    ensure_warm_filter_page()
    print(f"Checked-in catalogue: appended {len(additions)} VST3-only parameters")


def ensure_ahdsr_pages() -> None:
    """Expose new stable VST-only Hold slots immediately after Attack.

    Works with both the bundled generated catalogue and older JSFX/Lua inputs.
    Repeated generator runs must not duplicate a parameter or rename its ID.
    """
    pages = PAGES_OUTPUT.read_text(encoding="utf-8")
    for page_index in (1, 3):  # Filter and Env both expose the same AHDSRs.
        for suffix, pairs in (
            ("Ids", (("slider005", "slider463"), ("slider087", "slider464"))),
            ("Names", (("Attack", "Hold"), ("ADSR2 Attack", "ADSR2 Hold"))),
        ):
            pattern = rf'(?m)^inline constexpr const char\* page{page_index}Parameter{suffix}\[\] = \{{.*\}};'
            match = re.search(pattern, pages)
            if match is None:
                raise RuntimeError(f"Missing AHDSR page: {page_index}/{suffix}")
            entries = re.findall(r'"([^"\n]+)"', match.group())
            for anchor, addition in pairs:
                entries = [entry for entry in entries if entry != addition]
                if anchor not in entries:
                    if page_index == 1 and anchor == "slider005":
                        # Filter page historically starts at Filter Cutoff, with
                        # ADSR1 Attack several controls later.
                        pass
                    else:
                        raise RuntimeError(f"Missing AHDSR anchor {anchor}")
                if anchor in entries:
                    entries.insert(entries.index(anchor) + 1, addition)
            new_line = (f'inline constexpr const char* page{page_index}Parameter{suffix}[] = {{ '
                        + ', '.join(f'"{cpp_string(v)}"' for v in entries) + ' };')
            pages = pages[:match.start()] + new_line + pages[match.end():]
    PAGES_OUTPUT.write_text(pages, encoding="utf-8", newline="\n")


def ensure_linked_filter_pages() -> None:
    pages = PAGES_OUTPUT.read_text(encoding="utf-8")
    additions = {
        1: [("slider017", "slider466", "HP Cutoff", "BP Cutoff"),
            ("slider096", "slider465", "Key Follow Filter Mode", "HP Key Follow")],
        3: [("slider096", "slider465", "Key Follow Filter Mode", "HP Key Follow")],
        5: [("slider356", "slider467", "LFO1 HP Noise", "LFO1 BP L1"),
            ("slider467", "slider468", "LFO1 BP L1", "LFO1 BP L2"),
            ("slider468", "slider469", "LFO1 BP L2", "LFO1 BP Noise")],
        6: [("slider359", "slider470", "LFO2 HP Noise", "LFO2 BP L1"),
            ("slider470", "slider471", "LFO2 BP L1", "LFO2 BP L2"),
            ("slider471", "slider472", "LFO2 BP L2", "LFO2 BP Noise")],
    }
    for page, pairs in additions.items():
        for suffix, offset in (("Ids", 0), ("Names", 2)):
            pattern = rf'(?m)^inline constexpr const char\* page{page}Parameter{suffix}\[\] = \{{.*\}};'
            match = re.search(pattern, pages)
            if match is None:
                raise RuntimeError(f"Missing filter page {page}")
            entries = re.findall(r'"([^"\n]+)"', match.group())
            for pair in pairs:
                anchor, addition = pair[offset:offset + 2]
                entries = [entry for entry in entries if entry != addition]
                entries.insert(entries.index(anchor) + 1, addition)
            replacement = (f'inline constexpr const char* page{page}Parameter{suffix}[] = {{ '
                           + ', '.join(f'"{cpp_string(item)}"' for item in entries) + ' };')
            pages = pages[:match.start()] + replacement + pages[match.end():]
    PAGES_OUTPUT.write_text(pages, encoding="utf-8", newline="\n")


def ensure_warm_filter_page() -> None:
    pages = PAGES_OUTPUT.read_text(encoding="utf-8")
    for suffix in ("Ids", "Names"):
        pattern = rf'(?m)^inline constexpr const char\* page2Parameter{suffix}\[\] = \{{.*\}};'
        match = re.search(pattern, pages)
        if match is None:
            raise RuntimeError("Missing Filter Routing page")
        entries = re.findall(r'"([^"\n]+)"', match.group())
        for source_index, source in enumerate(("L1", "L2", "Noise")):
            start = 473 + source_index * 5
            labels = [f"Warm {control} {source}" for control in ("LP", "BP", "HP", "Cutoff", "Resonance")]
            ids = [f"slider{n:03d}" for n in range(start, start + 5)]
            additions = ids if suffix == "Ids" else labels
            anchor = ("slider399", "slider403", "slider407")[source_index] if suffix == "Ids" else f"HP Resonance {source}"
            entries = [entry for entry in entries if entry not in additions]
            pos = entries.index(anchor) + 1
            entries[pos:pos] = additions
        replacement = (f'inline constexpr const char* page2Parameter{suffix}[] = {{ '
                       + ', '.join(f'"{cpp_string(item)}"' for item in entries) + ' };')
        pages = pages[:match.start()] + replacement + pages[match.end():]
    PAGES_OUTPUT.write_text(pages, encoding="utf-8", newline="\n")


def main() -> None:
    if not (SOURCE.is_file() and EXTENSION_SOURCE.is_file() and LUA_SOURCE.is_file()):
        regenerate_from_bundled_headers()
        return

    parameters: list[dict[str, str]] = []
    for line_number, line in enumerate(SOURCE.read_text(encoding="utf-8").splitlines(), 1):
        if re.match(r"^slider\d+:", line) is None:
            continue
        match = SLIDER_RE.match(line)
        if match is None:
            raise RuntimeError(f"Unsupported slider declaration at line {line_number}: {line}")
        parameters.append(match.groupdict(default=""))

    for line in VST_ONLY_DECLARATIONS:
        match = SLIDER_RE.match(line)
        if match is None:
            raise RuntimeError(f"Unsupported VST-only slider declaration: {line}")
        parameters.append(match.groupdict(default=""))

    # The companion JSFX only exists to bypass REAPER's 256-slider ceiling.
    # In VST3 its three declarations become ordinary stable parameters after
    # the existing catalogue; no gmem or second plug-in is reproduced.
    for line_number, line in enumerate(EXTENSION_SOURCE.read_text(encoding="utf-8").splitlines(), 1):
        if re.match(r"^slider\d+:", line) is None:
            continue
        match = SLIDER_RE.match(line)
        if match is None:
            raise RuntimeError(
                f"Unsupported extender slider declaration at line {line_number}: {line}"
            )
        parameter = match.groupdict(default="")
        parameter["number"] = str(EXTENSION_SLIDER_OFFSET + int(parameter["number"]))
        parameters.append(parameter)

    for parameter in parameters:
        override = VST_PARAMETER_OVERRIDES.get(int(parameter["number"]))
        if override is not None:
            parameter.update(override)

    numbers = [int(p["number"]) for p in parameters]
    if len(numbers) != len(set(numbers)):
        raise RuntimeError("Duplicate JSFX slider number")

    lua = LUA_SOURCE.read_text(encoding="utf-8")
    public_name_by_internal: dict[str, str] = {}
    for internal_name, public_name in lua_bindings(lua):
        internal_name = LUA_PARAMETER_ALIASES.get(internal_name, internal_name)
        public_name_by_internal.setdefault(internal_name, public_name)

    rows = []
    for parameter in sorted(parameters, key=lambda p: int(p["number"])):
        number = int(parameter["number"])
        choices = parameter["choices"].replace(",", "|")
        public_name = VST_DISPLAY_NAME_OVERRIDES.get(
            number, public_name_by_internal.get(parameter["name"], parameter["name"]))
        rows.append(
            "    { %d, \"slider%03d\", \"%s\", \"%s\", %s, %s, %s, %s, \"%s\" },"
            % (
                number,
                number,
                cpp_string(parameter["name"]),
                cpp_string(public_name),
                cpp_float(parameter["minimum"]),
                cpp_float(parameter["maximum"]),
                cpp_float(parameter["step"]),
                cpp_float(parameter["default"]),
                cpp_string(choices),
            )
        )

    content = """// Generated by Tools/generate_parameters.py. Do not edit by hand.
// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

namespace ljuno::generated
{
struct ParameterDescriptor
{
    int sliderNumber;
    const char* id;
    const char* name;
    const char* displayName;
    float minimum;
    float maximum;
    float step;
    float defaultValue;
    const char* choices;
};

inline constexpr ParameterDescriptor parameters[] = {
""" + "\n".join(rows) + "\n};\n}\n"

    OUTPUT.parent.mkdir(parents=True, exist_ok=True)
    OUTPUT.write_text(content, encoding="utf-8", newline="\n")
    print(f"Generated {len(parameters)} parameters in {OUTPUT}")

    generate_pages(parameters)
    ensure_ahdsr_pages()
    ensure_linked_filter_pages()


def generate_pages(parameters: list[dict[str, str]]) -> None:
    lua = LUA_SOURCE.read_text(encoding="utf-8")
    parameter_by_name = {parameter["name"]: int(parameter["number"]) for parameter in parameters}
    preserved_pages: dict[str, tuple[list[str], list[str]]] = {}
    if PAGES_OUTPUT.exists():
        old_pages = PAGES_OUTPUT.read_text(encoding="utf-8")
        old_id_arrays = {
            name: re.findall(r'"([^"]+)"', body)
            for name, body in re.findall(
                r"inline constexpr const char\* (\w+ParameterIds)\[\] = \{(.*?)\};",
                old_pages,
                re.DOTALL,
            )
        }
        old_name_arrays = {
            name: re.findall(r'"([^"]+)"', body)
            for name, body in re.findall(
                r"inline constexpr const char\* (\w+ParameterNames)\[\] = \{(.*?)\};",
                old_pages,
                re.DOTALL,
            )
        }
        for page_name, id_array, name_array in re.findall(
            r'\{\s*"([^"]+)",\s*(\w+ParameterIds),\s*(\w+ParameterNames),',
            old_pages,
        ):
            if id_array in old_id_arrays and name_array in old_name_arrays:
                preserved_pages[page_name] = (
                    old_id_arrays[id_array], old_name_arrays[name_array]
                )
    page_tables = [
        ("Osc", "osc_bindings"),
        ("Filter", "filter_bindings"),
        ("Filter Routing", "filter_routing_bindings"),
        ("Env", "env_bindings"),
        ("Micro Motion", "micro_motion_bindings"),
        ("LFO 1", "lfo1_bindings"),
        ("LFO 2", "lfo2_bindings"),
        ("EQ", "eq_bindings"),
        ("FX", "fx_bindings"),
        ("SuperWave L1", "superwave_l1_bindings"),
        ("SuperWave L2", "superwave_l2_bindings"),
        ("Arp", "arp_bindings"),
        ("Arp Modulation", "arp_mod_bindings"),
        ("Arp 2", "arp2_bindings"),
        ("Sequencer", "sequencer_bindings"),
        ("Global", "global_bindings"),
    ]

    page_rows: list[str] = []
    id_arrays: list[str] = []
    name_arrays: list[str] = []
    for page_index, (page_name, table_name) in enumerate(page_tables):
        if page_name not in {"Filter", "Filter Routing"} and page_name in preserved_pages:
            preserved_ids, preserved_names = preserved_pages[page_name]
            preserved_names = [
                VST_DISPLAY_NAME_OVERRIDES.get(int(ident.removeprefix("slider")), name)
                if ident.startswith("slider") else name
                for ident, name in zip(preserved_ids, preserved_names)
            ]
            if page_name in ("LFO 1", "LFO 2"):
                voice_id, voice_name, sync_id, sync_name, rate_id = (
                    ("slider439", "LFO 1 Voice Mode", "slider441", "LFO 1 BPM Sync", "slider026")
                    if page_name == "LFO 1"
                    else ("slider440", "LFO 2 Voice Mode", "slider442", "LFO 2 BPM Sync", "slider036")
                )
                for ident, label in ((voice_id, voice_name), (sync_id, sync_name)):
                    if ident in preserved_ids:
                        idx = preserved_ids.index(ident)
                        del preserved_ids[idx]
                        del preserved_names[idx]
                preserved_ids.insert(1, voice_id)
                preserved_names.insert(1, voice_name)
                if rate_id not in preserved_ids:
                    raise RuntimeError("Missing LFO frequency anchor")
                idx = preserved_ids.index(rate_id)
                preserved_ids.insert(idx, sync_id)
                preserved_names.insert(idx, sync_name)
            if page_name == "Osc":
                # VST3-only per-source saturators. Keep the original Osc order
                # intact while grouping the three sound-source selectors.
                saturation_ids = ("slider424", "slider430", "slider427",
                                  "slider425", "slider431", "slider428",
                                  "slider426", "slider432", "slider429")
                saturation_names = ("Saturation L1", "Saturation Amount L1",
                                    "Saturation Position L1", "Saturation L2",
                                    "Saturation Amount L2", "Saturation Position L2",
                                    "Saturation Noise", "Saturation Amount Noise",
                                    "Saturation Position Noise")
                selected = set(saturation_ids)
                old_pairs = [(ident, name) for ident, name in
                             zip(preserved_ids, preserved_names) if ident not in selected]
                preserved_ids = [ident for ident, _ in old_pairs]
                preserved_names = [name for _, name in old_pairs]
                insertion = (preserved_ids.index("slider050") + 1
                             if "slider050" in preserved_ids else len(preserved_ids))
                preserved_ids[insertion:insertion] = list(saturation_ids)
                preserved_names[insertion:insertion] = list(saturation_names)
                # Keyboard Scale controls sit immediately after Detune L2.
                scale_ids = ("slider436", "slider437", "slider438")
                scale_names = ("Keyboard Scale L1", "Keyboard Scale L2",
                               "Keyboard Scale Noise")
                selected_scale = set(scale_ids)
                old_pairs = [(ident, name) for ident, name in
                             zip(preserved_ids, preserved_names)
                             if ident not in selected_scale]
                preserved_ids = [ident for ident, _ in old_pairs]
                preserved_names = [name for _, name in old_pairs]
                insertion = (preserved_ids.index("slider012") + 1
                             if "slider012" in preserved_ids else len(preserved_ids))
                preserved_ids[insertion:insertion] = list(scale_ids)
                preserved_names[insertion:insertion] = list(scale_names)
            if page_name == "FX":
                # The source Lua predates LJuno's VST3-only Degrade stage.
                # Append only missing IDs: regeneration must preserve all earlier rows.
                for number, name in ((446, "Reverb Room Size"),
                                     (447, "Reverb FDN Damping"),
                                     (448, "Reverb Tail Tone"),
                                     (449, "Reverb Gain"),
                                     (450, "Reverb Gate Threshold"),
                                     (451, "Reverb Gate Decay"),
                                     (420, "Degrade Amount"), (421, "Degrade Bits"),
                                     (422, "Degrade Hold"), (423, "Degrade Jitter")):
                    param_id = f"slider{number:03d}"
                    if param_id not in preserved_ids:
                        preserved_ids.append(param_id)
                        preserved_names.append(name)
                distortion_ids = ("slider433", "slider434", "slider435")
                distortion_names = ("FX Distortion Type", "FX Distortion Amount",
                                    "FX Harmonics Even Odd")
                pairs = [(ident, name) for ident, name in zip(preserved_ids, preserved_names)
                         if ident not in distortion_ids]
                preserved_ids = list(distortion_ids) + [ident for ident, _ in pairs]
                preserved_names = list(distortion_names) + [name for _, name in pairs]
            array_name = f"page{page_index}ParameterIds"
            id_arrays.append(
                f"inline constexpr const char* {array_name}[] = {{ "
                + ", ".join(f'\"{cpp_string(value)}\"' for value in preserved_ids)
                + " };"
            )
            names_array_name = f"page{page_index}ParameterNames"
            name_arrays.append(
                f"inline constexpr const char* {names_array_name}[] = {{ "
                + ", ".join(f'\"{cpp_string(value)}\"' for value in preserved_names)
                + " };"
            )
            page_rows.append(
                f'    {{ "{cpp_string(page_name)}", {array_name}, {names_array_name}, std::size ({array_name}) }},'
            )
            continue

        table_match = re.search(
            rf"local\s+{re.escape(table_name)}\s*=\s*\{{(?P<body>.*?)\n\}}",
            lua,
            re.DOTALL,
        )
        if table_match is None:
            raise RuntimeError(f"Lua binding table not found: {table_name}")

        bindings = lua_bindings(table_match.group("body"))
        slider_ids: list[str] = []
        public_names: list[str] = []
        missing: list[str] = []
        for name, public_name in bindings:
            slider_number = parameter_by_name.get(LUA_PARAMETER_ALIASES.get(name, name))
            if slider_number is None:
                # Bypass and Wet are REAPER's host parameters, not JSFX sliders.
                missing.append(name)
                continue
            slider_ids.append(f'"slider{slider_number:03d}"')
            public_names.append(f'"{cpp_string(public_name)}"')

        if page_name == "Sequencer" and '"slider364"' in slider_ids:
            offset = slider_ids.index('"slider364"') + 1
            slider_ids.insert(offset, '"slider452"')
            public_names[ offset - 1 ] = '"Input Polyphony L1"'
            public_names.insert(offset, '"Input Polyphony L2"')

        array_name = f"page{page_index}ParameterIds"
        id_arrays.append(
            f"inline constexpr const char* {array_name}[] = {{ {', '.join(slider_ids)} }};"
        )
        names_array_name = f"page{page_index}ParameterNames"
        name_arrays.append(
            f"inline constexpr const char* {names_array_name}[] = {{ {', '.join(public_names)} }};"
        )
        page_rows.append(
            f'    {{ "{cpp_string(page_name)}", {array_name}, {names_array_name}, std::size ({array_name}) }},'
        )
        if missing:
            print(f"Skipped non-JSFX host parameters on {page_name}: {', '.join(missing)}")

    pages_content = """// Generated by Tools/generate_parameters.py from Lua PAGE_BINDINGS. Do not edit.
// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

namespace ljuno::generated
{
struct PageDescriptor
{
    const char* name;
    const char* const* parameterIds;
    const char* const* parameterNames;
    std::size_t parameterCount;
};

""" + "\n".join(id_arrays + name_arrays) + "\n\ninline constexpr PageDescriptor pages[] = {\n" + "\n".join(page_rows) + "\n};\n}\n"
    PAGES_OUTPUT.write_text(pages_content, encoding="utf-8", newline="\n")
    ensure_warm_filter_page()
    print(f"Generated {len(page_tables)} pages in {PAGES_OUTPUT}")


if __name__ == "__main__":
    main()
