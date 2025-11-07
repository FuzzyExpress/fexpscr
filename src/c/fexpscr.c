#include <pebble.h>


static Window *s_main_window;
static TextLayer *s_time_layer;
static Layer *s_battery_layer;
static int s_battery_level;


static void update_time() {
    // Get a tm structure
    time_t temp = time(NULL);
    struct tm *tick_time = localtime(&temp);
  
    // Write the current hours and minutes into a buffer
    static char s_buffer[8];
    strftime(s_buffer, sizeof(s_buffer), clock_is_24h_style() ?
                                            "%H:%M" : "%I:%M", tick_time);
  
    // Display this time on the TextLayer
    text_layer_set_text(s_time_layer, s_buffer);
}


static void draw_line(GContext *ctx, int x, int y, int x2, int y2) {
    // Begin drawing path
    graphics_context_set_stroke_color(ctx, GColorWhite);
    graphics_draw_line(ctx, GPoint(x, y), GPoint(x2, y2));
}

static void battery_update_proc(Layer *layer, GContext *ctx) {
    GRect bounds = layer_get_bounds(layer);
    
    // Set fill and stroke colors to white
    graphics_context_set_fill_color(ctx, GColorWhite);
    graphics_context_set_stroke_color(ctx, GColorWhite);
    
    // Draw battery outline
    graphics_draw_rect(ctx, GRect(0, 0, 52, 6));
    
    // Calculate half width
    int half = 50 / 2;
    
    // Draw battery level lines
    draw_line(ctx, 2, 2, 2+half, 2);
    draw_line(ctx, 2, 3, 2+half + (s_battery_level % 2), 3);
    draw_line(ctx, 52, 2, 52, 3);

}


static void main_window_load(Window *window) {
    window_set_background_color(window, GColorBlack);

    // Get information about the Window
    Layer *window_layer = window_get_root_layer(window);
    GRect bounds = layer_get_bounds(window_layer);

    // Create the TextLayer with specific bounds
    s_time_layer = text_layer_create(
            GRect(0, PBL_IF_ROUND_ELSE(58, 52), bounds.size.w, 50));

    // Improve the layout to be more like a watchface
    text_layer_set_background_color(s_time_layer, GColorBlack);
    text_layer_set_text_color(s_time_layer, GColorWhite);
    text_layer_set_text(s_time_layer, "00:00");
    text_layer_set_font(s_time_layer, fonts_get_system_font(FONT_KEY_BITHAM_42_BOLD));
    text_layer_set_text_alignment(s_time_layer, GTextAlignmentCenter);

    // Add it as a child layer to the Window's root layer
    layer_add_child(window_layer, text_layer_get_layer(s_time_layer));

    // Create battery meter Layer
    s_battery_layer = layer_create(GRect((bounds.size.w / 2) - (54 / 2), 1, 54, 6));
    layer_set_update_proc(s_battery_layer, battery_update_proc);

    // Add to Window
    layer_add_child(window_get_root_layer(window), s_battery_layer);
}



static void main_window_unload(Window *window) {
    // Destroy TextLayer
    text_layer_destroy(s_time_layer);
}

static void tick_handler(struct tm *tick_time, TimeUnits units_changed) {
    update_time();
}


static void battery_callback(BatteryChargeState state) {
    // Record the new battery level
    s_battery_level = state.charge_percent;
    // Update meter
    layer_mark_dirty(s_battery_layer);
}

static void init() {
    // Create main Window element and assign to pointer
    s_main_window = window_create();

    // Set handlers to manage the elements inside the Window
    window_set_window_handlers(s_main_window, (WindowHandlers) {
        .load = main_window_load,
        .unload = main_window_unload
    });

    // Show the Window on the watch, with animated=true
    window_stack_push(s_main_window, true);

    // Register with TickTimerService
    tick_timer_service_subscribe(MINUTE_UNIT, tick_handler);

    // Register with BatteryService
    battery_state_service_subscribe(battery_callback);

    // Update time
    update_time();

    // Ensure battery level is displayed from the start
    battery_callback(battery_state_service_peek());
}

static void deinit() {
    // Destroy Window
    window_destroy(s_main_window);
    layer_destroy(s_battery_layer);
}

int main(void) {
    init();
    app_event_loop();
    deinit();
}