#include <havarti/orderbook.h>
#include <havarti/order.h>

namespace havarti {

OrderBook::OrderBook(TradeSink& sink):
    sink_(sink)
{}

void
OrderBook::add_order(const Order& incoming)
{
    Quantity remaining_qty = incoming.quantity;

    if (incoming.side == Side::BUY) {

        Price resting_price = NO_PRICE;

        // Match incoming buy orders against lowest available sell prices
        while (remaining_qty > 0 &&
               (resting_price = sells_.best_price()) != 0 &&
               resting_price <= incoming.price) {

            // Consume FIFO orders at this price level
            while (remaining_qty > 0 && !sells_.empty(resting_price)) {
                BookOrder& resting = sells_.front(resting_price);

                Quantity filled_qty = std::min(remaining_qty, resting.remaining);
                if (!sink_.submit(Trade(incoming.id, resting.id, resting_price, filled_qty))) {
                    // TODO: handle failure
                }

                remaining_qty -= filled_qty;
                resting.remaining -= filled_qty;

                if (resting.remaining == 0) {
                    sells_.pop_front(resting_price);
                }
            }
        }

        if (remaining_qty > 0) {
            // Use incoming price as resting price
            buys_.push_back(BookOrder{incoming.id, incoming.price, remaining_qty});
        }

    } else { // incoming.side == Side::SELL

        Price resting_price = NO_PRICE;

        // Match incoming sell orders against highest available buy prices
        while (remaining_qty > 0 &&
               (resting_price = buys_.best_price()) != NO_PRICE &&
               resting_price >= incoming.price) {

            // Consume FIFO orders at this price level
            while (remaining_qty > 0 && !buys_.empty(resting_price)) {
                BookOrder& resting = buys_.front(resting_price);

                Quantity filled_qty = std::min(remaining_qty, resting.remaining);

                if (!sink_.submit(Trade(resting.id, incoming.id, resting_price, filled_qty))) {
                    // TODO: handle failure
                }

                remaining_qty -= filled_qty;
                resting.remaining -= filled_qty;

                if (resting.remaining == 0) {
                    buys_.pop_front(resting_price);
                }
            }
        }

        if (remaining_qty > 0) {
            // Use incoming price as resting price
            sells_.push_back(BookOrder{incoming.id, incoming.price, remaining_qty});
        }
    }
}

void
OrderBook::rest_order(const Order& order)
{
    BookOrder bo{order.id, order.price, order.quantity};
    if (order.side == Side::BUY) {
        buys_.push_back(bo);
    } else {
        sells_.push_back(bo);
    }
}

Quantity
OrderBook::execute_order(OrderId id, Quantity qty, Price price)
{
    if (BookOrder* order = buys_.find(id))
        return execute_order_<Side::BUY>(order, qty, price);

    if (BookOrder* order = sells_.find(id))
        return execute_order_<Side::SELL>(order, qty, price);

    return 0;
}

Quantity
OrderBook::execute_order(OrderId id, Quantity qty)
{
    if (BookOrder* order = buys_.find(id))
        return execute_order_<Side::BUY>(order, qty, order->price);

    if (BookOrder* order = sells_.find(id))
        return execute_order_<Side::SELL>(order, qty, order->price);

    return 0;
}

template <Side side>
Quantity
OrderBook::execute_order_(BookOrder* order, Quantity qty, Price price)
{
    if (qty == 0) return 0;

    const OrderId id = order->id;
    Quantity executed_qty;

    if constexpr (side == Side::BUY) {
        executed_qty = buys_.reduce(order, qty);
        if (executed_qty == 0) return 0;
        sink_.submit(Trade{id, NO_ORDERID, price, executed_qty});
    } else {
        executed_qty = sells_.reduce(order, qty);
        if (executed_qty == 0) return 0;
        sink_.submit(Trade{NO_ORDERID, id, price, executed_qty});
    }

    return executed_qty;
}

template Quantity OrderBook::execute_order_<Side::BUY>(BookOrder*, Quantity, Price);
template Quantity OrderBook::execute_order_<Side::SELL>(BookOrder*, Quantity, Price);

Quantity
OrderBook::reduce_order(OrderId id, Quantity qty)
{
    if (BookOrder* order = buys_.find(id)) {
        const Quantity reduced_qty = buys_.reduce(order, qty);
        return reduced_qty;
    }

    if (BookOrder* order = sells_.find(id)) {
        const Quantity reduced_qty = sells_.reduce(order, qty);
        return reduced_qty;
    }

    // Couldn't find the order ID in the book
    return 0;

}

bool
OrderBook::replace_order(OrderId old_id, OrderId new_id, Quantity qty, Price price)
{
    if (buys_.erase(old_id)) {
        buys_.push_back(BookOrder{new_id, price, qty});
        return true;
    }
    if (sells_.erase(old_id)) {
        sells_.push_back(BookOrder{new_id, price, qty});
        return true;
    }
    return false;
}

bool
OrderBook::cancel_order(const OrderId id)
{
    return buys_.erase(id) || sells_.erase(id);
}

} // namespace havarti
