#pragma once

#include <cstddef>
#include <stdexcept>
#include <string>

#include "../../../lab1/src/base/DynamicArray.hpp"

template <typename TWeight>
struct Edge {
    int from = 0;
    int to = 0;
    TWeight weight = TWeight();

    int Other(int vertex) const { return vertex == from ? to : from; }
};

template <typename TWeight>
class Graph {
public:
    explicit Graph(int vertexCount = 0) {
        if (vertexCount < 0) {
            throw std::invalid_argument("число вершин не может быть отрицательным");
        }
        for (int i = 0; i < vertexCount; ++i) {
            AddVertex();
        }
    }

    int AddVertex() {
        adjacency_.Append(DynamicArray<size_t>());
        return GetVertexCount() - 1;
    }

    void AddEdge(int from, int to, TWeight weight) {
        CheckVertex(from);
        CheckVertex(to);
        if (from == to) {
            throw std::invalid_argument("петля: ребро из вершины " + std::to_string(from) + " в нее же");
        }
        size_t index = edges_.GetLength();
        edges_.Append(Edge<TWeight>{from, to, weight});
        adjacency_[from].Append(index);
        adjacency_[to].Append(index);
    }

    int GetVertexCount() const { return static_cast<int>(adjacency_.GetLength()); }

    size_t GetEdgeCount() const { return edges_.GetLength(); }

    const Edge<TWeight>& GetEdge(size_t index) const { return edges_[index]; }

    const DynamicArray<size_t>& EdgesOf(int vertex) const {
        CheckVertex(vertex);
        return adjacency_[vertex];
    }

private:
    void CheckVertex(int vertex) const {
        if (vertex < 0 || vertex >= GetVertexCount()) {
            throw std::out_of_range("нет вершины " + std::to_string(vertex));
        }
    }

    DynamicArray<Edge<TWeight>> edges_;
    DynamicArray<DynamicArray<size_t>> adjacency_;
};
