#include "../src/algorithms/Components.hpp"
#include "../src/benchmark/Benchmark.hpp"
#include "../src/graph/GraphText.hpp"
#include "../../lab1/src/collections/BinaryTree.hpp"
#include "Tests.hpp"

#include <limits>
#include <utility>

namespace {

void TestPath() {
    Graph<double> graph = GenerateTopologyGraph(GraphTopology::kPath, 5, 0, 3, 3, EdgeOrder::kRandom, 42);
    assert(graph.GetVertexCount() == 5 && graph.GetEdgeCount() == 4);
    assert(graph.EdgesOf(0).GetLength() == 1 && graph.EdgesOf(4).GetLength() == 1);
    for (size_t i = 0; i < graph.GetEdgeCount(); ++i) {
        const auto& edge = graph.GetEdge(i);
        assert(edge.to == edge.from + 1 && edge.weight == 3);
    }
    assert(FindComponents(graph).count == 1);

    Graph<double> single = GenerateTopologyGraph(GraphTopology::kPath, 1, 0, 3, 3, EdgeOrder::kRandom, 42);
    assert(single.GetVertexCount() == 1 && single.GetEdgeCount() == 0);
}

void TestCycle() {
    Graph<double> graph = GenerateTopologyGraph(GraphTopology::kCycle, 5, 0, -10, 20, EdgeOrder::kAscending, 42);
    assert(graph.GetVertexCount() == 5 && graph.GetEdgeCount() == 5);
    for (int v = 0; v < graph.GetVertexCount(); ++v) {
        assert(graph.EdgesOf(v).GetLength() == 2);
    }
    assert(FindComponents(graph).count == 1);

    double expected = 0;
    for (size_t i = 1; i < graph.GetEdgeCount(); ++i) {
        assert(graph.GetEdge(i - 1).weight <= graph.GetEdge(i).weight);
        expected += graph.GetEdge(i - 1).weight;
    }
    for (const auto& algorithm : kSpanningAlgorithms<double>) {
        const auto forest = algorithm.run(graph);
        assert(forest.treeCount == 1 && forest.edges.GetLength() == 4 && forest.totalWeight == expected);
    }
}

void TestGrid() {
    Graph<double> graph = GenerateTopologyGraph(GraphTopology::kGrid, 2, 3, -4, 6, EdgeOrder::kDescending, 17);
    assert(graph.GetVertexCount() == 6 && graph.GetEdgeCount() == 7);
    Set<std::pair<int, int>> expected;
    const std::pair<int, int> gridEdges[] = {{0, 1}, {0, 3}, {1, 2}, {1, 4}, {2, 5}, {3, 4}, {4, 5}};
    for (const auto& endpoints : gridEdges) {
        expected.Insert(endpoints);
    }
    for (size_t i = 0; i < graph.GetEdgeCount(); ++i) {
        const auto& edge = graph.GetEdge(i);
        assert(expected.Remove({edge.from, edge.to}));
        assert(edge.weight >= -4 && edge.weight <= 6);
        assert(i == 0 || graph.GetEdge(i - 1).weight >= edge.weight);
    }
    assert(expected.IsEmpty());
    assert(FindComponents(graph).count == 1);
    const auto randomGrid = GenerateTopologyGraph(GraphTopology::kGrid, 2, 3, -4, 6, EdgeOrder::kRandom, 17);
    assert(GraphToText(randomGrid) == GraphToText(
        GenerateTopologyGraph(GraphTopology::kGrid, 2, 3, -4, 6, EdgeOrder::kRandom, 17)));

    const auto column = GenerateTopologyGraph(GraphTopology::kGrid, 4, 1, 1, 1, EdgeOrder::kRandom, 17);
    assert(column.GetVertexCount() == 4 && column.GetEdgeCount() == 3);
    assert(FindComponents(column).count == 1);
    const auto row = GenerateTopologyGraph(GraphTopology::kGrid, 1, 4, 1, 1, EdgeOrder::kRandom, 17);
    assert(row.GetVertexCount() == 4 && row.GetEdgeCount() == 3);
    assert(FindComponents(row).count == 1);
}

void TestInvalidTopologyParameters() {
    assert(Throws([] { GenerateTopologyGraph(GraphTopology::kPath, 0, 0, 1, 1, EdgeOrder::kRandom, 0); }));
    assert(Throws([] { GenerateTopologyGraph(GraphTopology::kCycle, 2, 0, 1, 1, EdgeOrder::kRandom, 0); }));
    assert(Throws([] { GenerateTopologyGraph(GraphTopology::kGrid, 3, 0, 1, 1, EdgeOrder::kRandom, 0); }));
    assert(Throws([] { GenerateTopologyGraph(GraphTopology::kGrid, 0, 3, 1, 1, EdgeOrder::kRandom, 0); }));
    assert(Throws([] {
        GenerateTopologyGraph(GraphTopology::kGrid, std::numeric_limits<int>::max(), 2, 1, 1, EdgeOrder::kRandom, 0);
    }));
    assert(Throws([] { GenerateTopologyGraph(GraphTopology::kPath, 3, 0, 2, 1, EdgeOrder::kRandom, 0); }));
}

}

void RunTopologyTests() {
    std::cout << "Генерация графов заданной топологии\n";
    RunTest("цепочка", TestPath);
    RunTest("цикл и его минимальный остов", TestCycle);
    RunTest("прямоугольная решётка, веса и порядок", TestGrid);
    RunTest("недопустимые параметры топологии", TestInvalidTopologyParameters);
}
