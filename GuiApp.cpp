#include "GuiApp.h"
#include <wx/dcbuffer.h>
#include <clocale>
#include <cmath>
#include <limits>
#include <vector>


static wxString Ru(const char* text) { return wxString::FromUTF8(text); }


wxBEGIN_EVENT_TABLE(GraphCanvas, wxPanel)
    EVT_PAINT(GraphCanvas::OnPaint)
wxEND_EVENT_TABLE()

// Конструктор холста для отрисовки графа.
GraphCanvas::GraphCanvas(wxWindow* parent, Graph<int>* graph, DynamicArray<int>** distancesPtr)
    : wxPanel(parent, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxFULL_REPAINT_ON_RESIZE | wxBORDER_SIMPLE),
      graphRef(graph),
      distances(distancesPtr) {

    SetBackgroundStyle(wxBG_STYLE_PAINT);
}

// Обработчик события отрисовки
void GraphCanvas::OnPaint(wxPaintEvent&) {

    wxAutoBufferedPaintDC dc(this);
    dc.Clear(); 

    if (!graphRef) return; 

    const int n = graphRef->GetVCount();
    if (n == 0) return; 

    // Располагаем вершины по кругу
    const wxSize sz = GetClientSize();
    const double cx = sz.GetWidth() / 2.0;
    const double cy = sz.GetHeight() / 2.0;
    const double radius = std::max(30.0, std::min(cx, cy) - 50.0);

    struct Pt { double x; double y; };
    std::vector<Pt> pos(n);
    const double twoPi = 2.0 * 3.14159265358979323846;
    const double step = twoPi / static_cast<double>(n);
    // Вычисляем координаты для каждой вершины
    for (int i = 0; i < n; i++) {
        const double ang = i * step;
        pos[i].x = cx + radius * std::cos(ang);
        pos[i].y = cy + radius * std::sin(ang);
    }

    dc.SetPen(wxPen(wxColour(160, 160, 160), 1)); // Устанавливаем перо для ребер

    const int vertexRadius = 18; 

    // Сначала рисуем ребра, чтобы они были под вершинами
    for (int i = 0; i < n; i++) {
        auto edges = graphRef->GetEdges(i);
        for (int k = 0; k < edges->GetLength(); k++) {
            auto e = edges->Get(k);
            const wxPoint p1(pos[i].x, pos[i].y);
            const wxPoint p2(pos[e.to].x, pos[e.to].y);
            dc.DrawLine(p1, p2);

            // Рисуем вес ребра рядом с его серединой со смещением, чтобы избежать наложения
            wxString wText = wxString::Format("%d", e.weight);
            wxPoint2DDouble mid((p1.x + p2.x) / 2.0, (p1.y + p2.y) / 2.0);
            double dx = p2.x - p1.x;
            double dy = p2.y - p1.y;
            double len = std::sqrt(dx * dx + dy * dy);
            if (len > 1e-3) {
                // Смещаем текст перпендикулярно ребру
                double nx = -dy / len;
                double ny = dx / len;
                double offset = (i < e.to) ? 10.0 : -10.0; // Смещение в разные стороны для встречных ребер
                mid.m_x += nx * offset;
                mid.m_y += ny * offset;
            }
            wxSize tSize = dc.GetTextExtent(wText);
            // Рисуем белый фон под текстом веса
            wxRect bg(mid.m_x - tSize.GetWidth() / 2 - 2,
                      mid.m_y - tSize.GetHeight() / 2 - 1,
                      tSize.GetWidth() + 4,
                      tSize.GetHeight() + 2);
            dc.SetBrush(*wxWHITE_BRUSH);
            dc.SetPen(*wxTRANSPARENT_PEN);
            dc.DrawRectangle(bg);
            dc.SetPen(wxPen(wxColour(160, 160, 160), 1));
            dc.DrawText(wText, bg.GetLeft() + 2, bg.GetTop() + 1);

            // Рисуем стрелку на конце ребра
            if (len > 1e-3) {
                double ux = dx / len;
                double uy = dy / len;

                wxPoint tip(p2.x - static_cast<int>(ux * vertexRadius),
                            p2.y - static_cast<int>(uy * vertexRadius));
                const double arrowLen = 12.0;           // Длина "усиков" стрелки.
                const double spread = 6.0;              // Ширина "усиков" стрелки.
                wxPoint left(tip.x - static_cast<int>(ux * arrowLen - uy * spread),
                             tip.y - static_cast<int>(uy * arrowLen + ux * spread));
                wxPoint right(tip.x - static_cast<int>(ux * arrowLen + uy * spread),
                              tip.y - static_cast<int>(uy * arrowLen - ux * spread));
                dc.DrawLine(tip, left);
                dc.DrawLine(tip, right);
            }
        }
    }

    // Рисуем вершины поверх ребер.
    for (int i = 0; i < n; i++) {
        const wxPoint center(pos[i].x, pos[i].y);

        int colorIdx = graphRef->GetColor(i);
        wxBrush brush(ColorForIndex(colorIdx)); // Получаем цвет для вершины.
        dc.SetBrush(brush);
        dc.SetPen(wxPen(*wxWHITE, 2)); // Белая обводка для красоты.
        dc.DrawCircle(center, vertexRadius);

        // Текст с индексом вершины.
        wxString label = wxString::Format("%d", i);
        wxSize tw = dc.GetTextExtent(label);
        dc.DrawText(label, center.x - tw.GetWidth() / 2, center.y - tw.GetHeight() / 2);

        // Если доступны расстояния от алгоритма Дейкстры, рисуем их под вершиной.
        if (distances && *distances) {
            int d = (*distances)->Get(i);
            wxString dText = (d == std::numeric_limits<int>::max())
                                 ? "inf" // Если расстояние - бесконечность.
                                 : wxString::Format("%d", d);
            wxSize dtw = dc.GetTextExtent(dText);
            dc.DrawText(dText, center.x - dtw.GetWidth() / 2, center.y + vertexRadius + 2);
        }
    }
}

// Возвращает цвет wxColour на основе индекса цвета, полученного от алгоритма раскраски
wxColour GraphCanvas::ColorForIndex(int colorIndex) const {
    switch (colorIndex) {
        case 0: return *wxRED;
        case 1: return *wxBLUE;
        case 2: return *wxGREEN;
        case 3: return *wxYELLOW;
        case 4: return *wxCYAN;
        case 5: return wxColour(255, 0, 255);    // Пурпурный
        case -1: return wxColour(180, 180, 180); // Серый для неокрашенных
        default: return wxColour(220, 220, 220); // Светло-серый для остальных
    }
}

// Конструктор окна приложения
MainFrame::MainFrame()
    : wxFrame(nullptr, wxID_ANY, Ru("Визуализатор графов (wxWidgets)"), wxDefaultPosition, wxSize(1200, 800)) {
    graph = new Graph<int>();

    auto* rootSizer = new wxBoxSizer(wxHORIZONTAL);
    SetSizer(rootSizer);

    // Панель управления
    auto* leftPanel = new wxPanel(this);
    auto* leftSizer = new wxBoxSizer(wxVERTICAL);
    leftPanel->SetSizer(leftSizer);

    // Создание элементов управления
    vertexCountCtrl = new wxSpinCtrl(leftPanel, wxID_ANY, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 1, 1000, 10);
    densityCtrl = new wxSpinCtrl(leftPanel, wxID_ANY, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 100, 30);
    startNodeCtrl = new wxTextCtrl(leftPanel, wxID_ANY, "0");
    logCtrl = new wxTextCtrl(leftPanel, wxID_ANY, "", wxDefaultPosition, wxSize(200, 200), wxTE_MULTILINE | wxTE_READONLY);

    auto* btnGenerate = new wxButton(leftPanel, wxID_ANY, Ru("Сгенерировать граф"));
    auto* btnColor = new wxButton(leftPanel, wxID_ANY, Ru("Раскрасить граф"));
    auto* btnDijkstra = new wxButton(leftPanel, wxID_ANY, Ru("Запустить Дейкстру"));

    // Добавление элементов управления
    leftSizer->Add(new wxStaticText(leftPanel, wxID_ANY, Ru("Количество вершин")), 0, wxALL, 5);
    leftSizer->Add(vertexCountCtrl, 0, wxEXPAND | wxLEFT | wxRIGHT, 5);
    leftSizer->Add(new wxStaticText(leftPanel, wxID_ANY, Ru("Плотность %")), 0, wxALL, 5);
    leftSizer->Add(densityCtrl, 0, wxEXPAND | wxLEFT | wxRIGHT, 5);
    leftSizer->Add(btnGenerate, 0, wxEXPAND | wxALL, 5);
    leftSizer->Add(btnColor, 0, wxEXPAND | wxALL, 5);
    leftSizer->Add(new wxStaticText(leftPanel, wxID_ANY, Ru("Начальная вершина (Дейкстра)")), 0, wxALL, 5);
    leftSizer->Add(startNodeCtrl, 0, wxEXPAND | wxLEFT | wxRIGHT, 5);
    leftSizer->Add(btnDijkstra, 0, wxEXPAND | wxALL, 5);
    leftSizer->Add(new wxStaticText(leftPanel, wxID_ANY, Ru("Журнал")), 0, wxALL, 5);
    leftSizer->Add(logCtrl, 1, wxEXPAND | wxALL, 5);

    // Холст для отрисовки
    canvas = new GraphCanvas(this, graph, &lastDistances);

    // Добавление панелей
    rootSizer->Add(leftPanel, 0, wxEXPAND | wxALL, 5);
    rootSizer->Add(canvas, 1, wxEXPAND | wxALL, 5);

    // Привязка событий кнопок к их обработчикам
    btnGenerate->Bind(wxEVT_BUTTON, &MainFrame::OnGenerate, this);
    btnColor->Bind(wxEVT_BUTTON, &MainFrame::OnColor, this);
    btnDijkstra->Bind(wxEVT_BUTTON, &MainFrame::OnDijkstra, this);
}

// Деструктор главного окна.
MainFrame::~MainFrame() {
    delete lastDistances; 
    delete graph;       
}

// Обработчик нажатия кнопки "Сгенерировать граф"
void MainFrame::OnGenerate(wxCommandEvent&) {
    int vCount = vertexCountCtrl->GetValue();
    int density = densityCtrl->GetValue();

    delete lastDistances;
    lastDistances = nullptr;                

    graph->CreateFromTopology(0, {});       
    graph->GenerateRandom(vCount, density); 
    Log(wxString::Format(Ru("Граф создан: %d вершин, плотность %d%%"), vCount, density));
    canvas->Refresh();                   
}

// Обработчик нажатия кнопки "Раскрасить граф"
void MainFrame::OnColor(wxCommandEvent&) {
    graph->ColorGraph();
    Log(Ru("Граф раскрашен"));
    canvas->Refresh(); 
}

// Обработчик нажатия кнопки "Запустить Дейкстру"
void MainFrame::OnDijkstra(wxCommandEvent&) {
    long startIdx = 0;

    if (!startNodeCtrl->GetValue().ToLong(&startIdx)) {
        Log(Ru("Некорректная начальная вершина"));
        return;
    }
    if (startIdx < 0 || startIdx >= graph->GetVCount()) {
        Log(Ru("Начальная вершина вне диапазона"));
        return;
    }

    delete lastDistances;
    lastDistances = graph->Dijkstra(static_cast<int>(startIdx)); // Запускаем алгоритм.
    Log(wxString::Format(Ru("Алгоритм Дейкстры запущен из вершины %ld"), startIdx));
    canvas->Refresh(); 
}

// Добавляет сообщение в окно журнала
void MainFrame::Log(const wxString& msg) {
    if (!logCtrl) return;
    logCtrl->AppendText(msg + "\n");
}

// Иницизализация
bool GraphApp::OnInit() {
    if (!wxApp::OnInit()) return false;

    if (!std::setlocale(LC_ALL, "ru_RU.UTF-8")) {
        std::setlocale(LC_ALL, "Russian");
        std::setlocale(LC_ALL, "ru_RU.CP1251");
    }
    if (!locale.Init(wxLANGUAGE_RUSSIAN)) {
        wxLogWarning("Не удалось инициализировать русскую локаль");
    }
    auto* frame = new MainFrame();
    frame->Show();
    return true;
}

wxIMPLEMENT_APP(GraphApp);
