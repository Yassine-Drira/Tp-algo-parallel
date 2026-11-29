import argparse
import csv
import os
import re
import statistics
import subprocess
import matplotlib.pyplot as plt

ROOT = os.path.dirname(os.path.abspath(__file__))
CAS1_EXE = os.path.join(ROOT, "cas1_lignes", "pmv_lignes.exe")
CAS2_EXE = os.path.join(ROOT, "cas2_colonnes", "pmv_colonnes.exe")
RESULTS_DIR = os.path.join(ROOT, "results")
CSV_PATH = os.path.join(RESULTS_DIR, "benchmark_results.csv")

N_VALUES = [2000, 4000, 6000, 8000, 10000, 12000]
FIXED_P = 4
P_VALUES = [1, 2, 3, 4, 6, 8]
FIXED_N = 10000
REPEATS = 3

LINE_RE = re.compile(
    r"T_seq=([\d.]+) s \| T_par=([\d.]+) s \| Speedup=([\d.]+) \| Verification=(\w+)"
)


def run_once(exe, p, n):
    out = subprocess.check_output(
        ["mpiexec", "-n", str(p), exe, str(n)], text=True
    ).strip()
    m = LINE_RE.search(out)
    if not m or m.group(4) != "OK":
        raise RuntimeError(f"Echec verification ({exe}, P={p}, N={n}): {out}")
    return float(m.group(1)), float(m.group(2))


def measure(exe, label, exp_name, p, n):
    t_seqs, t_pars = [], []
    for _ in range(REPEATS):
        ts, tp = run_once(exe, p, n)
        t_seqs.append(ts)
        t_pars.append(tp)
    med_seq = statistics.median(t_seqs)
    med_par = statistics.median(t_pars)
    speedup = med_seq / med_par if med_par > 0 else 0.0
    print(f"[{exp_name}] {label:8s} | N={n:5d} | P={p} | T_seq={med_seq:.4f}s | T_par={med_par:.4f}s | S={speedup:.3f}")
    return {
        "experiment": exp_name,
        "cas": label,
        "N": n,
        "P": p,
        "T_seq_s": round(med_seq, 6),
        "T_par_s": round(med_par, 6),
        "Speedup": round(speedup, 4),
    }


def _pearson(xs, ys):
    mx, my = statistics.mean(xs), statistics.mean(ys)
    num = sum((x - mx) * (y - my) for x, y in zip(xs, ys))
    den = (sum((x - mx) ** 2 for x in xs) * sum((y - my) ** 2 for y in ys)) ** 0.5
    return num / den if den > 0 else 0.0


def _annotate_pair(ax, xs, ys1, ys2, color1, color2):
    """Place 3-decimal labels above the higher series and below the lower one."""
    for x, y1, y2 in zip(xs, ys1, ys2):
        off1, off2 = ((0, 9), (0, -14)) if y1 >= y2 else ((0, -14), (0, 9))
        ax.annotate(f"{y1:.3f}", (x, y1), textcoords="offset points", xytext=off1,
                    ha="center", fontsize=8.5, color=color1, fontweight="bold")
        ax.annotate(f"{y2:.3f}", (x, y2), textcoords="offset points", xytext=off2,
                    ha="center", fontsize=8.5, color=color2, fontweight="bold")


def plot_curves(rows):
    plt.rcParams.update({"font.size": 9.5, "axes.grid": True, "grid.alpha": 0.3})
    y_min, y_max = 0.25, 0.43
    yticks = [round(y_min + 0.02 * i, 2) for i in range(10)]  # 0.25 -> 0.43

    configs = [
        {
            "experiment": "speedup_vs_N",
            "x_key": "N",
            "title": f"Speedup zoomé (S < 1) et écart Cas 1 vs Cas 2 selon N (P = {FIXED_P})",
            "xlabel": "Taille de la matrice N (N x N entiers)",
            "out": "speedup_vs_N.png",
        },
        {
            "experiment": "speedup_vs_P",
            "x_key": "P",
            "title": f"Speedup zoomé (S < 1) et écart Cas 1 vs Cas 2 selon P (N = {FIXED_N})",
            "xlabel": "Nombre de processus MPI (P)",
            "out": "speedup_vs_P.png",
        },
    ]

    for cfg in configs:
        sub = [r for r in rows if r["experiment"] == cfg["experiment"]]
        c1 = [r for r in sub if r["cas"] == "Cas1"]
        c2 = [r for r in sub if r["cas"] == "Cas2"]
        xs = [int(r[cfg["x_key"]]) for r in c1]
        ys1 = [float(r["Speedup"]) for r in c1]
        ys2 = [float(r["Speedup"]) for r in c2]
        diffs = [y1 - y2 for y1, y2 in zip(ys1, ys2)]
        r_corr = _pearson(ys1, ys2)

        fig, (ax, ax_d) = plt.subplots(
            2, 1, figsize=(8.8, 6.0), dpi=160, sharex=True, layout="constrained",
            gridspec_kw={"height_ratios": [2.6, 1.0]}
        )

        ax.plot(xs, ys1, marker="o", linewidth=2.2, color="#1f77b4", label="Cas 1 : Blocs de lignes (Scatterv + Gatherv)")
        ax.plot(xs, ys2, marker="s", linewidth=2.2, color="#d62728", label="Cas 2 : Blocs de colonnes (Scatterv + Reduce)")
        ax.fill_between(xs, ys1, ys2, where=[y1 >= y2 for y1, y2 in zip(ys1, ys2)],
                        interpolate=True, color="#1f77b4", alpha=0.14, label="Avantage Cas 1")
        ax.fill_between(xs, ys1, ys2, where=[y2 > y1 for y1, y2 in zip(ys1, ys2)],
                        interpolate=True, color="#d62728", alpha=0.14, label="Avantage Cas 2")
        _annotate_pair(ax, xs, ys1, ys2, "#1f77b4", "#d62728")

        ax.set_title(cfg["title"], fontweight="bold")
        ax.set_ylabel("Acceleration S = T_seq / T_par")
        ax.set_yticks(yticks)
        ax.set_ylim(y_min, y_max)
        ax.legend(loc="upper left", ncol=2, fontsize=8.5, frameon=True)
        ax.text(0.99, 0.05, f"Correlation r(Cas1, Cas2) = {r_corr:.2f} | Seuil S = 1.0 hors echelle",
                transform=ax.transAxes, ha="right", va="bottom", fontsize=8.5,
                bbox=dict(boxstyle="round,pad=0.25", facecolor="white", alpha=0.85, edgecolor="#cccccc"))

        bar_w = (max(xs) - min(xs)) * 0.045
        bar_colors = ["#1f77b4" if d >= 0 else "#d62728" for d in diffs]
        ax_d.axhline(0.0, color="#444444", linewidth=1.0, linestyle="--")
        ax_d.bar(xs, diffs, width=bar_w, color=bar_colors, alpha=0.85)
        for x, d in zip(xs, diffs):
            ax_d.annotate(f"{d:+.3f}", (x, d), textcoords="offset points",
                          xytext=(0, 4 if d >= 0 else -11), ha="center", fontsize=8,
                          color="#1f77b4" if d >= 0 else "#d62728", fontweight="bold")
        ax_d.set_ylabel("Ecart ΔS\n(Cas1 - Cas2)")
        ax_d.set_xlabel(cfg["xlabel"])
        ax_d.set_ylim(-0.025, 0.075)
        if cfg["x_key"] == "P":
            ax_d.set_xticks(P_VALUES)
        else:
            ax_d.set_xticks(N_VALUES)

        fig.savefig(os.path.join(RESULTS_DIR, cfg["out"]))
        plt.close(fig)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--replot", action="store_true", help="Regenere les courbes depuis benchmark_results.csv sans relancer mpiexec.")
    args = parser.parse_args()

    os.makedirs(RESULTS_DIR, exist_ok=True)
    if args.replot:
        with open(CSV_PATH, newline="", encoding="utf-8") as f:
            rows = list(csv.DictReader(f))
        plot_curves(rows)
        print(f"Courbes regenerees depuis : {CSV_PATH}")
        return

    rows = []
    for n in N_VALUES:
        rows.append(measure(CAS1_EXE, "Cas1", "speedup_vs_N", FIXED_P, n))
        rows.append(measure(CAS2_EXE, "Cas2", "speedup_vs_N", FIXED_P, n))
    for p in P_VALUES:
        rows.append(measure(CAS1_EXE, "Cas1", "speedup_vs_P", p, FIXED_N))
        rows.append(measure(CAS2_EXE, "Cas2", "speedup_vs_P", p, FIXED_N))

    with open(CSV_PATH, "w", newline="", encoding="utf-8") as f:
        writer = csv.DictWriter(f, fieldnames=["experiment", "cas", "N", "P", "T_seq_s", "T_par_s", "Speedup"])
        writer.writeheader()
        writer.writerows(rows)

    plot_curves(rows)
    print(f"CSV sauvegarde : {CSV_PATH}")


if __name__ == "__main__":
    main()