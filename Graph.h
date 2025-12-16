#pragma once
#include "DynamicArray.h"
#include "LinkedList.h"
#include "Exception.h"
#include <iostream>
#include <random>
#include <tuple>
#include <vector>
#include <limits>
#include <queue>

template <typename T>
class Graph {
public:
    // Структура для представления ребра графа.
    struct Edge {
        int to;      // Индекс вершины, в которую ведет ребро.
        int weight;  // Вес ребра.
    };

private:
    DynamicArray<T>* vertices;                // Храниение значений вершин.
    DynamicArray<LinkedList<Edge>*>* adjList; // Список смежности для хранения ребер.
    DynamicArray<int>* colors;                // Массив для хранения цветов вершин (-1, если цвет не назначен).

public:
    // Конструктор для инициализации пустого графа.
    Graph() {
        vertices = new DynamicArray<T>();
        adjList = new DynamicArray<LinkedList<Edge>*>();
        colors = new DynamicArray<int>();
    }

    // Деструктор для освобождения памяти, выделенной под граф.
    ~Graph() {
        for (int i = 0; i < adjList->GetSize(); i++) {
            delete adjList->Get(i);
        }
        delete adjList;
        delete vertices;
        delete colors;
    }

    // Добавляет новую вершину в граф с заданным значением.
    void AddVertex(T value) {
        vertices->Append(value);
        adjList->Append(new LinkedList<Edge>());
        colors->Append(-1);
    }

    // Добавляет ориентированное ребро от вершины 'from' к вершине 'to' с весом 'weight'.
    void AddEdge(int from, int to, int weight) {
        if (from < 0 || from >= vertices->GetSize() || to < 0 || to >= vertices->GetSize())
            return; // Можно было бы выбросить исключение

        Edge e = { to, weight };
        adjList->Get(from)->Append(e);
    }

    // Создает граф на основе заданной топологии.
    void CreateFromTopology(int vertexCount, const std::vector<std::tuple<int, int, int>>& topology) {
        if (vertexCount < 0) throw SetException(SizeBelowZero);

        // Очистка старых данных графа
        for (int i = 0; i < adjList->GetSize(); i++) {
            delete adjList->Get(i);
        }
        delete vertices;
        delete adjList;
        delete colors;

        vertices = new DynamicArray<T>();
        adjList = new DynamicArray<LinkedList<Edge>*>();
        colors = new DynamicArray<int>();

        // Создание вершин со значениями, равными их индексам
        for (int i = 0; i < vertexCount; i++) {
            AddVertex(static_cast<T>(i));
        }

        // Добавление ребер из топологии
        for (const auto& edge : topology) {
            AddEdge(std::get<0>(edge), std::get<1>(edge), std::get<2>(edge));
        }
    }

    // алгоритм Дейкстры для поиска кратчайших путей от заданной стартовой вершины.
    DynamicArray<int>* Dijkstra(int startNode) {
        int n = vertices->GetSize();
        if (startNode < 0 || startNode >= n) throw SetException(IndexOutOfRange);

        const int INF = std::numeric_limits<int>::max();

        // Инициализация массива расстояний
        DynamicArray<int>* dist = new DynamicArray<int>(n);
        for (int i = 0; i < n; i++) dist->Set(i, INF);
        dist->Set(startNode, 0);

        // Создаем приоритетную очередь 'pq' для хранения пар {расстояние, вершина}, упорядоченных по расстоянию.
        using NodeDist = std::pair<int, int>; 
        std::priority_queue<NodeDist, std::vector<NodeDist>, std::greater<NodeDist>> pq;
        pq.push({0, startNode});

        while (!pq.empty()) {
            // Извлекаем вершину 'v' с наименьшим расстоянием.
            auto [d, v] = pq.top();
            pq.pop();
            // Если текущее расстояние до 'v' больше, чем сохраненное, пропускаем
            if (d != dist->Get(v)) continue;
            
            LinkedList<Edge>* edges = adjList->Get(v);
            for (int k = 0; k < edges->GetLength(); k++) {
                // Вычисляем новое потенциальное расстояние.
                Edge edge = edges->Get(k);
                if (dist->Get(v) == INF) continue;
                long long candidate = static_cast<long long>(dist->Get(v)) + edge.weight;
                // Если оно меньше текущего расстояния до 'edge.to', обновляем расстояние и добавляем 'edge.to' в очередь.
                if (candidate < dist->Get(edge.to)) {
                    dist->Set(edge.to, static_cast<int>(candidate));
                    pq.push({dist->Get(edge.to), edge.to});
                }
            }
        }
        return dist;
    }

    // Генерирует случайный граф с заданным количеством вершин и плотностью ребер.
    void GenerateRandom(int count, int densityPercent) {
        for (int i = 0; i < count; i++) {
            AddVertex((T)i);
        }

        std::random_device rd;
        std::mt19937 gen(rd());
        std::uniform_int_distribution<> distProb(0, 100);
        std::uniform_int_distribution<> distWeight(1, 20);

        for (int i = 0; i < count; i++) {
            for (int j = 0; j < count; j++) {
                if (i == j) continue;

                if (distProb(gen) < densityPercent) {
                    AddEdge(i, j, distWeight(gen));
                }
            }
        }
    }

    // Выполняет раскраску графа, используя жадный алгоритм.
    void ColorGraph() {
        // Инициализируем цвета всех вершин как "неокрашенные" (-1)
        int n = vertices->GetSize();
        for (int i = 0; i < n; i++) colors->Set(i, -1);

        bool* usedColors = new bool[n];

        for (int u = 0; u < n; u++) {
            // Массив для отслеживания цветов, использованных смежными вершинами.
            for (int i = 0; i < n; i++) usedColors[i] = false;

            // Отмечаем цвета смежных вершин (по исходящим и входящим ребрам).
            LinkedList<Edge>* edges = adjList->Get(u);
            for (int k = 0; k < edges->GetLength(); k++) {
                int v = edges->Get(k).to;
                int c = colors->Get(v);
                if (c != -1) usedColors[c] = true;
            }
            for (int src = 0; src < n; src++) {
                if (src == u) continue;
                LinkedList<Edge>* backEdges = adjList->Get(src);
                for (int k = 0; k < backEdges->GetLength(); k++) {
                    if (backEdges->Get(k).to == u) {
                        int c = colors->Get(src);
                        if (c != -1) usedColors[c] = true;
                    }
                }
            }
            // Находим первый неисплользованный цвет и присваиваем вершине
            int color;
            for (color = 0; color < n; color++) {
                if (usedColors[color] == false) break;
            }
            colors->Set(u, color);
        }
        delete[] usedColors;
    }

    // Возвращает количество вершин в графе.
    int GetVCount() { return vertices->GetSize(); }

    // Возвращает значение вершины по ее индексу.
    T GetVertexVal(int index) { return vertices->Get(index); }

    // Возвращает список ребер, исходящих из вершины с заданным индексом.
    LinkedList<Edge>* GetEdges(int index) { return adjList->Get(index); }

    // Возвращает цвет вершины по ее индексу.
    int GetColor(int index) {
        if (index < 0 || index >= colors->GetSize()) return -1;
        return colors->Get(index);
    }
};
