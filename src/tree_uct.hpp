#pragma once

#include "board.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <memory>
#include <random>
#include <unordered_map>
#include <unordered_set>

struct RootEdgeStats {
    int action;
    int visits;
    int reward_sum;
};

struct TreeSearchResult {
    int action;
    std::vector<RootEdgeStats> edges;
};

namespace uct_detail {

inline int random_action(const Board& board, std::mt19937& random) {
    const auto actions = board.legal_moves();
    constexpr std::uint64_t range = std::uint64_t{1} << 32;
    const auto limit = range - range % actions.size();
    auto sample = random();
    while (sample >= limit) sample = random();
    return actions[sample % actions.size()];
}

class Search {
public:
    explicit Search(bool share_states) : share_states_(share_states) {}

    TreeSearchResult run(const Board& board, int budget, std::uint32_t seed) {
        if (budget <= 0 || board.outcome()) {
            throw std::invalid_argument("Search requires a nonterminal board and positive budget");
        }
        Node& root = node_for(board);
        std::mt19937 random(seed);
        for (int i = 0; i < budget; ++i) simulate(root, random);

        const auto best = std::max_element(root.edges.begin(), root.edges.end(),
            [](const auto& a, const auto& b) { return a.visits < b.visits; });
        TreeSearchResult result{best->action, {}};
        for (const auto& edge : root.edges) {
            result.edges.push_back(edge);
        }
        return result;
    }

    struct Structure {
        std::size_t nodes;
        std::size_t unique_states;
        std::size_t edges;
    };

    Structure structure() const {
        std::unordered_set<std::string> keys;
        std::size_t edges = 0;
        for (const auto& node : nodes_) {
            keys.insert(node->board.key());
            edges += node->expanded;
        }
        return {nodes_.size(), keys.size(), edges};
    }

    struct Node;
    struct Edge : RootEdgeStats {
        Node* child;
    };

    struct Node {
        explicit Node(const Board& position) : board(position) {
            for (int action : board.legal_moves()) edges.push_back({{action, 0, 0}, nullptr});
        }

        Board board;
        std::vector<Edge> edges;
        int departures = 0;
        std::size_t expanded = 0;
    };

    Node& node_for(const Board& board) {
        const auto key = share_states_ ? board.key() : std::string{};
        if (share_states_) {
            if (const auto found = index_.find(key); found != index_.end()) return *found->second;
        }
        nodes_.push_back(std::make_unique<Node>(board));
        if (share_states_) index_.emplace(key, nodes_.back().get());
        return *nodes_.back();
    }

    int simulate(Node& node, std::mt19937& random) {
        if (const auto outcome = node.board.outcome()) return *outcome;

        const bool expand = node.expanded < node.edges.size();
        Edge& edge = expand ? node.edges[node.expanded++] : select(node);
        if (expand) edge.child = &node_for(node.board.play(edge.action));
        const int winner = expand ? rollout(edge.child->board, random) : simulate(*edge.child, random);
        ++node.departures;
        ++edge.visits;
        if (winner != 0) edge.reward_sum += winner == node.board.turn() ? 1 : -1;
        return winner;
    }

private:
    bool share_states_;
    std::vector<std::unique_ptr<Node>> nodes_;
    std::unordered_map<std::string, Node*> index_;

    static int rollout(Board board, std::mt19937& random) {
        for (;;) {
            if (const auto outcome = board.outcome()) return *outcome;
            board = board.play(random_action(board, random));
        }
    }

    static Edge& select(Node& node) {
        Edge* best = &node.edges.front();
        double best_score = -2.0;
        const double exploration = 2.0 * std::log(node.departures);
        for (auto& edge : node.edges) {
            const double score = static_cast<double>(edge.reward_sum) / edge.visits
                + std::sqrt(exploration / edge.visits);
            if (score > best_score) {
                best_score = score;
                best = &edge;
            }
        }
        return *best;
    }
};

} // namespace uct_detail

class TreeUCT {
public:
    static TreeSearchResult search(const Board& board, int budget, std::uint32_t seed) {
        return uct_detail::Search(false).run(board, budget, seed);
    }
};
