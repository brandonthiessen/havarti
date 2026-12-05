#pragma once

#include "order.h"
#include "price_levels.h"
#include "trade_sink.h"

namespace havarti {

class OrderBook {
    public:
        OrderBook(TradeSink& sink);
        OrderBook(const OrderBook&) = delete;
        OrderBook& operator=(const OrderBook&) = delete;

        // Matching
        void add_order(const Order& incoming);

        // Reconstruction
        void rest_order(const Order& order);
        Quantity execute_order(OrderId id, Quantity qty);
        Quantity execute_order(OrderId id, Quantity qty, Price price);
        Quantity reduce_order(OrderId id, Quantity qty);
        bool replace_order(OrderId old_id, OrderId new_id, Quantity qty, Price price);

        // Shared
        bool cancel_order(const OrderId id);

    private:
        template <Side side>
        Quantity execute_order_(BookOrder* order, Quantity qty, Price price);
        PriceLevels<Side::BUY> buys_; // Ordered by price (high-low)
        PriceLevels<Side::SELL> sells_; // Ordered by price (low-high)

        // Non-owning reference. TradeSink must outlive this OrderBook.
        TradeSink& sink_;
};

} // namespace havarti
