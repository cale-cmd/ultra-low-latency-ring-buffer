#ifndef  RING_BUFFER_H
#define RING_BUFFER_H

#include<stddef.h>
#include<atomic>

    template<typename T,size_t size>
    class SPSCQueue{

        static_assert((size & (size-1))==0,"size must be power of 2");

        alignas(64) std::atomic<size_t> head{0};
        alignas(64) std::atomic<size_t> tail{0};
        alignas(64) T buffer[size];

    public:
        
        bool push(const T& item);
        bool pop(T& item);
        size_t Size();
        bool empty();
    };

    struct MarketDataMessage{
        uint64_t timestamp;
        uint32_t symbol_id;
        uint32_t price;
        uint32_t quantity;
        char side;
    };

    extern SPSCQueue<MarketDataMessage,65536> g_market_data_queue;


#endif