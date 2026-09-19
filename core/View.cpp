#include "View.h"
#include "Util.h"

void View::draw(DrawContext &dc)
{
    for (auto child : children) {
        child->draw(dc);
    }
}

void View::measure()
{
    for (auto child : children) {
        child->measure();
    }
}

void View::layout()
{
    for (auto child : children) {
        child->layout();
    }
}

std::string View::name() const
{
    return "View";
}

std::string View::attributes() const
{
    return std::format("frame=\"{},{},{},{}\"", frame.origin.x, frame.origin.y, frame.size.width, frame.size.height);
}

std::string View::description() const
{
    auto b = util::indent_string_builder();

    b.appendln("<{} {}{}>", name(), attributes(), children.empty() ? "/" : "");
    b.indent([&]() {
        for (auto child : children) {
            b.appendln("{}", child->description());
        }
    });

    if (!children.empty()) {
        b.appendln("</{}>", name());
    }

    return b.str();
}
