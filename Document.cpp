#include "Document.h"
#include "DocumentParser.h"
#include "DocumentDescriber.h"

std::expected<Document, std::string> Document::fromFile(const std::string &filepath)
{
    return DocumentParser::parseFromFile(filepath);
}

std::string Document::description()
{
    return DocumentDescriber::describe(*this);
}
