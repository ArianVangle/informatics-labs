#include "Gui.hpp"

#include <wx/notebook.h>
#include <wx/spinctrl.h>
#include <wx/wx.h>

#include <fstream>
#include <iomanip>
#include <sstream>
#include <string>

#include "../index/AlphabeticIndex.hpp"
#include "../benchmark/Benchmark.hpp"
#include "../text/TextLayout.hpp"

namespace {

const size_t kShowLimit = 2000;

wxString ToWx(const std::string& text) { return wxString::FromUTF8(text); }

std::string FromWx(const wxString& text) { return std::string(text.utf8_str()); }

std::string PadRight(const std::string& text, size_t width) {
    size_t length = TextLength(text);
    return length < width ? text + std::string(width - length, ' ') : text + " ";
}

wxTextCtrl* MakeView(wxWindow* parent) {
    auto* view = new wxTextCtrl(parent, wxID_ANY, "", wxDefaultPosition, wxDefaultSize,
                                wxTE_MULTILINE | wxTE_READONLY | wxTE_DONTWRAP);
    view->SetFont(wxFontInfo(10).Family(wxFONTFAMILY_TELETYPE));
    return view;
}

class MainFrame : public wxFrame {
public:
    MainFrame() : wxFrame(nullptr, wxID_ANY, L"Алфавитный указатель · ЛР-2", wxDefaultPosition, wxSize(1300, 820)) {
        auto* panel = new wxPanel(this);
        auto* columns = new wxBoxSizer(wxHORIZONTAL);
        columns->Add(MakeInputColumn(panel), 1, wxEXPAND | wxALL, 8);
        columns->Add(MakeResultColumn(panel), 1, wxEXPAND | wxALL, 8);
        panel->SetSizer(columns);
        CreateStatusBar();

        text_->SetValue(ToWx(JoinWords(GenerateWords(300, 60, 2, 8, 1), 12)));
        Build();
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

    wxSizer* MakeInputColumn(wxWindow* parent) {
        auto* column = new wxBoxSizer(wxVERTICAL);
        column->Add(new wxStaticText(parent, wxID_ANY, L"Текст"));
        text_ = new wxTextCtrl(parent, wxID_ANY, "", wxDefaultPosition, wxDefaultSize, wxTE_MULTILINE);
        column->Add(text_, 1, wxEXPAND | wxTOP | wxBOTTOM, 4);

        auto* fileRow = new wxBoxSizer(wxHORIZONTAL);
        AddButton(parent, fileRow, L"Загрузить из файла…")->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { Load(); });
        column->Add(fileRow, 0, wxBOTTOM, 8);

        auto* generateBox = new wxStaticBoxSizer(wxVERTICAL, parent, L"Генерация");
        auto* generateRow = new wxBoxSizer(wxHORIZONTAL);
        count_ = AddSpin(parent, generateRow, L"слов", 300, 1, 5000000);
        vocabulary_ = AddSpin(parent, generateRow, L"разных", 60, 1, 1000000);
        generateBox->Add(generateRow);
        auto* generateRow2 = new wxBoxSizer(wxHORIZONTAL);
        minLength_ = AddSpin(parent, generateRow2, L"длина от", 2, 1, 50);
        maxLength_ = AddSpin(parent, generateRow2, L"до", 8, 1, 50);
        seed_ = AddSpin(parent, generateRow2, "seed", 1, 0, 1000000);
        generateBox->Add(generateRow2, 0, wxTOP, 4);
        auto* generateButton = new wxButton(parent, wxID_ANY, L"Сгенерировать");
        generateButton->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { Generate(); });
        generateBox->Add(generateButton, 0, wxTOP, 6);
        column->Add(generateBox, 0, wxEXPAND | wxBOTTOM, 8);

        auto* indexBox = new wxStaticBoxSizer(wxVERTICAL, parent, L"Указатель");
        auto* sizeRow = new wxBoxSizer(wxHORIZONTAL);
        pageSize_ = AddSpin(parent, sizeRow, L"страница", 400, 2, 1000000);
        lineWidth_ = AddSpin(parent, sizeRow, L"строка", 60, 1, 1000000);
        indexBox->Add(sizeRow);
        auto* structureRow = new wxBoxSizer(wxHORIZONTAL);
        structureRow->Add(new wxStaticText(parent, wxID_ANY, L"структура"), 0, wxALIGN_CENTER_VERTICAL | wxLEFT, 6);
        structure_ = new wxChoice(parent, wxID_ANY);
        structure_->Append(L"AVL-дерево");
        structure_->Append(L"Хеш-таблица");
        structure_->SetSelection(0);
        structureRow->Add(structure_, 0, wxLEFT | wxRIGHT, 4);
        AddButton(parent, structureRow, L"Построить")->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { Build(); });
        indexBox->Add(structureRow, 0, wxTOP, 4);
        column->Add(indexBox, 0, wxEXPAND);
        return column;
    }

    wxSizer* MakeResultColumn(wxWindow* parent) {
        auto* tabs = new wxNotebook(parent, wxID_ANY);

        pages_ = MakeView(tabs);
        tabs->AddPage(pages_, L"Страницы");

        auto* indexPage = new wxPanel(tabs);
        auto* indexColumn = new wxBoxSizer(wxVERTICAL);
        auto* findRow = new wxBoxSizer(wxHORIZONTAL);
        findWord_ = new wxTextCtrl(indexPage, wxID_ANY, "", wxDefaultPosition, wxSize(200, -1), wxTE_PROCESS_ENTER);
        findWord_->Bind(wxEVT_TEXT_ENTER, [this](wxCommandEvent&) { Find(); });
        findRow->Add(findWord_, 0, wxRIGHT, 6);
        AddButton(indexPage, findRow, L"Найти")->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { Find(); });
        findResult_ = new wxStaticText(indexPage, wxID_ANY, "");
        findRow->Add(findResult_, 1, wxALIGN_CENTER_VERTICAL);
        indexColumn->Add(findRow, 0, wxEXPAND | wxALL, 4);
        index_ = MakeView(indexPage);
        indexColumn->Add(index_, 1, wxEXPAND);
        indexPage->SetSizer(indexColumn);
        tabs->AddPage(indexPage, L"Указатель");

        auto* comparePage = new wxPanel(tabs);
        auto* compareColumn = new wxBoxSizer(wxVERTICAL);
        auto* compareRow = new wxBoxSizer(wxHORIZONTAL);
        AddButton(comparePage, compareRow, L"Сравнить на этом тексте")->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { Compare(); });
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

    Index& Current() { return structure_->GetSelection() == 0 ? static_cast<Index&>(tree_) : hash_; }

    const IEnumerable<std::string>& Keys() const {
        return structure_->GetSelection() == 0 ? static_cast<const IEnumerable<std::string>&>(tree_) : hash_;
    }

    void Build() {
        try {
            layout_ = MakeLayout(FromWx(text_->GetValue()), pageSize_->GetValue(), lineWidth_->GetValue());
        } catch (const std::exception& error) {
            wxMessageBox(ToWx(error.what()), L"Ошибка", wxICON_ERROR);
            return;
        }
        tree_ = TreeIndex();
        hash_ = HashIndex();
        BuildIndex(layout_, Current());
        ShowPages();
        ShowIndex();
        SetStatusText(ToWx("слов в тексте: " + std::to_string(layout_.words.GetLength()) +
                           ", страниц: " + std::to_string(layout_.pageCount) +
                           ", слов в указателе: " + std::to_string(Current().GetCount())));
    }

    void ShowPages() {
        std::string out;
        int page = 0;
        for (size_t i = 0; i < layout_.lines.GetLength() && i < kShowLimit; ++i) {
            if (layout_.linePages[i] != page) {
                page = layout_.linePages[i];
                out += "── страница " + std::to_string(page) + ", вмещает " +
                       std::to_string(PageCapacity(page, pageSize_->GetValue())) + " симв. ──\n";
            }
            out += layout_.lines[i] + "\n";
        }
        if (layout_.lines.GetLength() > kShowLimit) {
            out += "… показаны первые " + std::to_string(kShowLimit) + " строк\n";
        }
        pages_->SetValue(ToWx(out));
    }

    void ShowIndex() {
        DynamicArray<std::string> words = SortedWords(Keys());
        std::string out;
        for (size_t i = 0; i < words.GetLength() && i < kShowLimit; ++i) {
            out += PadRight(words[i], 18) + PagesText(*Current().Get(words[i])) + "\n";
        }
        if (words.GetLength() > kShowLimit) {
            out += "… показаны первые " + std::to_string(kShowLimit) + " слов\n";
        }
        index_->SetValue(ToWx(out));
    }

    void Load() {
        wxFileDialog dialog(this, L"Текстовый файл", "", "", L"Текст (*.txt)|*.txt|Все файлы|*", wxFD_OPEN | wxFD_FILE_MUST_EXIST);
        if (dialog.ShowModal() != wxID_OK) {
            return;
        }
        std::ifstream file(FromWx(dialog.GetPath()));
        std::ostringstream content;
        content << file.rdbuf();
        text_->SetValue(ToWx(content.str()));
        Build();
    }

    void Generate() {
        if (minLength_->GetValue() > maxLength_->GetValue()) {
            wxMessageBox(L"Минимальная длина больше максимальной", L"Ошибка", wxICON_ERROR);
            return;
        }
        wxBusyCursor busy;
        DynamicArray<std::string> words = GenerateWords(count_->GetValue(), vocabulary_->GetValue(),
                                                        minLength_->GetValue(), maxLength_->GetValue(),
                                                        seed_->GetValue());
        text_->SetValue(ToWx(JoinWords(words, 12)));
        Build();
    }

    void Find() {
        std::string word = NormalizeWord(FromWx(findWord_->GetValue()));
        if (Current().ContainsKey(word)) {
            findResult_->SetLabel(ToWx("страницы: " + PagesText(*Current().Get(word))));
        } else {
            findResult_->SetLabel(ToWx("слова «" + word + "» нет в тексте"));
        }
    }

    void Compare() {
        wxBusyCursor busy;
        TreeIndex tree;
        HashIndex hash;
        BuildIndex(layout_, tree);
        BuildIndex(layout_, hash);
        DynamicArray<std::string> a = SortedWords(tree);
        DynamicArray<std::string> b = SortedWords(hash);
        bool same = a.GetLength() == b.GetLength();
        for (size_t i = 0; same && i < a.GetLength(); ++i) {
            same = a[i] == b[i] && PagesText(*tree.Get(a[i])) == PagesText(*hash.Get(b[i]));
        }
        Timing t = MeasureTree(layout_);
        Timing h = MeasureHash(layout_);
        std::ostringstream out;
        out << (same ? "Указатели совпадают: " : "Указатели РАЗЛИЧАЮТСЯ: ") << a.GetLength() << " слов\n\n"
            << "время, мс      построение   поиск   по алфавиту\n" << std::fixed << std::setprecision(2)
            << "AVL-дерево  " << std::setw(12) << t.buildMs << std::setw(8) << t.searchMs << std::setw(14) << t.sortMs << "\n"
            << "хеш-таблица " << std::setw(12) << h.buildMs << std::setw(8) << h.searchMs << std::setw(14) << h.sortMs << "\n";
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
        auto* frame = new wxFrame(this, wxID_ANY, L"График", wxDefaultPosition, wxSize(1000, 800));
        double scale = 980.0 / image.GetWidth();
        image.Rescale(980, static_cast<int>(image.GetHeight() * scale), wxIMAGE_QUALITY_HIGH);
        new wxStaticBitmap(frame, wxID_ANY, wxBitmap(image));
        frame->Show();
    }

    wxTextCtrl* text_;
    wxSpinCtrl* count_;
    wxSpinCtrl* vocabulary_;
    wxSpinCtrl* minLength_;
    wxSpinCtrl* maxLength_;
    wxSpinCtrl* seed_;
    wxSpinCtrl* pageSize_;
    wxSpinCtrl* lineWidth_;
    wxChoice* structure_;
    wxTextCtrl* pages_;
    wxTextCtrl* index_;
    wxTextCtrl* findWord_;
    wxStaticText* findResult_;
    wxTextCtrl* compare_;

    ::Layout layout_;
    TreeIndex tree_;
    HashIndex hash_;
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
