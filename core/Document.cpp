#include "Document.h"
#include "DocumentParser.h"

Fraction TimeTable::timeForMeasure(int measure)
{
    if (measure <= 1 || timeSignatures.empty()) {
        return Fraction{0, 1};
    }

    int currentMeasure = 1;
    Fraction currentTime{0, 1};

    auto it = timeSignatures.begin();

    while (it != timeSignatures.end()) {
        const auto &ts = *(it->second);
        Fraction measureLength{ts.count, ts.unit};

        auto itNext = std::next(it);

        if (itNext == timeSignatures.end()) {
            int remainingMeasures = measure - currentMeasure;
            return currentTime + measureLength * Fraction{remainingMeasures, 1};
        }

        auto nextChangeTime = itNext->first;
        auto timeWindow = nextChangeTime - currentTime;
        auto measuresInCurrentTS = (timeWindow / measureLength).toInteger();

        if (measure <= currentMeasure + measuresInCurrentTS) {
            auto diff = measure - currentMeasure;
            return currentTime + measureLength * Fraction{diff, 1};
        }

        currentTime += measureLength * Fraction{measuresInCurrentTS, 1};
        currentMeasure += measuresInCurrentTS;
        
        it = itNext;
    }

    throw std::runtime_error("should never reach here.");
}

std::expected<Document, std::string> Document::fromFile(const std::string &filepath)
{
    return DocumentParser::parseFromFile(filepath);
}

void Document::addObserver(std::shared_ptr<Document::Observer> observer)
{
    observers.push_back(observer); 
}

void Document::notify()
{
    std::erase_if(observers, [&](auto &&weak) {
        if (auto observer = weak.lock()) {
            observer->update(*this);
            return false;
        }
        return true;
    });
}
