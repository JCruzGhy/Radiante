#include "prism/render/renderer.hpp"

#include "prism/render/buffers.hpp"
#include "prism/render/hdr_output.hpp"
#include "prism/render/render_framework.hpp"
#include "prism/render/textures.hpp"
#include "prism/render/world.hpp"

#include <algorithm>
#include <stdexcept>

std::filesystem::path Renderer::folderPath{};
Options Renderer::options{};

namespace {

RenderView makeView(const std::shared_ptr<Framework> &framework) {
    return {framework, Buffers::create(framework), World::create(framework)};
}

} // namespace

Renderer::Renderer(const SharedDeviceHandles &handles) {
    views_[prism::view::MAIN] = makeView(Framework::create(handles));
    textures_ = Textures::create(views_[prism::view::MAIN].framework);
}

Renderer::~Renderer() = default;

std::shared_ptr<Framework> Renderer::framework() {
    return views_[prism::view::selected()].framework;
}

std::shared_ptr<Textures> Renderer::textures() {
    return textures_;
}

std::shared_ptr<Buffers> Renderer::buffers() {
    return views_[prism::view::selected()].buffers;
}

std::shared_ptr<World> Renderer::world() {
    return views_[prism::view::selected()].world;
}

void Renderer::openView(uint32_t view) {
    const auto &main = views_[prism::view::MAIN].framework;
    if (view >= views_.size() || isOpen(view) || main == nullptr) throw std::invalid_argument("this view cannot be opened");
    std::scoped_lock lock(main->recreateMtx());
    views_[view] = makeView(Framework::create(main, view));
    views_[view].framework->acquireContext();
}

void Renderer::closeView(uint32_t view) {
    if (view == prism::view::MAIN || !isOpen(view)) throw std::invalid_argument("this view cannot be closed");
    const auto &main = views_[prism::view::MAIN].framework;
    std::scoped_lock lock(main->recreateMtx());
    {
        const prism::view::Scope working(view);
        // First: nothing may still be building or drawing when the world lets go of what it holds.
        views_[view].framework->closeView();
        views_[view].world->close();
    }
    views_[view] = {};
    // What the view held was retired as it went, and the device has done nothing since.
    main->waitDeviceIdle();
}

bool Renderer::isOpen(uint32_t view) const {
    return view < views_.size() && views_[view].framework != nullptr;
}

bool Renderer::isSplit() const {
    return std::any_of(views_.begin() + prism::view::MAIN + 1, views_.end(),
                       [](const RenderView &view) { return view.framework != nullptr; });
}

std::vector<std::shared_ptr<Framework>> Renderer::frameworks() const {
    std::vector<std::shared_ptr<Framework>> open;
    for (const RenderView &view : views_) {
        if (view.framework != nullptr) open.push_back(view.framework);
    }
    return open;
}

void Renderer::close() {
    for (uint32_t view = prism::view::MAIN + 1; view < views_.size(); view++) {
        if (isOpen(view)) closeView(view);
    }
    RenderView &main = views_[prism::view::MAIN];
    // Nothing may still be running on the GPU when the HDR output and the world let go of what they hold.
    if (main.framework != nullptr) main.framework->waitDeviceIdle();
    HdrOutput::instance().release();

    if (main.world != nullptr) main.world->close();
    if (main.framework != nullptr) main.framework->close();

    textures_ = nullptr;
    main = {};
}
