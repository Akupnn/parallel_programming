import random
import os
import sys


def generate_matrix(filename, N):
    with open(filename, "w") as file:
        file.write(str(N) + "\n")

        for i in range(N):
            row = []

            for j in range(N):
                if random.choice([True, False]):
                    number = random.randint(-5, 5)
                else:
                    number = round(random.uniform(-5, 5), 3)

                row.append(str(number))

            file.write(" ".join(row) + "\n")


def main():
    if len(sys.argv) > 1:
        N = int(sys.argv[1])
    else:
        N = random.randint(2, 1000)

    if N <= 0:
        raise ValueError("Invalid matrix size")

    os.makedirs("input", exist_ok=True)

    generate_matrix("input/inputA.txt", N)
    generate_matrix("input/inputB.txt", N)

    print(f"Generated two matrices {N}x{N}")


if __name__ == "__main__":
    main()
