#include "LayoutResolver.h"

#include "Layout.h"
#include "LayoutAligner.h"
#include "LayoutDimensioner.h"
#include "LayoutInflater.h"
#include "LayoutPlan.h"

#include <cstdio>
#include <memory>
#include <print>

std::shared_ptr<Layout> LayoutResolver::layout()
{
    auto plan = LayoutPlan::build(*ctx->document);
    std::println(stderr, "{}", plan);

    auto layout = LayoutInflater(ctx).inflate(plan);

    LayoutAligner(ctx).process(*layout);
    LayoutDimensioner(ctx).process(*layout);

    std::println(stderr, "{}", layout->description());

    return layout;
}
