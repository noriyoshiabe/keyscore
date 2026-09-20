#include "Document.h"

#include "DocumentParser.h"
#include "Type.h"

#include <algorithm>
#include <expected>
#include <iterator>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <variant>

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
            return timeFromWindowStart % measureLength;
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

int Document::measureCount() const
{
    Fraction timeAtEnd;

    for (auto &part : parts) {
        if (!part->clefEvents.empty()) {
            timeAtEnd = std::max(timeAtEnd, part->clefEvents.rbegin()->second->time);
        }

        for (auto &voice : part->voices) {
            if (!voice->events.empty()) {
                auto [time, timeValue] = std::visit([](auto &e) {
                    return std::pair<Fraction, Fraction>(e.time, e.duration.time);
                }, *voice->events.rbegin()->second);

                timeAtEnd = std::max(timeAtEnd, time + timeValue);
            }
        }
    }

    auto measureNumber = timeTable.measureForTime(timeAtEnd);
    auto timeInMeasure = timeTable.timeInMeasure(timeAtEnd);

    return Fraction::zero() < timeInMeasure ? measureNumber : measureNumber - 1;
}
