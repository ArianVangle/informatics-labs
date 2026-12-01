#pragma once

#include <iterator>

#include "Graph.hpp"

namespace delivery {

inline constexpr const char* pointNames[] = {"Склад Север", "Пункт выдачи", "Клиент", "Склад Юг"};
inline constexpr Edge<double> links[] = {
    Edge<double>{0, 1, 4},
    Edge<double>{1, 2, 3},
    Edge<double>{0, 2, 2},
    Edge<double>{0, 3, 5},
    Edge<double>{1, 3, 6},
};

struct LinkPermission {
    bool fromAllowed;
    bool toAllowed;
};

using Permissions = LinkPermission[std::size(links)];

inline Graph<double> BuildNetwork(const Permissions& permissions) {
    Graph<double> graph(static_cast<int>(std::size(pointNames)));
    for (size_t i = 0; i < std::size(links); ++i) {
        if (permissions[i].fromAllowed && permissions[i].toAllowed) {
            const auto& link = links[i];
            graph.AddEdge(link.from, link.to, link.weight);
        }
    }
    return graph;
}

}
