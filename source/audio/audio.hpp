#pragma once

#include "../core/sim_models.hpp"

namespace medsim3ds {
namespace audio {

void init();
void exit();

void play_tick(bool enabled);
void play_confirm(bool enabled);
void play_error(bool enabled);
void play_alarm(bool enabled);

void play_heart_sound(bool enabled, HeartSoundKind kind);
void play_lung_sound(bool enabled, LungSoundKind kind);

} // namespace audio
} // namespace medsim3ds
