// Build against the src directory of the parent of the speed-up (1910ad2).
#include <algorithm>
#include <iostream>
#include <map>
#include <numeric>
#include <stdexcept>
#include <vector>

#include "Graphs/graphs.cpp"
#include "H0/compute_h0_on_circuit.cpp"
#include "H0/compute_h0.cpp"

int main() {
    int vertices, nodes;
    while (std::cin >> vertices >> nodes) {
        std::vector<int> degrees(vertices), genera(vertices);
        for (auto &degree : degrees) std::cin >> degree;
        for (auto &genus : genera) std::cin >> genus;
        std::vector<std::vector<int>> edges(nodes, std::vector<int>(2));
        for (auto &edge : edges) std::cin >> edge[0] >> edge[1];

        std::vector<std::vector<std::vector<int>>> component_edges;
        std::vector<std::vector<int>> component_degrees, component_genera;
        find_connected_components(edges, degrees, genera, component_edges,
                                  component_degrees, component_genera);
        int sections = 0, ambiguous_smooth = 0;
        bool ambiguous_nodal = false;
        for (size_t i = 0; i < component_edges.size(); ++i) {
            bool bound;
            sections += h0_on_nodal_curve(component_degrees[i], component_edges[i],
                                          component_genera[i], bound);
            if (bound && component_edges[i].empty()) ++ambiguous_smooth;
            if (bound && !component_edges[i].empty()) ambiguous_nodal = true;
        }
        std::cout << sections << ' ' << ambiguous_smooth << ' ' << ambiguous_nodal << '\n';
    }
}
