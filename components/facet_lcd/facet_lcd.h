#pragma once
#include "esphome/components/display/display.h"
#include "esphome/core/component.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

namespace esphome::facet_lcd {
class FacetLCD : public display::Display {
 public:
  void setup() override;
  void dump_config() override;
  void update() override;
  void loop() override;
  float get_setup_priority() const override { return setup_priority::HARDWARE - 1; }
  display::DisplayType get_display_type() override { return display::DISPLAY_TYPE_COLOR; }
  void draw_pixel_at(int x, int y, Color color) override;
 protected:
  int get_width_internal() override { return 320; }
  int get_height_internal() override { return 480; }
  void draw_pixels_internal(int x, int y, int w, int h, const uint8_t *ptr,
       display::ColorBitness bitness, bool big_endian, int x_offset, int y_offset, int x_pad) override;
  bool checked_(esp_err_t result, const char *operation);
  void push_frame_();
  esp_lcd_panel_io_handle_t io_{nullptr};
  esp_lcd_panel_handle_t panel_{nullptr};
  SemaphoreHandle_t transfer_{nullptr};
  uint8_t *frame_{nullptr};
  bool ready_{false};
  uint32_t frames_{0};
  bool pending_{false};
  uint32_t flushes_{0}, report_at_{0}, report_frames_{0}, max_transfer_us_{0};
  uint64_t transfer_total_us_{0};
};
}
