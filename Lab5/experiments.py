import argparse
import csv
import subprocess
from pathlib import Path
from statistics import median
from tempfile import TemporaryDirectory

import matplotlib.image as image
import matplotlib.pyplot as plt


LAYOUTS = {"blocks": "Полосы", "cyclic": "Чередование"}
DEFAULT_THREADS = [1, 2, 3, 4, 5, 6, 7, 8, 16]


def run(exe, view, threads, layout, output=None):
    command = [str(exe), str(view), str(threads), layout]
    if output is not None:
        command.append(str(output))
    result = subprocess.run(command, capture_output=True, text=True, check=True)
    values = dict(line.split("=", 1) for line in result.stdout.splitlines())
    return (
        float(values["time_sec"]),
        [float(seconds) for seconds in values["worker_times_sec"].split(",")],
    )


def sample(exe, view, threads, layout, repeats):
    runs = [run(exe, view, threads, layout) for _ in range(repeats)]
    seconds = median(total for total, _ in runs)
    workers = [median(times) for times in zip(*(workers for _, workers in runs))]
    return seconds, workers


def measure(args):
    timings, workers = [], []
    exe = args.exe.resolve()
    for view in (1, 2):
        baseline, sequential_workers = sample(exe, view, 1, "blocks", args.repeats)
        for threads in args.threads:
            for layout in LAYOUTS:
                if threads == 1:
                    seconds, worker_times = baseline, sequential_workers
                else:
                    seconds, worker_times = sample(exe, view, threads, layout, args.repeats)

                timings.append({
                    "view": view, "layout": layout, "threads": threads,
                    "time_sec": seconds, "speedup": baseline / seconds,
                })
                workers.extend(
                    {"view": view, "layout": layout, "threads": threads, "worker": worker,
                     "time_sec": time}
                    for worker, time in enumerate(worker_times)
                )
                print(f"View {view}, {layout}, {threads} threads: {seconds * 1000:.2f} ms", flush=True)
    return timings, workers


def save_csv(path, rows):
    with path.open("w", newline="", encoding="utf-8") as file:
        writer = csv.DictWriter(file, fieldnames=list(rows[0]))
        writer.writeheader()
        writer.writerows(rows)


def plot(rows, destination):
    fig, axes = plt.subplots(2, 2, figsize=(10, 6.4), layout="constrained")
    for view, (time_axis, speedup_axis) in enumerate(axes, start=1):
        for layout, label in LAYOUTS.items():
            group = [row for row in rows if row["view"] == view and row["layout"] == layout]
            threads = [row["threads"] for row in group]
            time_axis.plot(threads, [row["time_sec"] * 1000 for row in group], marker="o", label=label)
            speedup_axis.plot(threads, [row["speedup"] for row in group], marker="o", label=label)
        for axis, metric in ((time_axis, "Время, мс"), (speedup_axis, "Ускорение")):
            axis.set(title=f"View {view}", xlabel="Число потоков", ylabel=metric, xticks=threads)
            axis.grid(alpha=0.25)
    handles, labels = axes[0, 0].get_legend_handles_labels()
    fig.legend(handles, labels, loc="outside upper center", ncols=len(LAYOUTS))
    fig.savefig(destination / "plots.png", dpi=150)
    plt.close(fig)


def save_images(exe, destination):
    with TemporaryDirectory() as directory:
        ppm = Path(directory) / "mandelbrot.ppm"
        for view in (1, 2):
            run(exe, view, 8, "cyclic", ppm)
            image.imsave(destination / f"view{view}.png", image.imread(ppm))


def main():
    parser = argparse.ArgumentParser(description="Compare row layouts for Mandelbrot rendering")
    parser.add_argument("exe", type=Path)
    parser.add_argument("--threads", type=int, nargs="+", default=DEFAULT_THREADS)
    parser.add_argument("--repeats", type=int, default=3)
    parser.add_argument("--out", type=Path, default=Path(__file__).resolve().parent / "results")
    args = parser.parse_args()
    if args.repeats < 1 or min(args.threads) < 1:
        parser.error("threads and repeats must be positive")
    args.threads = sorted({1, *args.threads})

    timings, workers = measure(args)
    args.out.mkdir(parents=True, exist_ok=True)
    save_csv(args.out / "times.csv", timings)
    save_csv(args.out / "worker_times.csv", workers)
    plot(timings, args.out)
    save_images(args.exe.resolve(), args.out)


if __name__ == "__main__":
    main()
