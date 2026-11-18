// Nocs NS2 firmware patch: run without the BridgeCo Wi-Fi module.
//
// The stock firmware only brings audio up once the module reports ready (BCO state 7), and
// its 200 ms poll then keeps reading the module. With an ESP32 (the Atom) supplying the audio
// clocks and a digital input on BR_SD instead, this code replaces four calls in main's loop:
//
//   bco_init_state_machine  -> nocs_task    bring audio up without the module; pick the input
//   module_poll             -> nocs_poll    only the DSP watchdog, no module reads
//   status_led_and_aux_task -> nocs_status  stock bookkeeping, then our LED; drops PE2's AUX
//   key_event_handler       -> nocs_keys    Setup = input mode, IR volume on both inputs
//
// plus one call before the loop (settings_write_u8(0x11, 2) -> nocs_init) to initialise.
// Everything else (standby, wake, IR decoding, volume storage, the DSP image and its FullSound
// tuning) is the stock code, called by address.
//
// Inputs: source 0 = AUX (DSP route 0xce1c), source 1 = digital from the Atom on BR_SD (0xce0c).
// Automatic mode plays the digital input while PC5 (test pad NIR0) is high, which the Atom
// drives while it sends audio, and AUX otherwise. The MCU's own pull-down makes a missing or
// unpowered Atom read as "AUX".
//
// LED (PC6 amber, PC7 green): steady amber while audio starts, blinking amber after a DSP
// failure (for 15 s after the last one), off otherwise and in standby. Changing the input mode
// gives two short flashes: amber = AUX, green = digital, both = automatic. A manual choice
// (Setup button, or the remote's source keys) lasts until the next standby.
#include <stdint.h>

#define R8(a)  (*(volatile uint8_t *)(a))
#define R32(a) (*(volatile uint32_t *)(a))

// ---- stock firmware globals (ARCHITECTURE.md, "RAM: key globals") ----
#define g_ms_tick        R32(0x200000f0)
#define g_sys_ready      R8(0x2000005d)   // gates every DSP write
#define g_powered_on     R8(0x2000005e)
#define g_source_index   R8(0x2000005f)   // 0 AUX, 1 module input (BR_SD)
#define g_dsp_boot_skip  R8(0x20000060)
#define g_muted          R8(0x20000061)
#define g_pending_key    R8(0x20000063)
#define g_led_state      R8(0x2000008f)
#define g_key_lock       R8(0x20000141)
#define g_ir_ready       R8(0x2000030e)
#define g_poll_ts        R32(0x200000cc)  // module_poll's 200 ms timestamp
#define g_wake_flag      R8(0x20000091)
#define g_wake_ts        R32(0x20000094)
#define g_volume         ((volatile uint8_t *)0x200000e6)   // per source, saved at standby

// ---- stock firmware functions (Thumb: address | 1) ----
#define FN(addr, type) ((type)((addr) | 1u))
#define dsp_boot            FN(0x36a8, int (*)(void))
#define dsp_upload          FN(0x3500, void (*)(const void *, uint32_t))
#define dsp_verify_or_reset FN(0x32f0, int (*)(void))
#define set_master_volume   FN(0x8bc4, void (*)(uint32_t))
#define amp_set_unmuted     FN(0x2c9c, void (*)(int))
#define status_led_and_aux  FN(0x5d48, void (*)(void))
#define key_event_handler   FN(0x5404, void (*)(void))
#define ir_code_to_key      FN(0x51e4, uint32_t (*)(void))
#define GPIOPinRead         FN(0x4c88, uint32_t (*)(uint32_t, uint32_t))
#define GPIOPinWrite        FN(0x4dd0, void (*)(uint32_t, uint32_t, uint32_t))
#define delay_ms            FN(0x3964, void (*)(uint32_t))
#define uart_printf         FN(0x7c08, void (*)(const char *, ...))
#define settings_write_u8   FN(0x43d4, void (*)(uint32_t, uint32_t))
#define SysCtlClockGet      FN(0x7f14, uint32_t (*)(void))
#define systick_init_1ms    FN(0x7eb8, void (*)(void))
#define timers_init         FN(0x86d0, void (*)(void))
#define enter_low_power     FN(0x3908, void (*)(void))

#define PORTC          0x40006000u
#define PIN_ACTIVE     0x20u              // PC5, pad NIR0: high = the Atom is sending audio
#define LED_AMBER      0x40u              // PC6
#define LED_GREEN      0x80u              // PC7
#define ROUTE_AUX      ((const void *)0xce1c)
#define ROUTE_DIGITAL  ((const void *)0xce0c)
#define LED_STATE_OURS 0x0e               // a state the stock LED code has no case for

// AUX input level: DSP volume step for source 0 (24 = stock default, 0 dB). Line-level
// sources (a USB DAC at about 2 V) were far too loud at 24, and there is no remote to
// turn it down, so the step is fixed here and applied at every start-up, after the stock
// code has restored (and clamped to 19-32) the stored volumes.
#ifndef NOCS_AUX_STEP
#define NOCS_AUX_STEP 10                  // -21.5 dB, chosen by ear (USB DAC and phone), 2026-11-17
#endif

// key codes produced by the button scanner and ir_code_to_key
enum { K_MUTE = 1, K_IR_DIGITAL = 2, K_IR_AUX = 3, K_PLAY = 9, K_NEXT = 10, K_PREV = 11,
       K_VOL_UP = 13, K_VOL_DOWN = 14, K_POWER = 15, K_SETUP = 0x10, K_SETUP_LONG = 0x11,
       K_RESET = 0x15, K_RESET_LONG = 0x16, K_SETUP_POWER = 0x18 };
enum { MODE_AUTO = 0, MODE_AUX = 1, MODE_DIGITAL = 2 };

// Our state lives in RAM the firmware never uses (its stack tops out at 0x200009c8).
struct nocs {
  uint32_t t_attempt;    // last bring-up attempt
  uint32_t err_until;    // show the error blink until then
  uint32_t t_want;       // when the wanted input last changed
  uint32_t fb_start;     // feedback flashes: start time
  uint8_t up;            // audio is up
  uint8_t mode;          // MODE_*
  uint8_t want;          // last wanted input
  uint8_t fb_leds;       // feedback flash colours, 0 = none
};
#define S ((struct nocs *)0x20001f00)

static int after(uint32_t t) { return (int32_t)(g_ms_tick - t) >= 0; }

static void leds(uint32_t on) {
  GPIOPinWrite(PORTC, LED_AMBER | LED_GREEN, on);
}

static uint8_t wanted_input(void) {
  if (S->mode == MODE_AUX) return 0;
  if (S->mode == MODE_DIGITAL) return 1;
  return GPIOPinRead(PORTC, PIN_ACTIVE) ? 1 : 0;
}

static void set_source(uint8_t src) {
  set_master_volume(0);                     // silent while the DSP input changes
  delay_ms(30);
  g_source_index = src;
  dsp_upload(src ? ROUTE_DIGITAL : ROUTE_AUX, 0x10);
  delay_ms(50);
  if (!g_muted) set_master_volume(g_volume[src]);
  uart_printf("nocs: input %s (%s)\r\n", src ? "digital" : "AUX",
              S->mode == MODE_AUTO ? "auto" : "manual");
}

static void set_mode(uint8_t mode) {
  static const uint8_t colour[3] = {LED_AMBER | LED_GREEN, LED_AMBER, LED_GREEN};
  S->mode = mode;
  S->fb_leds = colour[mode];
  S->fb_start = g_ms_tick;
  S->t_want = g_ms_tick - 1000;             // apply the new mode at once
}

// Called once before main's loop, in place of settings_write_u8(0x11, 2).
void nocs_init(uint32_t a, uint32_t b) {
  uint8_t *p = (uint8_t *)S;
  for (unsigned i = 0; i < sizeof(struct nocs); i++) p[i] = 0;
  S->t_attempt = g_ms_tick - 10000;
  S->err_until = g_ms_tick;
  g_dsp_boot_skip = 0;
  uart_printf("nocs: patched firmware, no module\r\n");
  settings_write_u8(a, b);
}

// In place of bco_init_state_machine (runs while powered on).
void nocs_task(void) {
  uint32_t now = g_ms_tick;
  if (!g_sys_ready) {                       // start-up, power-on, or the DSP watchdog fired
    if (S->up) {
      S->up = 0;
      S->err_until = now + 15000;
      S->t_attempt = now;
      uart_printf("nocs: DSP lost, restarting audio\r\n");
    }
    if (now - S->t_attempt < 2000) return;  // retry spacing
    S->t_attempt = now;
    S->want = wanted_input();
    S->t_want = now;
    g_source_index = S->want;               // dsp_boot routes and sets the volume for it
    g_volume[0] = NOCS_AUX_STEP;            // AUX level, see NOCS_AUX_STEP
    g_sys_ready = 1;
    g_dsp_boot_skip = 0;
    if (dsp_boot() != 0) {
      g_sys_ready = 0;
      S->err_until = now + 15000;
      uart_printf("nocs: DSP boot failed\r\n");
      return;
    }
    amp_set_unmuted(1);
    S->up = 1;
    uart_printf("nocs: audio up, input %s\r\n", g_source_index ? "digital" : "AUX");
    return;
  }
  uint8_t w = wanted_input();
  if (w != S->want) { S->want = w; S->t_want = now; }
  if (w != g_source_index && now - S->t_want >= 200) set_source(w);   // 200 ms debounce
}

// In place of module_poll (runs while g_sys_ready): keep only the DSP watchdog. On a handshake
// timeout dsp_verify_or_reset re-boots the DSP and clears g_sys_ready; nocs_task then restarts.
void nocs_poll(void) {
  if (g_ms_tick - g_poll_ts > 200 && dsp_verify_or_reset() == 0) g_poll_ts = g_ms_tick;
}

// In place of status_led_and_aux_task (runs while powered on).
void nocs_status(void) {
  uint8_t key_before = g_pending_key;
  g_led_state = LED_STATE_OURS;             // the stock LED switch then does nothing
  status_led_and_aux();                     // timers, volume-key enable, ...
  if (g_pending_key == K_IR_AUX && key_before != K_IR_AUX)
    g_pending_key = key_before;             // undo its "PE2 high -> switch to AUX"
  g_led_state = LED_STATE_OURS;

  uint32_t on = 0, now = g_ms_tick;
  if (S->fb_leds) {                         // two 150 ms flashes
    uint32_t t = now - S->fb_start;
    if (t >= 600) S->fb_leds = 0;
    else if (t < 150 || (t >= 300 && t < 450)) on = S->fb_leds;
  }
  if (!S->fb_leds) {
    if (!after(S->err_until)) on = ((now / 250) & 1) ? LED_AMBER : 0;
    else if (!S->up) on = LED_AMBER;
  }
  leds(on);
}

// In place of key_event_handler (runs always, also in standby).
void nocs_keys(void) {
  if (g_key_lock || !g_powered_on) { key_event_handler(); return; }   // stock wake-up path
  uint32_t k = g_pending_key;
  if (k) g_pending_key = 0;
  else if (g_ir_ready == 1) { g_ir_ready = 0; k = ir_code_to_key(); }
  switch (k) {
  case 0:
    return;
  case K_SETUP:                             // cycle auto -> AUX -> digital -> auto
    set_mode((uint8_t)((S->mode + 1) % 3));
    return;
  case K_IR_AUX:                            // remote's source keys: that input, again = auto
    set_mode(S->mode == MODE_AUX ? MODE_AUTO : MODE_AUX);
    return;
  case K_IR_DIGITAL:
    set_mode(S->mode == MODE_DIGITAL ? MODE_AUTO : MODE_DIGITAL);
    return;
  case K_VOL_UP:
  case K_VOL_DOWN: {                        // DSP volume on both inputs, kept per input
    uint8_t src = g_source_index, v = g_volume[src];
    if (k == K_VOL_UP) { if (v < 0x3f) v++; } else { if (v) v--; }
    g_volume[src] = v;
    g_muted = 0;
    set_master_volume(v);
    return;
  }
  case K_MUTE:
    g_muted = !g_muted;
    set_master_volume(g_muted ? 0 : g_volume[g_source_index]);
    return;
  case K_SETUP_LONG: case K_RESET: case K_RESET_LONG: case K_SETUP_POWER:
  case K_PLAY: case K_NEXT: case K_PREV:
    return;                                 // module features: WPS, factory reset, telnet, transport
  default:                                  // power and anything else: stock handling
    if (k == K_POWER) {                     // going to standby:
      S->up = 0;                            //   not a DSP failure
      S->mode = MODE_AUTO;                  //   a manual input choice lasts until standby
    }
    g_pending_key = (uint8_t)k;
    key_event_handler();
    return;
  }
}

// RAM test only: main's loop with the four replacements, entered from a halted CPU over JTAG.
void nocs_test_main(void) {
  nocs_init(0x11, 2);
  for (;;) {
    if (g_powered_on) {
      nocs_task();
      if (g_sys_ready) nocs_poll();
      nocs_status();
    }
    nocs_keys();
    if (g_wake_flag == 2) {
      SysCtlClockGet(); systick_init_1ms(); timers_init();
      g_wake_flag = 3;
      g_wake_ts = g_ms_tick;
    }
    if (g_wake_flag == 3 && g_ms_tick - g_wake_ts > 200) enter_low_power();
    if (g_wake_flag == 1) enter_low_power();
  }
}
