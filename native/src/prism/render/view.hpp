#pragma once

#include <cstdint>

// Several cameras drawn in every frame: a split screen (docs/couch/VIEWS.md). A view is one of them. It has a Framework,
// Buffers and a World of its own, so nothing kept from one frame to the next is ever another camera's, and
// Renderer::framework(), buffers() and world() answer with those of the view the calling thread works for. Java selects
// it on the render thread and on every thread that builds sections. A thread that never selects one works for Minecraft's
// own camera, and a game without a split screen has no other.
namespace prism::view {

inline constexpr uint32_t MAIN = 0;
// How many there can be, Minecraft's own among them.
inline constexpr uint32_t LIMIT = 8;

inline uint32_t &selectedHere() noexcept {
    thread_local uint32_t view = MAIN;
    return view;
}

inline uint32_t selected() noexcept {
    return selectedHere();
}

inline void select(uint32_t view) noexcept {
    selectedHere() = view < LIMIT ? view : MAIN;
}

// Works for `view` until the end of the block.
class Scope {
  public:
    explicit Scope(uint32_t view) noexcept : before_(selected()) {
        select(view);
    }
    ~Scope() {
        select(before_);
    }
    Scope(const Scope &) = delete;
    Scope &operator=(const Scope &) = delete;

  private:
    uint32_t before_;
};

} // namespace prism::view
