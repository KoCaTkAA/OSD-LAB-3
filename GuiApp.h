#pragma once
#include <wx/wx.h>
#include <wx/intl.h>
#include <wx/spinctrl.h>
#include "Graph.h"

class GraphCanvas; 

// Главное окно приложения
class MainFrame : public wxFrame {
public:
    MainFrame();
    ~MainFrame() override;

private:
    Graph<int>* graph = nullptr;                // Указатель на объект графа.
    DynamicArray<int>* lastDistances = nullptr; // Указатель на массив расстояний, вычисленный Дейкстрой.


    wxSpinCtrl* vertexCountCtrl = nullptr;      // Поле для ввода количества вершин.
    wxSpinCtrl* densityCtrl = nullptr;          // Поле для ввода плотности графа.
    wxTextCtrl* startNodeCtrl = nullptr;        // Поле для ввода начальной вершины для Дейкстры.
    wxTextCtrl* logCtrl = nullptr;              // Текстовое поле для вывода логов.
    GraphCanvas* canvas = nullptr;              // Холст для отрисовки графа.

    // Обработчики событий кнопок.
    void OnGenerate(wxCommandEvent& evt);
    void OnColor(wxCommandEvent& evt);
    void OnDijkstra(wxCommandEvent& evt);
    
    // Вспомогательный метод для логирования.
    void Log(const wxString& msg);
};

// Панель для отрисовки графа
class GraphCanvas : public wxPanel {
public:
    // Конструктор, принимающий родительское окно, граф и указатель на расстояния.
    GraphCanvas(wxWindow* parent, Graph<int>* graph, DynamicArray<int>** distancesPtr);

private:
    Graph<int>* graphRef = nullptr;             
    DynamicArray<int>** distances = nullptr;    

    // Метод, вызываемый при перерисовке окна.
    void OnPaint(wxPaintEvent& evt);

    // Метод для получения цвета по его индексу.
    wxColour ColorForIndex(int colorIndex) const;

    wxDECLARE_EVENT_TABLE();
};

// Основной класс приложения.
class GraphApp : public wxApp {
public:
    // Метод, вызываемый при инициализации приложения.
    bool OnInit() override;

private:
    wxLocale locale; // Объект для управления локализацией (в данном случае, для поддержки русского языка).
};
