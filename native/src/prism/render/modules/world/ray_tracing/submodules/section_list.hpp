#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

/**
 * The sections of the terrain that are drawn, in the order of their slots, with what the shaders read of each: an
 * instance per section and, one after the other, the entries of its geometries. All in flat lists, as they are uploaded.
 *
 * While the world loads a few sections change in every frame, and visiting thousands of them for those took half a
 * millisecond, so a list can be made from the one before (replace): what lies between the sections that changed is taken
 * over as it was, and only moves to its new place.
 *
 * `Structure` holds a section's acceleration structure alive; section_list_test.cpp has a number there.
 */
template <typename Structure>
struct SectionList {
    struct Instance {
        Structure blas;
        // The structure's own, here so that placing thousands of them reads one list from end to end.
        uint64_t blasAddress;
        size_t slot;
        int x, y, z;
        uint32_t sbtOffset;
        // The blocks its geometry spans along x and z (Chunk1::minX).
        int minX, maxX, minZ, maxZ;

        bool operator==(const Instance &) const = default;
    };

    std::vector<Instance> instances;
    // Per instance its shadow slot, then one name per geometry. They point into the chunks' own name lists, which the
    // frame retainer keeps alive while a frame may still use them; copying them cost an allocation each.
    std::vector<const std::string *> hitGroupNames;
    // Per instance, the index of its first geometry.
    std::vector<uint32_t> blasOffsets;
    std::vector<uint64_t> indexAddresses;
    std::vector<uint64_t> positionAddresses;
    std::vector<uint64_t> materialAddresses;
    // Per geometry its hit group's number (rayQueryGroup), where a device traces with ray queries only.
    std::vector<uint32_t> rayQueryGroups;

    bool operator==(const SectionList &) const = default;

    void clear() {
        instances.clear();
        hitGroupNames.clear();
        blasOffsets.clear();
        indexAddresses.clear();
        positionAddresses.clear();
        materialAddresses.clear();
        rayQueryGroups.clear();
    }

    // Adds a section after the others; its geometries follow with addGeometry. Its sbtOffset is worked out here.
    void add(Instance instance, const std::string *shadowGroup) {
        instance.sbtOffset = static_cast<uint32_t>(hitGroupNames.size());
        instances.push_back(std::move(instance));
        blasOffsets.push_back(static_cast<uint32_t>(indexAddresses.size()));
        hitGroupNames.push_back(shadowGroup);
    }

    void addGeometry(const std::string *hitGroup, uint32_t group, uint64_t index, uint64_t position, uint64_t material) {
        hitGroupNames.push_back(hitGroup);
        rayQueryGroups.push_back(group);
        indexAddresses.push_back(index);
        positionAddresses.push_back(position);
        materialAddresses.push_back(material);
    }

    // The first instance of that slot or a later one, looked for from `start` on.
    size_t firstFrom(size_t slot, size_t start = 0) const {
        const auto found = std::lower_bound(instances.begin() + static_cast<ptrdiff_t>(start), instances.end(), slot,
                                            [](const Instance &instance, size_t value) { return instance.slot < value; });
        return static_cast<size_t>(found - instances.begin());
    }

    // Makes this the list `before` was, which is left empty, with the slots of `changed` as they are now: addSlot(slot)
    // adds the section that is there, if any.
    template <typename AddSlot>
    void replace(SectionList &before, std::vector<int64_t> &changed, AddSlot &&addSlot) {
        clear();
        std::sort(changed.begin(), changed.end());
        changed.erase(std::unique(changed.begin(), changed.end()), changed.end());
        size_t next = 0;
        for (const int64_t id : changed) {
            const auto slot = static_cast<size_t>(id);
            const size_t at = before.firstFrom(slot, next);
            take(before, next, at);
            addSlot(slot);
            next = at < before.instances.size() && before.instances[at].slot == slot ? at + 1 : at;
        }
        take(before, next, before.instances.size());
        before.clear();
    }

  private:
    // Takes over the instances from `first` to `last` (exclusive) of another list, with all that is theirs.
    void take(SectionList &from, size_t first, size_t last) {
        if (first == last) return;
        const auto geometriesBefore = [&](size_t instance) -> size_t {
            return instance < from.instances.size() ? from.blasOffsets[instance] : from.indexAddresses.size();
        };
        const size_t firstGeometry = geometriesBefore(first), lastGeometry = geometriesBefore(last);
        const auto moved = static_cast<uint32_t>(indexAddresses.size() - firstGeometry);
        const auto recordsMoved = static_cast<uint32_t>(hitGroupNames.size() - from.instances[first].sbtOffset);
        for (size_t i = first; i < last; i++) {
            blasOffsets.push_back(from.blasOffsets[i] + moved);
            instances.push_back(std::move(from.instances[i]));
            instances.back().sbtOffset += recordsMoved;
        }
        const auto append = [](auto &to, const auto &source, size_t begin, size_t end) {
            to.insert(to.end(), source.begin() + static_cast<ptrdiff_t>(begin),
                      source.begin() + static_cast<ptrdiff_t>(end));
        };
        // Each instance has a record of its own before those of its geometries.
        append(hitGroupNames, from.hitGroupNames, firstGeometry + first, lastGeometry + last);
        append(rayQueryGroups, from.rayQueryGroups, firstGeometry, lastGeometry);
        append(indexAddresses, from.indexAddresses, firstGeometry, lastGeometry);
        append(positionAddresses, from.positionAddresses, firstGeometry, lastGeometry);
        append(materialAddresses, from.materialAddresses, firstGeometry, lastGeometry);
    }
};
