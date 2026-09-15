#include "View.h"
#include "Util.h"

void View::draw(DrawContext &dc)
{
}

std::string View::name() const
{
    return "View";
}

std::string View::attributes() const
{
    return std::format("rect=\"{},{},{},{}\"", rect.origin.x, rect.origin.y, rect.size.width, rect.size.height);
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
