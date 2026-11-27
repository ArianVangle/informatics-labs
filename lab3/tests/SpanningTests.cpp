#include "../src/algorithms/Components.hpp"
#include "../src/algorithms/SpanningForest.hpp"
#include "../src/benchmark/Benchmark.hpp"
#include "Tests.hpp"

namespace {

template <typename TWeight>
void CheckForest(const Graph<TWeight>& graph, const SpanningForest<TWeight>& forest) {
    DisjointSets sets(graph.GetVertexCount());
    TWeight sum = TWeight();
    for (size_t i = 0; i < forest.edges.GetLength(); ++i) {
        const Edge<TWeight>& edge = graph.GetEdge(forest.edges[i]);
        assert(sets.Unite(edge.from, edge.to));
        sum = sum + edge.weight;
    }
    assert(sum == forest.totalWeight);
    Components components = FindComponents(graph);
    assert(forest.treeCount == components.count);
    assert(static_cast<int>(forest.edges.GetLength()) == graph.GetVertexCount() - components.count);
}

template <typename TWeight>
void CheckAll(const Graph<TWeight>& graph, TWeight weight, int trees) {
    for (const SpanningAlgorithm<TWeight>& algorithm : kSpanningAlgorithms<TWeight>) {
        SpanningForest<TWeight> forest = algorithm.run(graph);
        CheckForest(graph, forest);
        assert(forest.totalWeight == weight && forest.treeCount == trees);
    }
}

void TestKnownGraph() {
    Graph<int> graph(4);
    graph.AddEdge(0, 1, 1);
    graph.AddEdge(1, 2, 2);
    graph.AddEdge(2, 3, 3);
    graph.AddEdge(0, 3, 4);
    graph.AddEdge(0, 2, 5);
    CheckAll(graph, 6, 1);
}

void TestDisconnected() {
    Graph<int> graph(6);
    graph.AddEdge(0, 1, 3);
    graph.AddEdge(1, 2, 1);
    graph.AddEdge(0, 2, 2);
    graph.AddEdge(3, 4, 5);
    CheckAll(graph, 8, 3);
}

void TestEmptyAndLonely() {
    CheckAll(Graph<int>(), 0, 0);
    CheckAll(Graph<int>(3), 0, 3);
}

void TestParallelNegativeEqual() {
    Graph<int> graph(3);
    graph.AddEdge(0, 1, 5);
    graph.AddEdge(0, 1, -2);
    graph.AddEdge(1, 2, -2);
    graph.AddEdge(0, 2, -2);
    CheckAll(graph, -4, 1);
}

void TestDoubleWeights() {
    Graph<double> graph(3);
    graph.AddEdge(0, 1, 0.5);
    graph.AddEdge(1, 2, 0.25);
    graph.AddEdge(0, 2, 1.0);
    CheckAll(graph, 0.75, 1);
}

void TestRandomAgree() {
    const EdgeOrder orders[] = {EdgeOrder::kAscending, EdgeOrder::kDescending, EdgeOrder::kRandom};
    for (unsigned seed = 0; seed < 100; ++seed) {
        int vertices = 2 + static_cast<int>(seed % 30);
        size_t edges = (seed * 7) % 70;
        Graph<double> graph = GenerateGraph(vertices, edges, -10, 10, orders[seed % 3], seed);
        SpanningForest<double> prim = PrimForest(graph);
        SpanningForest<double> kruskal = KruskalForest(graph);
        CheckForest(graph, prim);
        CheckForest(graph, kruskal);
        assert(prim.totalWeight == kruskal.totalWeight && prim.treeCount == kruskal.treeCount);
    }
}

void TestGenerate() {
    DynamicArray<Edge<double>> ascending = GenerateEdges(10, 50, 1, 100, EdgeOrder::kAscending, 7);
    DynamicArray<Edge<double>> descending = GenerateEdges(10, 50, 1, 100, EdgeOrder::kDescending, 7);
    assert(ascending.GetLength() == 50 && descending.GetLength() == 50);
    for (size_t i = 0; i < 50; ++i) {
        assert(ascending[i].from != ascending[i].to);
        assert(ascending[i].weight >= 1 && ascending[i].weight <= 100);
        assert(ascending[i].weight == descending[49 - i].weight);
        assert(i == 0 || ascending[i - 1].weight <= ascending[i].weight);
    }
    assert(GenerateEdges(10, 50, 1, 100, EdgeOrder::kRandom, 3)[0].weight ==
           GenerateEdges(10, 50, 1, 100, EdgeOrder::kRandom, 3)[0].weight);
    assert(Throws([] { GenerateEdges(1, 1, 1, 2, EdgeOrder::kRandom, 1); }));
    assert(Throws([] { GenerateEdges(5, 1, 3, 2, EdgeOrder::kRandom, 1); }));
}

}

void RunSpanningTests() {
    std::cout << "Остов: Прим и Краскал\n";
    RunTest("известный граф", TestKnownGraph);
    RunTest("несвязный граф — остовный лес", TestDisconnected);
    RunTest("пустой граф и граф без ребер", TestEmptyAndLonely);
    RunTest("кратные, отрицательные и равные веса", TestParallelNegativeEqual);
    RunTest("вещественные веса", TestDoubleWeights);
    RunTest("совпадение на 100 случайных графах", TestRandomAgree);
    RunTest("генерация графа", TestGenerate);
}
