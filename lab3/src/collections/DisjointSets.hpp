#pragma once

#include <utility>

#include "../../../lab1/src/base/DynamicArray.hpp"

class DisjointSets {
public:
    explicit DisjointSets(int count) {
        for (int i = 0; i < count; ++i) {
            parent_.Append(i);
            rank_.Append(0);
        }
    }

    int Find(int element) {
        if (parent_[element] != element) {
            parent_[element] = Find(parent_[element]);
        }
        return parent_[element];
    }

    bool Unite(int a, int b) {
        a = Find(a);
        b = Find(b);
        if (a == b) {
            return false;
        }
        if (rank_[a] < rank_[b]) {
            std::swap(a, b);
        }
        parent_[b] = a;
        if (rank_[a] == rank_[b]) {
            ++rank_[a];
        }
        return true;
    }

private:
    DynamicArray<int> parent_;
    DynamicArray<int> rank_;
};
