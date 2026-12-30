#pragma once

#include <cstdint>
#include <functional>

// Deferred destruction of GPU objects.
//
// A Vulkan object may only be destroyed once no submitted work refers to it any more. Frames are recorded while the
// previous ones still run, so an object dropped while recording frame N can still be in use by frames N-1 .. N-k.
// Instead of every owner keeping its old objects alive by hand, destruction goes through here: what is retired while
// a frame slot is open is destroyed when that slot comes round again, after the framework has waited for the work it
// held. Safe to call from any thread.
namespace gpu::retire {

// How many frame slots there are (the frames that can be in flight at once), from firstSlot on: every view of a split
// screen has some of its own. Called again when it changes.
void configure(uint32_t firstSlot, uint32_t frameSlots);

// Runs `destroy` once no frame that may use what it destroys is in flight any more.
void later(std::function<void()> destroy);

// Called when a frame slot opens, after waiting for the GPU work it last held: runs what was retired in that slot.
// Returns the moment it opened, for drain.
uint64_t openSlot(uint32_t slot);

// Called about once a second while no frame is recorded (ray tracing off, a menu), after checking that the GPU is done with
// the last ones: no slot opens then, and what other calls retire would pile up without end. Destroys what was waiting at
// the call before this one, so that everything still waits a second.
void idle();

// Runs everything still waiting that was retired before the slot opened at `moment` did. Only once the device is idle
// (rebuilds that wait for it, shutdown). A frame that is recorded and not submitted yet, as another view's is while the
// next one is drawn, may use all that was retired since its slot opened.
void drain(uint64_t moment = UINT64_MAX);

} // namespace gpu::retire
