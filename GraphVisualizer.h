#pragma once
#include <iostream>
#include <sstream>
#include <string>
#include "Graph.h"


template <typename T>
class GraphVisualizer {
private:
    Graph<T>* graph;

public:
    explicit GraphVisualizer(Graph<T>* g) : graph(g) {}

    void Show() {
        if (graph == nullptr) return;

        int n = graph->GetVCount();
        std::cout << "Graph visualization (console)\n";
        std::cout << "Vertices: " << n << "\n";

        for (int i = 0; i < n; i++) {
            std::stringstream ss;
            ss << "V" << i << " (value=" << graph->GetVertexVal(i) << ", color=" << graph->GetColor(i) << "): ";

            auto edges = graph->GetEdges(i);
            for (int k = 0; k < edges->GetLength(); k++) {
                auto e = edges->Get(k);
                ss << "->" << e.to << "(w=" << e.weight << ") ";
            }

            std::cout << ss.str() << "\n";
        }
    }
};
