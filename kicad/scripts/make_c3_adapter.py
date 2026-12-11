"""Generate the ESP32-C3 SuperMini plug-in adapter project (schematic + unrouted board).

The adapter replaces the AI-Thinker ESP32-CAM in the main board's U1 sockets:
two 1x8 male headers underneath, at the exact ESP32-CAM pin geometry, and two 1x8
female sockets on top for the SuperMini. See docs/design/esp32c3_supermini_study.md.

Run from kicad/ with KiCad's Python:
    "/c/Program Files/KiCad/9.0/bin/python.exe" scripts/make_c3_adapter.py sch
    kicad-cli sch export netlist ...   (the script runs it for you in "pcb")
    "/c/Program Files/KiCad/9.0/bin/python.exe" scripts/make_c3_adapter.py pcb

The board is left unrouted: placement, outline, nets, silkscreen and an antenna keep-out only.
"""
import json
import os
import re
import subprocess
import sys
import uuid

NAME = "adapter_c3_supermini"
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "adapters", NAME)
SYMDIR = r"C:\Program Files\KiCad\9.0\share\kicad\symbols"
FPDIR = r"C:\Program Files\KiCad\9.0\share\kicad\footprints"
KICAD_CLI = r"C:\Program Files\KiCad\9.0\bin\kicad-cli.exe"

ROOT = "6f3c2a51-0c3e-4f7e-9a3c-5c3e0a2d7b01"  # fixed so regenerating keeps the links


def uid(tag):
    return str(uuid.uuid5(uuid.UUID(ROOT), tag))


# ---------------------------------------------------------------- connections
# ESP32-CAM pin -> net, as wired on the main board (U1 at 143.2,59.08 rot 180).
# Header J1 = ESP32-CAM pins 1..8, J2 = pins 9..16. None = not connected.
J1 = ["NC", "BUZZ", "SDA", "SCL", "INT_N", "NEO_IO", "GND", "NC"]           # 1 IO4, 2 IO2 ... 8 5V
J2 = ["3V3_ROBOT", "NC", "IO0", "GND", "NC", "ESP_RX", "ESP_TX", "NC"]      # 9 3V3 ... 16 GND_3
# SuperMini, USB-C up: left row 5V G 3V3 4 3 2 1 0, right row 5 6 7 8 9 10 20 21.
J3 = ["NC", "GND", "+3V3", "BUZZ", "NC", "NC", "NC", "NC"]
J4 = ["INT_N", "SDA", "SCL", "NC", "IO0", "NEO_IO", "ESP_RX", "ESP_TX"]
PINNAMES = {
    "J1": ["IO4", "IO2", "IO14", "IO15", "IO13", "IO12", "GND", "5V"],
    "J2": ["3V3", "IO16", "IO0", "GND", "VCC", "U0R", "U0T", "GND"],
    "J3": ["5V", "GND", "3V3", "GPIO4", "GPIO3", "GPIO2", "GPIO1", "GPIO0"],
    "J4": ["GPIO5", "GPIO6", "GPIO7", "GPIO8", "GPIO9", "GPIO10", "GPIO20", "GPIO21"],
}
POWER = {"GND", "+3V3"}
# silkscreen text next to each header pin (ESP32-CAM pin order), top and bottom
HDR_LABELS = {
    "J1": ["1 nc", "2 BUZ", "3 SDA", "4 SCL", "5 INT", "6 NEO", "7 GND", "8 nc"],
    "J2": ["9 3V3", "10 nc", "11 IO0", "12 GND", "13 nc", "14 RX", "15 TX", "16 nc"],
}

HDR_M = "Connector_PinHeader_2.54mm:PinHeader_1x08_P2.54mm_Vertical"
HDR_F = "Connector_PinSocket_2.54mm:PinSocket_1x08_P2.54mm_Vertical"
JP_FP = "Jumper:SolderJumper-2_P1.3mm_Bridged_RoundedPad1.0x1.5mm"

PARTS = {
    # ref: (lib_id, value, footprint, LCSC, MPN, sch x, sch y)
    "J1": ("Connector_Generic:Conn_01x08", "ESP32-CAM pins 1-8", HDR_M, "C492407", "PZ254V-11-08P, fitted underneath", 76.2, 63.5),
    "J2": ("Connector_Generic:Conn_01x08", "ESP32-CAM pins 9-16", HDR_M, "C492407", "PZ254V-11-08P, fitted underneath", 76.2, 101.6),
    "J3": ("Connector_Generic:Conn_01x08", "SuperMini 5V..GPIO0", HDR_F, "C27438", "1x8 female header 8.5 mm", 177.8, 63.5),
    "J4": ("Connector_Generic:Conn_01x08", "SuperMini GPIO5..21", HDR_F, "C27438", "1x8 female header 8.5 mm", 177.8, 101.6),
    "JP1": ("Jumper:SolderJumper_2_Bridged", "3V3 link", JP_FP, "", "PCB solder jumper, bridged", 127.0, 139.7),
}


# ---------------------------------------------------------------- schematic helpers
def lib_symbol(lib, name):
    text = open(os.path.join(SYMDIR, lib + ".kicad_sym"), encoding="utf-8").read()
    start = text.index('\t(symbol "%s"\n' % name) + 1
    depth = 0
    for i in range(start, len(text)):
        if text[i] == "(":
            depth += 1
        elif text[i] == ")":
            depth -= 1
            if depth == 0:
                body = text[start:i + 1]
                break
    assert "(extends" not in body, name
    body = body.replace('(symbol "%s"' % name, '(symbol "%s:%s"' % (lib, name), 1)
    return "\t" + body.replace("\n", "\n\t")


def eff(hide=False, justify=None):
    s = "(effects (font (size 1.27 1.27))"
    if justify:
        s += " (justify %s)" % justify
    if hide:
        s += " (hide yes)"
    return s + ")"


def prop(name, value, x, y, hide=False):
    return '\t\t(property "%s" "%s" (at %.2f %.2f 0) %s)\n' % (name, value, x, y, eff(hide))


def symbol(ref, lib_id, value, fp, x, y, pins, lcsc="", mpn="", rot=0, power=False):
    s = "\t(symbol (lib_id \"%s\") (at %.2f %.2f %d) (unit 1) (exclude_from_sim no) (in_bom %s) (on_board %s) (dnp no)\n" % (
        lib_id, x, y, rot, "no" if power else "yes", "no" if power else "yes")
    s += "\t\t(uuid \"%s\")\n" % uid("sym " + ref)
    if power:
        s += prop("Reference", ref, x, y + 3.81, hide=True)
        s += prop("Value", value, x, y + (-3.81 if value.startswith("+") else 3.81))
    else:
        s += prop("Reference", ref, x, y - 13.97)
        s += prop("Value", value, x, y + 15.24 if lib_id.endswith("08") else y - 3.81)
    s += prop("Footprint", fp, x, y, hide=True)
    s += prop("Datasheet", "", x, y, hide=True)
    s += prop("Description", "", x, y, hide=True)
    if not power:
        s += prop("LCSC", lcsc, x, y, hide=True)
        s += prop("LCSC_status", "ok" if lcsc else "not needed", x, y, hide=True)
        s += prop("MPN", mpn, x, y, hide=True)
    for p in pins:
        s += '\t\t(pin "%s" (uuid "%s"))\n' % (p, uid("pin %s %s" % (ref, p)))
    s += '\t\t(instances (project "%s" (path "/%s" (reference "%s") (unit 1))))\n\t)\n' % (NAME, ROOT, ref)
    return s


def wire(x1, y1, x2, y2):
    return '\t(wire (pts (xy %.2f %.2f) (xy %.2f %.2f)) (stroke (width 0) (type default)) (uuid "%s"))\n' % (
        x1, y1, x2, y2, uid("w %.2f %.2f %.2f %.2f" % (x1, y1, x2, y2)))


def label(name, x, y):
    return '\t(label "%s" (at %.2f %.2f 180) (fields_autoplaced yes) %s (uuid "%s"))\n' % (
        name, x, y, eff(justify="right bottom"), uid("lbl %s %.2f %.2f" % (name, x, y)))


def noconn(x, y):
    return '\t(no_connect (at %.2f %.2f) (uuid "%s"))\n' % (x, y, uid("nc %.2f %.2f" % (x, y)))


def text(t, x, y):
    t = t.replace('"', '\\"').replace("\n", "\\n")
    return '\t(text "%s" (exclude_from_sim no) (at %.2f %.2f 0) %s (uuid "%s"))\n' % (
        t, x, y, eff(justify="left top"), uid("txt %.2f %.2f" % (x, y)))


PWR_N = [0]


def power(net, x, y):
    PWR_N[0] += 1
    ref = "#PWR%02d" % PWR_N[0]
    return symbol(ref, "power:" + net, net, "", x, y, ["1"], power=True)


def make_sch():
    os.makedirs(OUT, exist_ok=True)
    body = ""
    flags = 0
    for ref, nets in (("J1", J1), ("J2", J2), ("J3", J3), ("J4", J4)):
        lib_id, value, fp, lcsc, mpn, x, y = PARTS[ref]
        body += symbol(ref, lib_id, value, fp, x, y, [str(i + 1) for i in range(8)], lcsc, mpn)
        for i, net in enumerate(nets):
            px, py = x - 5.08, y - 7.62 + 2.54 * i            # pin i+1 end (symbol y is up)
            body += text(PINNAMES[ref][i], x + 3.81, py - 0.635)
            if net == "NC":
                body += noconn(px, py)
                continue
            ex = px - 7.62
            body += wire(px, py, ex, py)
            if net in POWER:
                body += power(net, ex, py)
            else:
                body += label(net, ex, py)
    # 3V3 link: robot 3V3 rail <-> SuperMini 3V3 (cut it to power the SuperMini from USB alone)
    lib_id, value, fp, lcsc, mpn, x, y = PARTS["JP1"]
    body += symbol("JP1", lib_id, value, fp, x, y, ["1", "2"], lcsc, mpn)
    body += wire(x - 3.81, y, x - 11.43, y) + label("3V3_ROBOT", x - 11.43, y)
    body += wire(x + 3.81, y, x + 11.43, y) + power("+3V3", x + 11.43, y)
    # power flags: nothing on the adapter drives the rails, the main board does
    for net, fx, fy in (("+3V3", 157.48, 139.7), ("GND", 170.18, 139.7)):
        flags += 1
        body += symbol("#FLG%02d" % flags, "power:PWR_FLAG", "PWR_FLAG", "", fx, fy, ["1"], power=True)
        body += wire(fx, fy, fx, fy + 5.08) + power(net, fx, fy + 5.08)
    body += text(
        "ESP32-C3 SuperMini plug-in adapter for the 4WD camera robot.\n"
        "Plugs into the ESP32-CAM sockets (U1) of the main board; nothing changes on the main board.\n"
        "J1/J2: male headers underneath, same geometry as the ESP32-CAM pins.\n"
        "J3/J4: female sockets on top for the SuperMini (component side up, USB-C toward the right edge, antenna left).\n"
        "JP1 bridged: SuperMini runs from the robot 3V3 rail. Cut JP1 to keep USB power off the robot rail.\n"
        "Not connected on purpose: ESP32-CAM 5V/VCC (pins 8, 13), IO4, IO16, GND_3 (pin 16) and SuperMini 5V.\n"
        "Unused SuperMini GPIO: 0, 1, 2, 3, 8.", 25.4, 152.4)
    libs = "".join(lib_symbol(l, n) + "\n" for l, n in (
        ("Connector_Generic", "Conn_01x08"), ("Jumper", "SolderJumper_2_Bridged"),
        ("power", "+3V3"), ("power", "GND"), ("power", "PWR_FLAG")))
    sch = ("(kicad_sch\n\t(version 20250114)\n\t(generator \"eeschema\")\n\t(generator_version \"9.0\")\n"
           "\t(uuid \"%s\")\n\t(paper \"A4\")\n"
           "\t(title_block (title \"ESP32-C3 SuperMini adapter\") (date \"2026-12-08\") (rev \"v1\") (company \"workshop-diy\"))\n"
           "\t(lib_symbols\n%s\t)\n%s"
           "\t(sheet_instances (path \"/\" (page \"1\")))\n\t(embedded_fonts no)\n)\n") % (ROOT, libs, body)
    open(os.path.join(OUT, NAME + ".kicad_sch"), "w", encoding="utf-8", newline="\n").write(sch)
    pro = os.path.join(OUT, NAME + ".kicad_pro")
    if not os.path.exists(pro):
        json.dump({"meta": {"filename": NAME + ".kicad_pro", "version": 3},
                   "sheets": [[ROOT, "Root"]]}, open(pro, "w"), indent=2)
    print("schematic written")


# ---------------------------------------------------------------- board
# Coordinates are those of the main board, so the adapter overlays U1 exactly:
# ESP32-CAM pin 1 at (143.2, 59.08), pins 1-8 going +y; pin 9 at (120.34, 76.86), pins 9-16 going -y.
CAM_X1, CAM_X2, CAM_Y0 = 143.2, 120.34, 59.08
OUTLINE = (118.27, 41.0, 145.27, 81.5)          # ESP32-CAM outline, 27 x 40.5 mm
C3_ROW_F, C3_ROW_R, C3_X1 = 42.88, 58.12, 140.66  # SuperMini rows (15.24 apart), USB end at +x
# Component side up, USB-C up: GPIO5..21 is the LEFT column, 5V..GPIO0 the RIGHT one (protosupplies pinout).
# Turned so USB-C points +x, the left column lands on the front row (J4), the right column on the rear row (J3).


def parse_netlist(path):
    """{(ref, pad): net} from a kicad-cli s-expression netlist."""
    txt = open(path, encoding="utf-8").read()
    out = {}
    for blk in re.split(r'\(net\s+\(code', txt)[1:]:
        name = re.search(r'\(name "([^"]*)"\)', blk).group(1)
        for r, p in re.findall(r'\(node\s+\(ref "([^"]+)"\)\s+\(pin "([^"]+)"\)', blk):
            out[(r, p)] = name
    return out


def make_pcb():
    import pcbnew
    sch = os.path.join(OUT, NAME + ".kicad_sch")
    net_path = os.path.join(OUT, NAME + ".net")
    subprocess.run([KICAD_CLI, "sch", "export", "netlist", "-o", net_path, sch], check=True)
    pad_net = parse_netlist(net_path)
    os.remove(net_path)

    board = pcbnew.BOARD()
    mm = pcbnew.FromMM
    nets = {}
    for name in sorted(set(pad_net.values())):
        n = pcbnew.NETINFO_ITEM(board, name)
        board.Add(n)
        nets[name] = n

    def place(ref, fp_id, pad1, pad2, bottom, value, sym_lcsc):
        lib, name = fp_id.split(":")
        fp = pcbnew.FootprintLoad(os.path.join(FPDIR, lib + ".pretty"), name)
        fp.SetReference(ref)
        fp.SetValue(value)
        board.Add(fp)
        if bottom:
            fp.Flip(fp.GetPosition(), pcbnew.FLIP_DIRECTION_TOP_BOTTOM)
        for rot in (0, 90, 180, 270):
            fp.SetOrientationDegrees(rot)
            fp.SetPosition(pcbnew.VECTOR2I(0, 0))
            p1 = fp.FindPadByNumber("1").GetPosition()
            fp.SetPosition(pcbnew.VECTOR2I(mm(pad1[0]) - p1.x, mm(pad1[1]) - p1.y))
            if pad2 is None:
                break
            q = fp.FindPadByNumber("2").GetPosition()
            if abs(q.x - mm(pad2[0])) < 1000 and abs(q.y - mm(pad2[1])) < 1000:
                break
        else:
            raise SystemExit("no orientation for " + ref)
        sid = uid("sym " + ref)
        fp.SetPath(pcbnew.KIID_PATH("/" + sid))
        for k, v in sym_lcsc.items():
            fp.SetField(k, v)
            fp.GetFieldByName(k).SetVisible(False)
        for pad in fp.Pads():
            n = pad_net.get((ref, pad.GetNumber()))
            if n:
                pad.SetNet(nets[n])
        return fp

    for ref, x, step in (("J1", CAM_X1, 1), ("J2", CAM_X2, -1)):
        y1 = CAM_Y0 if step == 1 else CAM_Y0 + 7 * 2.54
        _, value, fp_id, lcsc, mpn, _, _ = PARTS[ref]
        place(ref, fp_id, (x, y1), (x, y1 + step * 2.54), True, value,
              {"LCSC": lcsc, "LCSC_status": "ok", "MPN": mpn})
    for ref, y in (("J3", C3_ROW_R), ("J4", C3_ROW_F)):
        _, value, fp_id, lcsc, mpn, _, _ = PARTS[ref]
        fp = place(ref, fp_id, (C3_X1, y), (C3_X1 - 2.54, y), False, value,
                   {"LCSC": lcsc, "LCSC_status": "ok", "MPN": mpn})
        r = fp.Reference()                          # park it at the free left end of the row
        r.SetPosition(pcbnew.VECTOR2I(mm(119.7), mm(y if y == C3_ROW_F else 55.2)))
        r.SetTextAngleDegrees(90)
    _, value, fp_id, lcsc, mpn, _, _ = PARTS["JP1"]
    jp = place("JP1", fp_id, (131.77 - 0.65, 66.04), None, False, value,
               {"LCSC": "", "LCSC_status": "not needed", "MPN": mpn})

    # outline: the ESP32-CAM rectangle, with the board cut away under the SuperMini's chip antenna.
    # The antenna sits at the module's left end, between the two socket rows (about x 120.5-123.5,
    # y 49-52), right above the main board's ANTENNA_KEEPOUT (x 115.8-147.8, y 37.3-52.8).
    # Notch: x < 121.3 from the front edge to y 57.2. Slot: x 121.3-124.6, y 46.2-55.0
    # (clear of the socket bodies, the J2 pin 16 pad and the pin labels).
    x0, y0, x1, y1 = OUTLINE
    pts = [(121.3, y0), (x1, y0), (x1, y1), (x0, y1), (x0, 57.2), (121.3, 57.2), (121.3, 55.0),
           (124.6, 55.0), (124.6, 46.2), (121.3, 46.2)]
    for a, b in zip(pts, pts[1:] + pts[:1]):
        seg = pcbnew.PCB_SHAPE(board)
        seg.SetShape(pcbnew.SHAPE_T_SEGMENT)
        seg.SetStart(pcbnew.VECTOR2I(mm(a[0]), mm(a[1])))
        seg.SetEnd(pcbnew.VECTOR2I(mm(b[0]), mm(b[1])))
        seg.SetLayer(pcbnew.Edge_Cuts)
        seg.SetWidth(mm(0.1))
        board.Add(seg)

    # no copper near the antenna end either (what is left of the board there)
    ka = pcbnew.ZONE(board)
    ka.SetIsRuleArea(True)
    ka.SetDoNotAllowTracks(True)
    ka.SetDoNotAllowVias(True)
    ka.SetDoNotAllowCopperPour(True)
    ka.SetDoNotAllowPads(False)
    ka.SetDoNotAllowFootprints(False)
    ls = pcbnew.LSET()
    ls.AddLayer(pcbnew.F_Cu)
    ls.AddLayer(pcbnew.B_Cu)
    ka.SetLayerSet(ls)
    ka.SetZoneName("SuperMini antenna keep-out")
    ol = ka.Outline()
    ol.NewOutline()
    for px, py in ((x0, y0), (121.6, y0), (121.6, 44.4), (127.5, 44.4), (127.5, 56.6), (121.6, 56.6),
                   (121.6, 57.6), (x0, 57.6)):
        ol.Append(mm(px), mm(py))
    board.Add(ka)

    def silk(t, x, y, size=1.0, layer=pcbnew.F_SilkS, rot=0):
        tx = pcbnew.PCB_TEXT(board)
        tx.SetText(t)
        tx.SetLayer(layer)
        tx.SetPosition(pcbnew.VECTOR2I(mm(x), mm(y)))
        tx.SetTextSize(pcbnew.VECTOR2I(mm(size), mm(size)))
        tx.SetTextThickness(mm(size * 0.15))
        tx.SetTextAngleDegrees(rot)
        if layer == pcbnew.B_SilkS:
            tx.SetMirrored(True)
        board.Add(tx)

    def both(t, x, y, size):
        for layer in (pcbnew.F_SilkS, pcbnew.B_SilkS):
            silk(t, x, y, size, layer)

    def width(t, size):
        return len(t) * size * 0.85

    # every pin labelled, on the top and the bottom
    for i, n in enumerate(["5V", "G", "3V3", "4", "3", "2", "1", "0"]):          # J3, rear row
        both(n, C3_X1 - 2.54 * i, C3_ROW_R - 2.2, 0.8)
    for i, n in enumerate(["5", "6", "7", "8", "9", "10", "20", "21"]):          # J4, front row
        both(n, C3_X1 - 2.54 * i, C3_ROW_F + 2.2, 0.8)
    s = 0.7
    for i, n in enumerate(HDR_LABELS["J1"]):                                     # right column
        y = CAM_Y0 + 2.54 * i + (0.9 if i == 0 else 0)                          # pin 1: below the J3 body
        both(n, CAM_X1 - 1.6 - width(n, s) / 2, y, s)
    for i, n in enumerate(HDR_LABELS["J2"]):                                     # left column, pin 9 at the rear
        y = CAM_Y0 + 7 * 2.54 - 2.54 * i + (0.9 if i == 7 else 0)               # pin 16: below the J3 body
        both(n, CAM_X2 + 1.6 + width(n, s) / 2, y, s)
    silk("ESP32-C3 SuperMini", 134.2, 50.5, 0.8)
    silk("USB-C >", 140.3, 54.0, 0.8)
    silk("ANT", 126.2, 50.5, 0.8, rot=90)
    silk("C3 adapter v1", 131.77, 74.0, 1.0)
    silk("1", CAM_X1, CAM_Y0 - 1.9, 0.8)
    silk("9", CAM_X2, CAM_Y0 + 7 * 2.54 + 1.9, 0.8)
    silk("JP1: cut = USB only", 131.77, 68.5, 0.7)
    silk("C3 adapter v1 - plugs into U1", 131.77, 79.5, 0.8, layer=pcbnew.B_SilkS)

    path = os.path.join(OUT, NAME + ".kicad_pcb")
    pcbnew.SaveBoard(path, board)
    # footprints need the sheet name/file next to their path, as eeschema writes them
    txt = open(path, encoding="utf-8").read()
    txt = re.sub(r'(\(path "/[0-9a-f-]+"\))', r'\1\n\t\t(sheetname "/")\n\t\t(sheetfile "%s.kicad_sch")' % NAME, txt)
    open(path, "w", encoding="utf-8", newline="\n").write(txt)
    for fp in board.GetFootprints():
        print(fp.GetReference(), fp.GetLayerName(), fp.GetOrientationDegrees(),
              [(p.GetNumber(), round(pcbnew.ToMM(p.GetPosition().x), 2), round(pcbnew.ToMM(p.GetPosition().y), 2), p.GetNetname())
               for p in fp.Pads()])
    print("board written")


if __name__ == "__main__":
    {"sch": make_sch, "pcb": make_pcb}[sys.argv[1]]()
