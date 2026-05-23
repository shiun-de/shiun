"""Shared dimensions and helpers for the Shiun puck enclosure macros.

Import from sibling macros via:

    import os, sys
    sys.path.insert(0, os.path.dirname(__file__))
    import common

All units are millimetres. Keep this file the single source of truth for
parameters; tweak constants here and re-run shiun_puck.FCMacro to regenerate.
"""

# ---------------------------------------------------------------------------
# Body dimensions
# ---------------------------------------------------------------------------
OUTER_DIAMETER = 80.0        # overall puck OD
HEIGHT = 25.0                # overall puck height
WALL = 1.6                   # nominal wall thickness for shells
CLEARANCE = 0.2              # sliding-fit clearance (0.1 for press fits)
FILLET_R = 10.0              # body fillet, wraps top and bottom edges
PARTING_Z = HEIGHT / 2 - 1.0  # equator parting line, 1 mm below middle

# ---------------------------------------------------------------------------
# Top dome
# ---------------------------------------------------------------------------
DOME_FLAT_TOP_R = 26.0       # radius of the flat-ish plateau where e-paper sits
EPAPER_W = 27.6              # 1.54" e-paper active area width
EPAPER_H = 27.6              # 1.54" e-paper active area height
EPAPER_RECESS = 0.4          # recess depth so the display reads as inset
ALS_WINDOW_D = 4.0           # ambient-light sensor window diameter
ALS_WINDOW_OFFSET = 18.0     # mm from puck center to ALS window center

# ---------------------------------------------------------------------------
# Bottom pad
# ---------------------------------------------------------------------------
TPE_PAD_D = 62.0             # recessed pad for TPE non-slip insert
TPE_PAD_DEPTH = 1.0          # pad recess depth
WORDMARK_W = 14.0            # wordmark width on bottom pad
WORDMARK_DEPTH = 0.3         # debossed depth of the wordmark

# ---------------------------------------------------------------------------
# USB-C
# ---------------------------------------------------------------------------
USBC_W = 9.2                 # cutout width (rounded slot)
USBC_H = 3.4                 # cutout height
USBC_FILLET = 1.0            # slot corner radius
USBC_Z_OFFSET = 4.0          # mm above parting line; cable tilts downward

# ---------------------------------------------------------------------------
# Light pipe (halo)
# ---------------------------------------------------------------------------
HALO_INNER_D = OUTER_DIAMETER - 2 * WALL - 2.0  # 2 mm inside the wall
HALO_OUTER_D = OUTER_DIAMETER - 2 * WALL
HALO_HEIGHT = 2.0            # vertical channel for the acrylic ring
HALO_GAP_DEG = 20.0          # angular gap at the back for USB-C area

# ---------------------------------------------------------------------------
# PCB carrier
# ---------------------------------------------------------------------------
PCB_W = 50.0                 # PCB width
PCB_H = 50.0                 # PCB height
PCB_THICKNESS = 1.6
PCB_Z_FROM_TOP = 4.0         # PCB top face this far below inside of top shell
BATT_W = 50.0                # battery pocket width
BATT_H = 35.0                # battery pocket length
BATT_THICKNESS = 6.5         # battery + protection PCB stackup

# ---------------------------------------------------------------------------
# Dummy PCB placement (visualization only — real layout owned by KiCad)
# ---------------------------------------------------------------------------
PCB_TOP_Z = 13.0             # PCB top face z in the assembled puck. Chosen so
                             # the LED sits at the same vertical band as the
                             # halo light pipe (parting line + halo height).

# Component placement on the PCB top face. Origin is the PCB centre.
# +X right, +Y towards e-paper FPC edge ("front" of the puck).
MCU_POS = (-8.0, 0.0)        # STM32L476 LQFP-64 (~10x10 mm)
MCU_SIZE = (10.0, 10.0, 1.4)
SCD41_POS = (12.0, 12.0)     # away from MCU heat, near edge for clean intake
SCD41_SIZE = (10.1, 10.1, 4.5)
VEML_POS = (ALS_WINDOW_OFFSET, 0.0)  # aligned with ALS window in top shell
VEML_SIZE = (2.0, 2.0, 0.8)
LED_POS = (0.0, -22.0)       # front edge of PCB, light guide carries to halo
LED_SIZE = (1.6, 1.6, 0.6)
USBC_POS = (0.0, -23.0)      # back edge of PCB, mid-mount
USBC_SIZE = (9.0, 7.3, 3.0)
LSE_POS = (-18.0, -7.0)      # near MCU, away from PWM/I2C noise
LSE_SIZE = (3.2, 1.5, 0.9)
TOUCH_POS = (-15.0, 17.0)    # top-left, copper pad area
TOUCH_R = 6.0
FPC_POS = (0.0, 22.0)        # e-paper FPC connector on top PCB edge
FPC_SIZE = (12.0, 3.0, 2.0)

# E-paper panel — floats above the PCB against the top shell viewport.
EPAPER_PANEL_Z = 22.4        # near the inside of the dome plateau
EPAPER_PANEL_THK = 1.3


def get_or_create_doc(name="shiun"):
    """Return the active doc named ``name``, creating it if needed."""
    import FreeCAD as App
    doc = App.ActiveDocument
    if doc is None or doc.Name != name:
        # Look for an existing doc with this name before making a new one.
        existing = None
        try:
            existing = App.getDocument(name)
        except Exception:
            existing = None
        if existing is not None:
            App.setActiveDocument(name)
            doc = App.ActiveDocument
        else:
            doc = App.newDocument(name)
    return doc


def fillet_all_edges(shape, radius):
    """Apply a uniform fillet to every edge of a shape.

    Returns the input unchanged if it has no edges or if the fillet operation
    raises (e.g. radius too large for the local geometry).
    """
    edges = list(shape.Edges) if hasattr(shape, "Edges") else []
    if not edges:
        return shape
    try:
        return shape.makeFillet(radius, edges)
    except Exception:
        return shape


def fillet_edges_where(shape, radius, predicate):
    """Fillet only edges for which ``predicate(edge)`` returns True.

    ``predicate`` receives a Part.Edge. Useful for filleting just the bottom
    outer edge or just inside floor corners.
    """
    edges = [e for e in shape.Edges if predicate(e)]
    if not edges:
        return shape
    try:
        return shape.makeFillet(radius, edges)
    except Exception:
        return shape


def rounded_slot(width, height, depth, fillet):
    """Return a solid rounded-rectangle slot of given outer dims and depth.

    Built procedurally from a wire so we avoid Sketcher entirely. The slot
    is centred on the origin, extruded along +Z by ``depth``.
    """
    import Part
    from FreeCAD import Vector

    w = width / 2.0
    h = height / 2.0
    r = min(fillet, w, h)

    # Eight points forming the rounded rectangle (corners replaced by arcs).
    p1 = Vector(-w + r, -h, 0)
    p2 = Vector(w - r, -h, 0)
    p3 = Vector(w, -h + r, 0)
    p4 = Vector(w, h - r, 0)
    p5 = Vector(w - r, h, 0)
    p6 = Vector(-w + r, h, 0)
    p7 = Vector(-w, h - r, 0)
    p8 = Vector(-w, -h + r, 0)

    # Arc midpoints (on the corner-radius circle).
    a_br = Vector(w - r + r * 0.70710678, -h + r - r * 0.70710678, 0)
    a_tr = Vector(w - r + r * 0.70710678, h - r + r * 0.70710678, 0)
    a_tl = Vector(-w + r - r * 0.70710678, h - r + r * 0.70710678, 0)
    a_bl = Vector(-w + r - r * 0.70710678, -h + r - r * 0.70710678, 0)

    edges = [
        Part.LineSegment(p1, p2).toShape(),
        Part.Arc(p2, a_br, p3).toShape(),
        Part.LineSegment(p3, p4).toShape(),
        Part.Arc(p4, a_tr, p5).toShape(),
        Part.LineSegment(p5, p6).toShape(),
        Part.Arc(p6, a_tl, p7).toShape(),
        Part.LineSegment(p7, p8).toShape(),
        Part.Arc(p8, a_bl, p1).toShape(),
    ]
    wire = Part.Wire(edges)
    face = Part.Face(wire)
    return face.extrude(Vector(0, 0, depth))


def wedge_solid(angle_deg, outer_r, height, z=0.0):
    """Build a wedge solid (pie slice) centred on the Z axis.

    Used to subtract the gap in the halo light pipe. The wedge spans
    [-angle/2, +angle/2] around the +X axis; rotate after construction
    to point the gap wherever you need it.
    """
    import math
    import Part
    from FreeCAD import Vector

    half = math.radians(angle_deg / 2.0)
    # Slightly oversize so boolean subtraction is robust.
    r = outer_r + 1.0

    p_center = Vector(0, 0, z)
    p_a = Vector(r * math.cos(-half), r * math.sin(-half), z)
    p_b = Vector(r * math.cos(half), r * math.sin(half), z)
    p_mid = Vector(r * math.cos(0.0), r * math.sin(0.0), z)

    edges = [
        Part.LineSegment(p_center, p_a).toShape(),
        Part.Arc(p_a, p_mid, p_b).toShape(),
        Part.LineSegment(p_b, p_center).toShape(),
    ]
    wire = Part.Wire(edges)
    face = Part.Face(wire)
    return face.extrude(Vector(0, 0, height))
