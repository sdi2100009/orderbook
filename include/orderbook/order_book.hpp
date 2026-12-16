#pragma once
#include <cstdint>
#include <functional>   // std::greater
#include <list>
#include <map>
#include <optional>
#include <unordered_map>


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


using BidBook = std::map<int64_t, std::list<RestingOrder>, std::greater<int64_t>>;
using AskBook = std::map<int64_t, std::list<RestingOrder>, std::less<int64_t>>;

// Side, iterator_map, iterator_list
struct Locator{
    Side side;
    BidBook::iterator bid_it;    
    AskBook::iterator ask_it;    
    std::list<RestingOrder>::iterator list_it;
};


enum class OpResult : std::uint8_t {
    Ok,
    UnknownId,
    DuplicateId,
    InvalidQty,
    InvalidPrice,
};

// Bids : ordered map (red black tree) of prices. Every price -> contains a list of   RestingOrders = (id,qty)
// Asks : ordered map (red black tree) of prices. Every price -> contains a list of   RestingOrders = (id,qty)
// HashMap: unorderd map (hashmap) of [id -> {bid_it,ask_it,list_it}]
class OrderBook{
    BidBook bids;
    AskBook asks;
    std::unordered_map<uint64_t, Locator> index;

public:
    [[nodiscard]] OpResult add(const Order& o);
    [[nodiscard]] OpResult cancel(uint64_t id);
    [[nodiscard]] OpResult reduce(uint64_t id, uint32_t qty);
    [[nodiscard]] OpResult replace(uint64_t old_id, uint64_t new_id, uint32_t price, uint32_t qty);
    void printBids() const;
    void printAsks() const;
    std::optional<int64_t> best_bid() const;
    std::optional<int64_t> best_ask() const;
    uint64_t level_qty(Side side, int64_t price) const;
    std::optional<uint64_t> front_id(Side side, int64_t price) const;
};

}
