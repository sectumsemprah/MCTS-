#pragma once

#include "tree_uct.hpp"

class DagUCT {
public:
    static TreeSearchResult search(const Board& board, int budget, std::uint32_t seed) {
        return uct_detail::Search(true).run(board, budget, seed);
    }
};
