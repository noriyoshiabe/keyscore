#include "LayoutResolver.h"
#include "LayoutInflater.h"
#include "LayoutAligner.h"

std::shared_ptr<Layout> LayoutResolver::layout()
{
    auto plan = LayoutPlan::build(*ctx->document);
    std::println(stderr, "{}", plan);

    auto layout = LayoutInflater(ctx).inflate(plan);

    LayoutAligner(ctx).process(*layout);

    std::println(stderr, "{}", layout->description());

    return layout;
}
