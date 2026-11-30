#include "Benchmark.hpp"

#include <algorithm>
#include <chrono>
#include <fstream>
#include <iomanip>
#include <limits>
#include <random>
#include <stdexcept>
#include <utility>

namespace {

void CheckWeightRange(int minWeight, int maxWeight) {
    if (minWeight > maxWeight) {
        throw std::invalid_argument("минимальный вес больше максимального");
    }
}

void OrderEdges(DynamicArray<Edge<double>>& edges, EdgeOrder order) {
    if (order == EdgeOrder::kRandom || edges.IsEmpty()) {
        return;
    }
    Edge<double>* begin = &edges[0];
    Edge<double>* end = begin + edges.GetLength();
    std::sort(begin, end, [](const Edge<double>& a, const Edge<double>& b) { return a.weight < b.weight; });
    if (order == EdgeOrder::kDescending) {
        std::reverse(begin, end);
    }
}

}

DynamicArray<Edge<double>> GenerateEdges(int vertexCount, size_t edgeCount, int minWeight, int maxWeight,
                                         EdgeOrder order, unsigned seed) {
    if (vertexCount < 0) {
        throw std::invalid_argument("число вершин не может быть отрицательным");
    }
    if (edgeCount > 0 && vertexCount < 2) {
        throw std::invalid_argument("для ребер нужно хотя бы 2 вершины");
    }
    CheckWeightRange(minWeight, maxWeight);
    std::mt19937 random(seed);
    std::uniform_int_distribution<int> vertex(0, std::max(vertexCount - 1, 0));
    std::uniform_int_distribution<int> weight(minWeight, maxWeight);
    DynamicArray<Edge<double>> edges;
    for (size_t i = 0; i < edgeCount; ++i) {
        int from = vertex(random);
        int to = vertex(random);
        while (to == from) {
            to = vertex(random);
        }
        edges.Append(Edge<double>{from, to, static_cast<double>(weight(random))});
    }
    OrderEdges(edges, order);
    return edges;
}

Graph<double> MakeGraph(int vertexCount, const DynamicArray<Edge<double>>& edges) {
    Graph<double> graph(vertexCount);
    for (size_t i = 0; i < edges.GetLength(); ++i) {
        graph.AddEdge(edges[i].from, edges[i].to, edges[i].weight);
    }
    return graph;
}

Graph<double> GenerateGraph(int vertexCount, size_t edgeCount, int minWeight, int maxWeight, EdgeOrder order,
                            unsigned seed) {
    return MakeGraph(vertexCount, GenerateEdges(vertexCount, edgeCount, minWeight, maxWeight, order, seed));
}

Graph<double> GenerateTopologyGraph(GraphTopology topology, int verticesOrRows, int columns,
                                   int minWeight, int maxWeight, EdgeOrder order, unsigned seed) {
    CheckWeightRange(minWeight, maxWeight);
    int vertexCount = verticesOrRows;
    if (topology == GraphTopology::kGrid) {
        if (verticesOrRows < 1 || columns < 1) {
            throw std::invalid_argument("в решётке должна быть хотя бы одна строка и один столбец");
        }
        if (verticesOrRows > std::numeric_limits<int>::max() / columns) {
            throw std::invalid_argument("слишком много вершин в решётке");
        }
        vertexCount = verticesOrRows * columns;
    } else if (topology == GraphTopology::kCycle && vertexCount < 3) {
        throw std::invalid_argument("для цикла нужно хотя бы 3 вершины");
    } else if (vertexCount < 1) {
        throw std::invalid_argument("для цепочки нужна хотя бы одна вершина");
    }

    std::mt19937 random(seed);
    std::uniform_int_distribution<int> weight(minWeight, maxWeight);
    DynamicArray<Edge<double>> edges;
    auto addEdge = [&](int from, int to) {
        edges.Append(Edge<double>{from, to, static_cast<double>(weight(random))});
    };

    if (topology == GraphTopology::kGrid) {
        for (int v = 0; v < vertexCount; ++v) {
            if (v % columns < columns - 1) {
                addEdge(v, v + 1);
            }
            if (v < vertexCount - columns) {
                addEdge(v, v + columns);
            }
        }
    } else {
        for (int v = 1; v < vertexCount; ++v) {
            addEdge(v - 1, v);
        }
        if (topology == GraphTopology::kCycle) {
            addEdge(vertexCount - 1, 0);
        }
    }
    if (order == EdgeOrder::kRandom && edges.GetLength() > 1) {
        std::shuffle(&edges[0], &edges[0] + edges.GetLength(), random);
    } else {
        OrderEdges(edges, order);
    }
    return MakeGraph(vertexCount, edges);
}

TimedForest RunTimed(const SpanningAlgorithm<double>& algorithm, const Graph<double>& graph) {
    auto start = std::chrono::steady_clock::now();
    SpanningForest<double> forest = algorithm.run(graph);
    double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
    return TimedForest{std::move(forest), ms};
}

bool RunBenchmark(bool quick, std::ostream& out) {
    const size_t sizes[] = {1000, 2000, 5000, 10000, 20000, 50000, 100000, 200000, 500000, 1000000};
    const EdgeOrder orders[] = {EdgeOrder::kAscending, EdgeOrder::kDescending, EdgeOrder::kRandom};
    const char* orderNames[] = {"ascending", "descending", "random"};
    const size_t limit = quick ? 100000 : 1000000;

    std::ofstream csv("results/results.csv");
    if (!csv) {
        out << "не удалось открыть results/results.csv, запускайте из папки lab3\n";
        return false;
    }
    csv << "algorithm,order,edges,vertices,ms\n";
    out << std::fixed << std::setprecision(2);
    out << "алгоритм, порядок ребер, ребер, вершин, мс\n";
    for (size_t edges : sizes) {
        if (edges > limit) {
            break;
        }
        int vertices = static_cast<int>(edges / 4);
        for (int order = 0; order < 3; ++order) {
            Graph<double> graph = GenerateGraph(vertices, edges, 1, 1000, orders[order], 42);
            bool first = true;
            double weight = 0;
            for (const SpanningAlgorithm<double>& algorithm : kSpanningAlgorithms<double>) {
                TimedForest result = RunTimed(algorithm, graph);
                if (first) {
                    weight = result.forest.totalWeight;
                    first = false;
                } else if (result.forest.totalWeight != weight) {
                    out << "ошибка: алгоритмы дали разный вес остова\n";
                }
                csv << algorithm.name << ',' << orderNames[order] << ',' << edges << ',' << vertices << ','
                    << result.ms << '\n';
                out << algorithm.name << ", " << orderNames[order] << ", " << edges << ", " << vertices << ", "
                    << result.ms << std::endl;
            }
        }
    }
    out << "результаты сохранены в results/results.csv\n";
    return true;
}
