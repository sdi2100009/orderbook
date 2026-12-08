#include <cassert>
#include <iostream>
#include "orderbook/order_book.hpp"

using ob::OrderBook;
using ob::Side;

int main() {
    // ---------- Άδειο βιβλίο ----------
    {
        OrderBook book;
        assert(!book.best_bid());
        assert(!book.best_ask());
    }

    // ================= ΕΙΣΕΡΧΟΜΕΝΟ BUY =================

    // B1. Δεν διασταυρώνεται: buy 104 < ask 105
    {
        OrderBook book;
        book.add({1, 105, 10, Side::Sell});
        book.add({2, 104, 10, Side::Buy});
        assert(book.best_bid() == 104);
        assert(book.best_ask() == 105);
        assert(book.level_qty(Side::Buy, 104) == 10);
        assert(book.level_qty(Side::Sell, 105) == 10);
    }

    // B2. Full fill: ίδια ποσότητα, ίδια τιμή -> άδειο βιβλίο
    {
        OrderBook book;
        book.add({1, 105, 10, Side::Sell});
        book.add({2, 105, 10, Side::Buy});
        assert(!book.best_bid());
        assert(!book.best_ask());
    }

    // B3. Partial: μένει ask
    {
        OrderBook book;
        book.add({1, 105, 10, Side::Sell});
        book.add({2, 105, 4, Side::Buy});
        assert(!book.best_bid());
        assert(book.best_ask() == 105);
        assert(book.level_qty(Side::Sell, 105) == 6);
    }

    // B4. Partial: μένει bid
    {
        OrderBook book;
        book.add({1, 105, 4, Side::Sell});
        book.add({2, 105, 10, Side::Buy});
        assert(!book.best_ask());
        assert(book.best_bid() == 105);
        assert(book.level_qty(Side::Buy, 105) == 6);
    }

    // B5. Sweep δύο levels
    {
        OrderBook book;
        book.add({1, 105, 5, Side::Sell});
        book.add({2, 106, 5, Side::Sell});
        book.add({3, 106, 8, Side::Buy});        // 5 @105 + 3 @106
        assert(!book.best_bid());
        assert(book.best_ask() == 106);
        assert(book.level_qty(Side::Sell, 105) == 0);
        assert(book.level_qty(Side::Sell, 106) == 2);
    }

    // B6. Sweep που σταματάει στο όριο τιμής
    {
        OrderBook book;
        book.add({1, 105, 5, Side::Sell});
        book.add({2, 107, 5, Side::Sell});
        book.add({3, 106, 8, Side::Buy});        // 5 @105, μετά 107 > 106 -> stop
        assert(book.best_bid() == 106);
        assert(book.level_qty(Side::Buy, 106) == 3);
        assert(book.best_ask() == 107);
        assert(book.level_qty(Side::Sell, 107) == 5);
    }

    // B7. FIFO: στην ίδια τιμή εκτελείται πρώτα η παλαιότερη
    {
        OrderBook book;
        book.add({1, 105, 5, Side::Sell});
        book.add({2, 105, 5, Side::Sell});
        book.add({3, 105, 5, Side::Buy});
        assert(book.front_id(Side::Sell, 105) == 2u);
        assert(book.level_qty(Side::Sell, 105) == 5);
    }

    // B8. FIFO με partial: η πρώτη μένει μισή, η δεύτερη ανέγγιχτη
    {
        OrderBook book;
        book.add({1, 105, 5, Side::Sell});
        book.add({2, 105, 5, Side::Sell});
        book.add({3, 105, 3, Side::Buy});
        assert(book.front_id(Side::Sell, 105) == 1u);
        assert(book.level_qty(Side::Sell, 105) == 7);
    }

    // ================= ΕΙΣΕΡΧΟΜΕΝΟ SELL =================

    // S1. Δεν διασταυρώνεται: sell 106 > bid 105
    {
        OrderBook book;
        book.add({1, 105, 10, Side::Buy});
        book.add({2, 106, 10, Side::Sell});
        assert(book.best_bid() == 105);
        assert(book.best_ask() == 106);
    }

    // S2. Full fill
    {
        OrderBook book;
        book.add({1, 105, 10, Side::Buy});
        book.add({2, 105, 10, Side::Sell});
        assert(!book.best_bid());
        assert(!book.best_ask());
    }

    // S3. Partial: μένει bid
    {
        OrderBook book;
        book.add({1, 105, 10, Side::Buy});
        book.add({2, 105, 4, Side::Sell});
        assert(!book.best_ask());
        assert(book.best_bid() == 105);
        assert(book.level_qty(Side::Buy, 105) == 6);
    }

    // S4. Partial: μένει ask
    {
        OrderBook book;
        book.add({1, 105, 4, Side::Buy});
        book.add({2, 105, 10, Side::Sell});
        assert(!book.best_bid());
        assert(book.best_ask() == 105);
        assert(book.level_qty(Side::Sell, 105) == 6);
    }

    // S5. Sweep: πρώτα ο ακριβότερος αγοραστής (106), μετά ο 105
    {
        OrderBook book;
        book.add({1, 106, 5, Side::Buy});
        book.add({2, 105, 5, Side::Buy});
        book.add({3, 105, 8, Side::Sell});       // 5 @106 + 3 @105
        assert(!book.best_ask());
        assert(book.best_bid() == 105);
        assert(book.level_qty(Side::Buy, 106) == 0);
        assert(book.level_qty(Side::Buy, 105) == 2);
    }

    // S6. Sweep που σταματάει στο όριο τιμής
    {
        OrderBook book;
        book.add({1, 107, 5, Side::Buy});
        book.add({2, 105, 5, Side::Buy});
        book.add({3, 106, 8, Side::Sell});       // 5 @107, μετά 105 < 106 -> stop
        assert(book.best_ask() == 106);
        assert(book.level_qty(Side::Sell, 106) == 3);
        assert(book.best_bid() == 105);
        assert(book.level_qty(Side::Buy, 105) == 5);
    }

    // S7. FIFO στα bids
    {
        OrderBook book;
        book.add({1, 105, 5, Side::Buy});
        book.add({2, 105, 5, Side::Buy});
        book.add({3, 105, 5, Side::Sell});
        assert(book.front_id(Side::Buy, 105) == 2u);
        assert(book.level_qty(Side::Buy, 105) == 5);
    }

    // ---------- Ποτέ crossed ----------
    {
        OrderBook book;
        book.add({1, 101, 7, Side::Buy});
        book.add({2, 100, 7, Side::Buy});
        book.add({3, 101, 10, Side::Sell});      // τρώει το bid 101, μένει ask 3 @101
        book.add({4, 102, 7, Side::Sell});
        assert(book.best_bid() == 100);
        assert(book.best_ask() == 101);
        assert(*book.best_bid() < *book.best_ask());
    }

    std::cout << "ALL TESTS PASSED\n";
    return 0;
}