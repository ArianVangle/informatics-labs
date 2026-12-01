#include "TextLayout.hpp"

#include <sstream>
#include <stdexcept>
#include <utility>

size_t TextLength(const std::string& text) {
    size_t length = 0;
    for (unsigned char c : text) {
        if ((c & 0xC0) != 0x80) {
            ++length;
        }
    }
    return length;
}

size_t PageCapacity(int page, size_t pageSize) {
    if (page == 1) {
        return pageSize / 2;
    }
    if (page % 10 == 0) {
        return pageSize * 3 / 4;
    }
    return pageSize;
}

namespace {

size_t SkipSymbols(const std::string& text, size_t start, size_t count) {
    size_t i = start;
    for (size_t n = 0; n < count && i < text.size(); ++n) {
        ++i;
        while (i < text.size() && (static_cast<unsigned char>(text[i]) & 0xC0) == 0x80) {
            ++i;
        }
    }
    return i;
}

struct Piece {
    std::string sourceWord;
    bool continuesWord = false;
};

class Builder {
public:
    Builder(size_t pageSize, size_t width) : pageSize_(pageSize), width_(width) {}

    void AddWord(const std::string& word) {
        size_t start = 0;
        bool continuesWord = false;
        while (start < word.size()) {
            size_t end = SkipSymbols(word, start, width_);
            AddPiece(word.substr(start, end - start), word, continuesWord);
            start = end;
            continuesWord = true;
        }
    }

    void EndLine() {
        if (line_.empty()) {
            return;
        }
        if (layout_.pageCount == 0 ||
            pageUsed_ + lineLength_ > PageCapacity(layout_.pageCount, pageSize_)) {
            ++layout_.pageCount;
            pageUsed_ = 0;
        }
        pageUsed_ += lineLength_;
        layout_.lines.Append(std::move(line_));
        layout_.linePages.Append(layout_.pageCount);
        for (size_t i = 0; i < pieces_.GetLength(); ++i) {
            Piece& piece = pieces_[i];
            if (piece.continuesWord) {
                if (layout_.wordPages.Last() == layout_.pageCount) {
                    continue;
                }
                layout_.words.Append(layout_.words.Last());
            } else {
                layout_.words.Append(std::move(piece.sourceWord));
            }
            layout_.wordPages.Append(layout_.pageCount);
        }
        pieces_ = DynamicArray<Piece>();
        line_.clear();
        lineLength_ = 0;
    }

    Layout Take() { return std::move(layout_); }

private:
    void AddPiece(const std::string& piece, const std::string& word, bool continuesWord) {
        size_t length = TextLength(piece);
        if (!line_.empty() && lineLength_ + 1 + length > width_) {
            EndLine();
        }
        if (!line_.empty()) {
            line_ += ' ';
            ++lineLength_;
        }
        line_ += piece;
        lineLength_ += length;
        pieces_.Append(Piece{continuesWord ? std::string{} : word, continuesWord});
    }

    size_t pageSize_;
    size_t width_;
    Layout layout_;
    std::string line_;
    size_t lineLength_ = 0;
    size_t pageUsed_ = 0;
    DynamicArray<Piece> pieces_;
};

}

Layout MakeLayout(const std::string& text, size_t pageSize, size_t lineWidth) {
    if (pageSize < 2 || lineWidth == 0) {
        throw std::invalid_argument("размер страницы должен быть не меньше 2, ширина строки — больше 0");
    }

    Builder builder(pageSize, lineWidth < pageSize / 2 ? lineWidth : pageSize / 2);

    std::istringstream lines(text);
    std::string sourceLine;

    while (std::getline(lines, sourceLine)) {
        std::istringstream words(sourceLine);
        std::string word;
        while (words >> word) {
            builder.AddWord(word);
        }
        builder.EndLine();
    }
    
    return builder.Take();
}
