#pragma once

#include "board.hpp"

#include <cmath>
#include <cstdint>
#include <memory>
#include <random>

struct RootEdgeStats {
    int action;
    int visits;
    int reward_sum;
};

struct TreeSearchResult {
    int action;
    std::vector<RootEdgeStats> edges;
};

class TreeUCT {
public:
    static TreeSearchResult search(const Board& board, int budget, std::uint32_t seed) {
        if (budget <= 0 || board.outcome()) {
            throw std::invalid_argument("Search requires a nonterminal board and positive budget");
        }
        Node root(board);
        std::mt19937 random(seed);
        for (int iteration = 0; iteration < budget; ++iteration) {
            simulate(root, random);
        }

        TreeSearchResult result{root.edges.front().action, {}};
        int best_visits = 0;
        for (const auto& edge : root.edges) {
            result.edges.push_back({edge.action, edge.visits, edge.reward_sum});
            if (edge.visits > best_visits) {
                result.action = edge.action;
                best_visits = edge.visits;
            }
        }
        return result;
    }

private:
    struct Edge;

    struct Node {
        explicit Node(const Board& position) : board(position) {
            for (int action : board.legal_moves()) edges.push_back({action, 0, 0, nullptr});
        }

        Board board;
        std::vector<Edge> edges;
        int departures = 0;
        std::size_t expanded = 0;
    };

    struct Edge {
        int action;
        int visits;
        int reward_sum;
        std::unique_ptr<Node> child;
    };

    static int rollout(Board board, std::mt19937& random) {
        while (!board.outcome()) {
            const auto actions = board.legal_moves();
            constexpr std::uint64_t range = std::uint64_t{1} << 32;
            const auto limit = range - range % actions.size();
            auto sample = random();
            while (sample >= limit) sample = random();
            board = board.play(actions[sample % actions.size()]);
        }
        return *board.outcome();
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

    static int simulate(Node& node, std::mt19937& random) {
        if (const auto outcome = node.board.outcome()) return *outcome;

        const bool expand = node.expanded < node.edges.size();
        Edge& edge = expand ? node.edges[node.expanded++] : select(node);
        int winner;
        if (expand) {
            edge.child = std::make_unique<Node>(node.board.play(edge.action));
            winner = rollout(edge.child->board, random);
        } else {
            winner = simulate(*edge.child, random);
        }
        ++node.departures;
        ++edge.visits;
        if (winner != 0) edge.reward_sum += winner == node.board.turn() ? 1 : -1;
        return winner;
    }
};
