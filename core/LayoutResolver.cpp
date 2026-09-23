#include "LayoutResolver.h"

#include "Layout.h"
#include "LayoutAligner.h"
#include "LayoutDimensioner.h"
#include "LayoutInflater.h"
#include "LayoutPlan.h"
#include "Util.h"

#include <memory>

std::shared_ptr<Layout> LayoutResolver::layout()
{
    auto plan = LayoutPlan::build(*ctx->document);
    util::debugln("{}", plan);

    auto layout = LayoutInflater(ctx).inflate(plan);

    LayoutAligner(ctx).process(*layout);
    LayoutDimensioner(ctx).process(*layout);

    util::debugln("{}", layout->description());

    return layout;
}
