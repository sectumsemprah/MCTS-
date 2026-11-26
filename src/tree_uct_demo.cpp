#include "minimax.hpp"
#include "tree_uct.hpp"

#include <algorithm>
#include <iostream>

int main() {
    constexpr int budget = 200;
    constexpr std::uint32_t seed = 20261126;
    const Board board = Board{}.play(1).play(4).play(2).play(5);
    const auto result = TreeUCT::search(board, budget, seed);
    const auto optimal = Minimax{}.solve(board);
    const bool hit = std::find(optimal.actions.begin(), optimal.actions.end(), result.action)
        != optimal.actions.end();

    std::cout << "state_key=" << board.key() << " budget=" << budget
              << " seed=" << seed << '\n';
    std::cout << "selected_action=" << result.action << " minimax_value=" << optimal.value
              << " optimal_hit=" << std::boolalpha << hit << '\n';
    std::cout << "action,visits,reward_sum\n";
    for (const auto& edge : result.edges) {
        std::cout << edge.action << ',' << edge.visits << ',' << edge.reward_sum << '\n';
    }
    return std::cout ? 0 : 1;
}
