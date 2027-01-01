"""Makes host/tablets.h from the tablet list of OpenTabletDriver.

python3 -I tools/tablets.py OPENTABLETDRIVER_FOLDER > host/tablets.h
"""
import base64, glob, itertools, json, os, re, sys

FORMATS = {
    "TabletReportParser": ("PLAIN", 0), "SkipByteTabletReportParser": ("PLAIN", 1),
    "UCLogicReportParser": ("UCLOGIC", 0), "UCLogicTiltReportParser": ("UCLOGIC_TILT", 0), "UCLogicV1ReportParser": ("UCLOGIC_1", 0), "UCLogicV2ReportParser": ("UCLOGIC_2", 0),
    "GianoReportParser": ("GIANO", 0), "HuionTiltReportParser": ("UCLOGIC_2", 0), "InspiroyReportParser": ("INSPIROY", 0),
    "XP_PenReportParser": ("XP_PEN", 0), "XP_PenOffsetAuxReportParser": ("XP_PEN_AUX", 0), "XP_PenOffsetPressureReportParser": ("XP_PEN_SOFT", 0), "XP_PenDeco03ReportParser": ("XP_PEN_DECO", 0), "XP_PenGen2ReportParser": ("XP_PEN_2", 0),
    "IntuosReportParser": ("INTUOS", 0), "WacomDriverIntuosReportParser": ("INTUOS", 1),
    "BambooReportParser": ("BAMBOO", 0), "GraphireReportParser": ("BAMBOO", 0),
    "IntuosV2ReportParser": ("INTUOS_2", 0), "WacomDriverIntuosV2ReportParser": ("INTUOS_2", 1), "IntuosV3ReportParser": ("INTUOS_3", 0),
    "VeikkReportParser": ("VEIKK", 0), "VeikkTiltReportParser": ("VEIKK_TILT", 0), "VeikkV1ReportParser": ("VEIKK_1", 0), "XENXReportParser": ("XENX", 0),
    "VeikkA15ReportParser": ("VEIKK_A15", 0), "UCLogicV0ReportParser": ("UCLOGIC_0", 0), "KamvasOffsetReportParser": ("KAMVAS", 0), "XenceLabsReportParser": ("XENCELABS", 0), "AcepenReportParser": ("ACEPEN", 0),
    "GeniusReportParser": ("GENIUS", 0), "GeniusReportParserV2": ("GENIUS_2", 0), "SilvercrestReportParser": ("GENIUS_2", 0), "LifetecReportParser": ("LIFETEC", 0), "WoodPadReportParser": ("WOODPAD", 0),
    "BostoReportParser": ("BOSTO", 0), "RobotPenReportParser": ("ROBOT", 0), "FmaReportParser": ("FMA", 0), "BambooPadReportParser": ("BAMBOO_PAD", 0), "PLReportParser": ("PL", 0), "PTUReportParser": ("PLAIN", 0),
}
for name in ["IntuosV1", "IntuosPro", "Intuos3", "Intuos4"]:
    FORMATS[name + "ReportParser"] = ("INTUOS_1", 0)
    FORMATS["WacomDriver" + name + "ReportParser"] = ("INTUOS_1", 1)
for name in ["CintiqV1", "Intuos3ExtraAux"]:
    FORMATS[name + "ReportParser"] = ("INTUOS_1", 0)


def plain(pattern):
    """A pattern as the texts it allows: \\1 is any digit, \\2 the start, \\3 the end and \\4 in front turns it round."""
    turned = re.fullmatch(r"\^\(\?!(.*)\)", pattern)
    if turned:
        return ["\4\2" + p for p in plain(turned[1])]
    pattern = pattern.replace("(?:", "(").replace(r"\x00*", "")
    if r"\x00" in pattern:
        pattern = pattern[:pattern.index(r"\x00")]
    parts = re.split(r"\(([^()]*)\)", pattern)
    out = []
    for choice in itertools.product(*[p.split("|") if i % 2 else [p] for i, p in enumerate(parts)]):
        text = re.sub(r"\\d(?:\{(\d+)\})?", lambda m: "\1" * int(m[1] or 1), "".join(choice))
        if text.startswith("^"):
            text = "\2" + text[1:]
        if text.endswith("$"):
            text = text[:-1] + "\3"
        text = re.sub(r"\\(.)", r"\1", text)
        assert not re.search(r"[\\\[\]{}()?*+|^$]", text), pattern
        out.append(text)
    return out


def quoted(text):
    return '"' + "".join(c if " " <= c <= "~" and c not in '"\\?' else "\\%03o" % ord(c) for c in text) + '"'


tablets, rows, left = [], [], 0
for path in sorted(glob.glob(os.path.join(sys.argv[1], "OpenTabletDriver.Configurations/Configurations/**/*.json"), recursive=True)):
    tablet = json.load(open(path, encoding="utf-8-sig"))
    size, pen = tablet["Specifications"]["Digitizer"], tablet["Specifications"]["Pen"]
    wait = int((tablet.get("Attributes") or {}).get("FeatureInitDelayMs", 0))
    mine = []
    for one in tablet["DigitizerIdentifiers"]:
        known = FORMATS.get(one["ReportParser"].split(".")[-1])
        if not known:
            left += 1
            continue
        asks = "\f".join("%03d" % int(k) + "\n".join(plain(v)) for k, v in (one.get("DeviceStrings") or {}).items())
        wake = ["s%02x" % i for i in one.get("InitializationStrings") or []]
        wake += ["f" + base64.b64decode(r).hex() for r in one.get("FeatureInitReport") or [] if r]
        wake += ["o" + base64.b64decode(r).hex() for r in one.get("OutputInitReport") or [] if r]
        mine.append("    { 0x%04x, 0x%04x, %d, %d, %s, %d, %d, %s, %s }," % (one["VendorID"], one["ProductID"], one.get("InputReportLength") or 0, one.get("OutputReportLength") or 0, known[0], known[1], len(tablets), quoted(asks), quoted(" ".join(wake))))
    if mine:
        tablets.append("    { %s, %s, %s, %s, %s, %s, %d }," % (quoted(tablet["Name"]), size["Width"], size["Height"], size["MaxX"], size["MaxY"], pen["MaxPressure"], wait))
        rows += mine
print("// Made by tools/tablets.py from the tablet list of OpenTabletDriver, https://github.com/OpenTabletDriver/OpenTabletDriver")
print("// Copyright (C) the contributors of OpenTabletDriver, under the GNU Lesser General Public License 3.0, see tablets.txt.")
print("static const Tablet TABLETS[] = {", *tablets, "};\n", "static const Seat SEATS[] = {", *rows, "};", sep="\n")
print("%d tablets, %d ways to connect, %d left out" % (len(tablets), len(rows), left), file=sys.stderr)
