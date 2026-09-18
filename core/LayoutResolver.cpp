#include "LayoutResolver.h"
#include "LayoutInflater.h"

void LayoutResolver::layout()
{
    auto plan = LayoutPlan::build(*ctx->document);
    std::println(stderr, "{}", plan);

    auto layout = LayoutInflater{ctx}.inflate(plan);
    std::println(stderr, "{}", layout->description());
}
