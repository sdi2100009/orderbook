#include <iostream>
#include <cassert>
#include "orderbook/order_book.hpp"
#include <optional>


// Everything is found inside namespace ob 
namespace ob { 

int version() { return 1; } 

OpResult OrderBook::add(const Order& o){    
    if (o.qty == 0) [[unlikely]]{ return OpResult::InvalidQty; }
    if (o.price <= 0) [[unlikely]]{ return OpResult::InvalidPrice; }
    if (index.contains(o.id)) [[unlikely]] {return OpResult::DuplicateId;}

    switch(o.side){
        case Side::Buy : {
            if (asks.empty()){                
                auto bids_pair = bids.try_emplace(o.price);              // bids_pair = <iterator, bool>
                auto bid_it = bids_pair.first;                // bid_it = iterators στο node(o.price)

                bid_it->second.emplace_back(o.id, o.qty);               // add to RestingOrderList at the end
                auto end_it = bid_it->second.end();
                auto list_it = std::prev(end_it);             // list_it 
                auto ask_it = AskBook::iterator{};            // ask_it = ask_it_null  

                Locator loc;
                loc.side = Side::Buy;
                loc.list_it = list_it; 
                loc.bid_it = bid_it; 
                loc.ask_it = ask_it; 

                index[o.id] = loc;
                return OpResult::Ok; 
            }


            uint32_t remaining_buy_qty = o.qty; 
            while(!asks.empty() && remaining_buy_qty > 0){
                auto first_ask = asks.begin();
                int64_t ask_price = first_ask->first;
                if (ask_price > o.price){
                    auto pair = bids.try_emplace(o.price);                  //  pair =  <iterator, bool>  
                    auto bid_it =  pair.first;                          // bid_it 
                    bid_it->second.emplace_back(o.id, remaining_buy_qty);
                    
                    auto ask_it = AskBook::iterator{};                  // ask_it 

                    auto end_it = bid_it->second.end(); 
                    auto list_it = std::prev(end_it);            // list_it
                    
                    Locator loc;
                    loc.ask_it = ask_it;
                    loc.bid_it = bid_it;
                    loc.side = Side::Buy;
                    loc.list_it = list_it;
                    index[o.id] = loc;

                    return OpResult::Ok;
                }
                
                std::list<RestingOrder>& RestingOrderList = first_ask->second; 
                for (auto ask = RestingOrderList.begin() ; ask != RestingOrderList.end() && remaining_buy_qty > 0 ;){
                    uint32_t fill = std::min(remaining_buy_qty,ask->qty);
                    ask->qty -= fill;
                    remaining_buy_qty -= fill;
                    
                    if (ask->qty == 0){
                        uint64_t id = ask->id;
                        //std::cout << "ID : " << id << "\n";
                        index.erase(id);
                        ask = RestingOrderList.erase(ask);
                    }
                    else
                        ask++; 
                }            
                if (RestingOrderList.empty()){
                    asks.erase(first_ask);
                }
            }


            if (remaining_buy_qty > 0){                
            
                auto pair = bids.try_emplace(o.price);
               
                auto bid_it = pair.first;
                bid_it->second.emplace_back(o.id,remaining_buy_qty);
                
                auto ask_it = AskBook::iterator{};

                auto end_it = bid_it->second.end();
                auto list_it = std::prev(end_it);

                Locator loc;
                loc.ask_it = ask_it;
                loc.bid_it = bid_it;
                loc.side = Side::Buy;
                loc.list_it = list_it;
                index[o.id] = loc;
            }
            
            break;
        }

        case Side::Sell : {
            uint32_t remaining_sell_qty = o.qty;
            while(!bids.empty() && remaining_sell_qty > 0 ){
                auto best_bid_it = bids.begin();
                if (o.price > best_bid_it->first){
                    auto ask_pair = asks.try_emplace(o.price);     // ask_pair = [iterator, bool]
                    auto ask_it = ask_pair.first;
                    ask_it->second.emplace_back(o.id,remaining_sell_qty);   // ask_it 
                 
                    auto bid_it = BidBook::iterator{};                      // bid_it 

                    auto end_it = ask_it->second.end();
                    auto list_it = std::prev(end_it);                       // list_it

                    Locator loc;
                    loc.ask_it = ask_it;
                    loc.bid_it = bid_it;
                    loc.list_it = list_it;
                    loc.side = Side::Sell;

                    index[o.id] = loc;

                    return OpResult::Ok;
                    
                }

                std::list<RestingOrder>& RestingOrderList = best_bid_it->second;
                for (auto bid = RestingOrderList.begin() ; bid != RestingOrderList.end() && remaining_sell_qty > 0 ;){
                    uint32_t fill = std::min(remaining_sell_qty, bid->qty);
                    remaining_sell_qty -= fill;
                    bid->qty -= fill;

                    if (bid->qty == 0){
                        
                        uint64_t id = bid->id;
                        //std::cout << "ID : " << id << "\n"; 
                        index.erase(id);
                        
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
                auto ask_pair = asks.try_emplace(o.price);
               
                auto ask_it = ask_pair.first;
                ask_it->second.emplace_back(o.id,remaining_sell_qty);
                
                auto bid_it = BidBook::iterator{};
                auto end_it = ask_it->second.end();
                auto list_it = std::prev(end_it);

                Locator loc;
                loc.ask_it = ask_it;
                loc.bid_it = bid_it;
                loc.side = Side::Sell;
                loc.list_it = list_it;
                index[o.id] = loc;
            }
            break;
        }
    }
    return OpResult::Ok;
}

OpResult OrderBook::cancel(uint64_t id){
    auto it = index.find(id);
    if (it == index.end()) return OpResult::UnknownId;

    auto& loc = it->second;

    switch (loc.side){
        case Side::Buy: {
            auto bid_it = loc.bid_it;
            auto& list = bid_it->second;      
            list.erase(loc.list_it);

            if (list.empty())
                bids.erase(bid_it);    
            break;    
        }

        case Side::Sell: {
            auto ask_it = loc.ask_it;
            auto& list = ask_it->second;      
            list.erase(loc.list_it);

            if (list.empty())
                asks.erase(ask_it);
            break;
        }
    }

    index.erase(it);

    return OpResult::Ok;
}

OpResult OrderBook::reduce(uint64_t id, uint32_t qty){
    // find id in index -> go to loc.list_it = [id,qty] and list_it.qty -= qty;
    auto it = index.find(id);

    // Edge Cases
    if(qty <= 0) [[unlikely]] {return OpResult::InvalidQty;}
    if(it == index.end()) [[unlikely]] {return OpResult::UnknownId;}
    
    auto& loc = it->second;
    auto& list_it = loc.list_it;


    if(qty > list_it->qty) [[unlikely]] {return OpResult::InvalidQty;}
    if(qty == list_it->qty) [[unlikely]] {  
        switch (loc.side){
            case Side::Buy: {
                auto& Rlist = (loc.bid_it)->second;
                Rlist.erase(list_it);
                if (Rlist.empty())
                    bids.erase(loc.bid_it);
                break;
            }
            case Side::Sell: {
                auto& Rlist = (loc.ask_it)->second;
                Rlist.erase(list_it); 
                if (Rlist.empty())
                    asks.erase(loc.ask_it);
                break;
            }
        }

        index.erase(it);
        return OpResult::Ok;
    }

    // if qty < list_it->qty 
    list_it->qty -= qty;
    return OpResult::Ok;
}

OpResult OrderBook::replace(uint64_t old_id, uint64_t new_id, int64_t price, uint32_t qty){
    // find id in index -> go to loc.list_it = [id,qty] => Rlist.erase(list_it) + construct order with new_id, price,qty => add(order);
    auto it = index.find(old_id);

    // Edge Cases
    if(qty == 0) [[unlikely]] {return OpResult::InvalidQty;}
    if(it == index.end()) [[unlikely]] {return OpResult::UnknownId;}
    if(index.contains(new_id)) [[unlikely]] {return OpResult::DuplicateId;}
    if(price == 0) [[unlikely]] {return OpResult::InvalidPrice;}

    auto& loc = it->second;
    auto& list_it = loc.list_it;

    switch (loc.side){
        case Side::Buy: {
            // Erase Old Order from list, bids (if needed)
            auto& Rlist = (loc.bid_it)->second; //
            Rlist.erase(list_it);
            if (Rlist.empty())
                bids.erase(loc.bid_it);  //
            
            // Construct New Order
            Order o; 
            o.id = new_id;
            o.price = price;
            o.qty  = qty;
            o.side = Side::Buy;
            
            // We erase old_id from the INDEX_HASH_MAP, before we add a new node. If we did the reverse, then in case of rehashing it would not be the correct iterator for the node with the old_id.
            index.erase(it);

            // Add New Order 
            add(o);
            break;
        }
        case Side::Sell: {
            // Erase Old Order from list, asks (if needed)
            auto& Rlist = (loc.ask_it)->second; //
            Rlist.erase(list_it);
            if (Rlist.empty())
                asks.erase(loc.ask_it);  //
            
            // Construct New Order
            Order o; 
            o.id = new_id;
            o.price = price;
            o.qty  = qty;
            o.side = Side::Sell;
            
            // We erase old_id from the INDEX_HASH_MAP, before we add a new node. If we did the reverse, then in case of rehashing it would not be the correct iterator for the node with the old_id.
            index.erase(it);

            // Add New Order 
            add(o);
            break;  
        }
    }

    return OpResult::Ok;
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
