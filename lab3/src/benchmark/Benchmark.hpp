#pragma once

#include <cstddef>
#include <ostream>

#include "../../../lab1/src/base/DynamicArray.hpp"

#include "../algorithms/SpanningForest.hpp"
#include "../graph/Graph.hpp"

enum class EdgeOrder { kAscending, kDescending, kRandom };
enum class GraphTopology { kPath, kCycle, kGrid };

DynamicArray<Edge<double>> GenerateEdges(int vertexCount, size_t edgeCount, int minWeight, int maxWeight,
                                         EdgeOrder order, unsigned seed);
Graph<double> MakeGraph(int vertexCount, const DynamicArray<Edge<double>>& edges);
Graph<double> GenerateGraph(int vertexCount, size_t edgeCount, int minWeight, int maxWeight, EdgeOrder order,
                            unsigned seed);
Graph<double> GenerateTopologyGraph(GraphTopology topology, int verticesOrRows, int columns,
                                   int minWeight, int maxWeight, EdgeOrder order, unsigned seed);

struct TimedForest {
    SpanningForest<double> forest;
    double ms = 0;
};

TimedForest RunTimed(const SpanningAlgorithm<double>& algorithm, const Graph<double>& graph);

bool RunBenchmark(bool quick, std::ostream& out);
