#pragma once

#include <cstddef>

#include "../../../lab1/src/base/DynamicArray.hpp"

#include "../graph/Graph.hpp"

struct Components {
    DynamicArray<int> componentOf;
    int count = 0;
};

template <typename TWeight>
Components FindComponents(const Graph<TWeight>& graph) {
    Components result;
    int vertexCount = graph.GetVertexCount();
    for (int v = 0; v < vertexCount; ++v) {
        result.componentOf.Append(-1);
    }
    DynamicArray<int> queue;
    size_t head = 0;
    for (int start = 0; start < vertexCount; ++start) {
        if (result.componentOf[start] != -1) {
            continue;
        }
        result.componentOf[start] = result.count;
        queue.Append(start);
        for (; head < queue.GetLength(); ++head) {
            int vertex = queue[head];
            const DynamicArray<size_t>& edges = graph.EdgesOf(vertex);
            for (size_t i = 0; i < edges.GetLength(); ++i) {
                int next = graph.GetEdge(edges[i]).Other(vertex);
                if (result.componentOf[next] == -1) {
                    result.componentOf[next] = result.count;
                    queue.Append(next);
                }
            }
        }
        ++result.count;
    }
    return result;
}
