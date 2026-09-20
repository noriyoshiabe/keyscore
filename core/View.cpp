#include "View.h"
#include "Util.h"

void View::draw(DrawContext &dc)
{
    for (auto child : children) {
# if 1
        dc.save();
        dc.setStrokeWidth(0.1);
        dc.setStrokeColor(Color::red());
        dc.strokeRect(child->frame);
        dc.restore();
#endif

        dc.save();
        dc.translate(child->frame.origin.x, child->frame.origin.y);

        child->draw(dc);

        dc.restore();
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
