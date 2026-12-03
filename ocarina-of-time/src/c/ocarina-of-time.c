#include <pebble.h>

static Window *s_main_window;

// Convenience macros
#define ANG_TO_X(r, a) ((r) * cos_lookup((a) - DEG_TO_TRIGANGLE(90)) / TRIG_MAX_RATIO)
#define ANG_TO_Y(r, a) ((r) * sin_lookup((a) - DEG_TO_TRIGANGLE(90)) / TRIG_MAX_RATIO)

// Time
static uint8_t s_minute, s_hour;

// Background
#define BG_WIDTH (PBL_DISPLAY_WIDTH)
#define BG_HEIGHT (PBL_DISPLAY_HEIGHT)
static BitmapLayer *s_bg_bmap_layer;
static GBitmap *s_bg_bmap;

// Medallions
#define MEDALLION_WIDTH 34
#define MEDALLION_HEIGHT 34
#define MEDALLION_COUNT 6
#define MEDALLION_ANGLE_OFFSET 0
#define MEDALLION_ANGLE DEG_TO_TRIGANGLE(60)
#define MEDALLION_RADIUS 17
#if defined(PBL_ROUND)
#define MEDALLION_INSET (MEDALLION_RADIUS + 2)
#else
#define MEDALLION_INSET (MEDALLION_RADIUS - 9)
#endif
static const uint32_t MEDALLION_IDS[MEDALLION_COUNT] = 
{
  RESOURCE_ID_MEDALLION_LIGHT,  
  RESOURCE_ID_MEDALLION_FOREST,
  RESOURCE_ID_MEDALLION_FIRE,
  RESOURCE_ID_MEDALLION_WATER,
  RESOURCE_ID_MEDALLION_SPIRIT,
  RESOURCE_ID_MEDALLION_SHADOW
};
static BitmapLayer *s_medallion_bmap_layers[MEDALLION_COUNT] = {NULL, NULL, NULL, NULL, NULL, NULL};
static GBitmap *s_medallion_bmaps[MEDALLION_COUNT] = {NULL, NULL, NULL, NULL, NULL, NULL};

// Ticks
#define TICK_OUTER_RADIUS 8
#define TICK_INNER_RADIUS 6
#define TICK_COUNT 6
#define TICK_ANGLE_OFFSET DEG_TO_TRIGANGLE(30)
#define TICK_ANGLE DEG_TO_TRIGANGLE(60)
#define TICK_INSET (MEDALLION_INSET)
#define TICK_SHADOW_X 2
#define TICK_SHADOW_Y 1
static Layer *s_tick_layer;

// Hands
#define MINUTE_HAND_INSET (TICK_INSET) // Width is always shorter than height... right?
#define HOUR_HAND_INSET ((PBL_DISPLAY_WIDTH - ((PBL_DISPLAY_WIDTH - (MINUTE_HAND_INSET * 2)) * 3 / 4)) / 2)
#define HOUR_HAND_LENGTH ((PBL_DISPLAY_WIDTH - (HOUR_HAND_INSET * 2)) / 2)
#define HOUR_HAND_OUTER_WIDTH 9
#define HOUR_HAND_INNER_WIDTH 5
#define MINUTE_HAND_OUTER_WIDTH 9
#define MINUTE_HAND_INNER_WIDTH 5
#define MINUTE_HAND_LENGTH ((PBL_DISPLAY_WIDTH - (MINUTE_HAND_INSET * 2)) / 2)
#define HAND_SHADOW_X 2
#define HAND_SHADOW_Y 1
#define HAND_X_OFFSET (-1)
#define HAND_Y_OFFSET (-1)
static Layer *s_hands_layer;
#define DEBUG_HANDS false

// Heart (Battery)
#define HEART_WIDTH 28
#define HEART_HEIGHT 24
static BitmapLayer *s_heart_bmap_layer;
static GBitmap *s_heart_bmap;

static void draw_ticks(Layer *layer, GContext *ctx)
{
  graphics_context_set_antialiased(ctx, false);

  GRect tick_bounds = GRect(
    TICK_INSET, 
    TICK_INSET, 
    PBL_DISPLAY_WIDTH - (TICK_INSET * 2),
    PBL_DISPLAY_HEIGHT - (TICK_INSET * 2)
  );

  for (uint8_t i = 0; i < TICK_COUNT; i++)
  {
    GPoint tick_point = gpoint_from_polar(
      tick_bounds,
      GOvalScaleModeFitCircle,
      i * TICK_ANGLE + TICK_ANGLE_OFFSET
    );

    GPoint tick_shadow_point = GPoint(
      tick_point.x + TICK_SHADOW_X,
      tick_point.y + TICK_SHADOW_Y
    );
    
    // Tick shadow
    graphics_context_set_fill_color(ctx, GColorBlack);
    graphics_fill_circle(ctx, tick_shadow_point, TICK_OUTER_RADIUS);
    // Tick itself
    graphics_context_set_fill_color(ctx, GColorWhite);
    graphics_fill_circle(ctx, tick_point, TICK_OUTER_RADIUS);
    graphics_context_set_fill_color(ctx, GColorBlack);
    graphics_fill_circle(ctx, tick_point, TICK_INNER_RADIUS);
    graphics_context_set_fill_color(ctx, GColorWhite);
    graphics_fill_circle(ctx, tick_point, TICK_INNER_RADIUS-1);
  }
}

static void draw_hands(Layer *layer, GContext *ctx)
{
  graphics_context_set_antialiased(ctx, true);

  // Origins
  GPoint hour_origin = GPoint(
    PBL_DISPLAY_WIDTH / 2 + HAND_X_OFFSET, 
    PBL_DISPLAY_HEIGHT / 2 + HAND_Y_OFFSET
  );
  GPoint minute_origin = GPoint(
    PBL_DISPLAY_WIDTH / 2 + HAND_X_OFFSET, 
    PBL_DISPLAY_HEIGHT / 2 + HAND_Y_OFFSET
  );
  // - Shadow Origins
  GPoint hour_shadow_origin = GPoint(
    hour_origin.x + HAND_SHADOW_X,
    hour_origin.y + HAND_SHADOW_Y
  );
  GPoint minute_shadow_origin = GPoint(
    minute_origin.x + HAND_SHADOW_X,
    minute_origin.y + HAND_SHADOW_Y
  );

  // Endpoints
  // - Hour
  int32_t hour_angle = TRIG_MAX_ANGLE * s_hour / 12 + TRIG_MAX_ANGLE / 12 * s_minute / 60;
  GPoint hour_endpoint = GPoint(
    hour_origin.x + ANG_TO_X(HOUR_HAND_LENGTH, hour_angle),
    hour_origin.y + ANG_TO_Y(HOUR_HAND_LENGTH, hour_angle)
  );
  printf("  %d, %d", hour_endpoint.x, hour_endpoint.y);
  GPoint hour_shadow_endpoint = GPoint(
    hour_endpoint.x + HAND_SHADOW_X,
    hour_endpoint.y + HAND_SHADOW_Y
  );
  // - Minute
  int32_t minute_angle = TRIG_MAX_ANGLE * s_minute / 60;
  GPoint minute_endpoint = GPoint(
    minute_origin.x + ANG_TO_X(MINUTE_HAND_LENGTH, minute_angle),
    minute_origin.y + ANG_TO_Y(MINUTE_HAND_LENGTH, minute_angle)
  );
  GPoint minute_shadow_endpoint = GPoint(
    minute_endpoint.x + HAND_SHADOW_X,
    minute_endpoint.y + HAND_SHADOW_Y
  );

  // Hour Hand
  // - Shadow
  graphics_context_set_stroke_width(ctx, HOUR_HAND_OUTER_WIDTH);
  graphics_context_set_stroke_color(ctx, GColorBlack);
  graphics_draw_line(ctx, hour_shadow_origin, hour_shadow_endpoint);
  // - Outer
  graphics_context_set_stroke_width(ctx, HOUR_HAND_OUTER_WIDTH);
  graphics_context_set_stroke_color(ctx, GColorWhite);
  graphics_draw_line(ctx, hour_origin, hour_endpoint);
  // - Inner
  graphics_context_set_stroke_width(ctx, HOUR_HAND_INNER_WIDTH);
  graphics_context_set_stroke_color(ctx, GColorBlack);
  graphics_draw_line(ctx, hour_origin, hour_endpoint);
  // Minute Hand
  // - Shadow
  graphics_context_set_stroke_width(ctx, MINUTE_HAND_OUTER_WIDTH);
  graphics_context_set_stroke_color(ctx, GColorBlack);
  graphics_draw_line(ctx, minute_shadow_origin, minute_shadow_endpoint);
  // - Outer
  graphics_context_set_stroke_width(ctx, MINUTE_HAND_OUTER_WIDTH);
  graphics_context_set_stroke_color(ctx, GColorWhite);
  graphics_draw_line(ctx, minute_origin, minute_endpoint);
  // - Inner
  graphics_context_set_stroke_width(ctx, MINUTE_HAND_INNER_WIDTH);
  graphics_context_set_stroke_color(ctx, GColorBlack);
  graphics_draw_line(ctx, minute_origin, minute_endpoint);
}

static void draw_battery(BatteryChargeState state) {
  if (s_heart_bmap != NULL)
  {
    gbitmap_destroy(s_heart_bmap);
  }
  if (state.charge_percent > 80)
  {
    s_heart_bmap = gbitmap_create_with_resource(state.is_charging ? RESOURCE_ID_CHARGE_4_4 : RESOURCE_ID_HEART_4_4);
  }
  else if (state.charge_percent > 60)
  {
    s_heart_bmap = gbitmap_create_with_resource(state.is_charging ? RESOURCE_ID_CHARGE_3_4 : RESOURCE_ID_HEART_3_4);
  }
  else if (state.charge_percent > 40)
  {
    s_heart_bmap = gbitmap_create_with_resource(state.is_charging ? RESOURCE_ID_CHARGE_2_4 : RESOURCE_ID_HEART_2_4);
  }
  else if (state.charge_percent > 20)
  {
    s_heart_bmap = gbitmap_create_with_resource(state.is_charging ? RESOURCE_ID_CHARGE_1_4 : RESOURCE_ID_HEART_1_4);
  }
  else
  {
    s_heart_bmap = gbitmap_create_with_resource(state.is_charging ? RESOURCE_ID_CHARGE_0_4 : RESOURCE_ID_HEART_0_4);
  }
  bitmap_layer_set_bitmap(s_heart_bmap_layer, s_heart_bmap);
}

static void main_window_load(Window *window)
{
  Layer *window_layer = window_get_root_layer(window);
  GRect bounds = layer_get_bounds(window_layer);
  
  // bg
  GRect bg_rect = GRect(
    (PBL_DISPLAY_WIDTH - BG_WIDTH) / 2,
    (PBL_DISPLAY_HEIGHT - BG_HEIGHT) / 2,
    BG_WIDTH,
    BG_HEIGHT
  );
  s_bg_bmap_layer = bitmap_layer_create(bg_rect);
  s_bg_bmap = gbitmap_create_with_resource(RESOURCE_ID_BG);
  bitmap_layer_set_bitmap(s_bg_bmap_layer, s_bg_bmap);
  layer_add_child(window_layer, bitmap_layer_get_layer(s_bg_bmap_layer));

  // medallions
  GRect medallion_bounds = GRect(
    MEDALLION_INSET, 
    MEDALLION_INSET, 
    PBL_DISPLAY_WIDTH - (MEDALLION_INSET * 2),
    PBL_DISPLAY_HEIGHT - (MEDALLION_INSET * 2)
  );
  for (uint8_t i = 0; i < MEDALLION_COUNT; i++)
  {
    GRect medallion_rect = grect_centered_from_polar(
      medallion_bounds, 
      GOvalScaleModeFitCircle, 
      i * MEDALLION_ANGLE + MEDALLION_ANGLE_OFFSET, 
      GSize(MEDALLION_WIDTH, MEDALLION_HEIGHT)
    );
    s_medallion_bmap_layers[i] = bitmap_layer_create(medallion_rect);
    s_medallion_bmaps[i] = gbitmap_create_with_resource(MEDALLION_IDS[i]);
    bitmap_layer_set_bitmap(s_medallion_bmap_layers[i], s_medallion_bmaps[i]);
    bitmap_layer_set_compositing_mode(s_medallion_bmap_layers[i], GCompOpSet);
    layer_add_child(window_layer, bitmap_layer_get_layer(s_medallion_bmap_layers[i]));
  }

  // ticks
  s_tick_layer = layer_create(GRect(0, 0, PBL_DISPLAY_WIDTH, PBL_DISPLAY_HEIGHT));
  layer_set_update_proc(s_tick_layer, draw_ticks);
  layer_add_child(window_layer, s_tick_layer);
  
  // hands
  s_hands_layer = layer_create(GRect(0, 0, PBL_DISPLAY_WIDTH, PBL_DISPLAY_HEIGHT));
  layer_set_update_proc(s_hands_layer, draw_hands);
  layer_add_child(window_layer, s_hands_layer);

  // heart
  GRect heart_rect = GRect(
    (PBL_DISPLAY_WIDTH - HEART_WIDTH) / 2,
    (PBL_DISPLAY_HEIGHT - HEART_HEIGHT) / 2,
    HEART_WIDTH,
    HEART_HEIGHT
  );
  s_heart_bmap_layer = bitmap_layer_create(heart_rect);
  s_heart_bmap = gbitmap_create_with_resource(RESOURCE_ID_HEART_4_4);
  bitmap_layer_set_compositing_mode(s_heart_bmap_layer, GCompOpSet);
  bitmap_layer_set_bitmap(s_heart_bmap_layer, s_heart_bmap);
  layer_add_child(window_layer, bitmap_layer_get_layer(s_heart_bmap_layer));
}

static void main_window_unload(Window *window)
{
  // unload layers
  if (s_tick_layer != NULL)
  {
    layer_destroy(s_tick_layer);
  }
  if (s_hands_layer != NULL)
  {
    layer_destroy(s_hands_layer);
  }

  // unload bitmap layers
  if (s_bg_bmap_layer != NULL)
  {
    bitmap_layer_destroy(s_bg_bmap_layer);
  }
  for (uint8_t i = 0; i < MEDALLION_COUNT; i++)
  {
    if (s_medallion_bmap_layers[i])
    {
      bitmap_layer_destroy(s_medallion_bmap_layers[i]);
    }
  }
  if (s_heart_bmap_layer != NULL)
  {
    bitmap_layer_destroy(s_heart_bmap_layer);
  }

  // unload gbitmaps
  if (s_bg_bmap != NULL)
  {
    gbitmap_destroy(s_bg_bmap);
  }
  for (uint8_t i = 0; i < MEDALLION_COUNT; i++)
  {
    if (s_medallion_bmaps[i])
    {
      gbitmap_destroy(s_medallion_bmaps[i]);
    }
  }
  if (s_heart_bmap != NULL)
  {
    gbitmap_destroy(s_heart_bmap);
  }
}

static void update_time()
{
  time_t temp = time(NULL);
  struct tm *tick_time = localtime(&temp);

  if (DEBUG_HANDS)
  {
    s_hour = tick_time->tm_min % 12;
    s_minute = tick_time->tm_sec;
    
  }
  else
  {
    s_hour = tick_time->tm_hour % 12;
    s_minute = tick_time->tm_min;
  }
  layer_mark_dirty(s_hands_layer);
}

static void tick_handler(struct tm *tick_time, TimeUnits units_changes)
{
  update_time(); // display the time
}

static void init()
{
  // setup window
  s_main_window = window_create();

  window_set_window_handlers(s_main_window, 
    (WindowHandlers) 
    {
      .load = main_window_load,
      .unload = main_window_unload
    }
  );

  window_set_background_color(s_main_window, GColorCyan);

  window_stack_push(s_main_window, true);

  // minute tick
  if (DEBUG_HANDS)
  {
    tick_timer_service_subscribe(SECOND_UNIT, tick_handler);
  }
  else
  {
    tick_timer_service_subscribe(MINUTE_UNIT, tick_handler);
  }
  update_time();
  // battery
  battery_state_service_subscribe(draw_battery);
  draw_battery(battery_state_service_peek());
}

static void deinit()
{
  window_destroy(s_main_window);
}

int main(void)
{
  init();
  app_event_loop();
  deinit();
}