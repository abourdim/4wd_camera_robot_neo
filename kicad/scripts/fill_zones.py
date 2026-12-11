"""Fill the copper zones of the saved board (filling inside gen_pcb, on a board built in memory, crashes pcbnew 9).
A GND pad whose thermal relief ends up with fewer than 2 spokes (DRC starved_thermal, pad crowded by its
neighbours) is joined to the plane solid instead, and the zones are filled again."""
import sys, json, os, subprocess, tempfile, pcbnew
f = sys.argv[1] if len(sys.argv) > 1 else r'D:/work/dev/16_workshop/1000_share/01_new_design/kicad/4wd_camera_robot_neo.kicad_pcb'
CLI = r'C:/Program Files/KiCad/9.0/bin/kicad-cli.exe'


def fill():
    b = pcbnew.LoadBoard(f)
    b.BuildConnectivity()
    pcbnew.ZONE_FILLER(b).Fill(b.Zones())
    b.Save(f)
    return b


def starved():
    out = os.path.join(tempfile.gettempdir(), 'fill_zones_drc.json')
    subprocess.run([CLI, 'pcb', 'drc', '--format', 'json', '-o', out, f], capture_output=True)
    rep = json.load(open(out, encoding='utf-8'))
    pads = []
    for v in rep.get('violations', []):
        if v.get('type') == 'starved_thermal':
            for it in v.get('items', []):
                d = it.get('description', '')
                if d.startswith('Pad '):
                    pads.append(d)              # "Pad 2 [GND] of C14 on F.Cu"
    return pads


b = fill()
fixed = []
for d in starved():
    num, ref = d.split()[1], d.split(' of ')[1].split()[0]
    fixed.append(ref + '.' + num)
if fixed:
    b = pcbnew.LoadBoard(f)
    for fp in b.GetFootprints():
        for pad in fp.Pads():
            if fp.GetReference() + '.' + pad.GetNumber() in fixed:
                pad.SetLocalZoneConnection(pcbnew.ZONE_CONNECTION_FULL)
    b.Save(f)
    b = fill()
zs = [z for z in b.Zones() if not z.GetIsRuleArea()]
print('filled', len(zs), 'zones:', ', '.join('%s %.0f mm2' % (z.GetZoneName(), z.GetFilledArea() / 1e12) for z in zs),
      '| pads made solid for lack of thermal spokes:', fixed)
