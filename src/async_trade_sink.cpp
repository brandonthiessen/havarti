#include <havarti/async_trade_sink.h>
#include <havarti/ring_buffer.h>
#include <havarti/trade.h>
#include <havarti/cpu.h>

namespace havarti {

AsyncTradeSink::AsyncTradeSink(std::optional<int> cpu) : cpu_(cpu)
{
    thread_ = std::thread(&AsyncTradeSink::run, this);
}

AsyncTradeSink::~AsyncTradeSink()
{
    shutdown();
}

bool
AsyncTradeSink::submit(const Trade& trade)
{
    if (auto* slot = queue_.try_claim()) {
        *slot = trade;
        queue_.commit();
    } else {
        trades_dropped_++;
        return false;
    }

    return true;
}

void
AsyncTradeSink::shutdown()
{
    running_.store(false, std::memory_order_relaxed);

    if (thread_.joinable()) {
        thread_.join();
    }
}

void
AsyncTradeSink::run()
{
    pin_if_set(cpu_, "trade sink");

    while (running_.load(std::memory_order_relaxed)) {
        while (auto* trade = queue_.try_peek()) {
            // Do not allow the compiler to optimize out consuming the trades
            const auto quantity = trade->quantity;
            asm volatile("" : : "r"(quantity));
            queue_.pop();
            trades_processed_++;
        }

        cpu_relax();
    }

    // Drain anything submitted before shutdown
    while (auto* trade = queue_.try_peek()) {
        const auto quantity = trade->quantity;
        asm volatile("" : : "r"(quantity));
        queue_.pop();
        trades_processed_++;
    }
}

} // namespace havarti
