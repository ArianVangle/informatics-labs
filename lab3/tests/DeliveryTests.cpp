#include "../src/algorithms/Components.hpp"
#include "../src/algorithms/SpanningForest.hpp"
#include "../src/graph/DeliveryNetwork.hpp"
#include "Tests.hpp"

namespace {

void TestDeliveryPermissions() {
    delivery::Permissions permissions;
    for (auto& permission : permissions) {
        permission = {true, true};
    }
    for (const auto& algorithm : kSpanningAlgorithms<double>) {
        assert(algorithm.run(delivery::BuildNetwork(permissions)).totalWeight == 10);
    }

    permissions[2] = {false, true};
    auto graph = delivery::BuildNetwork(permissions);
    assert(graph.GetEdgeCount() == 4);
    for (const auto& algorithm : kSpanningAlgorithms<double>) {
        const auto forest = algorithm.run(graph);
        assert(forest.totalWeight == 12 && forest.treeCount == 1);
    }

    permissions[2] = {true, false};
    permissions[1] = {true, false};
    graph = delivery::BuildNetwork(permissions);
    assert(graph.GetVertexCount() == 4 && graph.GetEdgeCount() == 3);
    auto components = FindComponents(graph);
    assert(components.count == 2 && graph.EdgesOf(2).IsEmpty());
    assert(components.componentOf[2] != components.componentOf[0]);
    assert(components.componentOf[3] == components.componentOf[0]);
    for (const auto& algorithm : kSpanningAlgorithms<double>) {
        const auto forest = algorithm.run(graph);
        assert(forest.totalWeight == 9 && forest.treeCount == 2);
    }
}

}

void RunDeliveryTests() {
    RunTest("доставка: разрешения двух точек и недоступный клиент", TestDeliveryPermissions);
}
