// Audio clock generator for the Nocs NS2 mainboard (replaces the dead Wi-Fi module's clocks).
//
// One I2S peripheral in parallel (LCD) output mode plays a looping 512-sample bit pattern,
// clocked from the ESP32 audio PLL. All three outputs come from the same sample counter, so
// they are locked by construction:
//   G22  master clock  11.2896 MHz  (256 x 44.1 kHz)  -> pad AMP_MCLK
//   G19  bit clock      2.8224 MHz  ( 64 x 44.1 kHz)  -> pad BR_BCLK
//   G23  word clock       44.1 kHz                    -> pad BR_LRCK
//   G33  audio data (held low = silence for now)      -> pad BR_SD
// The I2S sample clock itself (WS/WR clock in parallel mode) is the master clock: APLL 90.3168 MHz
// / 2 (clkm) / 2 (bck) / 2 (parallel mode) = 11.2896 MHz. The bit and word clocks are data bits that
// change once per sample, so they are locked to the master clock by construction.
// (Toggling a data bit every sample needs twice the sample rate, which the DMA cannot sustain.)
//
// Self-test: each output pad keeps its input buffer enabled and a pulse counter (PCNT) counts
// its rising edges, so the firmware measures its own pins. Serial 115200:
//   m = measure now, 0 / 8 / g = route outputs from I2S data bit base 0 / 8 / 16.
#include <Arduino.h>
#include "soc/i2s_struct.h"
#include "soc/i2s_reg.h"
#include "soc/gpio_sig_map.h"
#include "soc/rtc.h"
#include "driver/periph_ctrl.h"
#include "driver/gpio.h"
#include "driver/pcnt.h"
#include "esp32/rom/lldesc.h"
#include "esp_rom_gpio.h"
#include "esp_heap_caps.h"
#include "esp_timer.h"
#include "esp_cpu.h"
#include <WiFi.h>

static const gpio_num_t PIN_MCLK = GPIO_NUM_22, PIN_BCLK = GPIO_NUM_19, PIN_LRCK = GPIO_NUM_23;
// Status, independent of USB: G21 heartbeat (toggles every 500 ms when the word clock measures
// 44.1 kHz +-1 %, every 100 ms when it does not) and the RGB LED on G27 (green ok / red fault).
static const gpio_num_t PIN_HEARTBEAT = GPIO_NUM_21;
// G33 -> pad BR_SD (DSP pin 10, the module's audio data input). Held low = digital silence
// until the audio-data firmware exists; never let a status signal reach this pin.
static const gpio_num_t PIN_DATA = GPIO_NUM_33;
static const int PIN_LED = 27;
static const int SAMPLES = 256;          // one word-clock period = 256 master clocks
static uint16_t *buf;
static lldesc_t *desc;
static int sig_base = I2S0O_DATA_OUT16_IDX;
static bool mclk_from_ws = true;

static void route_outputs(int base) {
  sig_base = base;
  const gpio_num_t pins[3] = {PIN_MCLK, PIN_BCLK, PIN_LRCK};
  for (int i = 0; i < 3; i++) {
    esp_rom_gpio_pad_select_gpio(pins[i]);
    gpio_set_direction(pins[i], GPIO_MODE_INPUT_OUTPUT);   // keep the input buffer for PCNT
    gpio_pullup_dis(pins[i]); gpio_pulldown_dis(pins[i]);
    int sig = (i == 0 && mclk_from_ws) ? I2S0O_WS_OUT_IDX : base + i;
    esp_rom_gpio_connect_out_signal(pins[i], sig, false, false);
    gpio_set_drive_capability(pins[i], GPIO_DRIVE_CAP_2);
  }
}

// sdm0 = 28 is the nearest setting for an ideal 40 MHz crystal (-0.3 ppm). This Atom's crystal
// measured -0.92 ppm against the Mac's NTP clock (calibrate.py, 2026-11-05, room temperature),
// so 29 is the best single step: master clock 11289605 Hz (+0.47 ppm) instead of -1.22 ppm.
static uint32_t apll_sdm0 = 29, apll_sdm1 = 8, apll_sdm2 = 5;
static double apll_nominal() {   // Hz, assuming an exact 40 MHz crystal
  return 40e6 * (4 + apll_sdm2 + apll_sdm1 / 256.0 + apll_sdm0 / 65536.0) / 4.0;
}
static void start_apll() {
  // f_out = 40 MHz * (4 + sdm2 + sdm1/2^8 + sdm0/2^16) / (2 * (o_div + 2))
  // sdm2=5, sdm1=8, sdm0=28, o_div=0 -> 90.31677 MHz (-0.3 ppm), VCO 361 MHz
  rtc_clk_apll_enable(true);
  rtc_clk_apll_coeff_set(0, apll_sdm0, apll_sdm1, apll_sdm2);
}

static int cfg_n = 2, cfg_m = 2, cfg_bits = 16;
static void start_i2s() {
  periph_module_enable(PERIPH_I2S0_MODULE);
  periph_module_reset(PERIPH_I2S0_MODULE);
  i2s_dev_t *dev = &I2S0;
  dev->conf.tx_reset = 1; dev->conf.tx_reset = 0;
  dev->conf.tx_fifo_reset = 1; dev->conf.tx_fifo_reset = 0;
  dev->lc_conf.out_rst = 1; dev->lc_conf.out_rst = 0;
  dev->lc_conf.ahbm_rst = 1; dev->lc_conf.ahbm_rst = 0;
  dev->lc_conf.ahbm_fifo_rst = 1; dev->lc_conf.ahbm_fifo_rst = 0;

  dev->conf2.val = 0;
  dev->conf2.lcd_en = 1;                  // parallel output mode
  dev->sample_rate_conf.val = 0;
  dev->sample_rate_conf.tx_bits_mod = cfg_bits;
  dev->sample_rate_conf.rx_bits_mod = cfg_bits;
  dev->sample_rate_conf.tx_bck_div_num = cfg_m;
  dev->sample_rate_conf.rx_bck_div_num = cfg_m;
  dev->clkm_conf.val = 0;
  dev->clkm_conf.clka_en = 1;             // clock source: APLL
  dev->clkm_conf.clkm_div_a = 1;
  dev->clkm_conf.clkm_div_b = 0;          // no fractional part
  dev->clkm_conf.clkm_div_num = cfg_n;
  dev->clkm_conf.clk_en = 1;
  dev->fifo_conf.val = 0;
  dev->fifo_conf.tx_fifo_mod_force_en = 1;
  dev->fifo_conf.rx_fifo_mod_force_en = 1;
  dev->fifo_conf.tx_fifo_mod = 1;
  dev->fifo_conf.tx_data_num = 32;
  dev->fifo_conf.rx_data_num = 32;
  dev->fifo_conf.dscr_en = 1;
  dev->conf1.val = 0;
  dev->conf1.tx_stop_en = 0;
  dev->conf1.tx_pcm_bypass = 1;
  dev->conf_chan.val = 0;
  dev->conf_chan.tx_chan_mod = 1;
  dev->conf_chan.rx_chan_mod = 1;
  dev->conf.tx_right_first = 1;
  dev->timing.val = 0;

  // one circular DMA descriptor over one word-clock period
  if (!buf) buf = (uint16_t *)heap_caps_malloc(SAMPLES * 2, MALLOC_CAP_DMA);
  if (!desc) desc = (lldesc_t *)heap_caps_malloc(sizeof(lldesc_t), MALLOC_CAP_DMA);
  for (int k = 0; k < SAMPLES; k++) {
    uint16_t v = (((k >> 1) & 1) << 1) | (((k >> 7) & 1) << 2);   // bit1 = BCLK (4 samples), bit2 = LRCK (256)
    buf[k] = v | (v << 8);                // same pattern in both bytes (bit-mapping quirks)
  }
  memset(desc, 0, sizeof(lldesc_t));
  desc->size = SAMPLES * 2;
  desc->length = SAMPLES * 2;
  desc->buf = (uint8_t *)buf;
  desc->owner = 1;
  desc->eof = 0;
  desc->qe.stqe_next = desc;              // loop forever, no CPU involvement

  dev->lc_conf.val = I2S_OUT_DATA_BURST_EN | I2S_OUTDSCR_BURST_EN;
  dev->out_link.addr = (uint32_t)desc;
  dev->out_link.start = 1;
  dev->conf.tx_start = 1;
}

static void setup_pcnt(pcnt_unit_t unit, gpio_num_t pin) {
  pcnt_config_t c = {};
  c.pulse_gpio_num = pin;
  c.ctrl_gpio_num = PCNT_PIN_NOT_USED;
  c.channel = PCNT_CHANNEL_0;
  c.unit = unit;
  c.pos_mode = PCNT_COUNT_INC;
  c.neg_mode = PCNT_COUNT_DIS;
  c.lctrl_mode = PCNT_MODE_KEEP;
  c.hctrl_mode = PCNT_MODE_KEEP;
  c.counter_h_lim = 32767;
  c.counter_l_lim = -1;
  pcnt_unit_config(&c);
  pcnt_filter_disable(unit);
}

static double measure(pcnt_unit_t unit, int64_t gate_us) {
  pcnt_counter_pause(unit); pcnt_counter_clear(unit);
  int64_t t0 = esp_timer_get_time();
  pcnt_counter_resume(unit);
  while (esp_timer_get_time() - t0 < gate_us) {}
  pcnt_counter_pause(unit);
  int64_t t1 = esp_timer_get_time();
  int16_t v = 0; pcnt_get_counter_value(unit, &v);
  return v * 1e6 / double(t1 - t0);
}

// Overhead-free frequency: (counts over long gate - counts over short gate) / (time difference).
// Any fixed start/stop latency appears in both gates and cancels.
static double cpu_hz() { return getCpuFrequencyMhz() * 1e6; }
static IRAM_ATTR double measure_counts(pcnt_unit_t unit, int64_t gate_us, int64_t *dt_cycles) {
  uint32_t gate = (uint32_t)(gate_us * (cpu_hz() / 1e6));
  pcnt_counter_pause(unit); pcnt_counter_clear(unit);
  bool quiet = gate_us <= 20000;                 // keep short gates free of interrupt jitter
  if (quiet) noInterrupts();
  uint32_t c0 = esp_cpu_get_cycle_count();
  pcnt_counter_resume(unit);
  while ((uint32_t)(esp_cpu_get_cycle_count() - c0) < gate) {}
  pcnt_counter_pause(unit);
  *dt_cycles = (uint32_t)(esp_cpu_get_cycle_count() - c0);
  if (quiet) interrupts();
  int16_t v = 0; pcnt_get_counter_value(unit, &v);
  return v;
}
static double measure_diff(pcnt_unit_t unit, int64_t g1, int64_t g2) {
  double s1 = 0, s2 = 0; int64_t d1 = 0, d2 = 0, t;
  int pairs = g2 > 20000 ? 6 : 60;
  for (int i = 0; i < pairs; i++) {           // average several pairs
    s1 += measure_counts(unit, g1, &t); d1 += t;
    s2 += measure_counts(unit, g2, &t); d2 += t;
  }
  return (s2 - s1) * cpu_hz() / double(d2 - d1);
}
static void report_precise() {
  int64_t dummy; measure_counts(PCNT_UNIT_0, 300, &dummy); measure_counts(PCNT_UNIT_0, 2850, &dummy);  // warm-up
  double fm = measure_diff(PCNT_UNIT_0, 300, 2850);
  double fb = measure_diff(PCNT_UNIT_1, 1000, 11500);
  double fl = measure_diff(PCNT_UNIT_2, 50000, 740000);
  // frequencies relative to the crystal; expected values follow from the APLL setting
  double exp_m = apll_nominal() / 8.0, exp_b = exp_m / 4.0, exp_l = exp_m / 256.0;
  Serial.printf("vs APLL setting: MCLK %+.1f ppm  BCLK %+.1f ppm  LRCK %+.1f ppm  (APLL nominal %.3f Hz)\n",
                (fm / exp_m - 1) * 1e6, (fb / exp_b - 1) * 1e6, (fl / exp_l - 1) * 1e6, apll_nominal());
  Serial.printf("PRECISE  MCLK %.5f MHz (%+.0f ppm)  BCLK %.5f MHz (%+.0f ppm)  LRCK %.4f kHz (%+.0f ppm)  ratios %.3f / %.3f\n",
                fm / 1e6, (fm / 11289600.0 - 1) * 1e6, fb / 1e6, (fb / 2822400.0 - 1) * 1e6,
                fl / 1e3, (fl / 44100.0 - 1) * 1e6, fm / fl, fb / fl);
}

static void report() {
  double fm = measure(PCNT_UNIT_0, 2000);     // ~22.6k counts
  double fb = measure(PCNT_UNIT_1, 10000);    // ~28.2k counts
  double fl = measure(PCNT_UNIT_2, 500000);   // ~22k counts
  Serial.printf("N=%d M=%d bits=%d base=%d mclk=%s  MCLK %.4f MHz  BCLK %.4f MHz  LRCK %.3f kHz  ratios %.2f / %.2f\n",
                cfg_n, cfg_m, cfg_bits, sig_base - I2S0O_DATA_OUT0_IDX, mclk_from_ws ? "ws" : "bit0", fm / 1e6, fb / 1e6, fl / 1e3,
                fl > 0 ? fm / fl : 0, fl > 0 ? fb / fl : 0);
}

// ---- load generator (core 0), to test whether CPU/memory/radio load disturbs the clocks ----
static volatile int load_mode = 0;                 // 0 idle, 1 CPU + memory copying, 2 also Wi-Fi scans
static uint8_t load_a[32768], load_b[32768];
static void load_task(void *) {
  bool wifi_on = false;
  for (;;) {
    if (load_mode >= 1) {
      for (int i = 0; i < 8; i++) {               // ~85 % busy: bursts of SRAM traffic and math
        memcpy(load_b, load_a, sizeof load_a); memcpy(load_a, load_b, sizeof load_b);
        volatile float x = 1.0f; for (int k = 0; k < 2000; k++) x = x * 1.0001f + 0.5f;
      }
    }
    if (load_mode == 2) {
      if (!wifi_on) { WiFi.mode(WIFI_STA); wifi_on = true; }
      if (WiFi.scanComplete() != WIFI_SCAN_RUNNING) WiFi.scanNetworks(true);   // results not used
    } else if (wifi_on) { WiFi.scanDelete(); WiFi.mode(WIFI_OFF); wifi_on = false; }
    vTaskDelay(1);                                 // let the idle task feed the watchdog
  }
}
// Latch check: clear the I2S interrupt flags, wait, and report whether the transmit FIFO ever
// ran empty (an underrun would stall the bit/word-clock pattern while the master clock runs on).
static void underrun_check(int ms) {
  I2S0.int_clr.val = 0xffffffff;
  delay(ms);
  Serial.printf("UNDERRUN check %d ms, load=%d: tx_fifo_empty=%d tx_hung=%d out_dscr_err=%d out_total_eof=%d\n",
                ms, load_mode, (int)I2S0.int_raw.tx_rempty, (int)I2S0.int_raw.tx_hung,
                (int)I2S0.int_raw.out_dscr_err, (int)I2S0.int_raw.out_total_eof);
}

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println("\natomclock: audio clock generator self-test");
  setup_pcnt(PCNT_UNIT_0, PIN_MCLK);          // PCNT config first: it reconfigures the pins
  setup_pcnt(PCNT_UNIT_1, PIN_BCLK);
  setup_pcnt(PCNT_UNIT_2, PIN_LRCK);
  start_apll();
  start_i2s();
  route_outputs(I2S0O_DATA_OUT16_IDX);
  uint32_t od, s0, s1, s2;
  uint32_t f = rtc_clk_apll_coeff_calc(90316800, &od, &s0, &s1, &s2);
  Serial.printf("APLL target 90316800 Hz: IDF would pick %u Hz (o_div=%u sdm0=%u sdm1=%u sdm2=%u); we set o_div=0 sdm0=28 sdm1=8 sdm2=5\n",
                (unsigned)f, (unsigned)od, (unsigned)s0, (unsigned)s1, (unsigned)s2);
  gpio_reset_pin(PIN_DATA);
  gpio_set_direction(PIN_DATA, GPIO_MODE_OUTPUT);
  gpio_set_level(PIN_DATA, 0);                       // silence on BR_SD
  gpio_reset_pin(PIN_HEARTBEAT);
  gpio_set_direction(PIN_HEARTBEAT, GPIO_MODE_OUTPUT);
  rgbLedWrite(PIN_LED, 0, 0, 25);                    // blue until the first clock check
  xTaskCreatePinnedToCore(load_task, "load", 4096, nullptr, 1, nullptr, 0);
  Serial.println("expect: MCLK 11.2896 MHz, BCLK 2.8224 MHz, LRCK 44.100 kHz, ratios 256 / 64");
}

void loop() {
  static uint32_t last = 0;
  if (Serial.available()) {
    int c = Serial.read();
    if (c == 't') { Serial.printf("T %lld\n", (long long)esp_timer_get_time()); return; }
    if (c == 'S') {                                     // S<sdm0>,<sdm1>\n : trim the APLL
      String a = Serial.readStringUntil('\n');
      int comma = a.indexOf(',');
      apll_sdm0 = a.substring(0, comma).toInt();
      if (comma > 0) apll_sdm1 = a.substring(comma + 1).toInt();
      rtc_clk_apll_coeff_set(0, apll_sdm0, apll_sdm1, apll_sdm2);
      Serial.printf("APLL set sdm0=%u sdm1=%u sdm2=%u nominal %.3f Hz -> MCLK %.4f Hz\n",
                    (unsigned)apll_sdm0, (unsigned)apll_sdm1, (unsigned)apll_sdm2, apll_nominal(), apll_nominal() / 8.0);
      return;
    }
    if (c == '0') route_outputs(I2S0O_DATA_OUT0_IDX);
    if (c == '8') route_outputs(I2S0O_DATA_OUT8_IDX);
    if (c == 'g') route_outputs(I2S0O_DATA_OUT16_IDX);
    if (c == 'p') report_precise();
    if (c == 'u') underrun_check(3000);
    if (c == 'X') {                                  // positive control: starve the I2S on purpose
      I2S0.int_clr.val = 0xffffffff;
      I2S0.out_link.stop = 1; delayMicroseconds(5000);
      int empty_while_stopped = I2S0.int_raw.tx_rempty;
      start_i2s(); route_outputs(sig_base);          // clean restart of the pattern
      Serial.printf("CONTROL DMA stopped 5 ms: tx_fifo_empty=%d (1 = the flag detects starvation)\n", empty_while_stopped);
    }
    if (c == 'L') { load_mode = (load_mode + 1) % 3; Serial.printf("LOAD mode %d\n", load_mode); }
    if (c == 'w') { mclk_from_ws = !mclk_from_ws; route_outputs(sig_base); report(); }
    // runtime clock experiments: restart I2S with other dividers / sample width
    if (c == 'a') { cfg_n = 2; cfg_m = 2; cfg_bits = 16; }
    if (c == 'b') { cfg_n = 1; cfg_m = 2; cfg_bits = 16; }
    if (c == 'c') { cfg_n = 2; cfg_m = 1; cfg_bits = 16; }
    if (c == 'd') { cfg_n = 2; cfg_m = 2; cfg_bits = 8; }
    if (c >= 'a' && c <= 'd') { start_i2s(); route_outputs(sig_base); }
    if (c == 'm' || c == '0' || c == '8' || c == 'g' || (c >= 'a' && c <= 'd')) report();
  }
  (void)last;   // reports only on request ('m' or 'p'), so 't' answers are never delayed
  static bool clocks_ok = false;
  static uint32_t last_check = 0, last_toggle = 0;
  static int hb = 0;
  if (millis() - last_check > 2000) {
    last_check = millis();
    double fl = measure(PCNT_UNIT_2, 100000);          // ~4410 counts in 100 ms
    clocks_ok = fl > 43659 && fl < 44541;              // 44.1 kHz +-1 %
    if (clocks_ok) rgbLedWrite(PIN_LED, 0, 25, 0); else rgbLedWrite(PIN_LED, 25, 0, 0);
  }
  if (millis() - last_toggle > (clocks_ok ? 500u : 100u)) {
    last_toggle = millis(); hb ^= 1; gpio_set_level(PIN_HEARTBEAT, hb);
  }
}
