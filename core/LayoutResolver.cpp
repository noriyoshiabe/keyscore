#include "LayoutResolver.h"
#include "ViewInflater.h"

void LayoutResolver::layout()
{
    auto plan = Plan::build(*vc->document);
    std::println(stderr, "{}", plan);

    ViewInflater{vc, rootView}.inflate(plan);

    rootView->measure();

    std::println(stderr, "{}", rootView->description());
}

