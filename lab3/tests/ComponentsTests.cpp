#include "../src/algorithms/Components.hpp"
#include "Tests.hpp"

namespace {

void TestEmpty() {
    Components components = FindComponents(Graph<int>());
    assert(components.count == 0 && components.componentOf.IsEmpty());
}

void TestNoEdges() {
    Components components = FindComponents(Graph<int>(4));
    assert(components.count == 4);
    for (int v = 0; v < 4; ++v) {
        assert(components.componentOf[v] == v);
    }
}

void TestConnected() {
    Graph<int> graph(4);
    graph.AddEdge(0, 1, 1);
    graph.AddEdge(2, 3, 1);
    graph.AddEdge(1, 2, 1);
    Components components = FindComponents(graph);
    assert(components.count == 1);
    for (int v = 0; v < 4; ++v) {
        assert(components.componentOf[v] == 0);
    }
}

void TestSeveral() {
    Graph<double> graph(6);
    graph.AddEdge(0, 1, 1.5);
    graph.AddEdge(2, 1, 1.5);
    graph.AddEdge(3, 4, 2);
    graph.AddEdge(4, 3, 7);
    Components components = FindComponents(graph);
    assert(components.count == 3);
    assert(components.componentOf[0] == 0 && components.componentOf[1] == 0 && components.componentOf[2] == 0);
    assert(components.componentOf[3] == 1 && components.componentOf[4] == 1);
    assert(components.componentOf[5] == 2);
}

}

void RunComponentsTests() {
    std::cout << "Компоненты связности\n";
    RunTest("пустой граф", TestEmpty);
    RunTest("граф без ребер", TestNoEdges);
    RunTest("связный граф", TestConnected);
    RunTest("несколько компонент", TestSeveral);
}
