// Audio clock and data source for the Nocs NS2 mainboard (replaces the dead Wi-Fi module).
//
// Outputs, all divided from the ESP32 audio PLL (APLL), so locked to each other by construction:
//   G22  master clock  11.2896 MHz  (256 x 44.1 kHz)  -> pad AMP_MCLK
//   G19  bit clock      2.8224 MHz  ( 64 x 44.1 kHz)  -> pad BR_BCLK
//   G23  word clock       44.1 kHz                    -> pad BR_LRCK
//   G33  audio data, left-justified 24-bit            -> pad BR_SD (DSP pin 10)
//   G25  high while sending audio (input select)      -> pad NIR0 (MCU PC5)
//
// I2S1 is a standard I2S master: APLL 90.3168 MHz / 8 = 11.2896 MHz, / 4 = bit clock, 2 x 32 bits
// per frame = word clock. The data is left-justified 24-bit: MSB on the first bit clock after each
// word-clock edge, changing on the falling edge and valid on the rising edge. That is the format
// the speaker's firmware configures the DSP inputs for (ARCHITECTURE.md, hardware configuration).
//
// I2S1 cannot put its own master clock on any pin the Atom exposes, so I2S0 makes the master clock
// from the same APLL. Two ways, switchable at runtime with 'k':
//   MCLK_BCK (default): I2S0 in standard mode; its bit clock, APLL / 4 / 2 = 11.2896 MHz, is the
//     master clock. A plain divided clock with low DMA load (1.4 MB/s).
//   MCLK_LCD (fallback, measured 2026-11-05): I2S0 in parallel (LCD) mode; its sample clock,
//     APLL / 2 / 2 / 2, is the master clock. Needs 22.6 MB/s of DMA.
// Both I2S blocks divide the same APLL by integers, so the 256 : 64 : 1 ratio is exact; only the
// phase between the master clock and the bit clock is arbitrary, and the receivers do not need it.
//
// Audio data: a looping DMA buffer, silence by default. The Atom's button (G39) toggles a 441 Hz
// test tone, identical on both channels so the left/right order does not matter yet.
// LED: blue = starting, green = clocks ok + silence, cyan = clocks ok + tone, red = fault.
// Heartbeat on G21: toggles every 500 ms when everything measures ok, every 100 ms otherwise.
//
// Self-test: every output pad keeps its input buffer, and a pulse counter (PCNT) counts its rising
// edges, so the firmware measures its own pins (including activity on the data line).
// Serial 115200:
//   m = measure, p = precise measurement, u = DMA underrun check, T = toggle tone,
//   + / - = tone level in 6 dB steps, k = switch master-clock mode, L = cycle load test,
//   F = data-format check (slows I2S1 briefly and decodes its own pins),
//   t = timestamp (calibrate.py), S<sdm0>,<sdm1> = trim the APLL.
#include <Arduino.h>
#include <math.h>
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
#include "soc/gpio_reg.h"
#include <WiFi.h>

static const gpio_num_t PIN_MCLK = GPIO_NUM_22, PIN_BCLK = GPIO_NUM_19, PIN_LRCK = GPIO_NUM_23;
static const gpio_num_t PIN_DATA = GPIO_NUM_33;
static const gpio_num_t PIN_HEARTBEAT = GPIO_NUM_21;
// G25 -> pad NIR0 (MCU PC5, which has a pull-down): high while the Atom sends audio, so the
// patched speaker firmware switches to this input automatically and back to AUX when low.
static const gpio_num_t PIN_ACTIVE = GPIO_NUM_25;
static const int PIN_BUTTON = 39;                    // Atom button, external pull-up, low = pressed
static const int PIN_LED = 27;

// ---- audio PLL ----
// sdm0 = 28 is the nearest setting for an ideal 40 MHz crystal (-0.3 ppm). This Atom's crystal
// measured -0.92 ppm against the Mac's NTP clock (calibrate.py, 2026-11-05, room temperature),
// so 29 is the best single step: master clock 11289605 Hz (+0.47 ppm) instead of -1.22 ppm.
static uint32_t apll_sdm0 = 29, apll_sdm1 = 8, apll_sdm2 = 5;
static double apll_nominal() {   // Hz, assuming an exact 40 MHz crystal
  return 40e6 * (4 + apll_sdm2 + apll_sdm1 / 256.0 + apll_sdm0 / 65536.0) / 4.0;
}
static void start_apll() {
  // f_out = 40 MHz * (4 + sdm2 + sdm1/2^8 + sdm0/2^16) / (2 * (o_div + 2)), VCO ~361 MHz
  rtc_clk_apll_enable(true);
  rtc_clk_apll_coeff_set(0, apll_sdm0, apll_sdm1, apll_sdm2);
}

// ---- common I2S helpers ----
static void i2s_reset(i2s_dev_t *dev) {
  dev->conf.tx_reset = 1; dev->conf.tx_reset = 0;
  dev->conf.tx_fifo_reset = 1; dev->conf.tx_fifo_reset = 0;
  dev->lc_conf.out_rst = 1; dev->lc_conf.out_rst = 0;
  dev->lc_conf.ahbm_rst = 1; dev->lc_conf.ahbm_rst = 0;
  dev->lc_conf.ahbm_fifo_rst = 1; dev->lc_conf.ahbm_fifo_rst = 0;
}
static void i2s_clock(i2s_dev_t *dev, int clkm_div, int bck_div, int bits) {
  dev->sample_rate_conf.val = 0;
  dev->sample_rate_conf.tx_bits_mod = bits;
  dev->sample_rate_conf.rx_bits_mod = bits;
  dev->sample_rate_conf.tx_bck_div_num = bck_div;
  dev->sample_rate_conf.rx_bck_div_num = bck_div;
  dev->clkm_conf.val = 0;
  dev->clkm_conf.clka_en = 1;                        // clock source: APLL
  dev->clkm_conf.clkm_div_a = 1;
  dev->clkm_conf.clkm_div_b = 0;                     // integer division only
  dev->clkm_conf.clkm_div_num = clkm_div;
  dev->clkm_conf.clk_en = 1;
}
// One DMA descriptor linked to itself: the buffer plays in a loop with no CPU involvement.
static void i2s_loop_dma(i2s_dev_t *dev, lldesc_t *d, void *buf, int bytes) {
  memset(d, 0, sizeof *d);
  d->size = bytes;
  d->length = bytes;
  d->buf = (uint8_t *)buf;
  d->owner = 1;
  d->eof = 0;
  d->qe.stqe_next = d;
  dev->lc_conf.val = I2S_OUT_DATA_BURST_EN | I2S_OUTDSCR_BURST_EN;
  dev->out_link.addr = (uint32_t)d;
  dev->out_link.start = 1;
  dev->conf.tx_start = 1;
}

// ---- I2S0: master clock ----
enum { MCLK_BCK = 0, MCLK_LCD = 1 };
static int mclk_mode = MCLK_BCK;
static const int MCLK_BYTES = 1024;                  // content is irrelevant, only the clock is used
static uint8_t *mclk_buf;
static lldesc_t *mclk_desc;

static void start_i2s0() {
  periph_module_enable(PERIPH_I2S0_MODULE);
  periph_module_reset(PERIPH_I2S0_MODULE);
  i2s_dev_t *dev = &I2S0;
  i2s_reset(dev);
  dev->pdm_conf.tx_pdm_en = 0;
  dev->pdm_conf.rx_pdm_en = 0;
  dev->conf2.val = 0;
  dev->fifo_conf.val = 0;
  dev->fifo_conf.tx_fifo_mod_force_en = 1;
  dev->fifo_conf.rx_fifo_mod_force_en = 1;
  dev->fifo_conf.tx_data_num = 32;
  dev->fifo_conf.rx_data_num = 32;
  dev->fifo_conf.dscr_en = 1;
  dev->conf1.val = 0;
  dev->conf1.tx_pcm_bypass = 1;
  dev->conf_chan.val = 0;
  dev->timing.val = 0;
  if (mclk_mode == MCLK_LCD) {                       // the configuration measured on 2026-11-05
    dev->conf2.lcd_en = 1;
    i2s_clock(dev, 2, 2, 16);
    dev->fifo_conf.tx_fifo_mod = 1;
    dev->conf_chan.tx_chan_mod = 1;
    dev->conf_chan.rx_chan_mod = 1;
    dev->conf.tx_right_first = 1;
  } else {                                           // standard mode, bit clock = master clock
    dev->conf.tx_slave_mod = 0;
    dev->conf.tx_msb_shift = 0;
    dev->conf.tx_short_sync = 0;
    dev->conf.tx_mono = 0;
    i2s_clock(dev, 4, 2, 32);                        // 90.3168 / 4 / 2 = 11.2896 MHz
    dev->fifo_conf.tx_fifo_mod = 2;                  // 32-bit stereo
    dev->conf_chan.tx_chan_mod = 0;
  }
  if (!mclk_buf) mclk_buf = (uint8_t *)heap_caps_calloc(1, MCLK_BYTES, MALLOC_CAP_DMA);
  if (!mclk_desc) mclk_desc = (lldesc_t *)heap_caps_malloc(sizeof(lldesc_t), MALLOC_CAP_DMA);
  i2s_loop_dma(dev, mclk_desc, mclk_buf, MCLK_BYTES);
}

// ---- I2S1: bit clock, word clock, audio data ----
static const int FRAMES = 400;                       // 4 periods of 441 Hz; 3200 bytes (< 4095)
static uint32_t *audio_buf;                          // [left, right] 32-bit words, data in bits 31..8
static lldesc_t *audio_desc;
static bool tone_on = false;
static int tone_db = -20;                            // dBFS
static bool fmt_test = false;                        // 'F': known words instead of audio

static void fill_audio() {
  if (fmt_test) {                                    // first word 0x123456, second 0xABCDEF
    for (int i = 0; i < FRAMES; i++) { audio_buf[2 * i] = 0x12345600; audio_buf[2 * i + 1] = 0xABCDEF00; }
    return;
  }
  double amp = tone_on ? 8388607.0 * pow(10.0, tone_db / 20.0) : 0.0;
  for (int i = 0; i < FRAMES; i++) {
    int32_t s = (int32_t)lround(amp * sin(2 * M_PI * i / 100.0));   // 44100 / 100 = 441 Hz
    uint32_t w = (uint32_t)s << 8;                   // 24-bit sample, MSB-aligned in the slot
    audio_buf[2 * i] = w;
    audio_buf[2 * i + 1] = w;
  }
}

static void start_i2s1(int clkm_div = 8, int bck_div = 4) {
  periph_module_enable(PERIPH_I2S1_MODULE);
  periph_module_reset(PERIPH_I2S1_MODULE);
  i2s_dev_t *dev = &I2S1;
  i2s_reset(dev);
  dev->conf2.val = 0;                                // standard serial mode
  dev->conf.tx_slave_mod = 0;                        // master: drives bit and word clocks
  dev->conf.tx_msb_shift = 0;                        // left-justified (1 would be Philips I2S)
  dev->conf.tx_short_sync = 0;
  dev->conf.tx_mono = 0;
  dev->conf.tx_msb_right = 0;
  dev->conf.tx_right_first = 0;
  i2s_clock(dev, clkm_div, bck_div, 32);             // 11.2896 MHz / 4 = 2.8224 MHz, / 64 = 44.1 kHz
  dev->fifo_conf.val = 0;
  dev->fifo_conf.tx_fifo_mod_force_en = 1;
  dev->fifo_conf.rx_fifo_mod_force_en = 1;
  dev->fifo_conf.tx_fifo_mod = 2;                    // 32-bit stereo
  dev->fifo_conf.tx_data_num = 32;
  dev->fifo_conf.rx_data_num = 32;
  dev->fifo_conf.dscr_en = 1;
  dev->conf1.val = 0;
  dev->conf1.tx_pcm_bypass = 1;
  dev->conf_chan.val = 0;
  dev->conf_chan.tx_chan_mod = 0;                    // both channels from memory
  dev->timing.val = 0;
  if (!audio_buf) audio_buf = (uint32_t *)heap_caps_calloc(FRAMES * 2, 4, MALLOC_CAP_DMA);
  if (!audio_desc) audio_desc = (lldesc_t *)heap_caps_malloc(sizeof(lldesc_t), MALLOC_CAP_DMA);
  fill_audio();
  i2s_loop_dma(dev, audio_desc, audio_buf, FRAMES * 8);
}

// ---- pin routing ----
static void route(gpio_num_t pin, int sig) {
  esp_rom_gpio_pad_select_gpio(pin);
  gpio_set_direction(pin, GPIO_MODE_INPUT_OUTPUT);   // keep the input buffer for PCNT
  gpio_pullup_dis(pin);
  gpio_pulldown_dis(pin);
  esp_rom_gpio_connect_out_signal(pin, sig, false, false);
  gpio_set_drive_capability(pin, GPIO_DRIVE_CAP_2);
}
static void route_mclk() { route(PIN_MCLK, mclk_mode == MCLK_LCD ? I2S0O_WS_OUT_IDX : I2S0O_BCK_OUT_IDX); }
static void route_all() {
  route_mclk();
  route(PIN_BCLK, I2S1O_BCK_OUT_IDX);
  route(PIN_LRCK, I2S1O_WS_OUT_IDX);
  route(PIN_DATA, I2S1O_DATA_OUT23_IDX);
}

// ---- self-measurement ----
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
static const pcnt_unit_t PC_MCLK = PCNT_UNIT_0, PC_BCLK = PCNT_UNIT_1, PC_LRCK = PCNT_UNIT_2,
                         PC_DATA = PCNT_UNIT_3;

static double measure(pcnt_unit_t unit, int64_t gate_us) {   // rising edges per second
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
  bool quiet = gate_us <= 20000;                     // keep short gates free of interrupt jitter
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
static double measure_diff(pcnt_unit_t unit, int64_t g1, int64_t g2, int pairs = 0) {
  double s1 = 0, s2 = 0; int64_t d1 = 0, d2 = 0, t;
  if (pairs <= 0) pairs = g2 > 20000 ? 6 : 60;
  for (int i = 0; i < pairs; i++) {                  // average several pairs
    s1 += measure_counts(unit, g1, &t); d1 += t;
    s2 += measure_counts(unit, g2, &t); d2 += t;
  }
  return (s2 - s1) * cpu_hz() / double(d2 - d1);
}
static void report_precise() {
  int64_t dummy; measure_counts(PC_MCLK, 300, &dummy); measure_counts(PC_MCLK, 2850, &dummy);  // warm-up
  double fm = measure_diff(PC_MCLK, 300, 2850);
  double fb = measure_diff(PC_BCLK, 1000, 11500);
  double fl = measure_diff(PC_LRCK, 50000, 740000);
  // frequencies relative to the crystal; expected values follow from the APLL setting
  double exp_m = apll_nominal() / 8.0, exp_b = exp_m / 4.0, exp_l = exp_m / 256.0;
  Serial.printf("vs APLL setting: MCLK %+.1f ppm  BCLK %+.1f ppm  LRCK %+.1f ppm  (APLL nominal %.3f Hz)\n",
                (fm / exp_m - 1) * 1e6, (fb / exp_b - 1) * 1e6, (fl / exp_l - 1) * 1e6, apll_nominal());
  Serial.printf("PRECISE  MCLK %.5f MHz (%+.0f ppm)  BCLK %.5f MHz (%+.0f ppm)  LRCK %.4f kHz (%+.0f ppm)  ratios %.3f / %.3f\n",
                fm / 1e6, (fm / 11289600.0 - 1) * 1e6, fb / 1e6, (fb / 2822400.0 - 1) * 1e6,
                fl / 1e3, (fl / 44100.0 - 1) * 1e6, fm / fl, fb / fl);
}

// Periodic check, also used by the LED and heartbeat.
struct Status { double fm, fb, fl, fd; bool clocks_ok, data_ok; };
static Status check() {
  Status s;
  s.fm = measure_diff(PC_MCLK, 300, 2850, 4);        // a plain 2 ms gate reads up to 0.7 % low
  s.fb = measure(PC_BCLK, 10000);                    // ~28.2k counts
  s.fl = measure(PC_LRCK, 100000);                   // ~4.4k counts
  s.fd = measure(PC_DATA, 10000);                    // rising edges on the data line
  auto near = [](double f, double want) { return f > want * 0.99 && f < want * 1.01; };
  s.clocks_ok = near(s.fm, 11289600) && near(s.fb, 2822400) && near(s.fl, 44100);
  s.data_ok = tone_on ? s.fd > 10000 : s.fd == 0;    // the tone toggles the line ~10^5 times/s
  return s;
}
static void report() {
  Status s = check();
  Serial.printf("mclk=%s tone=%s(%d dBFS)  MCLK %.4f MHz  BCLK %.4f MHz  LRCK %.3f kHz  ratios %.2f / %.2f  "
                "DATA %.0f edges/s  clocks %s data %s\n",
                mclk_mode == MCLK_LCD ? "lcd" : "bck", tone_on ? "on" : "off", tone_db,
                s.fm / 1e6, s.fb / 1e6, s.fl / 1e3, s.fl > 0 ? s.fm / s.fl : 0, s.fl > 0 ? s.fb / s.fl : 0,
                s.fd, s.clocks_ok ? "ok" : "FAULT", s.data_ok ? "ok" : "FAULT");
}

// ---- format check ('F') ----
// Slows I2S1 down to a ~5.6 kHz bit clock, plays two known 24-bit words, and reads G19/G23/G33
// with the CPU. Same hardware, same edge relationships, just slow enough to poll. Checks:
//   - data and word clock change only while the bit clock is low (i.e. on its falling edge),
//   - 32 bit clocks per word-clock half,
//   - the word sampled from the first rising edge after a word-clock change is 0x123456 or
//     0xABCDEF followed by 0x00 (left-justified; Philips I2S would be shifted by one bit).
static const int CAP = 320;
static uint8_t cap_d[CAP], cap_l[CAP];
static IRAM_ATTR int capture(int *d_hi, int *d_lo, int *l_hi, int *l_lo) {
  uint32_t in0 = REG_READ(GPIO_IN_REG), in1 = REG_READ(GPIO_IN1_REG);
  uint32_t pb = (in0 >> PIN_BCLK) & 1, pl = (in0 >> PIN_LRCK) & 1, pd = (in1 >> (PIN_DATA - 32)) & 1;
  int k = 0;
  uint32_t c0 = esp_cpu_get_cycle_count(), limit = (uint32_t)(cpu_hz() / 10);   // 100 ms
  while (k < CAP && (uint32_t)(esp_cpu_get_cycle_count() - c0) < limit) {
    // data (GPIO_IN1) before the clocks (GPIO_IN): a data change on a falling edge is then always
    // seen with the bit clock already low, and one on a rising edge always with it high
    in1 = REG_READ(GPIO_IN1_REG); in0 = REG_READ(GPIO_IN_REG);
    uint32_t b = (in0 >> PIN_BCLK) & 1, l = (in0 >> PIN_LRCK) & 1, d = (in1 >> (PIN_DATA - 32)) & 1;
    if (d != pd) { if (b) (*d_hi)++; else (*d_lo)++; }
    if (l != pl) { if (b) (*l_hi)++; else (*l_lo)++; }
    if (b && !pb) { cap_d[k] = d; cap_l[k] = l; k++; }
    pb = b; pl = l; pd = d;
  }
  return k;
}
static void format_check() {
  fmt_test = true;
  start_i2s1(255, 63);                               // 90.3168 MHz / 255 / 63 = 5.62 kHz bit clock
  delay(30);
  int d_hi = 0, d_lo = 0, l_hi = 0, l_lo = 0;
  noInterrupts();
  int n = capture(&d_hi, &d_lo, &l_hi, &l_lo);
  interrupts();
  fmt_test = false;
  start_i2s1();                                      // back to 44.1 kHz and the normal buffer
  route_all();
  Serial.printf("FORMAT %d bit clocks captured; data changed %d x with bit clock low, %d x high; "
                "word clock changed %d x low, %d x high\n", n, d_lo, d_hi, l_lo, l_hi);
  int i = 1;
  while (i < n && cap_l[i] == cap_l[i - 1]) i++;
  int good = 0, bad = 0;
  for (; i + 32 <= n; i += 32) {
    uint32_t w = 0; bool steady = true;
    for (int j = 0; j < 32; j++) { w = (w << 1) | cap_d[i + j]; if (cap_l[i + j] != cap_l[i]) steady = false; }
    bool edge_ok = i + 32 >= n || cap_l[i + 32] != cap_l[i];
    bool ok = steady && edge_ok && (w == 0x12345600 || w == 0xABCDEF00);
    Serial.printf("  word clock %s: %08lX%s\n", cap_l[i] ? "high" : "low ", (unsigned long)w,
                  ok ? "" : (steady && edge_ok ? "  <- unexpected value" : "  <- half not 32 bits"));
    if (ok) good++; else bad++;
  }
  bool edges_ok = d_hi == 0 && l_hi == 0 && d_lo > 0 && l_lo > 0;
  Serial.printf("FORMAT %s: %d words ok, %d bad, edges %s\n", good > 0 && bad == 0 && edges_ok ? "PASS" : "FAIL",
                good, bad, edges_ok ? "ok" : "WRONG");
}

// ---- load generator (core 0), to test whether CPU/memory/radio load disturbs the outputs ----
static volatile int load_mode = 0;                   // 0 idle, 1 CPU + memory copying, 2 also Wi-Fi scans
static uint8_t load_a[32768], load_b[32768];
static void load_task(void *) {
  bool wifi_on = false;
  for (;;) {
    if (load_mode >= 1) {
      for (int i = 0; i < 8; i++) {                 // ~85 % busy: bursts of SRAM traffic and math
        memcpy(load_b, load_a, sizeof load_a); memcpy(load_a, load_b, sizeof load_b);
        volatile float x = 1.0f; for (int k = 0; k < 2000; k++) x = x * 1.0001f + 0.5f;
      }
    }
    if (load_mode == 2) {
      if (!wifi_on) { WiFi.mode(WIFI_STA); wifi_on = true; }
      if (WiFi.scanComplete() != WIFI_SCAN_RUNNING) WiFi.scanNetworks(true);   // results not used
    } else if (wifi_on) { WiFi.scanDelete(); WiFi.mode(WIFI_OFF); wifi_on = false; }
    vTaskDelay(1);                                   // let the idle task feed the watchdog
  }
}
// Latch check: clear the I2S interrupt flags, wait, and report whether either transmit FIFO ever
// ran empty (an underrun would stall or repeat data while the clocks run on).
static void underrun_check(int ms) {
  I2S0.int_clr.val = 0xffffffff;
  I2S1.int_clr.val = 0xffffffff;
  delay(ms);
  Serial.printf("UNDERRUN check %d ms, load=%d: I2S0 tx_fifo_empty=%d dscr_err=%d  I2S1 tx_fifo_empty=%d dscr_err=%d\n",
                ms, load_mode, (int)I2S0.int_raw.tx_rempty, (int)I2S0.int_raw.out_dscr_err,
                (int)I2S1.int_raw.tx_rempty, (int)I2S1.int_raw.out_dscr_err);
}

// ---- status ----
static bool status_ok = false;
static void show_status() {
  if (!status_ok) rgbLedWrite(PIN_LED, 25, 0, 0);
  else if (tone_on) rgbLedWrite(PIN_LED, 0, 20, 20);
  else rgbLedWrite(PIN_LED, 0, 25, 0);
}
static void set_tone(bool on) {
  tone_on = on;
  fill_audio();                                      // rewritten in place; a click at most
  gpio_set_level(PIN_ACTIVE, on);                    // "digital input active" to the speaker
  show_status();
  Serial.printf("TONE %s, %d dBFS\n", on ? "on" : "off", tone_db);
}

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println("\natomclock: audio clocks + left-justified 24-bit data on BR_SD");
  gpio_reset_pin(PIN_DATA);                          // G33: digital function, not the RTC/32k-crystal pad
  setup_pcnt(PC_MCLK, PIN_MCLK);                     // PCNT config first: it reconfigures the pins
  setup_pcnt(PC_BCLK, PIN_BCLK);
  setup_pcnt(PC_LRCK, PIN_LRCK);
  setup_pcnt(PC_DATA, PIN_DATA);
  start_apll();
  start_i2s0();
  start_i2s1();
  route_all();
  gpio_reset_pin(PIN_HEARTBEAT);
  gpio_set_direction(PIN_HEARTBEAT, GPIO_MODE_OUTPUT);
  gpio_reset_pin(PIN_ACTIVE);
  gpio_set_direction(PIN_ACTIVE, GPIO_MODE_OUTPUT);
  gpio_set_level(PIN_ACTIVE, 0);                     // silence: let the speaker play AUX
  pinMode(PIN_BUTTON, INPUT);
  rgbLedWrite(PIN_LED, 0, 0, 25);                    // blue until the first check
  xTaskCreatePinnedToCore(load_task, "load", 4096, nullptr, 1, nullptr, 0);
  Serial.printf("APLL o_div=0 sdm0=%u sdm1=%u sdm2=%u, nominal %.3f Hz\n",
                (unsigned)apll_sdm0, (unsigned)apll_sdm1, (unsigned)apll_sdm2, apll_nominal());
  Serial.println("expect: MCLK 11.2896 MHz, BCLK 2.8224 MHz, LRCK 44.100 kHz, ratios 256 / 64, DATA 0 (silence)");
}

void loop() {
  if (Serial.available()) {
    int c = Serial.read();
    if (c == 't') { Serial.printf("T %lld\n", (long long)esp_timer_get_time()); return; }
    if (c == 'S') {                                  // S<sdm0>,<sdm1>\n : trim the APLL
      String a = Serial.readStringUntil('\n');
      int comma = a.indexOf(',');
      apll_sdm0 = a.substring(0, comma).toInt();
      if (comma > 0) apll_sdm1 = a.substring(comma + 1).toInt();
      rtc_clk_apll_coeff_set(0, apll_sdm0, apll_sdm1, apll_sdm2);
      Serial.printf("APLL set sdm0=%u sdm1=%u sdm2=%u nominal %.3f Hz -> MCLK %.4f Hz\n",
                    (unsigned)apll_sdm0, (unsigned)apll_sdm1, (unsigned)apll_sdm2, apll_nominal(), apll_nominal() / 8.0);
      return;
    }
    if (c == 'm') report();
    if (c == 'p') report_precise();
    if (c == 'u') underrun_check(3000);
    if (c == 'F') format_check();
    if (c == 'T') set_tone(!tone_on);
    if (c == '+' || c == '-') {
      tone_db = constrain(tone_db + (c == '+' ? 6 : -6), -60, -6);
      set_tone(tone_on);
    }
    if (c == 'k') {
      mclk_mode = mclk_mode == MCLK_LCD ? MCLK_BCK : MCLK_LCD;
      start_i2s0(); route_mclk(); report();
    }
    if (c == 'L') { load_mode = (load_mode + 1) % 3; Serial.printf("LOAD mode %d\n", load_mode); }
  }

  // button: toggle the tone on each press (40 ms debounce)
  static bool btn_prev = true;
  static uint32_t btn_t = 0;
  bool btn = digitalRead(PIN_BUTTON);
  if (btn != btn_prev && millis() - btn_t > 40) {
    btn_t = millis(); btn_prev = btn;
    if (!btn) set_tone(!tone_on);
  }

  static uint32_t last_check = 0, last_toggle = 0;
  static int hb = 0;
  if (millis() - last_check > 2000) {
    last_check = millis();
    Status s = check();
    status_ok = s.clocks_ok && s.data_ok;
    show_status();
  }
  if (millis() - last_toggle > (status_ok ? 500u : 100u)) {
    last_toggle = millis(); hb ^= 1; gpio_set_level(PIN_HEARTBEAT, hb);
  }
}
