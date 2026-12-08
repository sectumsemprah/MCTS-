#pragma once

#include <array>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

class Board {
public:
    int turn() const { return turn_; }
    int moves() const { return moves_; }

    std::optional<int> outcome() const {
        constexpr int lines[][3] = {
            {0,1,2}, {3,4,5}, {6,7,8}, {0,3,6},
            {1,4,7}, {2,5,8}, {0,4,8}, {2,4,6}
        };
        for (const auto& line : lines) {
            const int first = cells_[line[0]];
            if (first && first == cells_[line[1]] && first == cells_[line[2]]) {
                return first;
            }
        }
        return moves_ == 9 ? std::optional<int>{0} : std::nullopt;
    }

    std::vector<int> legal_moves() const {
        std::vector<int> result;
        if (outcome()) return result;
        for (int action = 1; action <= 9; ++action) {
            if (cells_[action - 1] == 0) result.push_back(action);
        }
        return result;
    }

    Board play(int action) const {
        if (action < 1 || action > 9 || outcome() || cells_[action - 1]) {
            throw std::invalid_argument("Illegal move");
        }
        Board next = *this;
        next.cells_[action - 1] = turn_;
        next.turn_ = 3 - turn_;
        ++next.moves_;
        return next;
    }

    std::string key() const {
        std::string result;
        for (int cell : cells_) result += static_cast<char>('0' + cell);
        result += static_cast<char>('0' + turn_);
        return result;
    }

private:
    std::array<int, 9> cells_{};
    int turn_ = 1;
    int moves_ = 0;
};
