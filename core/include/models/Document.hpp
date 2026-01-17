#pragma once

#include <string>
#include <vector>
#include <memory>

namespace PrintCapture {
namespace Core {

/**
 * @class DocumentPage
 * @brief Represents a single page in a document
 */
class DocumentPage {
public:
    int pageNumber;
    int widthPixels;
    int heightPixels;
    std::vector<uint8_t> rasterData;
    
    bool hasText;
    bool hasImages;
    bool hasGraphics;
};

/**
 * @class Document
 * @brief High-level representation of a document being printed
 */
class Document {
public:
    Document() = default;
    ~Document() = default;

    std::string title;
    std::string author;
    std::string subject;
    
    std::vector<std::shared_ptr<DocumentPage>> pages;
    std::string fullText;
    std::vector<std::string> fonts;
    
    int totalPages() const { return static_cast<int>(pages.size()); }
    bool isEmpty() const { return pages.empty(); }
};

} // namespace Core
} // namespace PrintCapture
