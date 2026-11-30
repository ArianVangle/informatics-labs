#include "Gui.hpp"

#include <wx/notebook.h>
#include <wx/spinctrl.h>
#include <wx/wx.h>

#include <cmath>
#include <fstream>
#include <iomanip>
#include <numbers>
#include <sstream>
#include <string>

#include "../algorithms/Components.hpp"
#include "../algorithms/SpanningForest.hpp"
#include "../benchmark/Benchmark.hpp"
#include "../graph/GraphText.hpp"

namespace {

const int kDrawLimit = 60;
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
        Bind(wxEVT_PAINT, [this](wxPaintEvent&) { Paint(); });
        Bind(wxEVT_SIZE, [this](wxSizeEvent& event) {
            Refresh();
            event.Skip();
        });
    }

    void SetData(const Graph<double>* graph, const Components* components, const SpanningForest<double>* forest) {
        graph_ = graph;
        components_ = components;
        forest_ = forest;
        Refresh();
    }

private:
    void Paint() {
        wxPaintDC dc(this);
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
        DynamicArray<wxPoint> points = Place(count);
        DrawEdges(dc, points);
        DrawVertices(dc, points);
    }

    DynamicArray<wxPoint> Place(int count) const {
        wxSize size = GetClientSize();
        double radius = std::min(size.x, size.y) / 2.0 - 40;
        DynamicArray<wxPoint> points;
        for (int v = 0; v < count; ++v) {
            double angle = 2 * std::numbers::pi * v / count - std::numbers::pi / 2;
            points.Append(wxPoint(static_cast<int>(size.x / 2.0 + radius * std::cos(angle)),
                                  static_cast<int>(size.y / 2.0 + radius * std::sin(angle))));
        }
        return points;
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
        dc.SetBackgroundMode(wxBRUSHSTYLE_SOLID);
        dc.SetTextBackground(*wxWHITE);
        for (int pass = 0; pass < 2; ++pass) {
            for (size_t i = 0; i < graph_->GetEdgeCount(); ++i) {
                if (inForest[i] != (pass == 1)) {
                    continue;
                }
                const Edge<double>& edge = graph_->GetEdge(i);
                dc.SetPen(wxPen(inForest[i] ? forestColour : otherColour, inForest[i] ? 3 : 1));
                dc.DrawLine(points[edge.from], points[edge.to]);
                if (graph_->GetEdgeCount() <= kWeightLimit) {
                    wxString weight = ToWx(Str(edge.weight));
                    wxSize extent = dc.GetTextExtent(weight);
                    dc.SetTextForeground(inForest[i] ? forestColour : wxColour(120, 120, 120));
                    dc.DrawText(weight, (points[edge.from].x + points[edge.to].x - extent.x) / 2,
                                (points[edge.from].y + points[edge.to].y - extent.y) / 2);
                }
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
            dc.SetBrush(wxBrush(palette[components_->componentOf[v] % 8]));
            dc.DrawCircle(points[v], 14);
            wxString label = wxString::Format("%zu", v);
            wxSize extent = dc.GetTextExtent(label);
            dc.DrawText(label, points[v].x - extent.x / 2, points[v].y - extent.y / 2);
        }
    }

    const Graph<double>* graph_ = nullptr;
    const Components* components_ = nullptr;
    const SpanningForest<double>* forest_ = nullptr;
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
        view_->SetData(&graph_, &components_, &forest_);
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
        text_->SetValue(ToWx(content.str()));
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
            if (selection == kRandomTopology) {
                graph = GenerateGraph(vertices_->GetValue(), edges_->GetValue(), minWeight, maxWeight, order, seed);
            } else {
                GraphTopology topology = kTopologies[selection - 1];
                int verticesOrRows = topology == GraphTopology::kGrid ? rows_->GetValue() : vertices_->GetValue();
                graph = GenerateTopologyGraph(topology, verticesOrRows, columns_->GetValue(),
                                              minWeight, maxWeight, order, seed);
            }
            text_->SetValue(ToWx(GraphToText(graph)));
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
