#include <iostream>
#include <cassert>
#include "orderbook/order_book.hpp"
#include <optional>

// Everything is found inside namespace ob 
namespace ob { 

int version() { return 1; } 

void OrderBook::add(const Order& o){
    switch(o.side){
        case Side::Buy : {
            if (asks.empty()){
                bids[o.price].emplace_back(o.id, o.qty);
                return; 
            }


            uint32_t remaining_buy_qty = o.qty; 
            while(!asks.empty() && remaining_buy_qty > 0){
                auto first_ask = asks.begin();
                int64_t ask_price = first_ask->first;
                if (ask_price > o.price){
                    bids[o.price].emplace_back(o.id, remaining_buy_qty);
                    return;
                }
                
                std::list<RestingOrder>& RestingOrderList = first_ask->second; 
                for (auto ask = RestingOrderList.begin() ; ask != RestingOrderList.end() && remaining_buy_qty > 0 ;){
                    uint32_t fill = std::min(remaining_buy_qty,(*ask).qty);
                    (*ask).qty -= fill;
                    remaining_buy_qty -= fill;
                    
                    if ((*ask).qty == 0){
                        ask = RestingOrderList.erase(ask);
                    }
                    else
                        ask++; 
                }            
                if (RestingOrderList.empty())
                    asks.erase(first_ask);
            }

            if (remaining_buy_qty > 0)
                bids[o.price].emplace_back(o.id,remaining_buy_qty);
            break;
        }

        case Side::Sell : {
            uint32_t remaining_sell_qty = o.qty;
            while(!bids.empty() && remaining_sell_qty > 0 ){
                auto best_bid_it = bids.begin();
                if (o.price > best_bid_it->first){
                    asks[o.price].emplace_back(o.id,remaining_sell_qty);
                    return;
                }

                std::list<RestingOrder>& RestingOrderList = best_bid_it->second;
                for (auto bid = RestingOrderList.begin() ; bid != RestingOrderList.end() && remaining_sell_qty > 0 ;){
                    uint32_t fill = std::min(remaining_sell_qty, bid->qty);
                    remaining_sell_qty -= fill;
                    bid->qty -= fill;

                    if (bid->qty == 0){
                        bid = RestingOrderList.erase(bid);
                    }
                    else 
                        bid++;
                }
                if (RestingOrderList.empty()){
                    bids.erase(best_bid_it);
                }
            } 
            if (remaining_sell_qty > 0){
                asks[o.price].emplace_back(o.id, remaining_sell_qty);
            }
            break;
        }
    }
}

void OrderBook::printBids() const{
        std::cout << "\n--- BIDS ---\n";
        for (const auto& [price, orderList] : bids) {
            std::cout << "Price " << price << ": ";
            for (const auto& order : orderList) {
                std::cout << "[ID:" << order.id << ", Qty:" << order.qty << "] ";
            }
            std::cout << '\n';
        }
}

void OrderBook::printAsks() const{ 
    std::cout << "\n--- ASKS ---" << "\n";
    for (const auto& [price, RestingOrderList] : asks){
        std::cout << "Price " << price << ":";
        for (const auto& o : RestingOrderList){
            std::cout << "[ID: " << o.id << ", Qty: " <<  o.qty << "] ";
        }
        std::cout << "\n";
    } 
    std::cout << "\n";
}

std::optional<int64_t> OrderBook::best_bid() const{
    // bids = [price, list]

    if (bids.empty())
        return std::nullopt;

    // it = [price,list]
    auto& Pair_price_list = *(bids.begin());
    return Pair_price_list.first;
}

std::optional<int64_t> OrderBook::best_ask() const{
    // asks =  [price, list]
    if ( asks.empty() )
        return std::nullopt;
    auto& Pair_price_list = *(asks.begin()); 
    return Pair_price_list.first;
}


uint64_t OrderBook::level_qty(Side side, int64_t price) const {
    const std::list<RestingOrder>* level = nullptr;
    if (side == Side::Buy) {
        auto it = bids.find(price);
        if (it != bids.end()) level = &it->second;
    } else {
        auto it = asks.find(price);
        if (it != asks.end()) level = &it->second;
    }
    if (!level) return 0;
    uint64_t total = 0;
    for (const auto& ro : *level) total += ro.qty;
    return total;
}

std::optional<uint64_t> OrderBook::front_id(Side side, int64_t price) const {
    if (side == Side::Buy) {
        auto it = bids.find(price);
        if (it == bids.end() || it->second.empty()) return std::nullopt;
        return it->second.front().id;
    }
    auto it = asks.find(price);
    if (it == asks.end() || it->second.empty()) return std::nullopt;
    return it->second.front().id;
}


}
