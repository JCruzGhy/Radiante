// The list of drawn sections made from the one before has to be the one made from nothing, whatever changed.
#include "prism/render/modules/world/ray_tracing/submodules/section_list.hpp"

#include <cstdio>
#include <optional>
#include <random>

namespace {

using List = SectionList<int>;

struct Section {
    int structure;
    uint32_t geometries;
};

const std::string kShadow = "shadow";
const std::string kNames[] = {"default", "clouds", "text"};

void add(List &list, const std::vector<std::optional<Section>> &slots, size_t slot) {
    if (!slots[slot].has_value()) return;
    const Section &section = *slots[slot];
    const int place = static_cast<int>(slot);
    list.add({section.structure, static_cast<uint64_t>(section.structure) * 256u, slot, place, 2 * place, 3 * place, 0,
              place, place + 16, place, place + 16}, &kShadow);
    for (uint32_t g = 0; g < section.geometries; g++) {
        const uint64_t address = static_cast<uint64_t>(section.structure) * 1000u + g;
        list.addGeometry(&kNames[g % 3], g % 3, address, address + 1, address + 2);
    }
}

} // namespace

int main() {
    std::mt19937 random(4);
    const auto below = [&](uint32_t limit) { return static_cast<uint32_t>(random() % limit); };
    int structures = 0;
    std::vector<std::optional<Section>> slots(200);
    List list, before;
    for (int round = 0; round < 2000; round++) {
        std::vector<int64_t> changed;
        // None, a few, some more than once, and now and then all of them gone or back.
        const uint32_t count = round % 100 == 0 ? 400 : below(12);
        for (uint32_t i = 0; i < count; i++) {
            const size_t slot = below(static_cast<uint32_t>(slots.size()));
            if (round % 200 == 100 || below(3) == 0) {
                slots[slot].reset();
            } else {
                slots[slot] = Section{++structures, below(5)};
            }
            changed.push_back(static_cast<int64_t>(slot));
        }
        std::swap(list, before);
        list.replace(before, changed, [&](size_t slot) { add(list, slots, slot); });

        List anew;
        for (size_t slot = 0; slot < slots.size(); slot++) add(anew, slots, slot);
        if (list != anew || !before.instances.empty()) {
            std::printf("round %d: the list differs from one made anew\n", round);
            return 1;
        }
    }
    std::printf("2000 rounds of changes, each list as one made anew\n");
    return 0;
}
