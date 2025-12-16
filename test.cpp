#include <iostream>
#include <limits>
#include <string>
#include "Graph.h"

// Структура для хранения результата выполнения теста.
struct TestResult {
    std::string name;    // Название теста.
    bool passed;         // Пройден ли тест (true/false).
    std::string message; // Сообщение об ошибке, если тест не пройден.
};

// Функция для вывода результата теста в консоль.
static void PrintResult(const TestResult& r) {
    std::cout << (r.passed ? "[OK] " : "[FAIL] ") << r.name;
    if (!r.passed && !r.message.empty()) {
        std::cout << " -> " << r.message;
    }
    std::cout << '\n';
}

// Тест базовой функциональности алгоритма Дейкстры.
TestResult TestDijkstraBasic() {
    Graph<int> g;
    for (int i = 0; i < 5; ++i) g.AddVertex(i);
    // Создаем граф с несколькими путями и одной изолированной вершиной.
    g.AddEdge(0, 1, 1);
    g.AddEdge(1, 2, 2);
    g.AddEdge(0, 3, 10);
    g.AddEdge(2, 3, 3);

    auto* dist = g.Dijkstra(0);
    const int INF = std::numeric_limits<int>::max();
    // Проверяем, что расстояния рассчитаны корректно.
    bool ok = dist->Get(0) == 0 &&
              dist->Get(1) == 1 &&
              dist->Get(2) == 3 &&
              dist->Get(3) == 6 &&
              dist->Get(4) == INF;
    delete dist;
    return {"Dijkstra basic path/inf", ok, ok ? "" : "Ожидаемые расстояния: 0,1,3,6,INF"};
}

// Тест, проверяющий, что ребра в графе являются ориентированными.
TestResult TestDijkstraDirectionMatters() {
    Graph<int> g;
    g.AddVertex(0);
    g.AddVertex(1);
    g.AddEdge(0, 1, 5);

    // Вычисляем расстояния от вершины 0 и от вершины 1.
    auto* distFrom0 = g.Dijkstra(0);
    auto* distFrom1 = g.Dijkstra(1);
    const int INF = std::numeric_limits<int>::max();
    // Проверяем, что путь от 0 к 1 существует, а обратный путь (от 1 к 0) - нет.
    bool ok = distFrom0->Get(1) == 5 && distFrom1->Get(0) == INF;
    delete distFrom0;
    delete distFrom1;
    return {"Dijkstra directed edge", ok, ok ? "" : "Направление ребра проигнорировано: путь 1->0 должен быть INF"};
}

// Тест, проверяющий корректность алгоритма раскраски графа.
TestResult TestColoringRespectsAdjacency() {
    Graph<int> g;
    for (int i = 0; i < 4; ++i) g.AddVertex(i);
    // Создаем простой граф-цепочку.
    g.AddEdge(0, 1, 1);
    g.AddEdge(1, 2, 1);
    g.AddEdge(2, 3, 1);
    g.ColorGraph();

    // Проверяем, что ни одна из смежных вершин не имеет одинаковый цвет.
    bool ok = true;
    for (int u = 0; u < g.GetVCount(); ++u) {
        auto edges = g.GetEdges(u);
        for (int k = 0; k < edges->GetLength(); ++k) {
            int v = edges->Get(k).to;
            if (g.GetColor(u) == g.GetColor(v)) {
                ok = false;
                break;
            }
        }
        if (!ok) break;
    }
    return {"Coloring adjacency check", ok, ok ? "" : "Смежные вершины имеют одинаковый цвет"};
}

int main() {
    TestResult results[] = {
        TestDijkstraBasic(),
        TestDijkstraDirectionMatters(),
        TestColoringRespectsAdjacency()
    };

    bool allOk = true;
    for (const auto& r : results) {
        PrintResult(r);
        allOk = allOk && r.passed;
    }


    if (!allOk) {
        std::cerr << "Некоторые тесты не пройдены\n";
        return 1;
    }

    return 0;
}
