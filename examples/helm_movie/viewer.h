// SPDX-License-Identifier: MIT
#pragma once
#include <optional>
#include "../helm/control.h"
#include "../helm/chase.h"
#include "../../plugins/camera/observer.h"
#include "../../plugins/camera/follow.h"

namespace helm_movie {
// One instance per local viewer, shared by all input surfaces and both
// providers. Only call from the presentation thread in an admitted world.
template<class Snapshot>
class Viewer {
    using Camera = camera::Observer<Snapshot>;
    Camera camera_;
    typename Camera::Ticket drive_, film_;
    camera::Follow follow_;
    helm::Chase chase_;

    std::optional<helm::Control> owned_;

public:
    // Standalone viewers own their controls. A joint viewer borrows the
    // module's stable control for one world, until the driver's detach.
    helm::Control& control;
    Viewer() : owned_(std::in_place), control(*owned_) {}
    explicit Viewer(helm::Control& driver) noexcept : control(driver) {}
    Viewer(const Viewer&) = delete;
    Viewer& operator=(const Viewer&) = delete;

    bool filming() const { return camera_.owns(film_); }
    bool riding() const { return camera_.owns(drive_); }

    // A toggle requests the normal synchronized Take or Leave path.
    // Only the helm's validated grant can engage driving.
    bool toggle() {
        if (filming() || control.waiting()) return false;
        control.toggle();
        return true;
    }
    bool action(unsigned key, bool down, bool repeat) {
        return control.driving() && control.action(key, down, repeat);
    }
    bool can_cast() const {
        return !control.driving() && !control.waiting() && !follow_.busy() && !filming();
    }

    template<class View>
    void update(View& view, camera::Subject ship, float distance, float pitch) {
        chase_.sync(follow_, control.driving(), ship, distance, pitch);
        follow_.update(view);
        chase_.observe(follow_);
        if (control.driving() && !follow_.busy()) control.cancel();
    }
    float ease(float yaw, std::uint64_t ms) { return chase_.ease(yaw, ms); }

    template<class Capture> bool begin_drive(Capture f) {
        return control.driving() && camera_.begin(drive_, f);
    }
    template<class Capture> bool begin_film(Capture f) {
        return can_cast() && camera_.begin(film_, f);
    }
    template<class Step> bool drive(Step f) { return camera_.use(drive_, f); }
    template<class Step> bool film(Step f) { return camera_.use(film_, f); }
    template<class Restore> bool finish_drive(Restore f) { return camera_.finish(drive_, f); }
    template<class Restore> bool finish_film(Restore f) { return camera_.finish(film_, f); }
    void discard_drive() { camera_.discard(drive_); }
    void discard_film() { camera_.discard(film_); }
};
}
