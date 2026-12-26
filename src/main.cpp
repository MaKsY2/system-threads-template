#include <chrono>
#include <exception>
#include <functional>
#include <iostream>
#include <numeric>
#include <ostream>
#include <random>
#include <stdexcept>
#include <string>
#include <thread>


struct InputData {
    size_t radius;
    size_t threads_cnt;

    friend std::istream& operator>>(std::istream& is, InputData& data)
    {
        if ((is >> data.radius >> data.threads_cnt || is.eof()) && data.radius >= 1 && data.threads_cnt >= 1) {
            return is;
        }
        throw std::invalid_argument("Wrong data was given");
    }
};

struct InputArgs {
    size_t tries;
    std::optional<size_t> seed;
};
InputArgs ParseInputData(int argc, char** argv)
{
    if (argc < 2) {
        throw std::invalid_argument("At least one argument is required");
    }
    InputArgs input;
    input.tries = std::stoull(argv[1]);
    if (argc > 2) {
        input.seed = std::stoull(argv[2]);
    }
    if (argc > 3) {
        throw std::invalid_argument("At most two argument is acceptable");
    }
    if (input.tries < 1 || input.seed.has_value() && input.seed.value() < 0) {
        throw std::invalid_argument("Wrong args were given");
    }
    return input;
}


bool SmackADot(std::mt19937_64& rng, std::uniform_real_distribution<double>& dist, size_t radius)
{
    double x = dist(rng);
    double y = dist(rng);

    return x * x + y * y <= 1.0;
}

void Worker(std::vector<size_t>& results, const InputArgs& args, const InputData& input, size_t thread_index, size_t tries)
{
    auto rng = args.seed.has_value() ? std::mt19937_64(args.seed.value() + thread_index) : std::mt19937_64();
    std::uniform_real_distribution<double> dist(-1.0, 1.0);
    size_t result = 0;

    for (size_t i = 0; i < tries; i++) {
        result += SmackADot(rng, dist, input.radius);
    }

    results[thread_index] = result;
}


int main(int argc, char** argv)
{
    try {
        const auto args = ParseInputData(argc, argv);

        std::cout << "Program args: \n"
                  << "Tries: " << args.tries << "\n"
                  << "Seed: " << (args.seed.has_value() ? std::to_string(args.seed.value()) : "NO") << std::endl;


        const auto rng = args.seed.has_value() ? std::mt19937_64(args.seed.value()) : std::mt19937_64();

        InputData input;
        while (std::cin >> input) {
            const auto start = std::chrono::steady_clock::now();
            std::vector<std::thread> threads;
            std::vector<size_t> results(input.threads_cnt, 0);
            threads.reserve(input.threads_cnt);


            for (size_t i = 0; i < input.threads_cnt; i++) {
                auto tries_cnt = args.tries / input.threads_cnt + (i < args.tries % input.threads_cnt);
                threads.emplace_back(Worker, std::ref(results), std::cref(args), std::cref(input), i, tries_cnt);
            }

            for (auto& thread : threads) {
                thread.join();
            }
            const auto end = std::chrono::steady_clock::now();

            size_t hits = std::accumulate(results.begin(), results.end(), 0);
            double area = static_cast<double>(4.0 * input.radius * input.radius * hits) / args.tries;
            double ms   = (static_cast<std::chrono::duration<double, std::milli>>(end - start)).count();
            std::cout << ms << " " << area << std::endl;
        }
        return 0;
    } catch (std::exception& e) {
        std::cerr << e.what() << std::endl;
        return 1;
    }
}
