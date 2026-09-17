#include "Document.h"
#include "DocumentParser.h"
#include "Type.h"

Fraction TimeTable::timeForMeasure(int measure) const
{
    if (measure <= 1 || timeSignatures.empty()) {
        return Fraction::zero();
    }

    auto currentMeasure = 1;
    auto currentTime = Fraction::zero();

    auto it = timeSignatures.begin();

    while (it != timeSignatures.end()) {
        auto measureLength = Fraction(it->second->count, it->second->unit);

        auto itNext = std::next(it);

        if (itNext == timeSignatures.end()) {
            int remainingMeasures = measure - currentMeasure;
            return currentTime + measureLength * Fraction(remainingMeasures, 1);
        }

        auto nextChangeTime = itNext->first;
        auto timeWindow = nextChangeTime - currentTime;
        auto measuresInCurrentTS = (timeWindow / measureLength).toInteger();

        if (measure <= currentMeasure + measuresInCurrentTS) {
            auto diff = measure - currentMeasure;
            return currentTime + measureLength * Fraction(diff, 1);
        }

        currentTime += measureLength * Fraction(measuresInCurrentTS, 1);
        currentMeasure += measuresInCurrentTS;
        
        it = itNext;
    }

    throw std::runtime_error("should never reach here.");
}

int TimeTable::measureForTime(Fraction time) const
{
    if (time <= Fraction::zero() || timeSignatures.empty()) {
        return 1;
    }

    auto currentMeasure = 1;
    auto currentTime = Fraction::zero();

    auto it = timeSignatures.begin();

    while (it != timeSignatures.end()) {
        auto measureLength = Fraction(it->second->count, it->second->unit);

        auto itNext = std::next(it);

        if (itNext == timeSignatures.end()) {
            auto timeFromWindowStart = time - currentTime;
            auto pastMeasures = (timeFromWindowStart / measureLength).toInteger();
            return currentMeasure + pastMeasures;
        }

        auto nextChangeTime = itNext->first;

        if (time < nextChangeTime) {
            auto timeFromWindowStart = time - currentTime;
            auto pastMeasures = (timeFromWindowStart / measureLength).toInteger();
            return currentMeasure + pastMeasures;
        }

        auto timeWindow = nextChangeTime - currentTime;
        auto measuresInCurrentTS = (timeWindow / measureLength).toInteger();

        currentTime += measureLength * Fraction(measuresInCurrentTS, 1);
        currentMeasure += measuresInCurrentTS;
        
        it = itNext;
    }

    throw std::runtime_error("should never reach here.");
}

Fraction TimeTable::timeInMeasure(Fraction time) const
{
    if (time <= Fraction::zero() || timeSignatures.empty()) {
        return Fraction::zero();
    }

    auto currentTime = Fraction::zero();

    auto it = timeSignatures.begin();

    while (it != timeSignatures.end()) {
        auto measureLength = Fraction{it->second->count, it->second->unit};

        auto itNext = std::next(it);

        if (itNext == timeSignatures.end() || time < itNext->first) {
            Fraction timeFromWindowStart = time - currentTime;
            int pastMeasures = (timeFromWindowStart / measureLength).toInteger();
            return timeFromWindowStart - (measureLength * Fraction(pastMeasures, 1));
        }

        auto nextChangeTime = itNext->first;
        auto timeWindow = nextChangeTime - currentTime;
        auto measuresInCurrentTS = (timeWindow / measureLength).toInteger();

        currentTime += measureLength * Fraction(measuresInCurrentTS, 1);
        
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
