#include "core/Util.h"

#include <gtest/gtest.h>

#include <vector>

using util::debug_category;

TEST(UtilTest, ParseDebugCategories)
{
    EXPECT_EQ(util::parse_debug_categories(""), std::vector<debug_category>{});
    EXPECT_EQ(util::parse_debug_categories("input,edit"), (std::vector{debug_category::input, debug_category::edit}));
    EXPECT_EQ(util::parse_debug_categories("layout,unknown"), std::vector{debug_category::layout});
    EXPECT_EQ(util::parse_debug_categories("all"), (std::vector{debug_category::input, debug_category::edit, debug_category::layout, debug_category::mnx}));
}
