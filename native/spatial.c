#define _GNU_SOURCE
#include "app.h"
#include <arpa/inet.h>
#include <math.h>
#include <pipewire/filter.h>
#include <pipewire/pipewire.h>
#include <spa/param/audio/format-utils.h>
#include <stdatomic.h>

// Binaural rendering of two virtual speakers, following SpatialAudioDspEngine
// of GalaxyBudsClient: Woodworth delays, head shadow and three early
// reflections.
#define DELAY 4096
typedef struct {
  float in[2][DELAY], shadow[2][2], yaw;
  unsigned cursor;
} Room;
static _Atomic float target_yaw, speaker = 0.523599f, ambience = 0.12f;

void buds_render_audio(Room *room, const float *left, size_t nl,
                       const float *right, size_t nr, float *out_l, size_t ol,
                       float *out_r, size_t oright, unsigned count, float rate,
                       float width, float wet, float goal);
static void render(Room *r, const float *inl, const float *inr, float *outl,
                   float *outr, unsigned n, float rate) {
  buds_render_audio(r, inl, inl ? n : 0, inr, inr ? n : 0, outl, outl ? n : 0,
                    outr, outr ? n : 0, n, rate, atomic_load(&speaker),
                    atomic_load(&ambience), atomic_load(&target_yaw));
}

static struct pw_thread_loop *loop;
static struct pw_filter *filter;
static void *ports[4];
static Room live;
static atomic_int filter_lost;

static void process(void *data, struct spa_io_position *pos) {
  (void)data;
  if (!pos)
    return;
  unsigned n = pos->clock.duration;
  float *buf[4];
  for (int i = 0; i < 4; i++)
    buf[i] = pw_filter_get_dsp_buffer(ports[i], n);
  render(&live, buf[0], buf[1], buf[2], buf[3], n, pos->clock.rate.denom);
}
// PipeWire was stopped or restarted. The filter does not come back on its own.
static void state_changed(void *data, enum pw_filter_state old,
                          enum pw_filter_state state, const char *error) {
  (void)data, (void)old, (void)error;
  if (state == PW_FILTER_STATE_ERROR || state == PW_FILTER_STATE_UNCONNECTED)
    atomic_store(&filter_lost, 1);
}
static const struct pw_filter_events events = {
    .version = PW_VERSION_FILTER_EVENTS,
    .state_changed = state_changed,
    .process = process};

// 1 means running, 2 means running again after PipeWire was gone.
int buds_spatial(int enable) {
  static int recovering;
  static gint64 retry;
  int lost = loop && atomic_load(&filter_lost);
  if (!enable)
    recovering = 0;
  else if (lost)
    recovering = 1;
  if (loop && (!enable || lost)) {
    pw_thread_loop_stop(loop);
    if (filter)
      pw_filter_destroy(filter);
    pw_thread_loop_destroy(loop);
    filter = NULL;
    loop = NULL;
    if (!enable)
      target_yaw = 0;
  }
  if (!enable || loop)
    return 1;
  if (recovering) {
    if (g_get_monotonic_time() < retry)
      return 0;
    retry = g_get_monotonic_time() + 2 * G_USEC_PER_SEC;
  }
  pw_init(NULL, NULL);
  spatial_apply();
  live = (Room){0};
  atomic_store(&filter_lost, 0);
  loop = pw_thread_loop_new("buds-render", NULL);
  if (!loop)
    return 0;
  filter = pw_filter_new_simple(
      pw_thread_loop_get_loop(loop), "Galaxy Buds Spatial",
      pw_properties_new(PW_KEY_NODE_NAME, "buds-spatial", PW_KEY_MEDIA_CLASS,
                        "Audio/Filter", PW_KEY_MEDIA_TYPE, "Audio",
                        PW_KEY_MEDIA_CATEGORY, "Filter", NULL),
      &events, NULL);
  if (!filter)
    goto fail;
  const char *names[] = {"in_L", "in_R", "out_L", "out_R"};
  for (int i = 0; i < 4; i++) {
    ports[i] = pw_filter_add_port(
        filter, i < 2 ? PW_DIRECTION_INPUT : PW_DIRECTION_OUTPUT,
        PW_FILTER_PORT_FLAG_MAP_BUFFERS, 1,
        pw_properties_new(PW_KEY_FORMAT_DSP, "32 bit float mono audio",
                          PW_KEY_PORT_NAME, names[i], NULL),
        NULL, 0);
    if (!ports[i])
      goto fail;
  }
  if (pw_filter_connect(filter, PW_FILTER_FLAG_RT_PROCESS, NULL, 0) < 0 ||
      pw_thread_loop_start(loop) < 0)
    goto fail;
  if (recovering) {
    recovering = 0;
    return 2;
  }
  return 1;
fail:
  if (filter)
    pw_filter_destroy(filter);
  pw_thread_loop_destroy(loop);
  loop = NULL;
  filter = NULL;
  return 0;
}

// The demo synthesizes the chord progression of the original and plays it on
// the default output.
static struct pw_thread_loop *demo_loop;
static struct pw_stream *demo;
static Room stage;
static double clock_time;

double buds_demo_samples(double start, float *left, size_t nl, float *right, size_t nr);
static void play(void *data) {
  (void)data;
  struct pw_buffer *b = pw_stream_dequeue_buffer(demo);
  if (!b)
    return;
  struct spa_data *d = &b->buffer->datas[0];
  float *dst = d->data;
  if (dst) {
    unsigned n = d->maxsize / (2 * sizeof(float));
    if (b->requested && b->requested < n)
      n = b->requested;
    for (unsigned done = 0; done < n;) {
      float raw[2][256], out[2][256];
      unsigned count = MIN(256, n - done);
      clock_time = buds_demo_samples(clock_time, raw[0], count, raw[1], count);
      render(&stage, raw[0], raw[1], out[0], out[1], count, 48000);
      for (unsigned i = 0; i < count; i++) {
        dst[2 * (done + i)] = out[0][i];
        dst[2 * (done + i) + 1] = out[1][i];
      }
      done += count;
    }
    d->chunk->offset = 0;
    d->chunk->stride = 2 * sizeof(float);
    d->chunk->size = n * 2 * sizeof(float);
  }
  pw_stream_queue_buffer(demo, b);
}
static const struct pw_stream_events demo_events = {
    .version = PW_VERSION_STREAM_EVENTS, .process = play};

// -1 only asks for the current state.
int buds_demo(int enable) {
  if (enable < 0)
    return demo_loop != NULL;
  if (demo_loop && !enable) {
    pw_thread_loop_stop(demo_loop);
    if (demo)
      pw_stream_destroy(demo);
    pw_thread_loop_destroy(demo_loop);
    demo = NULL;
    demo_loop = NULL;
  }
  if (!enable || demo_loop)
    return demo_loop != NULL;
  pw_init(NULL, NULL);
  spatial_apply();
  stage = (Room){0};
  clock_time = 0;
  demo_loop = pw_thread_loop_new("buds-demo", NULL);
  if (!demo_loop)
    return 0;
  demo = pw_stream_new_simple(
      pw_thread_loop_get_loop(demo_loop), "Galaxy Buds 360° Demo",
      pw_properties_new(PW_KEY_MEDIA_TYPE, "Audio", PW_KEY_MEDIA_CATEGORY,
                        "Playback", PW_KEY_MEDIA_ROLE, "Music", NULL),
      &demo_events, NULL);
  uint8_t space[1024];
  struct spa_pod_builder b = SPA_POD_BUILDER_INIT(space, sizeof space);
  const struct spa_pod *params[] = {spa_format_audio_raw_build(
      &b, SPA_PARAM_EnumFormat,
      &SPA_AUDIO_INFO_RAW_INIT(.format = SPA_AUDIO_FORMAT_F32, .channels = 2,
                               .rate = 48000,
                               .position = {SPA_AUDIO_CHANNEL_FL,
                                            SPA_AUDIO_CHANNEL_FR}))};
  if (demo &&
      pw_stream_connect(demo, PW_DIRECTION_OUTPUT, PW_ID_ANY,
                        PW_STREAM_FLAG_AUTOCONNECT |
                            PW_STREAM_FLAG_MAP_BUFFERS |
                            PW_STREAM_FLAG_RT_PROCESS,
                        params, 1) >= 0 &&
      pw_thread_loop_start(demo_loop) >= 0)
    return 1;
  if (demo)
    pw_stream_destroy(demo);
  pw_thread_loop_destroy(demo_loop);
  demo = NULL;
  demo_loop = NULL;
  return 0;
}

// Head orientation. OSC goes to port 9000, OpenTrack to port 4242, both only
// on this computer. The pose math lives in Blood (src/tracking.blood) and the
// readout UI in src/spatial_ui.blood; this side keeps the C ABI, UDP output
// and the atomic audio parameters used by the realtime filter.
typedef struct {
  double x, y, z, w;
} Quat;
typedef struct {
  Quat reference, smooth, raw, relative;
  double yaw, pitch, roll;
  int centered;
} HeadPose;
static HeadPose tracking;
void buds_update_pose(HeadPose *pose, int64_t x, int64_t y, int64_t z,
                      int64_t w, int reset, int osc, int opentrack);
void buds_spatial_pose(HeadPose *pose) __attribute__((weak));
void buds_spatial_unpose(HeadPose *pose) __attribute__((weak));
void buds_spatial_readout(uintptr_t parent, int active) __attribute__((weak));
static int osc, opentrack, udp = -1;

void spatial_apply(void) {
  int angle = pref("angle"), room = pref("ambience");
  atomic_store(&speaker, CLAMP(angle, 15, 75) * (float)M_PI / 180);
  atomic_store(&ambience, CLAMP(room, 0, 40) / 100.f);
  osc = pref("osc");
  opentrack = pref("opentrack");
}
void buds_transmit(int port, const void *data, size_t n) {
  if (udp < 0)
    udp = socket(AF_INET, SOCK_DGRAM | SOCK_CLOEXEC | SOCK_NONBLOCK, 0);
  struct sockaddr_in to = {.sin_family = AF_INET,
                           .sin_port = htons(port),
                           .sin_addr.s_addr = htonl(INADDR_LOOPBACK)};
  if (udp >= 0)
    sendto(udp, data, n, MSG_NOSIGNAL, (struct sockaddr *)&to, sizeof to);
}
void buds_pose(int64_t x, int64_t y, int64_t z, int64_t w, int reset) {
  buds_update_pose(&tracking, x, y, z, w, reset, osc, opentrack);
  atomic_store(&target_yaw, (float)tracking.yaw);
  if (buds_spatial_pose)
    buds_spatial_pose(&tracking);
}
void buds_unpose(void) {
  if (buds_spatial_unpose)
    buds_spatial_unpose(&tracking);
  else
    tracking.centered = 0;
}
void buds_readout(uintptr_t parent, int active) {
  if (buds_spatial_readout)
    buds_spatial_readout(parent, active);
}
