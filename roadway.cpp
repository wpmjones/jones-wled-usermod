#include "wled.h"

/*
 * Roadway — dashed centre lines scrolling past a row of LEGO vehicles.
 * Flat brightness along the length (it's a road, not a spotlight), with a
 * short taper at each end and a dim ambient wash under the dashes.
 * Centre index is set in Settings > Usermods.
 */

static uint16_t roadway_center_led = 0;

// Off-white, very slightly warm — road paint rather than headlight white.
static const uint8_t roadway_r = 255, roadway_g = 245, roadway_b = 225;

// How many LEDs at each end fade out. Tunable by eye.
static const uint16_t roadway_fade_len = 10;

static const char _data_FX_MODE_ROADWAY[] PROGMEM =
  "Roadway@Speed,Span,Dash length,Gap,Road glow,Reverse;;!;1;sx=185,ix=160,c1=51,c2=95,c3=8";

static void modeRoadway() {
  uint16_t half_span = 1 + ((uint32_t)SEGMENT.intensity * 126) / 255;

  uint16_t dash_len = 1 + ((uint32_t)SEGMENT.custom1 * 15) / 255;   // 1-16 px
  uint16_t gap_len  = 1 + ((uint32_t)SEGMENT.custom2 * 31) / 255;   // 1-32 px
  uint16_t period   = dash_len + gap_len;

  uint16_t step_ms = 120 - ((uint32_t)SEGMENT.speed * 110) / 255;   // 10-120 ms per LED
  uint32_t shift   = (strip.now / step_ms) % period;

  uint8_t glow = SEGMENT.custom3;
  if (glow > 31) glow = 31;                                          // 5-bit slider
  uint8_t ambient = (uint8_t)(((uint32_t)glow * 120) / 31);          // 0-120

  // Keep the end taper sane if the span is shortened a long way.
  uint16_t fade_len = roadway_fade_len;
  if (fade_len > half_span / 2) fade_len = half_span / 2;
  if (fade_len < 1) fade_len = 1;

  SEGMENT.fill(0);

  for (int offset = -(int)half_span; offset <= (int)half_span; offset++) {
    int led_idx = (int)roadway_center_led + offset;
    while (led_idx < 0)       led_idx += SEGLEN;
    while (led_idx >= SEGLEN) led_idx -= SEGLEN;

    uint16_t x = (uint16_t)(offset + (int)half_span);   // 0-based along the road

    // Dashes travel toward lower LED indices by default.
    uint16_t pattern_pos = SEGMENT.check1
      ? (uint16_t)(((uint32_t)x + period - shift) % period)
      : (uint16_t)(((uint32_t)x + shift) % period);

    uint8_t level = ambient;
    if (pattern_pos < dash_len) {
      uint8_t dash_level = 255;
      // Ease the two end pixels of each dash so the motion doesn't look steppy.
      if (dash_len >= 3 && (pattern_pos == 0 || pattern_pos == dash_len - 1)) {
        dash_level = 200;
      }
      if (dash_level > level) level = dash_level;
    }

    // Flat along the middle, tapering only near the two ends.
    uint16_t distance = (offset < 0) ? -offset : offset;
    if (distance > half_span - fade_len) {
      uint16_t into = distance - (half_span - fade_len);
      uint8_t  edge = 255 - (uint8_t)(((uint32_t)into * 255) / fade_len);
      level = scale8(level, edge);
    }

    SEGMENT.setPixelColor(led_idx, RGBW32(scale8(roadway_r, level),
                                          scale8(roadway_g, level),
                                          scale8(roadway_b, level), 0));
  }
}

class RoadwayUsermod : public Usermod {
  private:
    static const char _name[];
    static const char _center[];

  public:
    void setup() override {
      strip.addEffect(255, &modeRoadway, _data_FX_MODE_ROADWAY);
    }

    void loop() override {}

    void addToConfig(JsonObject& root) override {
      JsonObject top = root.createNestedObject(FPSTR(_name));
      top[FPSTR(_center)] = roadway_center_led;
    }

    bool readFromConfig(JsonObject& root) override {
      JsonObject top = root[FPSTR(_name)];
      bool config_complete = !top.isNull();
      config_complete &= getJsonValue(top[FPSTR(_center)], roadway_center_led, 0);
      return config_complete;
    }

    void appendConfigData(Print& settingsScript) override {
      settingsScript.print(F("addInfo('"));
      settingsScript.print(FPSTR(_name));
      settingsScript.print(F(":centerLed',1,'<i>LED index at the middle of the road (0-711)</i>');"));
    }
};

const char RoadwayUsermod::_name[]   PROGMEM = "Roadway";
const char RoadwayUsermod::_center[] PROGMEM = "centerLed";

static RoadwayUsermod roadway_usermod;
REGISTER_USERMOD(roadway_usermod);