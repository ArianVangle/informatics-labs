#include "../src/collections/DisjointSets.hpp"
#include "../src/graph/Graph.hpp"
#include "../src/graph/GraphText.hpp"
#include "Tests.hpp"

namespace {

void TestEmptyGraph() {
    Graph<int> empty;
    assert(empty.GetVertexCount() == 0 && empty.GetEdgeCount() == 0);
    Graph<int> graph(3);
    assert(graph.GetVertexCount() == 3 && graph.GetEdgeCount() == 0);
    assert(graph.AddVertex() == 3 && graph.GetVertexCount() == 4);
    assert(graph.EdgesOf(0).IsEmpty());
    assert(Throws([] { Graph<int> bad(-1); }));
}

void TestAddEdges() {
    Graph<int> graph(3);
    graph.AddEdge(0, 1, 5);
    graph.AddEdge(1, 2, 7);
    graph.AddEdge(1, 0, 2);
    assert(graph.GetEdgeCount() == 3);
    assert(graph.EdgesOf(0).GetLength() == 2 && graph.EdgesOf(1).GetLength() == 3);
    assert(graph.EdgesOf(2).GetLength() == 1 && graph.EdgesOf(2)[0] == 1);
    const Edge<int>& edge = graph.GetEdge(1);
    assert(edge.from == 1 && edge.to == 2 && edge.weight == 7);
    assert(edge.Other(1) == 2 && edge.Other(2) == 1);
}

void TestBadEdges() {
    Graph<int> graph(3);
    assert(Throws([&] { graph.AddEdge(0, 0, 1); }));
    assert(Throws([&] { graph.AddEdge(0, 3, 1); }));
    assert(Throws([&] { graph.AddEdge(-1, 0, 1); }));
    assert(Throws([&] { graph.EdgesOf(5); }));
    assert(Throws([&] { graph.GetEdge(0); }));
    assert(graph.GetEdgeCount() == 0);
}

void TestParse() {
    Graph<double> graph = ParseGraph<double>("3\n0 1 2.5\n\n  1 2 -1\n");
    assert(graph.GetVertexCount() == 3 && graph.GetEdgeCount() == 2);
    assert(graph.GetEdge(0).weight == 2.5 && graph.GetEdge(1).weight == -1);
    assert(ParseGraph<int>("").GetVertexCount() == 0);
    Graph<int> lonely = ParseGraph<int>("4\n");
    assert(lonely.GetVertexCount() == 4 && lonely.GetEdgeCount() == 0);
}

void TestParseErrors() {
    assert(ErrorOf([] { ParseGraph<int>("x"); }).starts_with("строка 1"));
    assert(ErrorOf([] { ParseGraph<int>("-2"); }).starts_with("строка 1"));
    assert(ErrorOf([] { ParseGraph<int>("3\n0 1\n"); }).starts_with("строка 2"));
    assert(ErrorOf([] { ParseGraph<int>("3\n0 1 2 4\n"); }).starts_with("строка 2"));
    assert(ErrorOf([] { ParseGraph<int>("3\n0 1 2\n\n0 5 1\n"); }).starts_with("строка 4"));
    assert(ErrorOf([] { ParseGraph<int>("3\n2 2 1\n"); }).starts_with("строка 2"));
    assert(ErrorOf([] { ParseGraph<int>("3\n0 1 x\n"); }).starts_with("строка 2"));
}

void TestToText() {
    const std::string text = "3\n0 1 5\n1 2 7\n";
    assert(GraphToText(ParseGraph<int>(text)) == text);
    assert(GraphToText(Graph<double>()) == "0\n");
}

void TestDisjointSets() {
    DisjointSets sets(5);
    for (int i = 0; i < 5; ++i) {
        assert(sets.Find(i) == i);
    }
    assert(sets.Unite(0, 1) && !sets.Unite(1, 0));
    assert(sets.Unite(2, 3));
    assert(sets.Find(0) == sets.Find(1) && sets.Find(1) != sets.Find(2));
    assert(sets.Unite(1, 3));
    assert(sets.Find(0) == sets.Find(3) && sets.Find(4) == 4);
    assert(Throws([&] { sets.Find(5); }));
}

}

void RunGraphTests() {
    std::cout << "Граф и текстовый формат\n";
    RunTest("пустой граф и вершины", TestEmptyGraph);
    RunTest("добавление ребер, кратные ребра", TestAddEdges);
    RunTest("петля и неверная вершина", TestBadEdges);
    RunTest("разбор текста", TestParse);
    RunTest("ошибки формата с номером строки", TestParseErrors);
    RunTest("вывод в текст", TestToText);
    RunTest("система непересекающихся множеств", TestDisjointSets);
}
