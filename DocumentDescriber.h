#pragma once

#include "Document.h"

#include <format>
#include <functional>

class DocumentDescriber {
public:
    static std::string describe(const Document &document);

private:
    int _indent = 0;
    std::string result;

    void indent(const std::function<void()>& action) {
        _indent += 2;
        action();
        _indent -= 2;
    }

    void deindent(const std::function<void()>& action) {
        _indent -= 2;
        action();
        _indent += 2;
    }

    template <typename... Args>
    void println(std::format_string<Args...> fmt, Args && ...args) {
        std::string str = std::format(fmt, std::forward<Args>(args)...);
        result += std::format("{:{}}{}\n", "", _indent, str);
    }

    void visit(const Document &document);
    void visit(const GlobalData &globalData);
    void visit(const TimeSignature &timeSignature);
    void visit(const Barline &barline);
    void visit(const Part &part);
    void visit(const MeasureEvent &measureEvent);
    void visit(const ClefEvent &clefEvent);
    void visit(const Voice &voice);
    void visit(const VoiceEvent &voiceEvent);
    void visit(const NoteEvent &noteEvent);
    void visit(const NoteValue &noteValue);
    void visit(const Note &note);
    void visit(const Pitch &pitch);
};
