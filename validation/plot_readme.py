"""Regenerate the README waveform from the same inputs as validate.py."""
from validate import HERE, PERIOD, TIP, last_lap, scores, table

run = "run_unseen"
fem = table(HERE / "fem/400_bra_run_unseen.csv")
model = last_lap(400, "bra", run)
assert len(fem) == len(model)
ranges = scores(model, fem)
svg = ['<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 960 388" font-family="sans-serif" font-size="15" fill="#b9cddd">',
       '<title>400 mL / bra / held-out run. N3 vertical displacement in mm.</title>',
       '<rect width="960" height="388" rx="15" fill="#101b2a"/>']


def label(x, y, value, anchor="start", size=15, color="#b9cddd"):
    svg.append(f'<text x="{x}" y="{y}" text-anchor="{anchor}" font-size="{size}" fill="{color}">{value}</text>')


def line(x, y, x2, y2, color="#2a3c50", width=1):
    svg.append(f'<path d="M{x} {y}L{x2} {y2}" stroke="{color}" stroke-width="{width}"/>')


label(32, 38, "N3   /   Vertical displacement (mm)", size=21, color="#ffffff")
label(922, 38, "400 mL    /    bra    /    run_unseen", "end")
for i in range(-2, 3):
    y = 207 - i * 52
    line(74, y, 916, y, "#577188" if i == 0 else "#2a3c50")
    label(59, y + 5, i * 10, "end")
for i in range(5):
    x = 74 + 842 * i / 4
    line(x, 103, x, 311)
    label(x, 337, f"{PERIOD[run]*i/4:.3f}", "middle")
label(495, 369, "Time within one stride (s)", "middle")
for i, (name, data, color) in enumerate([("FEM", fem, "#ffc56e"), ("NatuPy", model, "#56e3cf")]):
    x = 74 + 310 * i
    line(x, 73, x + 27, 73, color, 4)
    label(x + 37, 78, f"{name}   {ranges[i]} mm peak-to-peak", color=color)
    points = " ".join(f"{74+842*j/len(data):.2f},{207-5.2*r[TIP]:.2f}" for j, r in enumerate(data))
    dash = ' stroke-dasharray="8 5"' if i == 0 else ''
    svg.append(f'<polyline points="{points}" stroke="{color}" stroke-width="3" fill="none"{dash}/>')
svg.append("</svg>")
(HERE.parent / "docs/run-comparison.svg").write_text("\n".join(svg)+"\n", encoding="utf-8")
print(ranges, min(r[TIP] for r in fem+model), max(r[TIP] for r in fem+model))
