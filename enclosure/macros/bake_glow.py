"""Headless emissive baker for the Shiun puck assembly.

`glow_demo.FCMacro` works from inside a live FreeCAD GUI — but if you
just want to persist a mood into the .FCStd so the file opens already
lit, freecadcmd alone won't do it: in pure console mode no ViewObject
is attached, and ShapeAppearance writes are no-ops.

This script bridges that gap. It runs the FreeCAD GUI under
QT_QPA_PLATFORM=offscreen so the ViewObject infrastructure exists,
opens the assembly, sets EmissiveColor on the LED / halo / light guide
/ e-paper face, saves, and exits without ever drawing a window.

Usage:
    QT_QPA_PLATFORM=offscreen freecadcmd enclosure/macros/bake_glow.py
or just:
    GLOW_MOOD=stable QT_QPA_PLATFORM=offscreen freecadcmd \
        enclosure/macros/bake_glow.py

Moods: stable (green), drifting (amber), rapid (red, default), morning
(halo off, e-paper warm white).

The runtime point-light injection lives in glow_demo.FCMacro, not here.
"""

import os
import sys

os.environ.setdefault("QT_QPA_PLATFORM", "offscreen")

import FreeCAD as App  # noqa: E402
import FreeCADGui as Gui  # noqa: E402

try:
    Gui.showMainWindow()
except Exception as exc:  # pragma: no cover - environment-dependent
    print(f"showMainWindow failed: {exc}")
    sys.exit(2)

_HERE = os.path.dirname(os.path.abspath(__file__))
EXPORTS = os.path.join(os.path.dirname(_HERE), "exports")
FCSTD = os.path.join(EXPORTS, "shiun_puck.FCStd")

if not os.path.exists(FCSTD):
    print(f"no {FCSTD} — build the assembly first")
    sys.exit(1)

PALETTES = {
    "stable":   {"led": (0.20, 1.00, 0.30), "halo": (0.20, 1.00, 0.30),
                 "epaper": (0.0, 0.0, 0.0), "guide": (0.20, 1.00, 0.30)},
    "drifting": {"led": (1.00, 0.55, 0.10), "halo": (1.00, 0.55, 0.10),
                 "epaper": (0.0, 0.0, 0.0), "guide": (1.00, 0.55, 0.10)},
    "rapid":    {"led": (1.00, 0.20, 0.10), "halo": (1.00, 0.20, 0.10),
                 "epaper": (1.00, 0.65, 0.45), "guide": (1.00, 0.20, 0.10)},
    "morning":  {"led": (0.0, 0.0, 0.0), "halo": (0.0, 0.0, 0.0),
                 "epaper": (0.96, 0.94, 0.88), "guide": (0.0, 0.0, 0.0)},
}
MOOD = os.environ.get("GLOW_MOOD", "rapid").lower()
if MOOD not in PALETTES:
    print(f"unknown GLOW_MOOD={MOOD!r}; defaulting to rapid")
    MOOD = "rapid"
palette = PALETTES[MOOD]


def set_glow(doc, obj_name, rgb, transparency=None):
    obj = doc.getObject(obj_name)
    if obj is None or obj.ViewObject is None:
        print(f"  ! {obj_name} skipped (missing or no ViewObject)")
        return
    if not any(rgb):
        # Mood says "off" — fall back to a neutral subtle colour.
        try:
            obj.ViewObject.Transparency = 0
        except Exception:
            pass
        return
    vo = obj.ViewObject
    r, g, b = rgb
    try:
        apps = list(vo.ShapeAppearance) or [App.Material()]
        mat = apps[0]
        mat.EmissiveColor = (r, g, b, 0.0)
        mat.DiffuseColor = (min(1.0, r * 0.6 + 0.1),
                            min(1.0, g * 0.6 + 0.1),
                            min(1.0, b * 0.6 + 0.1),
                            0.0)
        mat.AmbientColor = (r * 0.2, g * 0.2, b * 0.2, 0.0)
        vo.ShapeAppearance = apps
    except Exception as exc:
        print(f"  ! ShapeAppearance failed for {obj_name} ({exc}); using ShapeColor")
        try:
            vo.ShapeColor = rgb
        except Exception:
            pass
    if transparency is not None:
        try:
            vo.Transparency = int(transparency)
        except Exception:
            pass
    print(f"  + {obj_name}: rgb={rgb} transparency={transparency}")


doc = App.openDocument(FCSTD)
Gui.updateGui()
print(f"opened {FCSTD} (mood={MOOD})")

set_glow(doc, "LED1_rgb_status", palette["led"], transparency=10)
set_glow(doc, "light_pipe", palette["halo"], transparency=40)
set_glow(doc, "light_guide_hint", palette["guide"], transparency=55)
set_glow(doc, "DS1_epaper_panel_face", palette["epaper"], transparency=0)

doc.recompute()
Gui.updateGui()
doc.save()
print(f"saved {doc.FileName}")

App.closeDocument(doc.Name)
try:
    Gui.getMainWindow().close()
except Exception:
    pass
sys.exit(0)
