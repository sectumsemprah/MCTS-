#include "dag_uct.hpp"
#include "minimax.hpp"

#include <algorithm>
#include <iostream>

void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

void check_transposition() {
    const Board root;
    uct_detail::Search graph(true);
    auto& first = graph.node_for(root.play(1).play(2).play(5));
    auto& second = graph.node_for(root.play(5).play(3).play(1));
    require(&first != &second, "The parents must be distinct");

    std::mt19937 random(20261126);
    const int first_winner = graph.simulate(first, random);
    const auto& left = first.edges.front();
    const auto& right = second.edges.front();
    require(left.action == 3 && right.action == 2, "Unexpected transposition moves");
    require(left.visits == 1 && left.child && !right.child && right.visits == 0,
            "The first rollout must only touch the left incoming edge");
    const int left_reward = left.reward_sum;

    const int second_winner = graph.simulate(second, random);
    require(left.child == right.child, "Both edges must lead to the same node");
    require(left.child->board.key() == root.play(1).play(2).play(5).play(3).key(),
            "Unexpected shared state");
    require(left.visits == 1 && left.reward_sum == left_reward && right.visits == 1,
            "The second rollout must leave the left incoming edge unchanged");
    constexpr int reward_for_o[] = {0, -1, 1};
    require(left_reward == reward_for_o[first_winner] &&
            right.reward_sum == reward_for_o[second_winner],
            "Incoming edges must store rewards from O's perspective");
}

void check_search() {
    constexpr int budget = 200;
    constexpr std::uint32_t seed = 20261126;
    const Board board = Board{}.play(1).play(4).play(2).play(5);
    const auto dag = DagUCT::search(board, budget, seed);
    const auto optimal = Minimax{}.solve(board).actions;
    require(std::find(optimal.begin(), optimal.end(), dag.action) != optimal.end(),
            "DAG search missed the immediate win");

    int visits = 0;
    for (const auto& edge : dag.edges) visits += edge.visits;
    require(visits == budget, "Root visit count must equal the simulation budget");

    uct_detail::Search no_sharing(false);
    const Board empty;
    require(&no_sharing.node_for(empty) != &no_sharing.node_for(empty),
            "Without sharing, the same state must create distinct nodes");
    const auto tree = TreeUCT::search(board, budget, seed);
    const auto unshared = no_sharing.run(board, budget, seed);
    require(tree.action == 3 && tree.action == unshared.action &&
            tree.edges.size() == unshared.edges.size(), "Tree baseline changed");
    require(tree.edges.front().visits == 178 && tree.edges.front().reward_sum == 178,
            "Tree demo statistics changed");
    for (std::size_t i = 0; i < tree.edges.size(); ++i) {
        const auto& a = tree.edges[i];
        const auto& b = unshared.edges[i];
        require(a.action == b.action && a.visits == b.visits && a.reward_sum == b.reward_sum,
                "Unshared search differs from Tree-UCT");
    }
}

int main() {
    try {
        check_transposition();
        check_search();
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
