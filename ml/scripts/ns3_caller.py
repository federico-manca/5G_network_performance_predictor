import csv
import random
import subprocess
from pathlib import Path


NS3 = "../ns3/ns-3-dev/ns3"
OUTPUT_FILE = "dataset.csv"

NUM_EXPERIMENTS = 1000


def run_simulation(
    ue_count,
    ue_distance,
    tx_power,
    frequency,
    bandwidth,
    numerology,
    shadowing,
):

    command = [
        NS3,
        "run",
        (
            "myexample "
            f"--ueCount={ue_count} "
            f"--ueDistance={ue_distance} "
            f"--txPower={tx_power} "
            f"--frequency={frequency} "
            f"--bandwidth={bandwidth} "
            f"--numerology={numerology} "
            f"--shadowing={int(shadowing)}"
        ),
    ]

    result = subprocess.run(
        command,
        capture_output=True,
        text=True,
        check=True,
    )

    for line in result.stdout.splitlines():

        if line.startswith("DATASET,"):
            values = line.strip().split(",")

            return values

    raise RuntimeError(
        "Could not find DATASET line in ns-3 output."
    )


def main():

    output_path = Path(OUTPUT_FILE)

    file_exists = output_path.exists()

    with open(
        output_path,
        "a",
        newline="",
    ) as csvfile:

        writer = csv.writer(csvfile)

        if not file_exists:

            writer.writerow([
                "ue_count",
                "ue_distance_m",
                "tx_power_dbm",
                "frequency_hz",
                "bandwidth_hz",
                "numerology",
                "shadowing",
                "throughput_mbps",
                "delay_ms",
                "packet_loss_percent",
            ])

        for experiment in range(NUM_EXPERIMENTS):

            # ------------------------------------------------
            # Randomly generate simulation parameters
            # ------------------------------------------------

            ue_count = random.randint(1, 10)

            ue_distance = random.uniform(
                20.0,
                200.0,
            )

            tx_power = random.uniform(
                20.0,
                35.0,
            )

            frequency = random.choice([
                3.5e9,
                3.7e9,
                28e9,
            ])

            bandwidth = random.choice([
                20e6,
                50e6,
                100e6,
            ])

            numerology = random.choice([
                0,
                1,
                2,
            ])

            shadowing = random.choice([
                True,
                False,
            ])

            # ------------------------------------------------
            # Run ns-3
            # ------------------------------------------------

            print(
                f"[{experiment + 1}/{NUM_EXPERIMENTS}] "
                f"UEs={ue_count}, "
                f"distance={ue_distance:.1f} m, "
                f"BW={bandwidth / 1e6:.0f} MHz"
            )

            values = run_simulation(
                ue_count,
                ue_distance,
                tx_power,
                frequency,
                bandwidth,
                numerology,
                shadowing,
            )

            # ------------------------------------------------
            # Remove "DATASET" from first field
            # ------------------------------------------------

            values = values[1:]

            writer.writerow(values)

            csvfile.flush()

            print(
                f"    throughput = "
                f"{values[7]} Mbps"
            )


if __name__ == "__main__":
    main()