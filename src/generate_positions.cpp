#include "minimax.hpp"

#include <algorithm>
#include <iostream>
#include <random>
#include <unordered_set>

void enumerate(const Board& board, std::unordered_set<std::string>& seen,
               std::array<std::vector<Board>, 3>& groups) {
    if (board.outcome() || !seen.insert(board.key()).second) return;
    const int count = board.moves();
    if (count > 0) groups[count <= 3 ? 0 : count <= 5 ? 1 : 2].push_back(board);
    for (int action : board.legal_moves()) enumerate(board.play(action), seen, groups);
}

int main() {
    const Board start;
    std::array<std::vector<Board>, 3> groups;
    std::unordered_set<std::string> seen;
    enumerate(start, seen, groups);

    Minimax minimax;
    std::array<std::vector<Board>, 3> samples;
    samples[0].push_back(start.play(1).play(5).play(2));
    samples[1].push_back(start.play(1).play(4).play(2).play(5));
    const auto multiple_optima = std::find_if(groups[0].begin(), groups[0].end(),
        [&](const auto& board) { return minimax.solve(board).actions.size() > 1; });
    if (multiple_optima != groups[0].end()) samples[0].push_back(*multiple_optima);

    std::mt19937 random(20261126);
    std::cout << "phase,state_key,value,optimal_actions\n";
    constexpr const char* phases[] = {"early", "middle", "late"};
    for (std::size_t phase = 0; phase < groups.size(); ++phase) {
        auto& pool = groups[phase];
        std::unordered_set<std::string> selected;
        for (const auto& board : samples[phase]) selected.insert(board.key());
        while (samples[phase].size() < 4) {
            const auto index = random() % pool.size();
            if (selected.insert(pool[index].key()).second) {
                samples[phase].push_back(pool[index]);
            }
        }
        for (const auto& board : samples[phase]) {
            const auto decision = minimax.solve(board);
            std::cout << phases[phase] << ',' << board.key() << ',' << decision.value << ',';
            for (std::size_t i = 0; i < decision.actions.size(); ++i) {
                if (i > 0) std::cout << '|';
                std::cout << decision.actions[i];
            }
            std::cout << '\n';
        }
    }
    return std::cout ? 0 : 1;
}
