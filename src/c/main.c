#include <pebble.h>

#define SETTINGS_KEY 1
#define STILL_MINUTES_TO_SLEEP 5
#define STILL_DELTA_MG 180
#define SECONDS_INTERVAL_BALANCED 0
#define FLICK_LIVE_SECONDS 10
#define FACE_REF_PX 260
#define SCOPE_PAD_PX 6
#define HUB_RADIUS_PX 68
#define SCOPE_PAD_MIN 4
#define HUB_RADIUS_MIN 52
#define RANGE_RINGS 3
#define SWEEP_SLICES 8
#define TIME_DATE_GAP 2

typedef struct ClaySettings {
  GColor BackgroundColor;
  GColor TimeColor;
  GColor HoursColor;
  GColor MinutesColor;
  GColor SecondsColor;
  bool BatterySave;
  uint8_t SecondsInterval;
} ClaySettings;

static ClaySettings s_settings;
static Window *s_window;
static Layer *s_canvas;
static AppTimer *s_seconds_timer;
static bool s_sleeping;
static bool s_ticking;
static bool s_tap_subscribed;
static bool s_battery_subscribed;
static bool s_backlight_subscribed;
static bool s_backlight_on;
static time_t s_flick_until;
static uint8_t s_still_minutes;
static AccelData s_last_accel;
static bool s_have_accel;

static void prv_schedule_seconds_timer(void);
static void prv_enter_sleep(void);
static void prv_exit_sleep(void);
static void prv_apply_power_mode(void);
static void tick_handler(struct tm *tick_time, TimeUnits units_changed);
static int prv_tuple_int(const Tuple *tuple);

static bool prv_is_balanced(void) {
  return s_settings.SecondsInterval == SECONDS_INTERVAL_BALANCED;
}

static bool prv_balanced_live(void) {
  if (s_backlight_on) {
    return true;
  }
  return time(NULL) < s_flick_until;
}

static uint8_t prv_sanitize_interval(int value) {
  if (value == SECONDS_INTERVAL_BALANCED || value == 1 || value == 10 || value == 30) {
    return (uint8_t)value;
  }
  return 10;
}

static uint8_t prv_parse_interval_tuple(const Tuple *tuple) {
  if (!tuple) {
    return 10;
  }

  if (tuple->type == TUPLE_CSTRING) {
    if (tuple->length == 0) {
      return 10;
    }
    const uint8_t first = tuple->value->uint8;
    if (first == 'a' || first == 'A' || first == 'b' || first == 'B') {
      return SECONDS_INTERVAL_BALANCED;
    }
    if (first < '0' || first > '9') {
      return 10;
    }
  }

  return prv_sanitize_interval(prv_tuple_int(tuple));
}

static GColor prv_tuple_color(const Tuple *tuple) {
  return GColorFromHEX(prv_tuple_int(tuple) & 0xFFFFFF);
}

static int32_t prv_progress_angle(int elapsed, int period) {
  if (elapsed <= 0 || period <= 0) {
    return 0;
  }
  return elapsed * TRIG_MAX_ANGLE / period;
}

static GColor prv_from_rgb2(int r, int g, int b) {
  if (r < 0) {
    r = 0;
  } else if (r > 3) {
    r = 3;
  }
  if (g < 0) {
    g = 0;
  } else if (g > 3) {
    g = 3;
  }
  if (b < 0) {
    b = 0;
  } else if (b > 3) {
    b = 3;
  }
  return GColorFromRGB(r * 85, g * 85, b * 85);
}

static GColor prv_mix_color(GColor a, GColor b) {
  return prv_from_rgb2((a.r + b.r) / 2, (a.g + b.g) / 2, (a.b + b.b) / 2);
}

static GColor prv_darken_color(GColor c) {
  return prv_from_rgb2(c.r > 0 ? c.r - 1 : 0,
                       c.g > 0 ? c.g - 1 : 0,
                       c.b > 0 ? c.b - 1 : 0);
}

static GColor prv_blend(GColor from, GColor to, int num, int den) {
  if (den <= 0 || num >= den) {
    return to;
  }
  if (num <= 0) {
    return from;
  }
  return prv_from_rgb2((from.r * (den - num) + to.r * num) / den,
                       (from.g * (den - num) + to.g * num) / den,
                       (from.b * (den - num) + to.b * num) / den);
}

static int prv_luma2(GColor c) {
  return (int)c.r + (int)c.g + (int)c.b;
}

static GColor prv_overlap_color(GColor hours, GColor seconds, GColor bg) {
  GColor mixed = prv_mix_color(hours, seconds);
  GColor dark = prv_darken_color(mixed);
  if (gcolor_equal(dark, hours) || gcolor_equal(dark, seconds) || gcolor_equal(dark, mixed)) {
    dark = prv_darken_color(dark);
  }
  if (gcolor_equal(dark, bg) || (prv_luma2(dark) == 0 && prv_luma2(bg) >= 4)) {
    if (!gcolor_equal(mixed, bg) && prv_luma2(mixed) > 0) {
      return mixed;
    }
    return prv_luma2(hours) <= prv_luma2(seconds) ? hours : seconds;
  }
  return dark;
}

static GPoint prv_polar(GPoint center, int32_t angle, int radius) {
  return GPoint(center.x + (sin_lookup(angle) * radius / TRIG_MAX_RATIO),
                center.y + (-cos_lookup(angle) * radius / TRIG_MAX_RATIO));
}

static void prv_fill_sector(GContext *ctx, GRect rect, uint16_t thickness,
                            int32_t start, int32_t end, GColor color) {
  if (end <= start) {
    return;
  }
  graphics_context_set_fill_color(ctx, color);
  graphics_fill_radial(ctx, rect, GOvalScaleModeFitCircle, thickness, start, end);
}

static void prv_fill_sweep(GContext *ctx, GRect rect, uint16_t thickness,
                           int32_t start, int32_t end, int32_t sweep_end,
                           GColor color, GColor dim) {
  if (end <= start) {
    return;
  }
  if (sweep_end <= 0) {
    prv_fill_sector(ctx, rect, thickness, start, end, color);
    return;
  }

  const int32_t span = end - start;
  for (int i = 0; i < SWEEP_SLICES; i++) {
    const int32_t a0 = start + span * i / SWEEP_SLICES;
    const int32_t a1 = start + span * (i + 1) / SWEEP_SLICES;
    const int mid = (int)((a0 + a1) / 2);
    prv_fill_sector(ctx, rect, thickness, a0, a1, prv_blend(dim, color, mid, (int)sweep_end));
  }
}

static void prv_draw_beam(GContext *ctx, GPoint center, int32_t angle,
                          int inner_r, int outer_r, GColor color, uint8_t width) {
  graphics_context_set_stroke_color(ctx, color);
  graphics_context_set_stroke_width(ctx, width);
  graphics_draw_line(ctx, prv_polar(center, angle, inner_r),
                     prv_polar(center, angle, outer_r));
}

static void prv_draw_radar_grid(GContext *ctx, GPoint center, int hub_r, int outer_r,
                                GColor ring_color) {
  graphics_context_set_stroke_color(ctx, ring_color);
  graphics_context_set_stroke_width(ctx, 1);

  const int band = outer_r - hub_r;
  for (int i = 1; i <= RANGE_RINGS; i++) {
    graphics_draw_circle(ctx, center, hub_r + band * i / (RANGE_RINGS + 1));
  }
  graphics_draw_circle(ctx, center, outer_r);

  const int32_t cardinal[4] = {0, TRIG_MAX_ANGLE / 4, TRIG_MAX_ANGLE / 2,
                               3 * TRIG_MAX_ANGLE / 4};
  for (int i = 0; i < 4; i++) {
    graphics_draw_line(ctx, prv_polar(center, cardinal[i], hub_r),
                       prv_polar(center, cardinal[i], outer_r));
  }
}

static uint8_t prv_seconds_step(void) {
  if (prv_is_balanced()) {
    return prv_balanced_live() ? 1 : 10;
  }
  const uint8_t step = s_settings.SecondsInterval;
  if (step == 1 || step == 10 || step == 30) {
    return step;
  }
  return 10;
}

static void prv_default_settings(void) {
  s_settings.BackgroundColor = GColorBlack;
  s_settings.TimeColor = GColorWhite;
  s_settings.HoursColor = GColorPictonBlue;
  s_settings.MinutesColor = GColorVividCerulean;
  s_settings.SecondsColor = GColorBlueMoon;
  s_settings.BatterySave = false;
  s_settings.SecondsInterval = 10;
}

static void prv_save_settings(void) {
  persist_write_data(SETTINGS_KEY, &s_settings, sizeof(s_settings));
}

static void prv_load_settings(void) {
  prv_default_settings();
  persist_read_data(SETTINGS_KEY, &s_settings, sizeof(s_settings));
  s_settings.SecondsInterval = prv_sanitize_interval(s_settings.SecondsInterval);
}

static int prv_tuple_int(const Tuple *tuple) {
  if (!tuple) {
    return 0;
  }
  if (tuple->type == TUPLE_CSTRING) {
    int value = 0;
    for (const char *p = tuple->value->cstring; *p >= '0' && *p <= '9'; p++) {
      value = value * 10 + (*p - '0');
    }
    return value;
  }
  switch (tuple->length) {
    case 1:
      return (int)tuple->value->int8;
    case 2:
      return (int)tuple->value->int16;
    default:
      return (int)tuple->value->int32;
  }
}

static void prv_format_time(struct tm *tick_time, char *buffer, size_t length) {
  if (clock_is_24h_style()) {
    strftime(buffer, length, "%H:%M", tick_time);
    return;
  }

  strftime(buffer, length, "%I:%M", tick_time);
  if (buffer[0] == '0') {
    memmove(buffer, buffer + 1, strlen(buffer));
  }
}

static void prv_format_date(struct tm *tick_time, char *buffer, size_t length) {
  strftime(buffer, length, "%a %d", tick_time);
  for (char *p = buffer; *p; p++) {
    if (*p >= 'a' && *p <= 'z') {
      *p = (char)(*p - ('a' - 'A'));
    }
  }
}

static void canvas_update_proc(Layer *layer, GContext *ctx) {
  const GRect full = layer_get_bounds(layer);
  const GRect bounds = layer_get_unobstructed_bounds(layer);

  if (s_sleeping) {
    graphics_context_set_fill_color(ctx, GColorBlack);
    graphics_fill_rect(ctx, full, 0, GCornerNone);
    return;
  }

  graphics_context_set_fill_color(ctx, s_settings.BackgroundColor);
  graphics_fill_rect(ctx, full, 0, GCornerNone);
  graphics_context_set_antialiased(ctx, true);

  const int side = bounds.size.w < bounds.size.h ? bounds.size.w : bounds.size.h;
  int pad = side * SCOPE_PAD_PX / FACE_REF_PX;
  int hub_r = side * HUB_RADIUS_PX / FACE_REF_PX;
  if (pad < SCOPE_PAD_MIN) {
    pad = SCOPE_PAD_MIN;
  }
  if (hub_r < HUB_RADIUS_MIN) {
    hub_r = HUB_RADIUS_MIN;
  }

  const GPoint center = grect_center_point(&bounds);
  int outer_r = side / 2 - pad;
  if (outer_r <= hub_r + 8) {
    outer_r = hub_r + 8;
  }
  const GRect scope = GRect(center.x - outer_r, center.y - outer_r, outer_r * 2, outer_r * 2);
  const uint16_t thickness = (uint16_t)(outer_r - hub_r);
  const GRect content = GRect(center.x - hub_r, center.y - hub_r, hub_r * 2, hub_r * 2);

  time_t now = time(NULL);
  struct tm *tick_time = localtime(&now);

  const int minute = tick_time->tm_min;
  const int step = prv_seconds_step();
  const int second_q = (tick_time->tm_sec / step) * step;
  const int hour_in_12 = tick_time->tm_hour % 12;

  const int32_t hour_angle = prv_progress_angle(hour_in_12 * 60 + minute, 12 * 60);
  const int32_t minute_angle = prv_progress_angle(minute * 60 + second_q, 60 * 60);
  const int32_t second_angle = prv_progress_angle(second_q, 60);
  const int32_t overlap = hour_angle < second_angle ? hour_angle : second_angle;

  const GColor hours_color = s_settings.HoursColor;
  const GColor seconds_color = s_settings.SecondsColor;
  const GColor minutes_color = s_settings.MinutesColor;
  const GColor bg = s_settings.BackgroundColor;
  const GColor overlap_color = prv_overlap_color(hours_color, seconds_color, bg);
  const GColor seconds_dim = prv_blend(bg, seconds_color, 1, 3);
  const GColor grid_color = prv_mix_color(minutes_color, bg);

  if (hour_angle > overlap) {
    prv_fill_sector(ctx, scope, thickness, overlap, hour_angle, hours_color);
  }
  if (second_angle > overlap) {
    prv_fill_sweep(ctx, scope, thickness, overlap, second_angle, second_angle,
                   seconds_color, seconds_dim);
  }
  prv_fill_sector(ctx, scope, thickness, 0, overlap, overlap_color);

  prv_draw_radar_grid(ctx, center, hub_r, outer_r, grid_color);
  prv_draw_beam(ctx, center, hour_angle, hub_r, outer_r - 6, hours_color, 3);
  prv_draw_beam(ctx, center, minute_angle, hub_r, outer_r - 2, minutes_color, 2);
  if (second_angle > 0) {
    prv_draw_beam(ctx, center, second_angle, hub_r, outer_r, seconds_color, 2);
  }

  graphics_context_set_fill_color(ctx, bg);
  graphics_fill_circle(ctx, center, hub_r - 1);
  graphics_context_set_stroke_color(ctx, grid_color);
  graphics_context_set_stroke_width(ctx, 1);
  graphics_draw_circle(ctx, center, hub_r);

  static char time_buffer[8];
  static char date_buffer[16];
  prv_format_time(tick_time, time_buffer, sizeof(time_buffer));
  prv_format_date(tick_time, date_buffer, sizeof(date_buffer));

  const GFont time_font = fonts_get_system_font(FONT_KEY_LECO_42_NUMBERS);
  const GFont date_font = fonts_get_system_font(FONT_KEY_GOTHIC_18);

  const GSize time_size = graphics_text_layout_get_content_size(
      time_buffer, time_font, content, GTextOverflowModeTrailingEllipsis, GTextAlignmentCenter);
  const GSize date_size = graphics_text_layout_get_content_size(
      date_buffer, date_font, content, GTextOverflowModeTrailingEllipsis, GTextAlignmentCenter);

  const int stack_h = time_size.h + date_size.h + TIME_DATE_GAP;
  int time_y = content.origin.y + (content.size.h - stack_h) / 2;
  if (time_y < content.origin.y) {
    time_y = content.origin.y;
  }

  const GRect time_rect = GRect(content.origin.x, time_y, content.size.w, time_size.h);
  const GRect date_rect = GRect(content.origin.x, time_y + time_size.h + TIME_DATE_GAP,
                                content.size.w, date_size.h);

  graphics_context_set_text_color(ctx, s_settings.TimeColor);
  graphics_draw_text(ctx, time_buffer, time_font, time_rect,
                     GTextOverflowModeTrailingEllipsis, GTextAlignmentCenter, NULL);
  graphics_draw_text(ctx, date_buffer, date_font, date_rect,
                     GTextOverflowModeTrailingEllipsis, GTextAlignmentCenter, NULL);
}

static void prv_mark_dirty(void) {
  if (s_canvas) {
    layer_mark_dirty(s_canvas);
  }
}

static void prv_cancel_seconds_timer(void) {
  if (s_seconds_timer) {
    app_timer_cancel(s_seconds_timer);
    s_seconds_timer = NULL;
  }
}

static void prv_set_ticking(bool on) {
  if (on && !s_ticking) {
    tick_timer_service_subscribe(MINUTE_UNIT, tick_handler);
    s_ticking = true;
  } else if (!on && s_ticking) {
    tick_timer_service_unsubscribe();
    s_ticking = false;
  }
}

static bool prv_is_plugged(void) {
  return battery_state_service_peek().is_plugged;
}

static int prv_abs_i(int value) {
  return value < 0 ? -value : value;
}

static bool prv_accel_still(const AccelData *now, const AccelData *prev) {
  return prv_abs_i(now->x - prev->x) < STILL_DELTA_MG &&
         prv_abs_i(now->y - prev->y) < STILL_DELTA_MG &&
         prv_abs_i(now->z - prev->z) < STILL_DELTA_MG;
}

static void prv_enter_sleep(void) {
  if (s_sleeping) {
    return;
  }
  s_sleeping = true;
  prv_cancel_seconds_timer();
  prv_set_ticking(false);
  if (s_window) {
    window_set_background_color(s_window, GColorBlack);
  }
  prv_mark_dirty();
}

static void prv_exit_sleep(void) {
  s_sleeping = false;
  s_still_minutes = 0;
  s_have_accel = false;
  if (s_window) {
    window_set_background_color(s_window, s_settings.BackgroundColor);
  }
  prv_set_ticking(true);
  prv_schedule_seconds_timer();
  prv_mark_dirty();
}

static void prv_check_idle(void) {
  if (!s_settings.BatterySave || s_sleeping) {
    return;
  }

  if (prv_is_plugged()) {
    prv_enter_sleep();
    return;
  }

  AccelData data;
  if (accel_service_peek(&data) != 0 || data.did_vibrate) {
    return;
  }

  if (s_have_accel && prv_accel_still(&data, &s_last_accel)) {
    if (s_still_minutes < 255) {
      s_still_minutes++;
    }
    if (s_still_minutes >= STILL_MINUTES_TO_SLEEP) {
      prv_enter_sleep();
      return;
    }
  } else {
    s_still_minutes = 0;
  }

  s_last_accel = data;
  s_have_accel = true;
}

static void prv_seconds_timer_callback(void *context);

static void prv_schedule_seconds_timer(void) {
  prv_cancel_seconds_timer();
  if (s_sleeping) {
    return;
  }

  const int step = prv_seconds_step();
  time_t now = 0;
  uint16_t ms = 0;
  time_ms(&now, &ms);
  struct tm *tick_time = localtime(&now);
  int remainder = tick_time->tm_sec % step;
  int wait_sec = step - remainder;
  if (wait_sec <= 0) {
    wait_sec = step;
  }

  uint32_t wait_ms = (uint32_t)wait_sec * 1000;
  if (wait_ms > ms) {
    wait_ms -= ms;
  }
  if (wait_ms == 0) {
    wait_ms = 1;
  }

  s_seconds_timer = app_timer_register(wait_ms, prv_seconds_timer_callback, NULL);
}

static void prv_seconds_timer_callback(void *context) {
  (void)context;
  s_seconds_timer = NULL;
  if (s_sleeping) {
    return;
  }
  prv_mark_dirty();
  prv_schedule_seconds_timer();
}

static void tick_handler(struct tm *tick_time, TimeUnits units_changed) {
  (void)tick_time;
  (void)units_changed;
  prv_mark_dirty();
  prv_check_idle();
  if (!s_sleeping) {
    prv_schedule_seconds_timer();
  }
}

static void prv_note_flick(void) {
  s_flick_until = time(NULL) + FLICK_LIVE_SECONDS;
}

static void prv_tap_handler(AccelAxisType axis, int32_t direction) {
  (void)axis;
  (void)direction;
  s_still_minutes = 0;
  s_have_accel = false;

  if (prv_is_balanced()) {
    prv_note_flick();
  }

  if (s_settings.BatterySave && s_sleeping && !prv_is_plugged()) {
    prv_exit_sleep();
    return;
  }

  if (prv_is_balanced() && !s_sleeping) {
    prv_schedule_seconds_timer();
    prv_mark_dirty();
  }
}

static void prv_backlight_handler(bool on) {
  s_backlight_on = on;
  if (!prv_is_balanced() || s_sleeping) {
    return;
  }
  prv_schedule_seconds_timer();
  prv_mark_dirty();
}

static void prv_battery_handler(BatteryChargeState charge) {
  if (!s_settings.BatterySave) {
    return;
  }
  if (charge.is_plugged) {
    prv_enter_sleep();
  } else if (s_sleeping) {
    prv_exit_sleep();
  }
}

static void prv_sync_event_services(void) {
  const bool need_tap = s_settings.BatterySave || prv_is_balanced();
  const bool need_battery = s_settings.BatterySave;
  const bool need_backlight = prv_is_balanced();

  if (need_tap && !s_tap_subscribed) {
    accel_tap_service_subscribe(prv_tap_handler);
    s_tap_subscribed = true;
  } else if (!need_tap && s_tap_subscribed) {
    accel_tap_service_unsubscribe();
    s_tap_subscribed = false;
  }

  if (need_battery && !s_battery_subscribed) {
    battery_state_service_subscribe(prv_battery_handler);
    s_battery_subscribed = true;
  } else if (!need_battery && s_battery_subscribed) {
    battery_state_service_unsubscribe();
    s_battery_subscribed = false;
  }

  if (need_backlight && !s_backlight_subscribed) {
    backlight_service_subscribe(prv_backlight_handler);
    s_backlight_subscribed = true;
    s_backlight_on = light_is_on();
  } else if (!need_backlight && s_backlight_subscribed) {
    backlight_service_unsubscribe();
    s_backlight_subscribed = false;
    s_backlight_on = false;
    s_flick_until = 0;
  }
}

static void prv_apply_power_mode(void) {
  prv_sync_event_services();

  if (!s_settings.BatterySave) {
    s_still_minutes = 0;
    s_have_accel = false;
  }

  if (s_settings.BatterySave) {
    if (prv_is_plugged()) {
      prv_enter_sleep();
      return;
    }
    if (s_sleeping) {
      return;
    }
  } else if (s_sleeping) {
    prv_exit_sleep();
    return;
  }

  prv_set_ticking(true);
  prv_schedule_seconds_timer();
}

static void prv_inbox_received(DictionaryIterator *iter, void *context) {
  (void)context;
  bool changed = false;

  Tuple *bg = dict_find(iter, MESSAGE_KEY_BackgroundColor);
  if (bg) {
    s_settings.BackgroundColor = prv_tuple_color(bg);
    changed = true;
  }
  Tuple *time_color = dict_find(iter, MESSAGE_KEY_TimeColor);
  if (time_color) {
    s_settings.TimeColor = prv_tuple_color(time_color);
    changed = true;
  }
  Tuple *hours = dict_find(iter, MESSAGE_KEY_HoursColor);
  if (hours) {
    s_settings.HoursColor = prv_tuple_color(hours);
    changed = true;
  }
  Tuple *minutes = dict_find(iter, MESSAGE_KEY_MinutesColor);
  if (minutes) {
    s_settings.MinutesColor = prv_tuple_color(minutes);
    changed = true;
  }
  Tuple *seconds = dict_find(iter, MESSAGE_KEY_SecondsColor);
  if (seconds) {
    s_settings.SecondsColor = prv_tuple_color(seconds);
    changed = true;
  }
  Tuple *interval = dict_find(iter, MESSAGE_KEY_SecondsInterval);
  if (interval) {
    s_settings.SecondsInterval = prv_parse_interval_tuple(interval);
    changed = true;
  }
  Tuple *battery_save = dict_find(iter, MESSAGE_KEY_BatterySave);
  if (battery_save) {
    s_settings.BatterySave = prv_tuple_int(battery_save) != 0;
    changed = true;
  }

  if (changed) {
    prv_save_settings();
    if (s_window) {
      window_set_background_color(s_window, s_settings.BackgroundColor);
    }
    prv_apply_power_mode();
    prv_mark_dirty();
  }
}

static void prv_unobstructed_change(AnimationProgress progress, void *context) {
  (void)progress;
  (void)context;
  prv_mark_dirty();
}

static void prv_unobstructed_did_change(void *context) {
  (void)context;
  prv_mark_dirty();
}

static void window_load(Window *window) {
  Layer *root = window_get_root_layer(window);
  const GRect bounds = layer_get_bounds(root);

  window_set_background_color(window, s_settings.BackgroundColor);

  s_canvas = layer_create(bounds);
  layer_set_update_proc(s_canvas, canvas_update_proc);
  layer_add_child(root, s_canvas);

  UnobstructedAreaHandlers handlers = {
    .change = prv_unobstructed_change,
    .did_change = prv_unobstructed_did_change
  };
  unobstructed_area_service_subscribe(handlers, NULL);
}

static void window_unload(Window *window) {
  (void)window;
  unobstructed_area_service_unsubscribe();
  layer_destroy(s_canvas);
  s_canvas = NULL;
}

static void init(void) {
  prv_load_settings();

  s_window = window_create();
  window_set_window_handlers(s_window, (WindowHandlers) {
    .load = window_load,
    .unload = window_unload
  });
  window_stack_push(s_window, true);

  app_message_register_inbox_received(prv_inbox_received);
  app_message_open(256, 256);

  prv_apply_power_mode();
}

static void deinit(void) {
  prv_cancel_seconds_timer();
  prv_set_ticking(false);
  if (s_tap_subscribed) {
    accel_tap_service_unsubscribe();
    s_tap_subscribed = false;
  }
  if (s_battery_subscribed) {
    battery_state_service_unsubscribe();
    s_battery_subscribed = false;
  }
  if (s_backlight_subscribed) {
    backlight_service_unsubscribe();
    s_backlight_subscribed = false;
  }
  app_message_deregister_callbacks();
  window_destroy(s_window);
}

int main(void) {
  init();
  app_event_loop();
  deinit();
}
