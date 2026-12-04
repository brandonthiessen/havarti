#pragma once

#include "order.h"

#include <cstdint>
#include <vector>

namespace havarti {

class OrderPool {
    public:
        static constexpr uint32_t INVALID = UINT32_MAX;

        struct OrderNode {
            BookOrder order;
            uint32_t prev = INVALID;
            uint32_t next = INVALID;
        };

        uint32_t allocate(BookOrder order);
        void release(uint32_t index);
        OrderNode& operator[](uint32_t index);
        const OrderNode& operator[](uint32_t index) const;
        uint32_t index_of(const OrderNode& node) const;

    private:
        std::vector<OrderNode> nodes_;
        std::vector<uint32_t> free_;
};

} // namespace havarti
