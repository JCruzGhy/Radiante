#include "prism/gpu/retire.hpp"

#include <algorithm>
#include <iterator>
#include <mutex>
#include <vector>

namespace gpu::retire {
namespace {

struct Retired {
    // How many slots had opened by then.
    uint64_t moment;
    std::function<void()> destroy;
};

struct State {
    std::mutex mutex;
    // One list per frame slot: what was retired while that slot was the open one.
    std::vector<std::vector<Retired>> slots;
    // Retired before the first slot opened, or after a reconfiguration: run on the next drain.
    std::vector<Retired> orphans;
    // What the last idle() found waiting.
    std::vector<Retired> idled;
    uint32_t open = 0;
    uint64_t moment = 0;
    bool configured = false;
};

// Never destroyed: at process exit the queued closures would release the device and allocator from a static
// destructor, after the driver may already be gone.
State &state() {
    static State *s = new State();
    return *s;
}

void runAll(std::vector<Retired> &list) {
    for (auto &retired : list) {
        if (retired.destroy) retired.destroy();
    }
    list.clear();
}

// Moves what was retired before `moment` from one list to another.
void take(std::vector<Retired> &from, uint64_t moment, std::vector<Retired> &to) {
    const auto kept = std::stable_partition(from.begin(), from.end(),
                                            [moment](const Retired &retired) { return retired.moment >= moment; });
    to.insert(to.end(), std::make_move_iterator(kept), std::make_move_iterator(from.end()));
    from.erase(kept, from.end());
}

} // namespace

void configure(uint32_t firstSlot, uint32_t frameSlots) {
    {
        State &s = state();
        std::lock_guard<std::mutex> lock(s.mutex);
        const uint32_t end = firstSlot + (frameSlots == 0 ? 1 : frameSlots);
        if (s.slots.size() < end) s.slots.resize(end);
        for (uint32_t slot = firstSlot; slot < end; slot++) take(s.slots[slot], UINT64_MAX, s.orphans);
        s.open = firstSlot;
        s.configured = true;
    }
}

void later(std::function<void()> destroy) {
    if (!destroy) return;
    State &s = state();
    std::lock_guard<std::mutex> lock(s.mutex);
    if (!s.configured) {
        s.orphans.push_back({s.moment, std::move(destroy)});
        return;
    }
    s.slots[s.open].push_back({s.moment, std::move(destroy)});
}

uint64_t openSlot(uint32_t slot) {
    std::vector<Retired> ready;
    uint64_t moment = 0;
    {
        State &s = state();
        std::lock_guard<std::mutex> lock(s.mutex);
        moment = ++s.moment;
        if (!s.configured) return moment;
        s.open = slot % static_cast<uint32_t>(s.slots.size());
        ready.swap(s.slots[s.open]);
        // Frames are recorded again: what idle() left waits for them like anything else.
        take(s.idled, UINT64_MAX, s.slots[s.open]);
    }
    // Destroyed outside the lock: a destructor may retire more objects.
    runAll(ready);
    return moment;
}

void idle() {
    std::vector<Retired> ready;
    {
        State &s = state();
        std::lock_guard<std::mutex> lock(s.mutex);
        ready.swap(s.idled);
        take(s.orphans, UINT64_MAX, s.idled);
        for (auto &slot : s.slots) take(slot, UINT64_MAX, s.idled);
    }
    runAll(ready);
}

void drain(uint64_t moment) {
    for (;;) {
        std::vector<Retired> ready;
        {
            State &s = state();
            std::lock_guard<std::mutex> lock(s.mutex);
            take(s.orphans, moment, ready);
            take(s.idled, moment, ready);
            for (auto &slot : s.slots) take(slot, moment, ready);
        }
        if (ready.empty()) return;
        runAll(ready);
    }
}

} // namespace gpu::retire
