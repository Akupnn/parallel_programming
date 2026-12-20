import argparse
import csv
import subprocess
from pathlib import Path
from statistics import median
from tempfile import TemporaryDirectory

from matrices import generate, read_matrix, verify


ROOT = Path(__file__).resolve().parent.parent
SIZES = [200, 400, 800, 1200, 1600, 2000]
CONFIGURATIONS = {"Lab1": [None], "Lab2": [1, 2, 4, 8], "Lab4": [8, 16, 32]}


def run(exe, a, b, c, configuration):
    command = [str(exe), str(a), str(b), str(c)]
    if configuration is not None:
        command.append(str(configuration))
    result = subprocess.run(command, check=True, capture_output=True, text=True)
    return dict(line.split("=", 1) for line in result.stdout.splitlines())


def measure(args):
    baseline = {}
    if args.baseline:
        with args.baseline.open(newline="") as source:
            baseline = {int(row["n"]): float(row["time_sec"]) for row in csv.DictReader(source)}

    rows = []
    exe = args.exe.resolve()
    with TemporaryDirectory() as directory:
        a, b, c = (Path(directory) / name for name in ("a.txt", "b.txt", "c.txt"))
        for n in args.sizes:
            generate(n, a, b)
            expected = read_matrix(a) @ read_matrix(b)
            serial = baseline.get(n)
            for configuration in CONFIGURATIONS[args.lab]:
                info = run(exe, a, b, c, configuration)
                error = verify(c, expected, fp32=args.lab == "Lab4")
                samples = [float(info["time_sec"])]
                for _ in range(args.repeats - 1):
                    samples.append(float(run(exe, a, b, "-", configuration)["time_sec"]))
                seconds = median(samples)
                row = {
                    "n": n,
                    "volume": n * n,
                    "time_sec": seconds,
                    "gflops": 2 * n ** 3 / seconds / 1e9,
                    "max_abs_error": error,
                }
                if args.lab == "Lab2":
                    threads = int(info["threads"])
                    if configuration == 1:
                        serial = seconds
                    row.update(threads=threads, speedup=serial / seconds,
                               efficiency=serial / seconds / threads)
                elif args.lab == "Lab4":
                    row.update(block=configuration, grid=info["grid"],
                               speedup=serial / seconds if serial else "")
                rows.append(row)
                print(f"N={n}, configuration={configuration}, {seconds:.6g} s, PASS", flush=True)
    return rows


def plot(rows, lab, directory):
    import matplotlib.pyplot as plt

    metrics = [("time_sec", "Время, с")]
    if lab == "Lab2":
        metrics += [("speedup", "Ускорение"), ("efficiency", "Эффективность, %")]
    if lab == "Lab4":
        metrics.append(("gflops", "Производительность, GFLOPS"))
        if any(row["speedup"] != "" for row in rows):
            metrics.append(("speedup", "Ускорение относительно Lab1"))

    series = {"Lab1": None, "Lab2": "threads", "Lab4": "block"}[lab]
    groups = sorted({row[series] for row in rows}) if series else [None]

    fig, axes = plt.subplots(1, len(metrics), figsize=(4.5 * len(metrics), 3.6),
                             layout="constrained", squeeze=False)
    for axis, (key, label) in zip(axes[0], metrics):
        for group in groups:
            points = sorted((row for row in rows if (not series or row[series] == group)
                             and row[key] != ""), key=lambda row: row["n"])
            legend = str(group) if lab == "Lab2" else f"{group} × {group}"
            scale = 100 if key == "efficiency" else 1
            axis.plot([row["n"] for row in points], [row[key] * scale for row in points],
                      marker="o", label=legend if series else None)
        axis.set(xlabel="Размер матрицы N", ylabel=label)
        axis.grid(alpha=0.25)
        if key == "time_sec":
            axis.set_yscale("log")
    if series:
        handles, labels = axes[0][0].get_legend_handles_labels()
        fig.legend(handles, labels, loc="outside upper center", ncols=len(groups),
                   title="Число потоков" if lab == "Lab2" else "Размер блока")
    fig.savefig(directory / "plots.png", dpi=150)
    plt.close(fig)


def main():
    parser = argparse.ArgumentParser(description="Measure and verify matrix multiplication")
    parser.add_argument("lab", choices=CONFIGURATIONS)
    parser.add_argument("exe", type=Path)
    parser.add_argument("--sizes", nargs="+", type=int, default=SIZES)
    parser.add_argument("--repeats", type=int, default=3)
    parser.add_argument("--baseline", type=Path, help="Lab1 times.csv for CUDA speedup")
    parser.add_argument("--out", type=Path)
    args = parser.parse_args()
    if args.repeats < 1 or min(args.sizes) < 1:
        parser.error("sizes and repeats must be positive")

    destination = args.out or ROOT / args.lab / "results"
    try:
        rows = measure(args)
    except subprocess.CalledProcessError as error:
        parser.exit(error.returncode, error.stderr or str(error))
    destination.mkdir(parents=True, exist_ok=True)
    with (destination / "times.csv").open("w", newline="") as target:
        writer = csv.DictWriter(target, fieldnames=list(rows[0]))
        writer.writeheader()
        writer.writerows(rows)
    plot(rows, args.lab, destination)


if __name__ == "__main__":
    main()
