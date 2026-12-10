#pragma once

//req: sound effects (bonus)
enum SoundId { SND_STEP, SND_BUMP, SND_SCENE, SND_VIEW, SND_HORROR };

void initAudio();            // call once after the window is created
void playSound(SoundId id);  // fire and forget
void loopSound(SoundId id);  // plays again and again until stopsound
void stopSound(SoundId id);
void destroyAudio();         // call once before exit
