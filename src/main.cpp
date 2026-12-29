#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <exception>
#include <functional>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <optional>
#include <random>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

constexpr double unit_radius        = 1.0;
constexpr std::size_t minimum_input = 1;

struct InputData {
  std::size_t radius_       = minimum_input;
  std::size_t thread_count_ = minimum_input;
};

static std::istream& operator>>(std::istream& stream, InputData& data)
{
  int64_t radius, thread_count;
  const bool read_radius = static_cast<bool>(stream >> radius);
  if (!read_radius && stream.eof()) {
    return stream;
  }
  const bool read_thread_count = static_cast<bool>(stream >> thread_count);

  if (read_radius && read_thread_count && (radius > 0) && (thread_count > 0)) {
    data.radius_       = static_cast<std::size_t>(radius);
    data.thread_count_ = static_cast<std::size_t>(thread_count);
    return stream;
  }

  throw std::invalid_argument("Wrong data was given");
}

struct InputArgs {
  std::size_t tries_;
  std::optional<std::size_t> seed_;
};

static InputArgs parseInputArgs(int argc, const char* const argv[])
{
  constexpr int tries_index   = 1;
  constexpr int seed_index    = 2;
  constexpr int max_arg_count = 3;

  if (argc <= tries_index) {
    throw std::invalid_argument("At least one argument is required");
  }

  const auto tries = std::stoll(argv[tries_index]);
  if (tries < 0) {
    throw std::invalid_argument("Wrong tries was given");
  }

  InputArgs args{static_cast<size_t>(tries), std::nullopt};
  if (argc > seed_index) {
    const auto seed = std::stoll(argv[seed_index]);
    if (seed < 0) {
      throw std::invalid_argument("Wrong seed was given");
    }
    args.seed_ = seed;
  }
  if (argc > max_arg_count) {
    throw std::invalid_argument("At most two argument is acceptable");
  }
  if (args.tries_ == 0) {
    throw std::invalid_argument("Wrong args were given");
  }
  return args;
}

static bool hitsUnitCircle(std::mt19937_64& rng, std::uniform_real_distribution<double>& coordinate)
{
  const double x = coordinate(rng);
  const double y = coordinate(rng);

  return x * x + y * y <= unit_radius * unit_radius;
}

static void countHits(std::vector<std::size_t>& results, const InputArgs& args, std::size_t index, std::size_t tries)
{
  auto rng = std::mt19937_64(args.seed_.value_or(0) + index);
  std::uniform_real_distribution<double> coordinate(-unit_radius, unit_radius);
  std::size_t hits = 0;

  for (std::size_t i = 0; i < tries; ++i) {
    hits += hitsUnitCircle(rng, coordinate);
  }

  results[index] = hits;
}

int main(int argc, char** argv)
{
  try {
    const auto args = parseInputArgs(argc, argv);

    InputData input{};
    while (std::cin >> input) {
      const auto start = std::chrono::steady_clock::now();
      std::vector<std::size_t> results(input.thread_count_, 0);
      std::vector<std::thread> threads;

      threads.reserve(input.thread_count_);

      const auto tries_per_thread = args.tries_ / input.thread_count_;
      const auto remainder        = args.tries_ % input.thread_count_;
      for (std::size_t i = 0; i < input.thread_count_; ++i) {
        const auto tries = tries_per_thread + (i < remainder);
        threads.emplace_back(countHits, std::ref(results), std::cref(args), i, tries);
      }

      for (auto& thread: threads) {
        thread.join();
      }

      const auto end = std::chrono::steady_clock::now();

      constexpr double square_area_factor = 4.0;
      const std::size_t hits              = std::accumulate(results.begin(), results.end(), 0ULL);
      const double area                   = square_area_factor * input.radius_ * input.radius_ * hits / args.tries_;
      const std::chrono::duration<double, std::milli> elapsed = end - start;
      std::cout << std::fixed << std::setprecision(3) << elapsed.count() << " " << area << std::endl;
    }
    return EXIT_SUCCESS;
  } catch (const std::exception& error) {
    std::cerr << error.what() << std::endl;
    return EXIT_FAILURE;
  }
}
