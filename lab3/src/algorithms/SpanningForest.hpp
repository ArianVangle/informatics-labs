#pragma once

#include <algorithm>
#include <cstddef>
#include <utility>

#include "../../../lab1/src/base/DynamicArray.hpp"
#include "../../../lab1/src/collections/BinaryTree.hpp"

#include "../collections/DisjointSets.hpp"
#include "../graph/Graph.hpp"

template <typename TWeight>
struct SpanningForest {
    DynamicArray<size_t> edges;
    TWeight totalWeight = TWeight();
    int treeCount = 0;
};

template <typename TWeight>
void AddToForest(SpanningForest<TWeight>& forest, const Graph<TWeight>& graph, size_t edge) {
    forest.edges.Append(edge);
    forest.totalWeight = forest.totalWeight + graph.GetEdge(edge).weight;
}

template <typename TWeight>
void FinishForest(SpanningForest<TWeight>& forest, const Graph<TWeight>& graph) {
    forest.treeCount = graph.GetVertexCount() - static_cast<int>(forest.edges.GetLength());
}

template <typename TWeight>
SpanningForest<TWeight> KruskalForest(const Graph<TWeight>& graph) {
    DynamicArray<size_t> order;
    for (size_t i = 0; i < graph.GetEdgeCount(); ++i) {
        order.Append(i);
    }
    if (!order.IsEmpty()) {
        std::sort(&order[0], &order[0] + order.GetLength(), [&graph](size_t a, size_t b) {
            return graph.GetEdge(a).weight < graph.GetEdge(b).weight;
        });
    }
    DisjointSets sets(graph.GetVertexCount());
    SpanningForest<TWeight> forest;
    for (size_t i = 0; i < order.GetLength(); ++i) {
        const Edge<TWeight>& edge = graph.GetEdge(order[i]);
        if (sets.Unite(edge.from, edge.to)) {
            AddToForest(forest, graph, order[i]);
        }
    }
    FinishForest(forest, graph);
    return forest;
}

template <typename TWeight>
using PrimQueue = Set<std::pair<TWeight, size_t>>;

template <typename TWeight>
std::pair<TWeight, size_t> TakeMin(PrimQueue<TWeight>& queue) {
    auto enumerator = queue.GetEnumerator();
    enumerator->MoveNext();
    std::pair<TWeight, size_t> min = enumerator->GetCurrent();
    queue.Remove(min);
    return min;
}

template <typename TWeight>
void Visit(const Graph<TWeight>& graph, int vertex, DynamicArray<bool>& inTree, PrimQueue<TWeight>& queue) {
    inTree[vertex] = true;
    const DynamicArray<size_t>& edges = graph.EdgesOf(vertex);
    for (size_t i = 0; i < edges.GetLength(); ++i) {
        const Edge<TWeight>& edge = graph.GetEdge(edges[i]);
        if (!inTree[edge.Other(vertex)]) {
            queue.Insert({edge.weight, edges[i]});
        }
    }
}

template <typename TWeight>
SpanningForest<TWeight> PrimForest(const Graph<TWeight>& graph) {
    DynamicArray<bool> inTree;
    for (int v = 0; v < graph.GetVertexCount(); ++v) {
        inTree.Append(false);
    }
    SpanningForest<TWeight> forest;
    PrimQueue<TWeight> queue;
    for (int start = 0; start < graph.GetVertexCount(); ++start) {
        if (inTree[start]) {
            continue;
        }
        Visit(graph, start, inTree, queue);
        while (!queue.IsEmpty()) {
            size_t index = TakeMin(queue).second;
            const Edge<TWeight>& edge = graph.GetEdge(index);
            int next = inTree[edge.from] ? edge.to : edge.from;
            if (inTree[next]) {
                continue;
            }
            AddToForest(forest, graph, index);
            Visit(graph, next, inTree, queue);
        }
    }
    FinishForest(forest, graph);
    return forest;
}

template <typename TWeight>
struct SpanningAlgorithm {
    const char* name;
    SpanningForest<TWeight> (*run)(const Graph<TWeight>&);
};

template <typename TWeight>
const SpanningAlgorithm<TWeight> kSpanningAlgorithms[] = {
    {"Прим", PrimForest<TWeight>},
    {"Краскал", KruskalForest<TWeight>},
};
