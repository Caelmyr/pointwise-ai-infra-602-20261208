#!/usr/bin/env python3
"""Create the published deterministic CLI workload beside this script."""

from pathlib import Path
from random import Random


def generate(directory):
    generator = Random(172975)
    with (directory / "load.model").open("w", encoding="ascii") as model:
        print("model 6 2048 17", file=model)
        for i in range(2048):
            feature = (i // 2) % 4
            cutoff = generator.randint(-2, 2)
            left_default = generator.randrange(2)
            tail = (4, 0, generator.randrange(2), 5, 0, generator.randrange(2))
            if i % 2 == 0:
                leaves = [(-5, 6, -3, 2)[(i // 2) % 4]] * 4
            elif i % 8 == 7:
                leaves = [-1, 1, -1, 1]
            else:
                leaves = [-5, -4, 4, 5]
            print(feature, cutoff, left_default, *tail, *leaves, file=model)

    with (directory / "load.batch").open("w", encoding="ascii") as batches:
        print("batches 5", file=batches)
        for batch_id, lower, upper, count in (
            (101, -180, 180, 12000), (103, -260, 320, 12000),
            (101, -180, 180, 0), (104, 50, 290, 12000), (103, -12, 70, 17),
        ):
            print("batch", batch_id, lower, upper, count, file=batches)
            for j in range(count):
                values = [generator.randint(8, 14) for _ in range(4)]
                if j % 16 == 0:
                    values[0] *= -1
                    values[1] *= -1
                elif j % 2 == 0:
                    values = [-value for value in values]
                if j % 41 == 7:
                    values[j % 4] = "?"
                tail = [generator.choice((-3, 0, 9, "?")) for _ in range(2)]
                print(j % 2901, int(j % 53 == 9), *values, *tail, file=batches)


if __name__ == "__main__":
    generate(Path(__file__).resolve().parent)
