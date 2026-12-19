import csv
import re
import subprocess
import sys
from pathlib import Path
import matplotlib.pyplot as plt

# Konfiguracja eksperymentu
EXE_CANDIDATES = [
    Path("Projekt_5.exe"),
    Path("Projekt_5"),
]
STEP_COUNTS = [
    100_000_000,
    1_000_000_000,
    3_000_000_000,
]
THREAD_COUNTS = list(range(1, 51))

CSV_OUTPUT = Path("wyniki_pi.csv")
PLOT_OUTPUT = Path("wykres_czas_watki.png")


def find_executable() -> Path:
    for candidate in EXE_CANDIDATES:
        if candidate.exists() and candidate.is_file():
            return candidate
    raise FileNotFoundError(
        "Nie znaleziono pliku wykonywalnego C++ (Projekt_5.exe lub Projekt_5). "
        "Najpierw skompiluj Projekt_5.cpp."
    )


def run_benchmark(exe_path: Path, steps: int, threads: int) -> tuple[float, float]:
    proc = subprocess.run(
        [str(exe_path), str(steps), str(threads)],
        capture_output=True,
        text=True,
        check=True,
    )
    output = proc.stdout

    pi_match = re.search(r"PI\s*=\s*([0-9]+(?:\.[0-9]+)?)", output)
    time_match = re.search(r"Czas\s*=\s*([0-9]+(?:\.[0-9]+)?)", output)

    if not pi_match or not time_match:
        raise ValueError(
            f"Nie udalo sie sparsowac wyjscia programu dla steps={steps}, threads={threads}:\n{output}"
        )

    return float(pi_match.group(1)), float(time_match.group(1))


def main() -> None:
    exe_path = find_executable()
    results: dict[int, list[tuple[int, float, float]]] = {s: [] for s in STEP_COUNTS}

    total_runs = len(STEP_COUNTS) * len(THREAD_COUNTS)
    current_run = 0

    for steps in STEP_COUNTS:
        for threads in THREAD_COUNTS:
            current_run += 1
            print(f"[{current_run}/{total_runs}] steps={steps}, threads={threads}...", end=" ", flush=True)
            pi_val, elapsed = run_benchmark(exe_path, steps, threads)
            results[steps].append((threads, elapsed, pi_val))
            print(f"PI={pi_val:.12f}, czas={elapsed:.6f} s")

    # Zapis do CSV (do tabel w LaTeX i ponownego rysowania bez powtarzania testow)
    with CSV_OUTPUT.open("w", newline="", encoding="utf-8") as f:
        writer = csv.writer(f)
        writer.writerow(["steps", "threads", "time_s", "pi"])
        for steps in STEP_COUNTS:
            for threads, elapsed, pi_val in results[steps]:
                writer.writerow([steps, threads, f"{elapsed:.6f}", f"{pi_val:.15f}"])

    print(f"\nZapisano wyniki do: {CSV_OUTPUT}")

    # Rysowanie wykresu (3 linie: po jednej dla kazdej liczby podzialow)
    plt.figure(figsize=(11, 6))
    for steps in STEP_COUNTS:
        xs = [row[0] for row in results[steps]]
        ys = [row[1] for row in results[steps]]
        label = f"N = {steps:,}".replace(",", " ")
        plt.plot(xs, ys, marker="o", markersize=3, linewidth=1.6, label=label)

    plt.title("Czas obliczania liczby PI w zaleznosci od liczby watkow")
    plt.xlabel("Liczba watkow")
    plt.ylabel("Czas wykonania [s]")
    plt.xticks(range(1, 51, 2))
    plt.grid(True, linestyle="--", alpha=0.5)
    plt.legend()
    plt.tight_layout()
    plt.savefig(PLOT_OUTPUT, dpi=300)
    print(f"Zapisano wykres do: {PLOT_OUTPUT}")


if __name__ == "__main__":
    try:
        main()
    except Exception as exc:
        print(f"Blad: {exc}", file=sys.stderr)
        sys.exit(1)