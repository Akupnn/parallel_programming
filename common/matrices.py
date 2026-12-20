import argparse
from pathlib import Path

import numpy as np


def generate(n, a_path, b_path):
    rng = np.random.default_rng(42)
    for path in (a_path, b_path):
        path.parent.mkdir(parents=True, exist_ok=True)
        matrix = rng.uniform(-1, 1, (n, n))
        np.savetxt(path, matrix, fmt="%.8f", header=str(n), comments="")


def read_matrix(path):
    with path.open() as source:
        n = int(source.readline())
        return np.loadtxt(source).reshape(n, n)


def verify(path, expected, *, fp32=False):
    actual = read_matrix(path)
    rtol, atol = (2e-5, 2e-3) if fp32 else (1e-9, 1e-9)
    np.testing.assert_allclose(actual, expected, rtol=rtol, atol=atol)
    return float(np.max(np.abs(actual - expected)))


def main():
    parser = argparse.ArgumentParser(description="Generate matrices or verify a product with NumPy")
    commands = parser.add_subparsers(dest="command", required=True)
    generator = commands.add_parser("generate")
    generator.add_argument("n", type=int)
    generator.add_argument("a", type=Path)
    generator.add_argument("b", type=Path)
    checker = commands.add_parser("verify")
    checker.add_argument("a", type=Path)
    checker.add_argument("b", type=Path)
    checker.add_argument("c", type=Path)
    checker.add_argument("--fp32", action="store_true")
    args = parser.parse_args()

    if args.command == "generate":
        if args.n <= 0:
            parser.error("n must be positive")
        generate(args.n, args.a, args.b)
    else:
        expected = read_matrix(args.a) @ read_matrix(args.b)
        error = verify(args.c, expected, fp32=args.fp32)
        print(f"PASS, max absolute error: {error:.3g}")


if __name__ == "__main__":
    main()
