#include <pebble.h>

static Window *s_main_window;

#define Y_OFFSET (PBL_DISPLAY_HEIGHT - 260) / 2
#define X_OFFSET (PBL_DISPLAY_WIDTH - 260) / 2

// Time
static uint8_t s_minute, s_hour;

// Background
static BitmapLayer *s_bg_bmap_layer;
static GBitmap *s_bg_bmap;

// Medallions
#define MEDALLION_WIDTH 32
#define MEDALLION_HEIGHT 32
#define MEDALLION_COUNT 6
#define MEDALLION_ANGLE_OFFSET 0
#define MEDALLION_ANGLE DEG_TO_TRIGANGLE(60)
#define MEDALLION_RADIUS 15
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
static Layer *s_tick_layer;

// Hands
#define MINUTE_HAND_INSET (TICK_INSET) // Width is always shorter than height... right?
#define HOUR_HAND_INSET ((PBL_DISPLAY_WIDTH - ((PBL_DISPLAY_WIDTH - (MINUTE_HAND_INSET * 2)) * 3 / 4)) / 2)
#define HOUR_HAND_OUTER_WIDTH 8
#define HOUR_HAND_INNER_WIDTH 6
#define MINUTE_HAND_OUTER_WIDTH 8
#define MINUTE_HAND_INNER_WIDTH 6
static Layer *s_hands_layer;

// Heart (Battery)
#define HEART_WIDTH 22
#define HEART_HEIGHT 20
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
    
    graphics_context_set_fill_color(ctx, GColorWhite);
    graphics_fill_circle(ctx, tick_point, TICK_OUTER_RADIUS);
    graphics_context_set_fill_color(ctx, GColorDarkGray);
    graphics_fill_circle(ctx, tick_point, TICK_INNER_RADIUS+1);
    graphics_context_set_fill_color(ctx, GColorBlack);
    graphics_fill_circle(ctx, tick_point, TICK_INNER_RADIUS);
    graphics_context_set_fill_color(ctx, GColorWhite);
    graphics_fill_circle(ctx, tick_point, TICK_INNER_RADIUS-1);
  }
}

static void draw_hands(Layer *layer, GContext *ctx)
{
  graphics_context_set_antialiased(ctx, true);

  // Calculate all of the positions
  int32_t hour_angle = TRIG_MAX_ANGLE * s_hour / 12 + TRIG_MAX_ANGLE / 12 * s_minute / 60;
  int32_t minute_angle = TRIG_MAX_ANGLE * s_minute / 60;
  GRect hour_bounds = GRect(
    HOUR_HAND_INSET, 
    HOUR_HAND_INSET, 
    PBL_DISPLAY_WIDTH - (HOUR_HAND_INSET * 2),
    PBL_DISPLAY_HEIGHT - (HOUR_HAND_INSET * 2)
  );
  GRect minute_bounds = GRect(
    MINUTE_HAND_INSET, 
    MINUTE_HAND_INSET, 
    PBL_DISPLAY_WIDTH - (MINUTE_HAND_INSET * 2),
    PBL_DISPLAY_HEIGHT - (MINUTE_HAND_INSET * 2)
  );
  GPoint hour_origin = grect_center_point(&hour_bounds);
  GPoint minute_origin = grect_center_point(&minute_bounds);

  GPoint hour_endpoint = gpoint_from_polar(hour_bounds, GOvalScaleModeFitCircle, hour_angle);
  GPoint minute_endpoint = gpoint_from_polar(minute_bounds, GOvalScaleModeFitCircle, minute_angle);

  // Hour Hand
  // - Outer
  graphics_context_set_stroke_width(ctx, HOUR_HAND_OUTER_WIDTH);
  graphics_context_set_stroke_color(ctx, GColorWhite);
  graphics_draw_line(ctx, hour_origin, hour_endpoint);
  // - Inner
  graphics_context_set_stroke_width(ctx, HOUR_HAND_INNER_WIDTH);
  graphics_context_set_stroke_color(ctx, GColorBlack);
  graphics_draw_line(ctx, hour_origin, hour_endpoint);
  // Minute Hand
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
  s_bg_bmap_layer = bitmap_layer_create(GRect(0 + X_OFFSET, 0 + Y_OFFSET, 260, 260));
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

  s_hour = tick_time->tm_hour % 12;
  s_minute = tick_time->tm_min;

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
  tick_timer_service_subscribe(MINUTE_UNIT, tick_handler);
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