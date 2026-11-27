#pragma once

#include <sstream>
#include <stdexcept>
#include <string>

#include "Graph.hpp"

inline std::invalid_argument LineError(int line, const std::string& message) {
    return std::invalid_argument("строка " + std::to_string(line) + ": " + message);
}

template <typename TWeight>
Graph<TWeight> ParseGraph(const std::string& text) {
    std::istringstream lines(text);
    std::string line;
    int lineNumber = 0;
    bool hasCount = false;
    Graph<TWeight> graph;
    while (std::getline(lines, line)) {
        ++lineNumber;
        std::istringstream in(line);
        if ((in >> std::ws).eof()) {
            continue;
        }
        if (!hasCount) {
            int count = 0;
            if (!(in >> count) || count < 0 || !(in >> std::ws).eof()) {
                throw LineError(lineNumber, "ожидалось число вершин");
            }
            graph = Graph<TWeight>(count);
            hasCount = true;
            continue;
        }
        int from = 0;
        int to = 0;
        TWeight weight = TWeight();
        if (!(in >> from >> to >> weight) || !(in >> std::ws).eof()) {
            throw LineError(lineNumber, "ожидалось «вершина вершина вес»");
        }
        try {
            graph.AddEdge(from, to, weight);
        } catch (const std::exception& error) {
            throw LineError(lineNumber, error.what());
        }
    }
    return graph;
}

template <typename TWeight>
std::string GraphToText(const Graph<TWeight>& graph) {
    std::ostringstream out;
    out << graph.GetVertexCount() << '\n';
    for (size_t i = 0; i < graph.GetEdgeCount(); ++i) {
        const Edge<TWeight>& edge = graph.GetEdge(i);
        out << edge.from << ' ' << edge.to << ' ' << edge.weight << '\n';
    }
    return out.str();
}
