# Shiun enclosure

Parametric FreeCAD macros for the Shiun bedside CO2/temperature/humidity
monitor. The design is a low-slung 80 mm puck with a soft-dome top, a flush
1.54" e-paper viewport, and an acrylic halo light pipe at the equator.

## Prerequisites

- **FreeCAD 1.0 or newer.** The macros use the procedural `Part` workbench
  only - no Sketcher, no PartDesign, no GUI selection state. They run the
  same way on Linux, macOS, and Windows.
- Optional: a system font (DejaVu Sans Bold is auto-detected on Linux) for
  the debossed `SHIUN` wordmark on the bottom pad. If no font is found the
  macro falls back to a chevron mark - swap it out by editing
  `shiun_base.FCMacro`.

## One-shot build

From the repository root:

```sh
freecad --console enclosure/macros/shiun_puck.FCMacro
```

This creates a fresh document named `shiun` containing four named parts:
`base`, `top`, `light_pipe`, `pcb_carrier`. A summary is printed to the
report view.

## GUI workflow

1. Launch FreeCAD.
2. **Macro -> Macros... -> Add Path** and point at `enclosure/macros/`.
3. Pick `shiun_puck.FCMacro` from the list and click **Execute**.
4. The assembly will appear in the 3D view. The macro switches to an
   isometric view and fits-all automatically when a GUI is attached.

You can also run each sub-macro individually (`shiun_base.FCMacro`,
`shiun_top.FCMacro`, `light_pipe.FCMacro`, `pcb_carrier.FCMacro`) if you
only want to iterate on one part.

## Tuning parameters

All dimensions live at the top of `enclosure/macros/common.py`. Edit a
value (for example, `OUTER_DIAMETER` or `EPAPER_RECESS`) and re-run
`shiun_puck.FCMacro`. The macro closes any open document named `shiun`
before rebuilding, so re-running is idempotent.

Key constants:

| Constant            | Purpose                                          |
|---------------------|--------------------------------------------------|
| `OUTER_DIAMETER`    | overall puck outer diameter (80 mm default)      |
| `HEIGHT`            | overall puck height (25 mm default)              |
| `WALL`              | shell wall thickness (1.6 mm)                    |
| `CLEARANCE`         | sliding-fit clearance (0.2 mm)                   |
| `FILLET_R`          | wraparound body fillet (10 mm)                   |
| `PARTING_Z`         | equator parting line                             |
| `EPAPER_W` / `_H`   | e-paper viewport opening                         |
| `EPAPER_RECESS`     | recess so the display reads as inset             |
| `HALO_GAP_DEG`      | angular gap in the halo at the back              |
| `PCB_W` / `PCB_H`   | internal PCB size                                |
| `BATT_*`            | battery pocket dimensions                        |

## Exporting STL for printing

1. Open the document built by `shiun_puck.FCMacro`.
2. Select a part in the tree (`base`, `top`, `light_pipe`, or `pcb_carrier`).
3. **File -> Export** and choose **STL Mesh (\*.stl)**.
4. In the export dialog, set the deviation/tolerance to **0.1 mm** and
   uncheck **ASCII** (binary STLs are smaller and slice faster).

## Print orientation recommendations

- **Top shell:** dome down on a brim or raft. The dome is the visible
  surface, so this keeps print lines off the user-facing side. Supports
  required only on the inner snap groove and the e-paper recess overhang.
- **Base:** open side up. The bottom pad and wordmark print cleanly on the
  first layer; no supports needed.
- **Light pipe:** print side-on (axis horizontal). With clear PETG at
  0.1 mm layer height this part is support-free and the layer lines act as
  micro-diffusers.
- **PCB carrier:** flat side down. Snap-fit hooks may need a small support
  blocker depending on slicer.

## Production note

The macros target print-validation, not injection moulding. For production
tooling we expect to:

- Move the parting line slightly off the equator to hide it under the halo
  channel.
- Add a 0.5-1 deg draft angle on the vertical side walls.
- Replace the snap lip with a proper undercut keyed to the chosen tooling
  steel.

These changes belong in a future `shiun_puck_production.FCMacro` and are
out of scope for the first demo build.
