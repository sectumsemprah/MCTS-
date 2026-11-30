#include "tree_uct.hpp"

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdlib>
#include <iostream>
#include <new>
#include <sstream>

namespace {
bool measuring = false;
std::size_t peak = 0;
}

#ifdef TRACK_ALLOCATIONS
namespace {
struct alignas(std::max_align_t) Allocation { std::size_t measured_size; };
std::size_t live = 0;
}
// Only the independent memory executable replaces allocation functions.
void* operator new(std::size_t bytes) {
    if (bytes > static_cast<std::size_t>(-1) - sizeof(Allocation)) throw std::bad_alloc();
    auto* raw = std::malloc(sizeof(Allocation) + std::max<std::size_t>(bytes, 1));
    if (!raw) throw std::bad_alloc();
    auto* allocation = ::new (raw) Allocation{measuring ? bytes : 0};
    live += allocation->measured_size;
    peak = std::max(peak, live);
    return allocation + 1;
}

void operator delete(void* ptr) noexcept {
    if (!ptr) return;
    auto* allocation = static_cast<Allocation*>(ptr) - 1;
    live -= allocation->measured_size;
    std::free(allocation);
}

void operator delete(void* ptr, std::size_t) noexcept { ::operator delete(ptr); }
void* operator new[](std::size_t bytes) { return ::operator new(bytes); }
void operator delete[](void* ptr) noexcept { ::operator delete(ptr); }
void operator delete[](void* ptr, std::size_t) noexcept { ::operator delete(ptr); }
#endif

std::optional<Board> reconstruct(const Board& board, const std::string& target) {
    if (board.key() == target) return board;
    for (const int action : board.legal_moves()) {
        if (target[action - 1] != '0' + board.turn()) continue;
        if (auto result = reconstruct(board.play(action), target)) return result;
    }
    return std::nullopt;
}

int match(bool dag, int budget, std::uint32_t seed, int player) {
    Board board;
    std::mt19937 search_seeds(seed);
    std::mt19937 opponent(seed ^ 0x9e3779b9U);
    while (!board.outcome()) {
        if (board.turn() == player) {
            board = board.play(uct_detail::Search(dag).run(board, budget, search_seeds()).action);
        } else {
            const auto actions = board.legal_moves();
            constexpr std::uint64_t range = std::uint64_t{1} << 32;
            const auto limit = range - range % actions.size();
            auto sample = opponent();
            while (sample >= limit) sample = opponent();
            board = board.play(actions[sample % actions.size()]);
        }
    }
    const int winner = *board.outcome();
    return winner == 0 ? 0 : winner == player ? 1 : -1;
}

void run_case(const std::string& mode, const std::string& algorithm, int budget,
              std::uint32_t seed, const std::string& input) {
    const bool dag = algorithm == "dag";
    if ((!dag && algorithm != "tree") || budget <= 0) throw std::invalid_argument("invalid configuration");
    if (mode == "match") {
        const int player = std::stoi(input);
        if (player != 1 && player != 2) throw std::invalid_argument("invalid player");
        std::cout << match(dag, budget, seed, player) << '\n';
        return;
    }
    const auto& key = input;
    if (key.size() != 10) throw std::invalid_argument("invalid state key");
    const auto board = reconstruct(Board{}, key);
    if (!board || board->outcome()) throw std::invalid_argument("invalid starting board");
    if (mode == "structure") {
        uct_detail::Search search(dag);
        const auto result = search.run(*board, budget, seed);
        const auto stats = search.structure();
        int visits = 0;
        for (const auto& edge : result.edges) visits += edge.visits;
        std::cout << result.action << ',' << visits << ',' << stats.nodes << ','
                  << stats.unique_states << ',' << stats.edges << '\n';
    } else if (mode == "time" || mode == "memory") {
#ifdef TRACK_ALLOCATIONS
        if (mode != "memory") throw std::invalid_argument("use uninstrumented executable");
#else
        if (mode != "time") throw std::invalid_argument("use memory executable");
#endif
        peak = 0;
        measuring = mode == "memory";
        const auto start = std::chrono::steady_clock::now();
        uct_detail::Search search(dag);
        const auto result = search.run(*board, budget, seed);
        const auto end = std::chrono::steady_clock::now();
        measuring = false;
        const auto ns = std::chrono::duration_cast<std::chrono::nanoseconds>(end - start).count();
        std::cout << result.action << ',' << (mode == "memory" ? peak : ns) << '\n';
    } else {
        throw std::invalid_argument("invalid mode");
    }
}

int main() try {
    std::string line;
    while (std::getline(std::cin, line)) {
        std::istringstream args(line);
        std::string mode, algorithm, input, extra;
        int budget;
        std::uint32_t seed;
        if (!(args >> mode >> algorithm >> budget >> seed >> input) || args >> extra) {
            throw std::invalid_argument("mode algorithm budget seed state_key_or_player");
        }
        run_case(mode, algorithm, budget, seed, input);
    }
} catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
}
