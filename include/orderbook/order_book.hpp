#pragma once
#include <cstdint>
namespace ob {
enum class Side : uint8_t { Buy, Sell };
struct Order {
    uint64_t id;
    int64_t  price;   // σε ticks, ποτέ double
    uint32_t qty;
    Side     side;
};
int version();
}
