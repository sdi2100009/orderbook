#pragma once
#include <cstdint>
#include <functional>   // std::greater
#include <list>
#include <map>
#include <optional>

namespace ob {

// Memory: 1 byte
enum class Side : uint8_t { Buy, Sell };

// Memory: 24 bytes  
struct Order {
    uint64_t id;      
    int64_t  price;   // σε ticks, ποτέ double
    
    uint32_t qty;     // μεγεθος , ποσες μετοχες
    
    Side     side;    // bid or ask.
};
int version();


// Memory: 16 bytes 
struct RestingOrder{
    uint64_t id;
    uint32_t qty;
};



// Bids : ordered hashmap of prices. Every price -> contains a list of   RestingOrders = (id,qty)
// Asks : ordered hashmap of prices. Every price -> contains a list of   RestingOrders = (id,qty)
class OrderBook{
    std::map <int64_t,  std::list<RestingOrder>,  std::greater<int64_t> > bids;
    std::map <int64_t,  std::list<RestingOrder>,  std::less<int64_t> > asks;
public:
    void add(const Order& o);
    void printBids() const;
    void printAsks() const;
    std::optional<int64_t> best_bid() const;
    std::optional<int64_t> best_ask() const;
    uint64_t level_qty(Side side, int64_t price) const;
    std::optional<uint64_t> front_id(Side side, int64_t price) const;
};

}
