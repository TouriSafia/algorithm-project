import csv, math
from collections import defaultdict

data = defaultdict(list)
with open("dp_results.csv") as f:
    for r in csv.DictReader(f):
        if r["optimal_value"] == "MATCH":
            data[r["folder"]].append(r)

folders = list(data.keys())
ns = [int(data[fld][0]["n"]) for fld in folders]
td = [sum(float(r["top_down_exTime"]) for r in data[fld])/len(data[fld]) for fld in folders]
bu = [sum(float(r["bottom_up_exTime"]) for r in data[fld])/len(data[fld]) for fld in folders]

W, H = 960, 520
L, R, T, B = 90, 40, 65, 95
pw, ph = W - L - R, H - T - B
ymax = 150.0
xmin, xmax = math.log10(min(ns)), math.log10(max(ns))
xs = [L + (math.log10(v) - xmin) / (xmax - xmin) * pw for v in ns]
ys_td = [T + ph - (v / ymax) * ph for v in td]
ys_bu = [T + ph - (v / ymax) * ph for v in bu]

xmlns = "http://www." + "w3.org/" + "2000/svg"
svg = [f'<svg xmlns="{xmlns}" width="{W}" height="{H}" style="background:#ffffff;font-family:Arial,sans-serif">']
svg.append(f'<text x="{W/2}" y="35" text-anchor="middle" font-size="18" font-weight="bold" fill="#111">Recursive vs Iterative DP Execution Time</text>')

for yv in range(0, 151, 25):
    yp = T + ph - (yv / ymax) * ph
    svg.append(f'<line x1="{L}" y1="{yp:.1f}" x2="{W-R}" y2="{yp:.1f}" stroke="#e0e0e0" stroke-dasharray="4,4"/>')
    svg.append(f'<text x="{L-10}" y="{yp+4:.1f}" text-anchor="end" font-size="12" fill="#333">{yv}</text>')

for xp, lbl in zip(xs, [str(n) for n in ns]):
    svg.append(f'<line x1="{xp:.1f}" y1="{T}" x2="{xp:.1f}" y2="{T+ph}" stroke="#eeeeee" stroke-dasharray="4,4"/>')
    svg.append(f'<text x="{xp:.1f}" y="{T+ph+18}" text-anchor="end" font-size="11" fill="#333" transform="rotate(-40 {xp:.1f} {T+ph+18})">{lbl}</text>')

svg.append(f'<line x1="{L}" y1="{T}" x2="{L}" y2="{T+ph}" stroke="#222" stroke-width="1.5"/>')
svg.append(f'<line x1="{L}" y1="{T+ph}" x2="{W-R}" y2="{T+ph}" stroke="#222" stroke-width="1.5"/>')
svg.append(f'<text x="{L+pw/2}" y="{H-15}" text-anchor="middle" font-size="14" font-weight="bold" fill="#111">n (nbr_items)</text>')
svg.append(f'<text x="25" y="{T+ph/2}" text-anchor="middle" font-size="14" font-weight="bold" fill="#111" transform="rotate(-90 25 {T+ph/2})">Average Execution Time (ms)</text>')

pts_td = " ".join(f"{x:.1f},{y:.1f}" for x, y in zip(xs, ys_td))
pts_bu = " ".join(f"{x:.1f},{y:.1f}" for x, y in zip(xs, ys_bu))
svg.append(f'<polyline fill="none" stroke="#1f77b4" stroke-width="2.5" points="{pts_td}"/>')
svg.append(f'<polyline fill="none" stroke="#d62728" stroke-width="2.5" points="{pts_bu}"/>')

for x, y in zip(xs, ys_td):
    svg.append(f'<circle cx="{x:.1f}" cy="{y:.1f}" r="4.5" fill="#1f77b4"/>')
for x, y in zip(xs, ys_bu):
    svg.append(f'<rect x="{x-4:.1f}" y="{y-4:.1f}" width="8" height="8" fill="#d62728"/>')

lx, ly = W - R - 385, T + 15
svg.append(f'<rect x="{lx}" y="{ly}" width="370" height="58" fill="#fff" stroke="#ccc" rx="5"/>')
svg.append(f'<line x1="{lx+12}" y1="{ly+20}" x2="{lx+42}" y2="{ly+20}" stroke="#1f77b4" stroke-width="2.5"/>')
svg.append(f'<circle cx="{lx+27}" cy="{ly+20}" r="4.5" fill="#1f77b4"/>')
svg.append(f'<text x="{lx+50}" y="{ly+24}" font-size="12" fill="#111">Recursive Dynamic Programming (Top-Down Memoization)</text>')
svg.append(f'<line x1="{lx+12}" y1="{ly+42}" x2="{lx+42}" y2="{ly+42}" stroke="#d62728" stroke-width="2.5"/>')
svg.append(f'<rect x="{lx+23}" y="{ly+38}" width="8" height="8" fill="#d62728"/>')
svg.append(f'<text x="{lx+50}" y="{ly+46}" font-size="12" fill="#111">Iterative Dynamic Programming (Bottom-Up Tabulation)</text>')
svg.append('</svg>')

with open("recu_iter_dp_comparaison.svg", "w") as out:
    out.write("\n".join(svg))
