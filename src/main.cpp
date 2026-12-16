#include <cassert>
#include <iostream>
#include "orderbook/order_book.hpp"

using ob::OrderBook;
using ob::Side;
using ob::OpResult;   // προσάρμοσε αν το enum είναι αλλού (π.χ. OrderBook::OpResult)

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

    // ================= CANCEL =================
    // Σημ.: το cancel ΔΕΝ μπαίνει μέσα στο assert(). Με -DNDEBUG (Release)
    // το assert σβήνεται ολόκληρο, άρα θα χανόταν και η κλήση.

    // C1. Cancel της μόνης εντολής -> το level εξαφανίζεται
    {
        OrderBook book;
        book.add({1, 105, 10, Side::Buy});
        auto r = book.cancel(1);
        assert(r == OpResult::Ok);
        assert(!book.best_bid());
        assert(book.level_qty(Side::Buy, 105) == 0);
    }

    // C2. Cancel του best level -> το best πάει στο επόμενο
    {
        OrderBook book;
        book.add({1, 105, 10, Side::Buy});
        book.add({2, 104, 10, Side::Buy});
        auto r = book.cancel(1);
        assert(r == OpResult::Ok);
        assert(book.best_bid() == 104);
    }

    // C3. Cancel της πρώτης στη σειρά -> η επόμενη γίνεται front
    {
        OrderBook book;
        book.add({1, 105, 5, Side::Sell});
        book.add({2, 105, 7, Side::Sell});
        auto r = book.cancel(1);
        assert(r == OpResult::Ok);
        assert(book.best_ask() == 105);
        assert(book.front_id(Side::Sell, 105) == 2u);
        assert(book.level_qty(Side::Sell, 105) == 7);
    }

    // C4. Cancel από τη μέση -> η FIFO των υπολοίπων μένει ίδια
    {
        OrderBook book;
        book.add({1, 105, 5, Side::Sell});
        book.add({2, 105, 5, Side::Sell});
        book.add({3, 105, 5, Side::Sell});
        auto r = book.cancel(2);
        assert(r == OpResult::Ok);
        assert(book.level_qty(Side::Sell, 105) == 10);
        assert(book.front_id(Side::Sell, 105) == 1u);
        book.add({4, 105, 5, Side::Buy});        // τρώει την 1
        assert(book.front_id(Side::Sell, 105) == 3u);   // η 3, όχι η 2
    }

    // C5. Cancel ask δεν αγγίζει τα bids (το copy-paste bug)
    {
        OrderBook book;
        book.add({1, 99, 10, Side::Buy});
        book.add({2, 101, 10, Side::Sell});
        auto r = book.cancel(2);
        assert(r == OpResult::Ok);
        assert(!book.best_ask());
        assert(book.best_bid() == 99);
        assert(book.level_qty(Side::Buy, 99) == 10);
    }

    // C6. Άγνωστο id -> UnknownId, το βιβλίο δεν αλλάζει
    {
        OrderBook book;
        book.add({1, 105, 10, Side::Buy});
        auto r = book.cancel(42);
        assert(r == OpResult::UnknownId);
        assert(book.best_bid() == 105);
        assert(book.level_qty(Side::Buy, 105) == 10);
    }

    // C7. Διπλό cancel -> το δεύτερο είναι UnknownId (index καθαρίστηκε)
    {
        OrderBook book;
        book.add({1, 105, 10, Side::Buy});
        auto r1 = book.cancel(1);
        auto r2 = book.cancel(1);
        assert(r1 == OpResult::Ok);
        assert(r2 == OpResult::UnknownId);
        assert(!book.best_bid());
    }

    // C8. Cancel resting εντολής που ΓΕΜΙΣΕ από matching -> UnknownId
    //     (ελέγχει ότι το matching σβήνει από το index)
    {
        OrderBook book;
        book.add({1, 105, 10, Side::Sell});
        book.add({2, 105, 10, Side::Buy});       // full fill, η 1 φεύγει
        auto r = book.cancel(1);
        assert(r == OpResult::UnknownId);
        assert(!book.best_ask());
        assert(!book.best_bid());
    }

    // C9. Cancel εισερχόμενης που γέμισε ολόκληρη -> δεν μπήκε ποτέ στο index
    {
        OrderBook book;
        book.add({1, 105, 10, Side::Sell});
        book.add({2, 105, 4, Side::Buy});        // η 2 γεμίζει ολόκληρη
        auto r = book.cancel(2);
        assert(r == OpResult::UnknownId);
        assert(book.level_qty(Side::Sell, 105) == 6);
    }

    // C10. Cancel resting εντολής που γέμισε ΜΕΡΙΚΩΣ -> Ok, φεύγει το υπόλοιπο
    {
        OrderBook book;
        book.add({1, 105, 10, Side::Sell});
        book.add({2, 105, 4, Side::Buy});        // μένουν 6 στην 1
        auto r = book.cancel(1);
        assert(r == OpResult::Ok);
        assert(!book.best_ask());
    }

    // C11. Cancel εισερχόμενης που γέμισε μερικώς και ΕΜΕΙΝΕ στο βιβλίο
    {
        OrderBook book;
        book.add({1, 105, 4, Side::Sell});
        book.add({2, 105, 10, Side::Buy});       // μένουν 6 bid @105
        auto r = book.cancel(2);
        assert(r == OpResult::Ok);
        assert(!book.best_bid());
        assert(!book.best_ask());
    }

    // C12. Μετά από cancel, το βιβλίο κάνει κανονικά matching
    {
        OrderBook book;
        book.add({1, 105, 5, Side::Sell});
        book.add({2, 106, 5, Side::Sell});
        auto r = book.cancel(1);
        assert(r == OpResult::Ok);
        book.add({3, 106, 5, Side::Buy});        // πρέπει να χτυπήσει την 2 @106
        assert(!book.best_ask());
        assert(!book.best_bid());
    }

    // ================= REDUCE =================

    // R1. Μερικό reduce: μειώνεται η ποσότητα, η θέση μένει ίδια
    {
        OrderBook book;
        book.add({1, 105, 10, Side::Sell});
        book.add({2, 105, 5, Side::Sell});
        auto r = book.reduce(1, 4);
        assert(r == OpResult::Ok);
        assert(book.level_qty(Side::Sell, 105) == 11);
        assert(book.front_id(Side::Sell, 105) == 1u);
    }

    // R2. Η μειωμένη εντολή εκτελείται ΠΡΩΤΗ (κράτησε την προτεραιότητα)
    {
        OrderBook book;
        book.add({1, 105, 10, Side::Sell});
        book.add({2, 105, 5, Side::Sell});
        auto r = book.reduce(1, 4);              // η 1 μένει με 6
        assert(r == OpResult::Ok);
        book.add({3, 105, 7, Side::Buy});        // 6 από την 1, 1 από τη 2
        assert(book.front_id(Side::Sell, 105) == 2u);
        assert(book.level_qty(Side::Sell, 105) == 4);
    }

    // R3. Reduce ακριβώς στο μέγεθος -> φεύγει η εντολή και το level
    {
        OrderBook book;
        book.add({1, 105, 10, Side::Buy});
        auto r = book.reduce(1, 10);
        assert(r == OpResult::Ok);
        assert(!book.best_bid());
        auto r2 = book.cancel(1);
        assert(r2 == OpResult::UnknownId);       // βγήκε και από το index
    }

    // R4. Το ίδιο για Sell (πιάνει τα bugs του switch / fallthrough)
    {
        OrderBook book;
        book.add({1, 99, 10, Side::Buy});
        book.add({2, 101, 10, Side::Sell});
        auto r = book.reduce(2, 10);
        assert(r == OpResult::Ok);
        assert(!book.best_ask());
        assert(book.best_bid() == 99);
        assert(book.level_qty(Side::Buy, 99) == 10);
    }

    // R5. Reduce μεγαλύτερο από την ποσότητα -> InvalidQty, τίποτα δεν αλλάζει
    {
        OrderBook book;
        book.add({1, 105, 10, Side::Buy});
        auto r = book.reduce(1, 15);
        assert(r == OpResult::InvalidQty);
        assert(book.level_qty(Side::Buy, 105) == 10);   // όχι 4294967291
    }

    // R6. qty == 0 -> InvalidQty
    {
        OrderBook book;
        book.add({1, 105, 10, Side::Buy});
        auto r = book.reduce(1, 0);
        assert(r == OpResult::InvalidQty);
        assert(book.level_qty(Side::Buy, 105) == 10);
    }

    // R7. Άγνωστο id -> UnknownId
    {
        OrderBook book;
        book.add({1, 105, 10, Side::Buy});
        auto r = book.reduce(42, 3);
        assert(r == OpResult::UnknownId);
        assert(book.level_qty(Side::Buy, 105) == 10);
    }

    // R8. Reduce και μετά cancel της ίδιας -> Ok, το level φεύγει
    {
        OrderBook book;
        book.add({1, 105, 10, Side::Sell});
        auto r1 = book.reduce(1, 3);
        auto r2 = book.cancel(1);
        assert(r1 == OpResult::Ok);
        assert(r2 == OpResult::Ok);
        assert(!book.best_ask());
    }

    // ================= REPLACE =================
    // replace(old_id, new_id, price, qty) = cancel + νέα εντολή, ίδιο side.
    // Χάνει ΠΑΝΤΑ την προτεραιότητα, ακόμα και με ίδια τιμή και μικρότερο qty.

    // RP1. Ίδια τιμή, μικρότερο qty -> πάει στο τέλος
    {
        OrderBook book;
        book.add({1, 105, 10, Side::Sell});
        book.add({2, 105, 5, Side::Sell});
        auto r = book.replace(1, 3, 105, 4);
        assert(r == OpResult::Ok);
        assert(book.front_id(Side::Sell, 105) == 2u);
        assert(book.level_qty(Side::Sell, 105) == 9);
    }

    // RP2. Ίδια τιμή, ίδιο qty -> πάλι στο τέλος
    {
        OrderBook book;
        book.add({1, 105, 10, Side::Buy});
        book.add({2, 105, 5, Side::Buy});
        auto r = book.replace(1, 3, 105, 10);
        assert(r == OpResult::Ok);
        assert(book.front_id(Side::Buy, 105) == 2u);
        assert(book.level_qty(Side::Buy, 105) == 15);
    }

    // RP3. Από τη μέση, μεγαλύτερο qty -> η σειρά γίνεται 1, 3, 4
    {
        OrderBook book;
        book.add({1, 105, 5, Side::Sell});
        book.add({2, 105, 5, Side::Sell});
        book.add({3, 105, 5, Side::Sell});
        auto r = book.replace(2, 4, 105, 8);
        assert(r == OpResult::Ok);
        assert(book.level_qty(Side::Sell, 105) == 18);
        assert(book.front_id(Side::Sell, 105) == 1u);
        book.add({5, 105, 5, Side::Buy});        // τρώει την 1
        assert(book.front_id(Side::Sell, 105) == 3u);
        book.add({6, 105, 5, Side::Buy});        // τρώει την 3
        assert(book.front_id(Side::Sell, 105) == 4u);
        assert(book.level_qty(Side::Sell, 105) == 8);
    }

    // RP4. Αλλαγή τιμής σε υπάρχον level -> στο τέλος του, το παλιό level φεύγει
    {
        OrderBook book;
        book.add({1, 105, 10, Side::Buy});
        book.add({2, 104, 5, Side::Buy});
        auto r = book.replace(1, 3, 104, 7);
        assert(r == OpResult::Ok);
        assert(book.best_bid() == 104);
        assert(book.level_qty(Side::Buy, 105) == 0);
        assert(book.level_qty(Side::Buy, 104) == 12);
        assert(book.front_id(Side::Buy, 104) == 2u);
    }

    // RP5. Μόνη εντολή, ίδια τιμή -> το level σβήνεται και ξαναφτιάχνεται
    //      (με ASan πιάνει χρήση του παλιού iterator)
    {
        OrderBook book;
        book.add({1, 105, 10, Side::Sell});
        auto r = book.replace(1, 2, 105, 5);
        assert(r == OpResult::Ok);
        assert(book.best_ask() == 105);
        assert(book.front_id(Side::Sell, 105) == 2u);
        assert(book.level_qty(Side::Sell, 105) == 5);
    }

    // RP6. Το side διατηρείται, η άλλη πλευρά δεν αλλάζει
    {
        OrderBook book;
        book.add({1, 99, 10, Side::Buy});
        book.add({2, 101, 10, Side::Sell});
        auto r = book.replace(2, 3, 102, 4);
        assert(r == OpResult::Ok);
        assert(book.best_ask() == 102);
        assert(book.level_qty(Side::Sell, 102) == 4);
        assert(book.best_bid() == 99);
        assert(book.level_qty(Side::Buy, 99) == 10);
    }

    // RP7. Index: το παλιό id έφυγε, το νέο δουλεύει
    {
        OrderBook book;
        book.add({1, 105, 10, Side::Buy});
        auto r = book.replace(1, 2, 106, 10);
        auto r_old = book.cancel(1);
        assert(r == OpResult::Ok);
        assert(r_old == OpResult::UnknownId);
        assert(book.level_qty(Side::Buy, 106) == 10);
        auto r_new = book.cancel(2);
        assert(r_new == OpResult::Ok);
        assert(!book.best_bid());
    }

    // RP8. Αλυσίδα 1 -> 2 -> 3
    {
        OrderBook book;
        book.add({1, 105, 10, Side::Buy});
        auto r1 = book.replace(1, 2, 106, 20);
        auto r2 = book.replace(2, 3, 104, 30);
        assert(r1 == OpResult::Ok);
        assert(r2 == OpResult::Ok);
        assert(book.best_bid() == 104);
        assert(book.front_id(Side::Buy, 104) == 3u);
        assert(book.level_qty(Side::Buy, 104) == 30);
    }

    // RP9. Άγνωστο old_id -> UnknownId, δεν μπαίνει νέα εντολή
    {
        OrderBook book;
        book.add({1, 105, 10, Side::Buy});
        auto r = book.replace(42, 3, 106, 5);
        assert(r == OpResult::UnknownId);
        assert(book.best_bid() == 105);
        assert(book.level_qty(Side::Buy, 105) == 10);
    }

    // RP10. Το new_id υπάρχει ήδη -> DuplicateId, η παλιά ΔΕΝ χάνεται
    //       (πρώτα οι έλεγχοι, μετά το cancel)
    {
        OrderBook book;
        book.add({1, 105, 10, Side::Buy});
        book.add({2, 105, 5, Side::Buy});
        auto r = book.replace(1, 2, 106, 5);
        assert(r == OpResult::DuplicateId);
        assert(book.best_bid() == 105);
        assert(book.front_id(Side::Buy, 105) == 1u);
        assert(book.level_qty(Side::Buy, 105) == 15);
    }

    // RP11. qty == 0 -> InvalidQty, η παλιά ΔΕΝ χάνεται
    {
        OrderBook book;
        book.add({1, 105, 10, Side::Buy});
        auto r = book.replace(1, 2, 106, 0);
        assert(r == OpResult::InvalidQty);
        assert(book.best_bid() == 105);
        assert(book.front_id(Side::Buy, 105) == 1u);
        assert(book.level_qty(Side::Buy, 105) == 10);
    }

    // RP12. new_id == old_id -> DuplicateId (σύμβαση: το replace θέλει νέο id)
    {
        OrderBook book;
        book.add({1, 105, 10, Side::Buy});
        auto r = book.replace(1, 1, 106, 5);
        assert(r == OpResult::DuplicateId);
        assert(book.best_bid() == 105);
        assert(book.level_qty(Side::Buy, 105) == 10);
    }

    // RP13. Μετά από partial fill -> ισχύει το νέο qty, όχι το υπόλοιπο
    {
        OrderBook book;
        book.add({1, 105, 10, Side::Sell});
        book.add({2, 105, 4, Side::Buy});        // μένουν 6 στην 1
        auto r = book.replace(1, 3, 105, 8);
        assert(r == OpResult::Ok);
        assert(book.front_id(Side::Sell, 105) == 3u);
        assert(book.level_qty(Side::Sell, 105) == 8);
    }

    // RP14. Η νέα τιμή περνάει το spread -> γίνεται matching, μένει το υπόλοιπο
    //       (μόνο για matching engine, όχι για ITCH replay)
    {
        OrderBook book;
        book.add({1, 99, 10, Side::Buy});
        book.add({2, 101, 6, Side::Sell});
        auto r = book.replace(1, 3, 101, 10);
        assert(r == OpResult::Ok);
        assert(!book.best_ask());
        assert(book.best_bid() == 101);
        assert(book.front_id(Side::Buy, 101) == 3u);
        assert(book.level_qty(Side::Buy, 101) == 4);
    }

    std::cout << "ALL TESTS PASSED\n";
    return 0;
}