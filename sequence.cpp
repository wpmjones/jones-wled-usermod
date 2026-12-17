#include "wled.h"

/*
 * Sequence — segments flash one at a time, in a shared running order.
 *
 * Every segment runs this same effect. A segment lights only during its own
 * slot of the cycle, set per segment with the "My slot" slider. All segments
 * read one clock, so they stay in step without knowing about each other.
 *
 * Colour and brightness come from each segment's own settings in the WLED UI,
 * so per-shelf levels are preserved.
 */

static const char _data_FX_MODE_SEQUENCE[] PROGMEM =
  "Sequence@Speed,On time,Slots,Base glow,My slot;!;!;1;sx=203,ix=140,c1=85,c2=60,c3=0";

static void modeSequence() {
  uint16_t slot_ms    = 1200 - ((uint32_t)SEGMENT.speed * 1130) / 255;   // 70-1200 ms
  uint8_t  slot_count = 1 + ((uint32_t)SEGMENT.custom1 * 15) / 255;      // 1-16 slots

  uint8_t my_slot = SEGMENT.custom3;
  if (my_slot > 31) my_slot = 31;          // custom3 is a 5-bit slider
  my_slot %= slot_count;

  uint32_t cycle_ms   = (uint32_t)slot_ms * slot_count;
  uint32_t into_cycle = strip.now % cycle_ms;
  uint8_t  live_slot  = (uint8_t)(into_cycle / slot_ms);
  uint32_t into_slot  = into_cycle % slot_ms;

  // How much of its slot this segment stays lit.
  uint32_t on_ms = ((uint32_t)slot_ms * SEGMENT.intensity) / 255;
  if (on_ms < 20) on_ms = 20;

  uint8_t flash = 0;
  if (live_slot == my_slot && into_slot < on_ms) {
    uint32_t attack = on_ms / 3;                   // hold, then fall away
    if (into_slot < attack) {
      flash = 255;
    } else {
      flash = 255 - (uint8_t)(((into_slot - attack) * 255) / (on_ms - attack));
    }
  }

  // Resting level between flashes, so the cabinet never goes fully dark.
  uint8_t base  = (uint8_t)(((uint32_t)SEGMENT.custom2 * 200) / 255);
  uint8_t level = base + scale8(255 - base, flash);

  uint32_t col = SEGCOLOR(0);
  if (col == 0) col = RGBW32(255, 255, 255, 0);

  SEGMENT.fill(RGBW32(scale8(R(col), level),
                      scale8(G(col), level),
                      scale8(B(col), level), 0));
}

class SequenceUsermod : public Usermod {
  public:
    void setup() override {
      strip.addEffect(255, &modeSequence, _data_FX_MODE_SEQUENCE);
    }
    void loop() override {}
};

static SequenceUsermod sequence_usermod;
REGISTER_USERMOD(sequence_usermod);