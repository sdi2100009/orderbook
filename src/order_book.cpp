#include <iostream>

#include "orderbook/order_book.hpp"

// Everything is found inside namespace ob 
namespace ob { 

int version() { return 1; } 

void OrderBook::add(const Order& o){
    if (o.side == Side::Buy){
        bids[o.price].emplace_back(o.id, o.qty);
    }


}

void OrderBook::printBids() const{
        std::cout << "--- BIDS ---\n";
        for (const auto& [price, orderList] : bids) {
            std::cout << "Price " << price << ": ";
            for (const auto& order : orderList) {
                std::cout << "[ID:" << order.id << ", Qty:" << order.qty << "] ";
            }
            std::cout << '\n';
        }
}

}

int main(){
    ob::OrderBook book;
    book.add({3, 100, 7, ob::Side::Buy});
    book.add({2, 102, 5, ob::Side::Buy});
    book.add({1, 10220102, 10, ob::Side::Buy});
    book.add({0231, 10220102, 10, ob::Side::Buy});


    book.printBids();

    return 0;
}