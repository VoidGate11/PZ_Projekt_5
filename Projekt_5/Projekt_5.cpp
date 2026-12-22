/**
 * @file Projekt_5.cpp
 * @brief Wielowatkowe obliczanie liczby PI metoda calkowania numerycznego.
 *
 * Calka oznaczona: integral_0^1 4 / (1 + x^2) dx = PI
 * Metoda: prostokatow z punktem srodkowym (midpoint rule).
 */

#include <chrono>
#include <iomanip>
#include <iostream>
#include <string>
#include <thread>
#include <vector>

 /**
  * @brief Oblicza przyblizona wartosc liczby PI z uzyciem watkow i wyrazen lambda.
  *
  * @param steps Liczba podprzedzialow calkowania na przedziale [0, 1].
  * @param num_threads Liczba watkow roboczych.
  * @return Przyblizona wartosc liczby PI.
  */
double compute_pi_parallel(unsigned long long steps, unsigned int num_threads) {
    const double h = 1.0 / static_cast<double>(steps);
    std::vector<double> partial_sums(num_threads, 0.0);
    std::vector<std::thread> threads;
    threads.reserve(num_threads);

    const unsigned long long base_steps = steps / num_threads;
    const unsigned long long remainder = steps % num_threads;

    unsigned long long current_start = 0;

    for (unsigned int tid = 0; tid < num_threads; ++tid) {
        const unsigned long long extra = (tid < remainder) ? 1ULL : 0ULL;
        const unsigned long long current_end = current_start + base_steps + extra;

        // Wyrazenie lambda wykonujace obliczenia dla przydzielonego przedzialu.
        auto worker = [tid, current_start, current_end, h, &partial_sums]() {
            double local_sum = 0.0;
            for (unsigned long long i = current_start; i < current_end; ++i) {
                const double x = (static_cast<double>(i) + 0.5) * h;
                local_sum += 4.0 / (1.0 + x * x);
            }
            partial_sums[tid] = local_sum;
            };

        threads.emplace_back(worker);
        current_start = current_end;
    }

    for (std::thread& t : threads) {
        t.join();
    }

    double total_sum = 0.0;
    for (double s : partial_sums) {
        total_sum += s;
    }

    return total_sum * h;
}

/**
 * @brief Punkt wejscia programu.
 *
 * Obsluguje tryb wsadowy (argumenty wiersza polecen) oraz tryb interaktywny,
 * waliduje parametry, mierzy czas pracy funkcji compute_pi_parallel() i wypisuje wynik.
 *
 * @param argc Liczba argumentow wiersza polecen.
 * @param argv Tablica argumentow: opcjonalnie `<liczba_podzialow> <liczba_watkow>`.
 * @return Kod wyjscia (`0` przy sukcesie, `1` przy bledzie wejscia).
 */
int main(int argc, char* argv[]) {
    unsigned long long steps = 0;
    unsigned int num_threads = 0;

    if (argc >= 3) {
        try {
            steps = std::stoull(argv[1]);
            num_threads = static_cast<unsigned int>(std::stoul(argv[2]));
        }
        catch (const std::exception&) {
            std::cerr << "Blad: niepoprawne argumenty. Uzycie: "
                << argv[0] << " <liczba_podzialow> <liczba_watkow>\n";
            return 1;
        }
    }
    else {
        std::cout << "Podaj liczbe podzialow przedzialu (np. 100000000): ";
        if (!(std::cin >> steps)) {
            std::cerr << "Blad odczytu liczby podzialow.\n";
            return 1;
        }

        std::cout << "Podaj liczbe watkow (np. 1..50): ";
        if (!(std::cin >> num_threads)) {
            std::cerr << "Blad odczytu liczby watkow.\n";
            return 1;
        }
    }

    if (steps == 0 || num_threads == 0) {
        std::cerr << "Blad: liczba podzialow oraz liczba watkow musza byc > 0.\n";
        return 1;
    }

    const auto start_time = std::chrono::steady_clock::now();
    const double pi = compute_pi_parallel(steps, num_threads);
    const auto end_time = std::chrono::steady_clock::now();

    const std::chrono::duration<double> elapsed = end_time - start_time;

    std::cout << std::fixed << std::setprecision(15);
    std::cout << "PI = " << pi << "\n";
    std::cout << std::setprecision(6);
    std::cout << "Czas = " << elapsed.count() << " s\n";

    return 0;
}
