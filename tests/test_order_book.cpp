#include <gtest/gtest.h>
#include "orderbook/order_book.hpp"
TEST(Setup, Works) { EXPECT_EQ(ob::version(), 1); }
