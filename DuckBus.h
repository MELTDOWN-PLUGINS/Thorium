#pragma once
#include <atomic>
#include <cstdint>

#if defined(__linux__) || defined(__APPLE__)
#include <fcntl.h>
#include <sys/mman.h>
#include <unistd.h>
#endif

namespace duckbus {

constexpr int kNumBuses = 8;

struct BusSlot {
    std::atomic<uint32_t> counter{0};
    std::atomic<float>    velocity{1.0f};
};

struct SharedState {
    uint32_t magic = 0x4D504344; // "MPCD"
    BusSlot  buses[kNumBuses];
};

inline SharedState* getSharedState() {
    static SharedState* statePtr = nullptr;
    if (statePtr != nullptr) return statePtr;

#if defined(__linux__) || defined(__APPLE__)
    int fd = shm_open("/mpc_mididuck_bus_v1", O_CREAT | O_RDWR, 0666);
    if (fd >= 0) {
        if (ftruncate(fd, sizeof(SharedState)) == 0) {
            void* ptr = mmap(nullptr, sizeof(SharedState), PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
            if (ptr != MAP_FAILED) {
                statePtr = static_cast<SharedState*>(ptr);
                if (statePtr->magic != 0x4D504344) {
                    new (statePtr) SharedState();
                }
            }
        }
        close(fd);
    }
#endif
    if (statePtr == nullptr) {
        static SharedState fallback;
        statePtr = &fallback;
    }
    return statePtr;
}

inline void sendTrigger(int busIndex, float normVelocity) {
    if (busIndex < 0 || busIndex >= kNumBuses) return;
    SharedState* s = getSharedState();
    s->buses[busIndex].velocity.store(normVelocity, std::memory_order_relaxed);
    s->buses[busIndex].counter.fetch_add(1, std::memory_order_release);
}

} // namespace duckbus
