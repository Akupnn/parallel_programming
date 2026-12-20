import subprocess
import csv
import os
from statistics import median

def read_time():
    with open("output/info.txt", "r") as file:
        for line in file:
            if line.startswith("Time:"):
                return float(line.split()[1])

    raise ValueError("Cannot read time")


def main():
    sizes = [200, 400, 800, 1200, 1600, 2000]
    processes = [1, 2, 4, 8]

    os.makedirs("output", exist_ok=True)

    with open("output/results.csv", "w", newline="") as file:
        writer = csv.writer(file)

        writer.writerow([
            "Size", "Processes", "Time", "Speedup", "Efficiency"
        ])

        for N in sizes:
            subprocess.run(["python3", "generate.py", str(N)], check=True)

            T1 = 0

            for p in processes:
                times = []

                for i in range(3):
                    subprocess.run(
                        ["mpirun", "-r", "ssh", "-np", str(p), "./program"],
                        check=True
                    )

                    subprocess.run(["python3", "verify.py"], check=True)

                    times.append(read_time())

                Tp = median(times)

                if p == 1:
                    T1 = Tp

                speedup = T1 / Tp
                efficiency = speedup / p

                writer.writerow([N, p, Tp, speedup, efficiency])
                file.flush()

                print(N, p, Tp, speedup, efficiency)


if __name__ == "__main__":
    main()
