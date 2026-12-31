#pragma once
#include <stddef.h>
#include <stdint.h>

#define DELAY 4096
typedef struct {
  float in[2][DELAY], shadow[2][2], yaw;
  unsigned cursor;
  // Mirrors AudioRoom in src/audio.blood, including its 64-bit tap indices.
  float cached_rate, cached_width, cached_yaw;
  uint64_t cached_whole[4];
  float cached_far[4], cached_gain[4], cached_keep[4];
} Room;

void buds_render_audio(Room *room, const float *left, size_t nl,
                       const float *right, size_t nr, float *out_l, size_t ol,
                       float *out_r, size_t oright, unsigned count, float rate,
                       float width, float wet, float goal);
