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
static uint32_t BG_IDS[12] = {
  RESOURCE_ID_BG_TEMPLE, // 12
  RESOURCE_ID_BG_TEMPLE, // 1
  RESOURCE_ID_BG_TEMPLE, // 2
  RESOURCE_ID_BG_TEMPLE, // 3
  RESOURCE_ID_BG_TEMPLE, // 4
  RESOURCE_ID_BG_TEMPLE, // 5
  RESOURCE_ID_BG_TEMPLE, // 6
  RESOURCE_ID_BG_TEMPLE, // 7
  RESOURCE_ID_BG_TEMPLE, // 8
  RESOURCE_ID_BG_FIELD,  // 9
  RESOURCE_ID_BG_TEMPLE, // 10
  RESOURCE_ID_BG_TEMPLE  // 11
};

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

// Date Box
#if defined(PBL_PLATFORM_GABBRO) || defined(PBL_PLATFORM_EMERY)
#define DATE_BOX_WIDTH 58
#define DATE_BOX_HEIGHT 25
#define DATE_BOX_ANGLE_TOP 45
#define DATE_BOX_ANGLE_BOTTOM 135
// - Days/Numbers
#define DAY_X_OFFSET 7
#define DAY_Y_OFFSET 5
#define DATE_X_OFFSET 29
#define DATE_Y_OFFSET 5
#define DATE_2_X_OFFSET 41
#define DATE_2_Y_OFFSET 5
#define DAY_WIDTH 15
#define DAY_HEIGHT 15
#define DATE_WIDTH 10
#define DATE_HEIGHT 15
#else
#define DATE_BOX_WIDTH 50
#define DATE_BOX_HEIGHT 22
#define DATE_BOX_ANGLE_TOP 30
#define DATE_BOX_ANGLE_BOTTOM 150
// - Letters/Numbers
#define DAY_X_OFFSET 7
#define DAY_Y_OFFSET 5
#define DATE_X_OFFSET 25
#define DATE_Y_OFFSET 5
#define DATE_2_X_OFFSET 35
#define DATE_2_Y_OFFSET 5
#define DAY_WIDTH 11
#define DAY_HEIGHT 12
#define DATE_WIDTH 8
#define DATE_HEIGHT 12
#endif
#if defined(PBL_PLATFORM_GABBRO) || defined(PBL_PLATFORM_EMERY)
#define DATE_BOX_INSET (MEDALLION_INSET + MEDALLION_RADIUS + DATE_BOX_WIDTH / 2)
#else
#define DATE_BOX_INSET (MEDALLION_INSET + MEDALLION_RADIUS + DATE_BOX_HEIGHT / 2)
#endif
static BitmapLayer *s_date_box_bmap_layer;
static GBitmap *s_date_box_bmap;
static BitmapLayer *s_day_bmap_layer;
static GBitmap *s_day_bmap;
static BitmapLayer *s_date_bmap_layer, *s_date_2_bmap_layer;
static GBitmap *s_date_bmap, *s_date_2_bmap;

// Heart (Battery)
#define HEART_WIDTH 28
#define HEART_HEIGHT 24
static BitmapLayer *s_heart_bmap_layer;
static GBitmap *s_heart_bmap;
// Heart Fill
#define HEART_FILL_WIDTH 20
#define HEART_FILL_HEIGHT 20
#define HEART_FILL_X_OFFSET ((HEART_WIDTH - HEART_FILL_WIDTH) / 2)
#define HEART_FILL_Y_OFFSET ((HEART_HEIGHT - HEART_FILL_HEIGHT) / 2)
static BitmapLayer *s_heart_fill_bmap_layer;
static GBitmap *s_heart_fill_bmap;
#define NUM_CHARGE_LEVELS 9
static uint32_t CHARGE_IDS[NUM_CHARGE_LEVELS] = {
  RESOURCE_ID_HEART_0_8,
  RESOURCE_ID_HEART_1_8,
  RESOURCE_ID_HEART_2_8,
  RESOURCE_ID_HEART_3_8,
  RESOURCE_ID_HEART_4_8,
  RESOURCE_ID_HEART_5_8,
  RESOURCE_ID_HEART_6_8,
  RESOURCE_ID_HEART_7_8,
  RESOURCE_ID_HEART_8_8
};
// No Bluetooth Symbol
#define NO_BT_WIDTH 15
#define NO_BT_HEIGHT 14
#define NO_BT_X_OFFSET (HEART_WIDTH / 2 + 2)
#define NO_BT_Y_OFFSET 1
static BitmapLayer *s_no_bt_bmap_layer;
static GBitmap *s_no_bt_bmap;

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

static void draw_face(Layer *layer, GContext *ctx)
{
  // Calc angles
  int32_t hour_angle = TRIG_MAX_ANGLE * s_hour / 12 + TRIG_MAX_ANGLE / 12 * s_minute / 60;
  int32_t minute_angle = TRIG_MAX_ANGLE * s_minute / 60;

  // Calc Origins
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

  // Calc Endpoints
  // - Hour
  GPoint hour_endpoint = GPoint(
    hour_origin.x + ANG_TO_X(HOUR_HAND_LENGTH, hour_angle),
    hour_origin.y + ANG_TO_Y(HOUR_HAND_LENGTH, hour_angle)
  );
  GPoint hour_shadow_endpoint = GPoint(
    hour_endpoint.x + HAND_SHADOW_X,
    hour_endpoint.y + HAND_SHADOW_Y
  );
  // - Minute
  GPoint minute_endpoint = GPoint(
    minute_origin.x + ANG_TO_X(MINUTE_HAND_LENGTH, minute_angle),
    minute_origin.y + ANG_TO_Y(MINUTE_HAND_LENGTH, minute_angle)
  );
  GPoint minute_shadow_endpoint = GPoint(
    minute_endpoint.x + HAND_SHADOW_X,
    minute_endpoint.y + HAND_SHADOW_Y
  );

  // Antialias the hands
  graphics_context_set_antialiased(ctx, true);

  // Draw Hour Hand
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

  // Draw Minute Hand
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
  static int8_t last_charge_state = -1;
  static int8_t last_charge_level = -1;

  if (last_charge_state != state.is_charging)
  {
    if (s_heart_bmap != NULL)
    {
      gbitmap_destroy(s_heart_bmap);
    }
    s_heart_bmap = gbitmap_create_with_resource(state.is_charging ? RESOURCE_ID_CHARGE : RESOURCE_ID_HEART);
    bitmap_layer_set_bitmap(s_heart_bmap_layer, s_heart_bmap);
    last_charge_state = state.is_charging;
  }

  int8_t new_charge_level = state.charge_percent / 11;
  if (new_charge_level > (NUM_CHARGE_LEVELS - 1))
  {
    new_charge_level = NUM_CHARGE_LEVELS - 1;
  }
  if (last_charge_level != new_charge_level)
  {
    if (s_heart_fill_bmap != NULL)
    {
      gbitmap_destroy(s_heart_fill_bmap);
    }
    s_heart_fill_bmap = gbitmap_create_with_resource(CHARGE_IDS[new_charge_level]);
    bitmap_layer_set_bitmap(s_heart_fill_bmap_layer, s_heart_fill_bmap);
    last_charge_level = new_charge_level;
  }
}

static void bt_conn_callback(bool connected)
{
  layer_set_hidden(bitmap_layer_get_layer(s_no_bt_bmap_layer), connected);
}

static int32_t calc_date_angle()
{
  static int32_t result = DEG_TO_TRIGANGLE(0); // Static, remember last angle if nothing's blocking

#if defined(PBL_PLATFORM_GABBRO) || defined(PBL_PLATFORM_EMERY)
  int8_t angle_mult = 1;

  // Hour on right? Date on left
  if (s_hour < 6)
  {
    angle_mult = -1;
  }
  
  // Minute on bottom? Date on top
  if ((s_minute % 45) >= 15)
  {
    result = DEG_TO_TRIGANGLE(DATE_BOX_ANGLE_TOP * angle_mult);
  }
  else
  {
    result = DEG_TO_TRIGANGLE(DATE_BOX_ANGLE_BOTTOM * angle_mult);
  }
#else
  int32_t hour_angle = TRIG_MAX_ANGLE * s_hour / 12 + TRIG_MAX_ANGLE * s_minute / 12 / 60;
  int32_t minute_angle = TRIG_MAX_ANGLE * s_minute / 60;

  bool hour_blocking_top = (hour_angle < DEG_TO_TRIGANGLE(30)) || (hour_angle > DEG_TO_TRIGANGLE(330));
  bool hour_blocking_bottom = (hour_angle > DEG_TO_TRIGANGLE(150)) && (hour_angle < DEG_TO_TRIGANGLE(210));
  bool minute_blocking_top = (minute_angle < DEG_TO_TRIGANGLE(30)) || (minute_angle > DEG_TO_TRIGANGLE(330));
  bool minute_blocking_bottom = (minute_angle > DEG_TO_TRIGANGLE(150)) && (minute_angle < DEG_TO_TRIGANGLE(210));

  bool hour_on_top = (hour_angle < DEG_TO_TRIGANGLE(90)) || (hour_angle > DEG_TO_TRIGANGLE(270));
  bool hour_on_bottom = (hour_angle >= DEG_TO_TRIGANGLE(90)) && (hour_angle <= DEG_TO_TRIGANGLE(270));
  bool minute_on_top = (minute_angle < DEG_TO_TRIGANGLE(90)) || (minute_angle > DEG_TO_TRIGANGLE(270));
  bool minute_on_bottom = (minute_angle >= DEG_TO_TRIGANGLE(90)) && (minute_angle <= DEG_TO_TRIGANGLE(270));

  // Priority 1: dodge hour hand if blocking
  if (hour_blocking_top)
  {
    result = DEG_TO_TRIGANGLE(180);
  }
  else if (hour_blocking_bottom)
  {
    result = DEG_TO_TRIGANGLE(0);
  }
  // Priority 2: dodge minute hand if blocking
  else if (minute_blocking_top)
  {
    result = DEG_TO_TRIGANGLE(180);
  }
  else if (minute_blocking_bottom)
  {
    result = DEG_TO_TRIGANGLE(0);
  }
  // Priority 3: If both hands are on the same side, go to oher side
  else if (hour_on_bottom && minute_on_bottom)
  {
    result = DEG_TO_TRIGANGLE(0);
  }
  else if (hour_on_top && minute_on_top)
  {
    result = DEG_TO_TRIGANGLE(180);
  }
#endif
  return result;
}

static void set_date_bmaps()
{
  time_t temp = time(NULL);
  struct tm *tick_time = localtime(&temp);
  if (DEBUG_HANDS)
  {
    tick_time->tm_wday = tick_time->tm_sec % 7;
    tick_time->tm_mday = (tick_time->tm_sec % 31) + 1;
  }

  // Day (Sunday + weekday)
  if (s_day_bmap != NULL)
  {
    gbitmap_destroy(s_day_bmap);
  }
  s_day_bmap = gbitmap_create_with_resource(RESOURCE_ID_DAY_SUNDAY + tick_time->tm_wday);
  bitmap_layer_set_bitmap(s_day_bmap_layer, s_day_bmap);

  // Date (0 + (mday / 10))
  if (s_date_bmap != NULL)
  {
    gbitmap_destroy(s_date_bmap);
  }
  s_date_bmap = gbitmap_create_with_resource(RESOURCE_ID_NUMBER_0 + (tick_time->tm_mday / 10));
  bitmap_layer_set_bitmap(s_date_bmap_layer, s_date_bmap);

  // Date 2 (0 + (mday % 10))
  if (s_date_2_bmap != NULL)
  {
    gbitmap_destroy(s_date_2_bmap);
  }
  s_date_2_bmap = gbitmap_create_with_resource(RESOURCE_ID_NUMBER_0 + (tick_time->tm_mday % 10));
  bitmap_layer_set_bitmap(s_date_2_bmap_layer, s_date_2_bmap);
}

static void set_bg_bmap()
{
  if (s_bg_bmap != NULL)
  {
    gbitmap_destroy(s_bg_bmap);
  }
  s_bg_bmap = gbitmap_create_with_resource(BG_IDS[s_hour]);
  bitmap_layer_set_bitmap(s_bg_bmap_layer, s_bg_bmap);
}

static void update_time()
{
  time_t temp_time = time(NULL);
  struct tm *tick_time = localtime(&temp_time);

  static int last_mday = -1;
  static uint8_t last_hour = -1;

  if (DEBUG_HANDS)
  {
    s_minute = (tick_time->tm_sec * 5) % 60;
    if (s_minute == 0)
    {
      s_hour = (s_hour + 1) % 12;
    }
    
  }
  else
  {
    s_hour = tick_time->tm_hour % 12;
    s_minute = tick_time->tm_min;
  }
  layer_mark_dirty(s_hands_layer);

  // Move date box
  GRect date_bounds = GRect(
    DATE_BOX_INSET, 
    DATE_BOX_INSET, 
    PBL_DISPLAY_WIDTH - (DATE_BOX_INSET * 2),
    PBL_DISPLAY_HEIGHT - (DATE_BOX_INSET * 2)
  );
  GRect date_box_rect = grect_centered_from_polar(
    date_bounds, 
    GOvalScaleModeFitCircle, 
    calc_date_angle(), 
    GSize(DATE_BOX_WIDTH, DATE_BOX_HEIGHT)
  );
  layer_set_frame(bitmap_layer_get_layer(s_date_box_bmap_layer), date_box_rect);
  // - day
  GRect day_rect = GRect(
    date_box_rect.origin.x + DAY_X_OFFSET,
    date_box_rect.origin.y + DAY_Y_OFFSET,
    DAY_WIDTH,
    DAY_HEIGHT
  );
  layer_set_frame(bitmap_layer_get_layer(s_day_bmap_layer), day_rect);
  // - date (first digit)
  GRect date_rect = GRect(
    date_box_rect.origin.x + DATE_X_OFFSET,
    date_box_rect.origin.y + DATE_Y_OFFSET,
    DATE_WIDTH,
    DATE_HEIGHT
  );
  layer_set_frame(bitmap_layer_get_layer(s_date_bmap_layer), date_rect);
  // - date (second digit)
  GRect date_2_rect = GRect(
    date_box_rect.origin.x + DATE_2_X_OFFSET,
    date_box_rect.origin.y + DATE_2_Y_OFFSET,
    DATE_WIDTH,
    DATE_HEIGHT
  );
  layer_set_frame(bitmap_layer_get_layer(s_date_2_bmap_layer), date_2_rect);
  // Update date bitmaps if it's a new day
  if (last_mday != tick_time->tm_mday || DEBUG_HANDS)
  {
    set_date_bmaps();
    last_mday = tick_time->tm_mday;
  }

  // Update bg bmap if hour changes
  if (last_hour != s_hour)
  {
    set_bg_bmap();
    last_hour = s_hour;
  }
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
  layer_add_child(window_layer, bitmap_layer_get_layer(s_bg_bmap_layer));
  set_bg_bmap();

  // date box
  // - box
  GRect date_bounds = GRect(
    DATE_BOX_INSET, 
    DATE_BOX_INSET, 
    PBL_DISPLAY_WIDTH - (DATE_BOX_INSET * 2),
    PBL_DISPLAY_HEIGHT - (DATE_BOX_INSET * 2)
  );
  GRect date_box_rect = grect_centered_from_polar(
    date_bounds, 
    GOvalScaleModeFitCircle, 
    calc_date_angle(), 
    GSize(DATE_BOX_WIDTH, DATE_BOX_HEIGHT)
  );
  s_date_box_bmap_layer = bitmap_layer_create(date_box_rect);
  s_date_box_bmap = gbitmap_create_with_resource(RESOURCE_ID_DATE_BOX);
  bitmap_layer_set_compositing_mode(s_date_box_bmap_layer, GCompOpSet);
  bitmap_layer_set_bitmap(s_date_box_bmap_layer, s_date_box_bmap);
  layer_add_child(window_layer, bitmap_layer_get_layer(s_date_box_bmap_layer));
  // - day
  GRect day_rect = GRect(
    date_box_rect.origin.x + DAY_X_OFFSET,
    date_box_rect.origin.y + DAY_Y_OFFSET,
    DAY_WIDTH,
    DAY_HEIGHT
  );
  s_day_bmap_layer = bitmap_layer_create(day_rect);
  layer_add_child(window_layer, bitmap_layer_get_layer(s_day_bmap_layer));
  // - date (first digit)
  GRect date_rect = GRect(
    date_box_rect.origin.x + DATE_X_OFFSET,
    date_box_rect.origin.y + DATE_Y_OFFSET,
    DATE_WIDTH,
    DATE_HEIGHT
  );
  s_date_bmap_layer = bitmap_layer_create(date_rect);
  layer_add_child(window_layer, bitmap_layer_get_layer(s_date_bmap_layer));
  // - date (second digit)
  GRect date_2_rect = GRect(
    date_box_rect.origin.x + DATE_2_X_OFFSET,
    date_box_rect.origin.y + DATE_2_Y_OFFSET,
    DATE_WIDTH,
    DATE_HEIGHT
  );
  s_date_2_bmap_layer = bitmap_layer_create(date_2_rect);
  layer_add_child(window_layer, bitmap_layer_get_layer(s_date_2_bmap_layer));
  // set the images
  set_date_bmaps();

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
  layer_set_update_proc(s_hands_layer, draw_face);
  layer_add_child(window_layer, s_hands_layer);

  // heart
  GRect heart_rect = GRect(
    (PBL_DISPLAY_WIDTH - HEART_WIDTH) / 2,
    (PBL_DISPLAY_HEIGHT - HEART_HEIGHT) / 2,
    HEART_WIDTH,
    HEART_HEIGHT
  );
  s_heart_bmap_layer = bitmap_layer_create(heart_rect);
  bitmap_layer_set_compositing_mode(s_heart_bmap_layer, GCompOpSet);
  layer_add_child(window_layer, bitmap_layer_get_layer(s_heart_bmap_layer));

  // heart fill blockout
  GRect heart_fill_rect = GRect(
    heart_rect.origin.x + HEART_FILL_X_OFFSET,
    heart_rect.origin.y + HEART_FILL_Y_OFFSET,
    HEART_FILL_WIDTH,
    HEART_FILL_HEIGHT
  );
  s_heart_fill_bmap_layer = bitmap_layer_create(heart_fill_rect);
  bitmap_layer_set_compositing_mode(s_heart_fill_bmap_layer, GCompOpSet);
  layer_add_child(window_layer, bitmap_layer_get_layer(s_heart_fill_bmap_layer));

  // no bt x
  GRect no_bt_rect = GRect(
    heart_rect.origin.x + NO_BT_X_OFFSET,
    heart_rect.origin.y + NO_BT_Y_OFFSET,
    NO_BT_WIDTH,
    NO_BT_HEIGHT
  );
  s_no_bt_bmap_layer = bitmap_layer_create(no_bt_rect);
  s_no_bt_bmap = gbitmap_create_with_resource(RESOURCE_ID_NO_BT);
  bitmap_layer_set_compositing_mode(s_no_bt_bmap_layer, GCompOpSet);
  bitmap_layer_set_bitmap(s_no_bt_bmap_layer, s_no_bt_bmap);
  layer_add_child(window_layer, bitmap_layer_get_layer(s_no_bt_bmap_layer));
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
    if (s_medallion_bmap_layers[i] != NULL)
    {
      bitmap_layer_destroy(s_medallion_bmap_layers[i]);
    }
  }
  if (s_heart_bmap_layer != NULL)
  {
    bitmap_layer_destroy(s_heart_bmap_layer);
  }
  if (s_heart_fill_bmap_layer != NULL)
  {
    bitmap_layer_destroy(s_heart_fill_bmap_layer);
  }
  if (s_no_bt_bmap_layer != NULL)
  {
    bitmap_layer_destroy(s_no_bt_bmap_layer);
  }
  if (s_date_box_bmap_layer != NULL)
  {
    bitmap_layer_destroy(s_date_box_bmap_layer);
  }
  if (s_day_bmap_layer != NULL)
  {
    bitmap_layer_destroy(s_day_bmap_layer);
  }
  if (s_date_bmap_layer != NULL)
  {
    bitmap_layer_destroy(s_date_bmap_layer);
  }
  if (s_date_2_bmap_layer != NULL)
  {
    bitmap_layer_destroy(s_date_2_bmap_layer);
  }

  // unload gbitmaps
  if (s_bg_bmap != NULL)
  {
    gbitmap_destroy(s_bg_bmap);
  }
  for (uint8_t i = 0; i < MEDALLION_COUNT; i++)
  {
    if (s_medallion_bmaps[i] != NULL)
    {
      gbitmap_destroy(s_medallion_bmaps[i]);
    }
  }
  if (s_heart_bmap != NULL)
  {
    gbitmap_destroy(s_heart_bmap);
  }
  if (s_heart_fill_bmap != NULL)
  {
    gbitmap_destroy(s_heart_fill_bmap);
  }
  if (s_no_bt_bmap != NULL)
  {
    gbitmap_destroy(s_no_bt_bmap);
  }
  if (s_date_box_bmap != NULL)
  {
    gbitmap_destroy(s_date_box_bmap);
  }
  if (s_day_bmap != NULL)
  {
    gbitmap_destroy(s_day_bmap);
  }
  if (s_date_bmap != NULL)
  {
    gbitmap_destroy(s_date_bmap);
  }
  if (s_date_2_bmap != NULL)
  {
    gbitmap_destroy(s_date_2_bmap);
  }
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
  // bluetooth
  connection_service_subscribe((ConnectionHandlers) {
    .pebble_app_connection_handler = bt_conn_callback
  });
  bt_conn_callback(connection_service_peek_pebble_app_connection());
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