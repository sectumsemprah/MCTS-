#pragma once

#include "board.hpp"
#include <unordered_map>

struct Decision {
    int value;
    std::vector<int> actions;
};

class Minimax {
public:
    Decision solve(const Board& board) {
        const auto key = board.key();
        const auto cached = cache_.find(key);
        if (cached != cache_.end()) return cached->second;

        Decision best{-2, {}};
        if (const auto outcome = board.outcome()) {
            best.value = *outcome == 0 ? 0 : (*outcome == board.turn() ? 1 : -1);
        } else {
            for (int action : board.legal_moves()) {
                const int value = -solve(board.play(action)).value;
                if (value > best.value) best = {value, {}};
                if (value == best.value) best.actions.push_back(action);
            }
        }
        cache_.emplace(key, best);
        return best;
    }

private:
    std::unordered_map<std::string, Decision> cache_;
};
