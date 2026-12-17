#include "wled.h"

/*
 * Harry Potter — the Sorting Hat deliberating and announcing a house.
 * Flickers between all four houses, slows, pauses, then flashes into the
 * chosen house's colours banded like a scarf.
 * Centre index is set in Settings > Usermods.
 */

static uint16_t harry_center_led = 0;

// Primary + secondary for each house. Hufflepuff's "black" becomes a very
// dark warm brown, since an emissive strip can't render black as a colour.
static const uint32_t hp_house_colors[4][2] = {
  { RGBW32(180,  20,  25, 0), RGBW32(230, 170,  30, 0) },   // Gryffindor: scarlet + gold
  { RGBW32( 20, 110,  50, 0), RGBW32(170, 180, 185, 0) },   // Slytherin:  green + silver
  { RGBW32( 25,  45, 120, 0), RGBW32(150,  90,  40, 0) },   // Ravenclaw:  navy + bronze
  { RGBW32(240, 190,  20, 0), RGBW32( 35,  28,  20, 0) }    // Hufflepuff: gold + near-black
};

static const char _data_FX_MODE_HARRY_POTTER[] PROGMEM =
  "Harry Potter@Cycle,Span,Band width,Scarf drift,House;;!;1;sx=191,ix=14,c1=73,c2=120,c3=0";

static uint16_t houseHash(uint32_t v) {
  v ^= v >> 13;
  v *= 0x9E3779B1UL;
  v ^= v >> 11;
  return (uint16_t)(v >> 8);
}

static void modeHarryPotter() {
  uint16_t half_span = 1 + ((uint32_t)SEGMENT.intensity * 126) / 255;

  const uint16_t deliberate_ms = 4000;
  const uint16_t pause_ms      =  400;
  const uint16_t flash_ms      =  250;

  uint32_t cycle_ms  = 24000 - ((uint32_t)SEGMENT.speed * 16000) / 255;   // 8-24 s
  uint32_t cycle_idx = strip.now / cycle_ms;
  uint32_t t         = strip.now % cycle_ms;

  uint32_t pause_start    = deliberate_ms;
  uint32_t announce_start = pause_start + pause_ms;

  // Which house the hat picked this time round.
  uint8_t house_lock = SEGMENT.custom3;
  uint8_t house = (house_lock >= 1 && house_lock <= 4)
                ? (uint8_t)(house_lock - 1)
                : (uint8_t)(houseHash(cycle_idx) % 4);

  uint16_t band_w   = 1 + ((uint32_t)SEGMENT.custom1 * 7) / 255;     // 1-8 px
  uint16_t drift_ms = 300 - ((uint32_t)SEGMENT.custom2 * 270) / 255; // 30-300 ms

  uint8_t shown_house = house;
  uint8_t master      = 255;   // overall brightness for this phase
  uint8_t draw_mode   = 0;     // 0 = split halves, 1 = solid primary, 2 = scarf

  if (t < pause_start) {
    // Deliberation: flicking through the houses, slowing as it decides.
    uint8_t  delib_p  = (uint8_t)(((uint32_t)t * 255) / deliberate_ms);
    uint16_t flick_ms = 60 + ((uint32_t)delib_p * 340) / 255;
    if (delib_p > 216) {
      shown_house = house;                      // it has landed
    } else {
      uint32_t flick_idx = strip.now / flick_ms;
      shown_house = (uint8_t)(houseHash(flick_idx * 31 + cycle_idx) % 4);
    }
    master    = 170;
    draw_mode = 0;

  } else if (t < announce_start) {
    // The held breath before the announcement.
    master    = 40;
    draw_mode = 0;

  } else if (t - announce_start < flash_ms) {
    // The shout.
    master    = 255;
    draw_mode = 1;

  } else {
    // The house scarf, drifting slowly.
    master    = 255;
    draw_mode = 2;
  }

  uint32_t c_primary   = hp_house_colors[shown_house][0];
  uint32_t c_secondary = hp_house_colors[shown_house][1];
  uint32_t drift       = strip.now / drift_ms;

  SEGMENT.fill(0);

  for (int offset = -(int)half_span; offset <= (int)half_span; offset++) {
    int led_idx = (int)harry_center_led + offset;
    while (led_idx < 0)       led_idx += SEGLEN;
    while (led_idx >= SEGLEN) led_idx -= SEGLEN;

    uint32_t colour;
    if (draw_mode == 2) {
      uint16_t x      = (uint16_t)(offset + (int)half_span);
      uint16_t period = band_w * 2;
      uint16_t pos    = (uint16_t)(((uint32_t)x + drift) % period);
      colour = (pos < band_w) ? c_primary : c_secondary;
    } else if (draw_mode == 1) {
      colour = c_primary;
    } else {
      colour = (offset < 0) ? c_primary : c_secondary;
    }

    uint16_t distance = (offset < 0) ? -offset : offset;
    uint8_t  falloff  = 255 - (uint8_t)(((uint32_t)distance * 255) / half_span);
    uint8_t  level    = scale8(falloff, master);

    SEGMENT.setPixelColor(led_idx, RGBW32(scale8(R(colour), level),
                                          scale8(G(colour), level),
                                          scale8(B(colour), level), 0));
  }
}

class HarryPotterUsermod : public Usermod {
  private:
    static const char _name[];
    static const char _center[];

  public:
    void setup() override {
      strip.addEffect(255, &modeHarryPotter, _data_FX_MODE_HARRY_POTTER);
    }

    void loop() override {}

    void addToConfig(JsonObject& root) override {
      JsonObject top = root.createNestedObject(FPSTR(_name));
      top[FPSTR(_center)] = harry_center_led;
    }

    bool readFromConfig(JsonObject& root) override {
      JsonObject top = root[FPSTR(_name)];
      bool config_complete = !top.isNull();
      config_complete &= getJsonValue(top[FPSTR(_center)], harry_center_led, 0);
      return config_complete;
    }

    void appendConfigData(Print& settingsScript) override {
      settingsScript.print(F("addInfo('"));
      settingsScript.print(FPSTR(_name));
      settingsScript.print(F(":centerLed',1,'<i>LED index at the Sorting Hat (0-711)</i>');"));
    }
};

const char HarryPotterUsermod::_name[]   PROGMEM = "HarryPotter";
const char HarryPotterUsermod::_center[] PROGMEM = "centerLed";

static HarryPotterUsermod harry_potter_usermod;
REGISTER_USERMOD(harry_potter_usermod);