#include "Gui.hpp"

#include <wx/dcbuffer.h>
#include <wx/notebook.h>
#include <wx/scrolwin.h>
#include <wx/spinctrl.h>
#include <wx/wx.h>

#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iterator>
#include <numbers>
#include <sstream>
#include <string>

#include "../algorithms/Components.hpp"
#include "../algorithms/SpanningForest.hpp"
#include "../benchmark/Benchmark.hpp"
#include "../graph/DeliveryNetwork.hpp"
#include "../graph/GraphText.hpp"

namespace {

const int kDrawLimit = 60;
const int kVertexRadius = 14;
const int kDrawingMargin = 40;
const size_t kWeightLimit = 150;
const size_t kShowLimit = 2000;
const int kRandomTopology = 0;
const GraphTopology kTopologies[] = {GraphTopology::kPath, GraphTopology::kCycle, GraphTopology::kGrid};

wxString ToWx(const std::string& text) { return wxString::FromUTF8(text); }

std::string FromWx(const wxString& text) { return std::string(text.utf8_str()); }

std::string Pad(const std::string& text, size_t width) {
    size_t length = 0;
    for (unsigned char c : text) {
        if ((c & 0xC0) != 0x80) {
            ++length;
        }
    }
    return length < width ? text + std::string(width - length, ' ') : text + " ";
}

template <typename T>
std::string Str(const T& value) {
    std::ostringstream out;
    out << value;
    return out.str();
}

std::string MsText(double ms) {
    std::ostringstream out;
    out << std::fixed << std::setprecision(3) << ms;
    return out.str();
}

wxTextCtrl* MakeView(wxWindow* parent) {
    auto* view = new wxTextCtrl(parent, wxID_ANY, "", wxDefaultPosition, wxDefaultSize,
                                wxTE_MULTILINE | wxTE_READONLY | wxTE_DONTWRAP);
    view->SetFont(wxFontInfo(10).Family(wxFONTFAMILY_TELETYPE));
    return view;
}

class GraphView : public wxPanel {
public:
    explicit GraphView(wxWindow* parent) : wxPanel(parent) {
        SetBackgroundColour(*wxWHITE);
        SetBackgroundStyle(wxBG_STYLE_PAINT);
        Bind(wxEVT_PAINT, [this](wxPaintEvent&) { Paint(); });
        Bind(wxEVT_SIZE, [this](wxSizeEvent& event) {
            if (manuallyPlaced_) {
                for (size_t v = 0; v < points_.GetLength(); ++v) {
                    points_[v] = KeepInView(points_[v]);
                }
                Refresh();
            } else {
                ResetPositions();
            }
            event.Skip();
        });
        Bind(wxEVT_LEFT_DOWN, [this](wxMouseEvent& event) { StartDrag(event.GetPosition()); });
        Bind(wxEVT_MOTION, [this](wxMouseEvent& event) {
            if (draggedVertex_ >= 0 && event.LeftIsDown()) {
                points_[draggedVertex_] = KeepInView(event.GetPosition() - dragOffset_);
                manuallyPlaced_ = true;
                Refresh(false);
            }
        });
        Bind(wxEVT_LEFT_UP, [this](wxMouseEvent&) { StopDrag(); });
        Bind(wxEVT_MOUSE_CAPTURE_LOST, [this](wxMouseCaptureLostEvent&) { draggedVertex_ = -1; });
    }

    ~GraphView() override { StopDrag(); }

    void SetData(const Graph<double>* graph, const Components* components, const SpanningForest<double>* forest,
                 int gridColumns, int depot = -1) {
        StopDrag();
        bool sameDelivery = depot_ >= 0 && depot >= 0 && graph_ == graph &&
                            points_.GetLength() == static_cast<size_t>(graph->GetVertexCount());
        graph_ = graph;
        components_ = components;
        forest_ = forest;
        gridColumns_ = gridColumns;
        depot_ = depot;
        if (sameDelivery) {
            Refresh(false);
            return;
        }
        manuallyPlaced_ = false;
        ResetPositions();
    }

private:
    void ResetPositions() {
        int count = graph_ == nullptr ? 0 : graph_->GetVertexCount();
        points_ = count > 0 && count <= kDrawLimit ? Place(count) : DynamicArray<wxPoint>();
        Refresh(false);
    }

    void StartDrag(const wxPoint& mouse) {
        for (int v = static_cast<int>(points_.GetLength()) - 1; v >= 0; --v) {
            wxPoint offset = mouse - points_[v];
            if (std::hypot(offset.x, offset.y) <= kVertexRadius) {
                draggedVertex_ = v;
                dragOffset_ = offset;
                if (!HasCapture()) {
                    CaptureMouse();
                }
                return;
            }
        }
    }

    void StopDrag() {
        draggedVertex_ = -1;
        if (HasCapture()) {
            ReleaseMouse();
        }
    }

    wxPoint KeepInView(wxPoint point) const {
        wxSize size = GetClientSize();
        const int inset = kVertexRadius + 1;
        const int marginX = std::min(inset, size.x / 2);
        const int marginY = std::min(inset, size.y / 2);
        point.x = std::clamp(point.x, marginX, size.x - marginX);
        point.y = std::clamp(point.y, marginY, size.y - marginY);
        return point;
    }

    void Paint() {
        wxAutoBufferedPaintDC dc(this);
        dc.SetBackground(*wxWHITE_BRUSH);
        dc.Clear();
        int count = graph_ == nullptr ? 0 : graph_->GetVertexCount();
        if (count == 0) {
            dc.DrawText(L"Граф пуст", 10, 10);
            return;
        }
        if (count > kDrawLimit) {
            dc.DrawText(ToWx("Рисунок строится для графов до " + std::to_string(kDrawLimit) +
                             " вершин. Результат — на вкладке «Результат»."), 10, 10);
            return;
        }
        DrawEdges(dc, points_);
        DrawVertices(dc, points_);
    }

    DynamicArray<wxPoint> Place(int count) const {
        wxSize size = GetClientSize();
        DynamicArray<wxPoint> points;
        if (gridColumns_ > 0) {
            int rows = count / gridColumns_;
            double width = std::max(0, size.x - 2 * kDrawingMargin);
            double height = std::max(0, size.y - 2 * kDrawingMargin);
            double step = gridColumns_ > 1 ? width / (gridColumns_ - 1) : height / std::max(1, rows - 1);
            if (rows > 1) {
                step = std::min(step, height / (rows - 1));
            }
            double left = (size.x - step * (gridColumns_ - 1)) / 2.0;
            double top = (size.y - step * (rows - 1)) / 2.0;
            for (int v = 0; v < count; ++v) {
                points.Append(wxPoint(static_cast<int>(left + (v % gridColumns_) * step),
                                      static_cast<int>(top + (v / gridColumns_) * step)));
            }
            return points;
        }
        double radius = std::max(0.0, std::min(size.x, size.y) / 2.0 - kDrawingMargin);
        if (count == 1) {
            radius = 0;
        }
        for (int v = 0; v < count; ++v) {
            double angle = 2 * std::numbers::pi * v / count - std::numbers::pi / 2;
            points.Append(wxPoint(static_cast<int>(size.x / 2.0 + radius * std::cos(angle)),
                                  static_cast<int>(size.y / 2.0 + radius * std::sin(angle))));
        }
        return points;
    }

    void DrawWeight(wxDC& dc, const wxString& text, const wxPoint& start, const wxPoint& end,
                    DynamicArray<wxRect>& occupied) const {
        const wxSize extent = dc.GetTextExtent(text);
        const wxSize size = GetClientSize();
        const wxRect bounds(0, 0, size.x, size.y);
        const int dx = end.x - start.x;
        const int dy = end.y - start.y;
        const double length = std::hypot(dx, dy);
        if (length == 0) {
            return;
        }
        const double fractions[] = {0.5, 0.38, 0.62, 0.26, 0.74};
        const int offsets[] = {0, 12, -12, 22, -22};
        for (int offset : offsets) {
            for (double fraction : fractions) {
                int x = static_cast<int>(start.x + fraction * dx - offset * dy / length) - extent.x / 2;
                int y = static_cast<int>(start.y + fraction * dy + offset * dx / length) - extent.y / 2;
                wxRect label(x - 2, y - 2, extent.x + 4, extent.y + 4);
                if (!bounds.Contains(label)) {
                    continue;
                }
                bool overlaps = false;
                for (size_t i = 0; i < occupied.GetLength(); ++i) {
                    if (occupied[i].Intersects(label)) {
                        overlaps = true;
                        break;
                    }
                }
                if (!overlaps) {
                    dc.DrawText(text, x, y);
                    occupied.Append(label);
                    return;
                }
            }
        }
    }

    void DrawEdges(wxDC& dc, const DynamicArray<wxPoint>& points) const {
        DynamicArray<bool> inForest;
        for (size_t i = 0; i < graph_->GetEdgeCount(); ++i) {
            inForest.Append(false);
        }
        for (size_t i = 0; i < forest_->edges.GetLength(); ++i) {
            inForest[forest_->edges[i]] = true;
        }
        const wxColour forestColour(214, 69, 46);
        const wxColour otherColour(190, 190, 190);
        for (int pass = 0; pass < 2; ++pass) {
            for (size_t i = 0; i < graph_->GetEdgeCount(); ++i) {
                if (inForest[i] != (pass == 1)) {
                    continue;
                }
                const Edge<double>& edge = graph_->GetEdge(i);
                dc.SetPen(wxPen(inForest[i] ? forestColour : otherColour, inForest[i] ? 3 : 1));
                dc.DrawLine(points[edge.from], points[edge.to]);
            }
        }
        if (graph_->GetEdgeCount() > kWeightLimit) {
            return;
        }
        DynamicArray<wxRect> occupied;
        for (size_t v = 0; v < points.GetLength(); ++v) {
            occupied.Append(wxRect(points[v].x - kVertexRadius, points[v].y - kVertexRadius,
                                   2 * kVertexRadius + 1, 2 * kVertexRadius + 1));
        }
        dc.SetBackgroundMode(wxBRUSHSTYLE_SOLID);
        dc.SetTextBackground(*wxWHITE);
        for (int pass = 1; pass >= 0; --pass) {
            for (size_t i = 0; i < graph_->GetEdgeCount(); ++i) {
                if (inForest[i] != (pass == 1)) {
                    continue;
                }
                const Edge<double>& edge = graph_->GetEdge(i);
                dc.SetTextForeground(inForest[i] ? forestColour : wxColour(120, 120, 120));
                DrawWeight(dc, ToWx(Str(edge.weight)), points[edge.from], points[edge.to], occupied);
            }
        }
    }

    void DrawVertices(wxDC& dc, const DynamicArray<wxPoint>& points) const {
        const wxColour palette[] = {{173, 216, 230}, {255, 223, 128}, {178, 223, 138}, {251, 154, 153},
                                    {202, 178, 214}, {255, 190, 120}, {166, 206, 227}, {220, 220, 170}};
        dc.SetBackgroundMode(wxBRUSHSTYLE_TRANSPARENT);
        dc.SetPen(*wxBLACK_PEN);
        dc.SetTextForeground(*wxBLACK);
        for (size_t v = 0; v < points.GetLength(); ++v) {
            if (depot_ >= 0) {
                bool reachable = components_->componentOf[v] == components_->componentOf[depot_];
                dc.SetBrush(wxBrush(reachable ? wxColour(173, 216, 230) : wxColour(225, 225, 225)));
                dc.SetPen(wxPen(*wxBLACK, static_cast<int>(v) == depot_ ? 3 : 1));
            } else {
                dc.SetBrush(wxBrush(palette[components_->componentOf[v] % 8]));
            }
            dc.DrawCircle(points[v], kVertexRadius);
            wxString label = wxString::Format("%zu", v);
            wxSize extent = dc.GetTextExtent(label);
            dc.DrawText(label, points[v].x - extent.x / 2, points[v].y - extent.y / 2);
        }
    }

    const Graph<double>* graph_ = nullptr;
    const Components* components_ = nullptr;
    const SpanningForest<double>* forest_ = nullptr;
    DynamicArray<wxPoint> points_;
    int gridColumns_ = 0;
    int depot_ = -1;
    int draggedVertex_ = -1;
    wxPoint dragOffset_;
    bool manuallyPlaced_ = false;
};

class DeliveryPage : public wxPanel {
public:
    explicit DeliveryPage(wxWindow* parent) : wxPanel(parent) {
        auto* columns = new wxBoxSizer(wxHORIZONTAL);
        auto* controls = new wxScrolledWindow(this, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxVSCROLL);
        controls->SetScrollRate(0, 12);
        auto* inputs = new wxBoxSizer(wxVERTICAL);

        inputs->Add(new wxStaticText(controls, wxID_ANY, L"Склад отправления"), 0, wxBOTTOM, 4);
        depot_ = new wxChoice(controls, wxID_ANY);
        depot_->Append(ToWx(delivery::pointNames[0]));
        depot_->Append(ToWx(delivery::pointNames[3]));
        depot_->SetSelection(0);
        inputs->Add(depot_, 0, wxEXPAND | wxBOTTOM, 10);

        inputs->Add(new wxStaticText(controls, wxID_ANY, L"Алгоритм остова"), 0, wxBOTTOM, 4);
        algorithm_ = new wxChoice(controls, wxID_ANY);
        for (const auto& algorithm : kSpanningAlgorithms<double>) {
            algorithm_->Append(ToWx(algorithm.name));
        }
        algorithm_->SetSelection(0);
        inputs->Add(algorithm_, 0, wxEXPAND | wxBOTTOM, 10);

        auto* links = new wxStaticBoxSizer(wxVERTICAL, controls, L"Прямые переезды");
        auto* hint = new wxStaticText(links->GetStaticBox(), wxID_ANY,
                                     L"Обе галочки разрешают переезд в обе стороны. Вес указан в усл. ед.");
        hint->Wrap(245);
        links->Add(hint, 0, wxBOTTOM, 8);
        auto* endpoints = new wxFlexGridSizer(3, 5, 6);
        for (const auto& link : delivery::links) {
            fromAllowed_.Append(AddPermission(links->GetStaticBox(), endpoints, link.from));
            endpoints->Add(new wxStaticText(links->GetStaticBox(), wxID_ANY, ToWx(Str(link.weight))),
                           0, wxALIGN_CENTER);
            toAllowed_.Append(AddPermission(links->GetStaticBox(), endpoints, link.to));
        }
        fromAllowed_[2]->SetValue(false);
        links->Add(endpoints);
        inputs->Add(links, 0, wxEXPAND);
        controls->SetSizer(inputs);
        controls->SetMinSize(wxSize(inputs->GetMinSize().x + FromDIP(24), -1));
        controls->FitInside();
        columns->Add(controls, 0, wxEXPAND | wxALL, 8);

        auto* output = new wxBoxSizer(wxVERTICAL);
        auto* legend = new wxStaticText(this, wxID_ANY,
                                       L"Жирный контур — склад.\nСерые вершины недоступны. Красные рёбра — остов.");
        output->Add(legend, 0, wxEXPAND | wxBOTTOM, 5);
        view_ = new GraphView(this);
        output->Add(view_, 2, wxEXPAND | wxBOTTOM, 5);
        result_ = new wxTextCtrl(this, wxID_ANY, "", wxDefaultPosition, wxDefaultSize, wxTE_MULTILINE | wxTE_READONLY);
        output->Add(result_, 1, wxEXPAND);
        columns->Add(output, 1, wxEXPAND | wxALL, 8);
        SetSizer(columns);

        depot_->Bind(wxEVT_CHOICE, [this](wxCommandEvent&) { Build(); });
        algorithm_->Bind(wxEVT_CHOICE, [this](wxCommandEvent&) { Build(); });
        Build();
    }

private:
    wxCheckBox* AddPermission(wxWindow* parent, wxSizer* sizer, int vertex) {
        auto* box = new wxCheckBox(parent, wxID_ANY,
                                   wxString::Format("%d ", vertex) + ToWx(delivery::pointNames[vertex]));
        box->SetValue(true);
        box->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent&) { Build(); });
        sizer->Add(box, 0, wxALIGN_CENTER_VERTICAL);
        return box;
    }

    void Build() {
        delivery::Permissions permissions{};
        for (size_t i = 0; i < std::size(permissions); ++i) {
            permissions[i] = {fromAllowed_[i]->GetValue(), toAllowed_[i]->GetValue()};
        }
        int depot = depot_->GetSelection() == 0 ? 0 : 3;
        graph_ = delivery::BuildNetwork(permissions);
        components_ = FindComponents(graph_);
        const auto& algorithm = kSpanningAlgorithms<double>[algorithm_->GetSelection()];
        forest_ = algorithm.run(graph_);
        view_->SetData(&graph_, &components_, &forest_, 2, depot);

        std::ostringstream out;
        out << "Точки сети\n";
        int depotComponent = components_.componentOf[depot];
        for (int v = 0; v < graph_.GetVertexCount(); ++v) {
            out << v << "  " << delivery::pointNames[v];
            if (v == depot) {
                out << " — отправление";
            } else if (components_.componentOf[v] != depotComponent) {
                out << " — недоступна со склада";
            }
            out << '\n';
        }

        double depotCost = 0;
        for (size_t i = 0; i < forest_.edges.GetLength(); ++i) {
            const auto& edge = graph_.GetEdge(forest_.edges[i]);
            if (components_.componentOf[edge.from] == depotComponent) {
                depotCost += edge.weight;
            }
        }
        out << "\nСтоимость остовного леса: " << forest_.totalWeight << " усл. ед."
            << "\nСтоимость сети в компоненте склада: " << depotCost << " усл. ед.";
        result_->ChangeValue(ToWx(out.str()));
    }

    wxChoice* depot_;
    wxChoice* algorithm_;
    DynamicArray<wxCheckBox*> fromAllowed_;
    DynamicArray<wxCheckBox*> toAllowed_;
    GraphView* view_;
    wxTextCtrl* result_;
    Graph<double> graph_;
    Components components_;
    SpanningForest<double> forest_;
};

class MainFrame : public wxFrame {
public:
    MainFrame() : wxFrame(nullptr, wxID_ANY, L"Остов и компоненты связности · ЛР-3", wxDefaultPosition, wxSize(1300, 820)) {
        auto* panel = new wxPanel(this);
        auto* columns = new wxBoxSizer(wxHORIZONTAL);
        columns->Add(MakeInputColumn(panel), 2, wxEXPAND | wxALL, 8);
        columns->Add(MakeResultColumn(panel), 3, wxEXPAND | wxALL, 8);
        panel->SetSizer(columns);
        CreateStatusBar();

        Generate();
    }

private:
    wxSpinCtrl* AddSpin(wxWindow* parent, wxSizer* row, const wxString& label, int value, int min, int max) {
        row->Add(new wxStaticText(parent, wxID_ANY, label), 0, wxALIGN_CENTER_VERTICAL | wxLEFT, 6);
        auto* spin = new wxSpinCtrl(parent, wxID_ANY, "", wxDefaultPosition, wxDefaultSize,
                                    wxSP_ARROW_KEYS, min, max, value);
        row->Add(spin, 0, wxLEFT, 4);
        return spin;
    }

    wxButton* AddButton(wxWindow* parent, wxSizer* row, const wxString& label) {
        auto* button = new wxButton(parent, wxID_ANY, label);
        row->Add(button, 0, wxRIGHT, 6);
        return button;
    }

    wxChoice* AddChoice(wxWindow* parent, wxSizer* row, const wxString& label) {
        row->Add(new wxStaticText(parent, wxID_ANY, label), 0, wxALIGN_CENTER_VERTICAL | wxLEFT, 6);
        auto* choice = new wxChoice(parent, wxID_ANY);
        row->Add(choice, 0, wxLEFT | wxRIGHT, 4);
        return choice;
    }

    wxSizer* MakeInputColumn(wxWindow* parent) {
        auto* column = new wxBoxSizer(wxVERTICAL);
        column->Add(new wxStaticText(parent, wxID_ANY, L"Граф: первая строка — число вершин, далее «вершина вершина вес»"));
        text_ = new wxTextCtrl(parent, wxID_ANY, "", wxDefaultPosition, wxDefaultSize, wxTE_MULTILINE);
        text_->Bind(wxEVT_TEXT, [this](wxCommandEvent&) { generatedGridColumns_ = 0; });
        text_->SetFont(wxFontInfo(10).Family(wxFONTFAMILY_TELETYPE));
        column->Add(text_, 1, wxEXPAND | wxTOP | wxBOTTOM, 4);

        auto* fileRow = new wxBoxSizer(wxHORIZONTAL);
        AddButton(parent, fileRow, L"Загрузить из файла…")->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { Load(); });
        column->Add(fileRow, 0, wxBOTTOM, 8);

        auto* generateBox = new wxStaticBoxSizer(wxVERTICAL, parent, L"Генерация");
        auto* topologyRow = new wxBoxSizer(wxHORIZONTAL);
        topology_ = AddChoice(parent, topologyRow, L"топология");
        topology_->Append(L"случайный граф");
        topology_->Append(L"цепочка");
        topology_->Append(L"цикл");
        topology_->Append(L"прямоугольная решётка");
        topology_->SetSelection(kRandomTopology);
        topology_->Bind(wxEVT_CHOICE, [this](wxCommandEvent&) { UpdateTopologyInputs(); });
        generateBox->Add(topologyRow);

        auto* sizeRow = new wxBoxSizer(wxHORIZONTAL);
        vertices_ = AddSpin(parent, sizeRow, L"вершин", 12, 0, 100000);
        edges_ = AddSpin(parent, sizeRow, L"ребер", 18, 0, 200000);
        generateBox->Add(sizeRow, 0, wxTOP, 4);
        auto* gridRow = new wxBoxSizer(wxHORIZONTAL);
        rows_ = AddSpin(parent, gridRow, L"строк", 3, 1, 300);
        columns_ = AddSpin(parent, gridRow, L"столбцов", 4, 1, 300);
        generateBox->Add(gridRow, 0, wxTOP, 4);
        UpdateTopologyInputs();
        auto* weightRow = new wxBoxSizer(wxHORIZONTAL);
        minWeight_ = AddSpin(parent, weightRow, L"вес от", 1, -1000000, 1000000);
        maxWeight_ = AddSpin(parent, weightRow, L"до", 20, -1000000, 1000000);
        generateBox->Add(weightRow, 0, wxTOP, 4);
        auto* orderRow = new wxBoxSizer(wxHORIZONTAL);
        order_ = AddChoice(parent, orderRow, L"порядок ребер");
        order_->Append(L"случайный");
        order_->Append(L"по возрастанию веса");
        order_->Append(L"по убыванию веса");
        order_->SetSelection(0);
        seed_ = AddSpin(parent, orderRow, "seed", 1, 0, 1000000);
        generateBox->Add(orderRow, 0, wxTOP, 4);
        auto* generateButton = new wxButton(parent, wxID_ANY, L"Сгенерировать");
        generateButton->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { Generate(); });
        generateBox->Add(generateButton, 0, wxTOP, 6);
        column->Add(generateBox, 0, wxEXPAND | wxBOTTOM, 8);

        auto* algorithmBox = new wxStaticBoxSizer(wxVERTICAL, parent, L"Остов");
        auto* algorithmRow = new wxBoxSizer(wxHORIZONTAL);
        algorithm_ = AddChoice(parent, algorithmRow, L"алгоритм");
        for (const SpanningAlgorithm<double>& algorithm : kSpanningAlgorithms<double>) {
            algorithm_->Append(ToWx(algorithm.name));
        }
        algorithm_->SetSelection(0);
        AddButton(parent, algorithmRow, L"Построить")->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { Build(); });
        algorithmBox->Add(algorithmRow);
        column->Add(algorithmBox, 0, wxEXPAND);
        return column;
    }

    wxSizer* MakeResultColumn(wxWindow* parent) {
        auto* tabs = new wxNotebook(parent, wxID_ANY);

        view_ = new GraphView(tabs);
        tabs->AddPage(view_, L"Рисунок");

        result_ = MakeView(tabs);
        tabs->AddPage(result_, L"Результат");

        auto* comparePage = new wxPanel(tabs);
        auto* compareColumn = new wxBoxSizer(wxVERTICAL);
        auto* compareRow = new wxBoxSizer(wxHORIZONTAL);
        AddButton(comparePage, compareRow, L"Сравнить на этом графе")->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { Compare(); });
        AddButton(comparePage, compareRow, L"Замеры")->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { Benchmark(); });
        AddButton(comparePage, compareRow, L"График")->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { Plot(); });
        compareColumn->Add(compareRow, 0, wxALL, 4);
        compare_ = MakeView(comparePage);
        compareColumn->Add(compare_, 1, wxEXPAND);
        comparePage->SetSizer(compareColumn);
        tabs->AddPage(comparePage, L"Сравнение");
        tabs->AddPage(new DeliveryPage(tabs), L"Доставка");

        auto* column = new wxBoxSizer(wxVERTICAL);
        column->Add(tabs, 1, wxEXPAND);
        return column;
    }

    const SpanningAlgorithm<double>& CurrentAlgorithm() const {
        return kSpanningAlgorithms<double>[algorithm_->GetSelection()];
    }

    void Build() {
        try {
            graph_ = ParseGraph<double>(FromWx(text_->GetValue()));
        } catch (const std::exception& error) {
            wxMessageBox(ToWx(error.what()), L"Ошибка", wxICON_ERROR);
            return;
        }
        wxBusyCursor busy;
        components_ = FindComponents(graph_);
        TimedForest result = RunTimed(CurrentAlgorithm(), graph_);
        forest_ = std::move(result.forest);
        view_->SetData(&graph_, &components_, &forest_, generatedGridColumns_);
        ShowResult(result.ms);
        SetStatusText(ToWx("вершин: " + std::to_string(graph_.GetVertexCount()) +
                           ", ребер: " + std::to_string(graph_.GetEdgeCount()) +
                           ", компонент: " + std::to_string(components_.count)));
    }

    void ShowResult(double ms) {
        std::ostringstream out;
        out << "вершин: " << graph_.GetVertexCount() << ", ребер: " << graph_.GetEdgeCount() << "\n\n";
        out << "компонент связности: " << components_.count << "\n";
        DynamicArray<std::string> members;
        for (int c = 0; c < components_.count; ++c) {
            members.Append("");
        }
        for (int v = 0; v < graph_.GetVertexCount(); ++v) {
            members[components_.componentOf[v]] += " " + std::to_string(v);
        }
        for (size_t c = 0; c < members.GetLength() && c < kShowLimit; ++c) {
            out << "  " << c + 1 << ":" << members[c] << "\n";
        }
        if (members.GetLength() > kShowLimit) {
            out << "  …\n";
        }
        out << "\nостов, алгоритм " << CurrentAlgorithm().name << ": ребер " << forest_.edges.GetLength()
            << ", деревьев " << forest_.treeCount << ", суммарный вес " << forest_.totalWeight
            << ", время " << MsText(ms) << " мс\n";
        for (size_t i = 0; i < forest_.edges.GetLength() && i < kShowLimit; ++i) {
            const Edge<double>& edge = graph_.GetEdge(forest_.edges[i]);
            out << "  " << edge.from << " — " << edge.to << "   " << edge.weight << "\n";
        }
        if (forest_.edges.GetLength() > kShowLimit) {
            out << "  …\n";
        }
        result_->SetValue(ToWx(out.str()));
    }

    void Load() {
        wxFileDialog dialog(this, L"Файл графа", "", "", L"Текст (*.txt)|*.txt|Все файлы|*", wxFD_OPEN | wxFD_FILE_MUST_EXIST);
        if (dialog.ShowModal() != wxID_OK) {
            return;
        }
        std::ifstream file(FromWx(dialog.GetPath()));
        std::ostringstream content;
        content << file.rdbuf();
        text_->ChangeValue(ToWx(content.str()));
        generatedGridColumns_ = 0;
        Build();
    }

    void UpdateTopologyInputs() {
        int selection = topology_->GetSelection();
        bool random = selection == kRandomTopology;
        bool grid = !random && kTopologies[selection - 1] == GraphTopology::kGrid;
        vertices_->Enable(!grid);
        edges_->Enable(random);
        rows_->Enable(grid);
        columns_->Enable(grid);
    }

    void Generate() {
        const EdgeOrder orders[] = {EdgeOrder::kRandom, EdgeOrder::kAscending, EdgeOrder::kDescending};
        try {
            wxBusyCursor busy;
            int selection = topology_->GetSelection();
            int minWeight = minWeight_->GetValue();
            int maxWeight = maxWeight_->GetValue();
            EdgeOrder order = orders[order_->GetSelection()];
            unsigned seed = seed_->GetValue();
            Graph<double> graph;
            int gridColumns = 0;
            if (selection == kRandomTopology) {
                graph = GenerateGraph(vertices_->GetValue(), edges_->GetValue(), minWeight, maxWeight, order, seed);
            } else {
                GraphTopology topology = kTopologies[selection - 1];
                int verticesOrRows = topology == GraphTopology::kGrid ? rows_->GetValue() : vertices_->GetValue();
                graph = GenerateTopologyGraph(topology, verticesOrRows, columns_->GetValue(),
                                              minWeight, maxWeight, order, seed);
                if (topology == GraphTopology::kGrid) {
                    gridColumns = columns_->GetValue();
                }
            }
            text_->ChangeValue(ToWx(GraphToText(graph)));
            generatedGridColumns_ = gridColumns;
        } catch (const std::exception& error) {
            wxMessageBox(ToWx(error.what()), L"Ошибка", wxICON_ERROR);
            return;
        }
        Build();
    }

    void Compare() {
        wxBusyCursor busy;
        std::ostringstream out;
        out << "вершин: " << graph_.GetVertexCount() << ", ребер: " << graph_.GetEdgeCount() << "\n\n";
        out << Pad("алгоритм", 12) << Pad("ребер", 10) << Pad("вес", 16) << "время, мс\n";
        bool first = true;
        bool same = true;
        double weight = 0;
        size_t edges = 0;
        for (const SpanningAlgorithm<double>& algorithm : kSpanningAlgorithms<double>) {
            TimedForest result = RunTimed(algorithm, graph_);
            if (first) {
                weight = result.forest.totalWeight;
                edges = result.forest.edges.GetLength();
                first = false;
            }
            same = same && result.forest.totalWeight == weight && result.forest.edges.GetLength() == edges;
            out << Pad(algorithm.name, 12) << Pad(Str(result.forest.edges.GetLength()), 10)
                << Pad(Str(result.forest.totalWeight), 16) << MsText(result.ms) << "\n";
        }
        out << "\n" << (same ? "Результаты совпадают: одинаковые суммарный вес и число ребер"
                             : "Результаты РАЗЛИЧАЮТСЯ") << "\n";
        compare_->SetValue(ToWx(out.str()));
    }

    void Benchmark() {
        wxBusyCursor busy;
        std::ostringstream out;
        RunBenchmark(true, out);
        compare_->SetValue(ToWx(out.str()));
    }

    void Plot() {
        if (wxExecute("python3 scripts/plot.py", wxEXEC_SYNC) != 0) {
            wxMessageBox(L"Не удалось построить график: нужен python3 с matplotlib и results/results.csv",
                         L"Ошибка", wxICON_ERROR);
            return;
        }
        wxImage image("results/time.png", wxBITMAP_TYPE_PNG);
        if (!image.IsOk()) {
            return;
        }
        auto* frame = new wxFrame(this, wxID_ANY, L"График", wxDefaultPosition, wxSize(1000, 450));
        double scale = 980.0 / image.GetWidth();
        image.Rescale(980, static_cast<int>(image.GetHeight() * scale), wxIMAGE_QUALITY_HIGH);
        new wxStaticBitmap(frame, wxID_ANY, wxBitmap(image));
        frame->Show();
    }

    wxTextCtrl* text_;
    wxChoice* topology_;
    wxSpinCtrl* vertices_;
    wxSpinCtrl* edges_;
    wxSpinCtrl* rows_;
    wxSpinCtrl* columns_;
    wxSpinCtrl* minWeight_;
    wxSpinCtrl* maxWeight_;
    wxChoice* order_;
    wxSpinCtrl* seed_;
    wxChoice* algorithm_;
    GraphView* view_;
    wxTextCtrl* result_;
    wxTextCtrl* compare_;

    Graph<double> graph_;
    Components components_;
    SpanningForest<double> forest_;
    int generatedGridColumns_ = 0;
};

}

class App : public wxApp {
public:
    bool OnInit() override {
        wxInitAllImageHandlers();
        (new MainFrame())->Show();
        return true;
    }
};

wxIMPLEMENT_APP_NO_MAIN(App);

int RunGui(int argc, char** argv) { return wxEntry(argc, argv); }
