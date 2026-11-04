#!/usr/bin/env python3
"""Write firmware/audit.tsv: one verdict per function (audit passes 2 and 3, 2026-11-04).

verdict:    confirmed | renamed (pass 1-3) | new (found in pass 2 or 3)
            | corrected (pass 3: name kept, but the earlier description was wrong)
confidence: high = read in full and consistent with registers / callers / bench logs
            medium = role clear, exact identity not provable from code alone
            low = group label only (C library internals)
"""
import csv, sys

V = {}  # name -> (verdict, confidence, purpose)
def v(name, verdict, conf, purpose): V[name] = (verdict, conf, purpose)

# ---------------- bootloader ----------------
v("boot_vector_table","confirmed","high","bootloader vector table at 0x0")
v("boot_copy_to_ram","renamed","high","copy bootloader to RAM 0x20000000, zero BSS, VTOR->RAM (was boot_jump_to_app)")
v("boot_Reset_Handler","confirmed","high","decide: UART loader / XMODEM update / jump to app at 0x1400")
v("boot_SVCall_Handler","confirmed","high","entry from app's enter_bootloader_update; re-copies loader to RAM")
v("boot_GPIOA_Handler","confirmed","high","bootloader default IRQ handler (infinite loop); only the GPIOA vector points at it")
v("boot_delay_loop","confirmed","high","busy-wait loop")
v("boot_delay","confirmed","high","delay wrapper")
v("boot_call_should_enter_uart","renamed","high","trampoline to RAM copy of 0x600")
v("boot_call_uart_init","renamed","high","trampoline to RAM copy of 0x718")
v("boot_call_update_flag_set","renamed","high","trampoline to RAM copy of 0x652")
v("boot_call_spi_init","renamed","high","trampoline to RAM copy of 0x18a")
v("boot_led_toggle","renamed","high","toggle PC6/PC7 LEDs during update")
v("boot_spi_init","renamed","high","SSI0 mode 3 8-bit; PC4 CS out, PB1 module reset high, PC5 in with PULL-DOWN, PC6/7 LEDs")
v("boot_crc16_ccitt","renamed","high","CRC-16-CCITT poly 0x1021 (XMODEM-CRC)")
v("boot_xmodem_write_block","renamed","high","verify XMODEM block CRC, program 128 B at 0x1400+n*128")
v("boot_xmodem_update_loop","confirmed","high","OTA update over SPI from module: '*$#' start, 'C', ACK 0x06/NAK 0x15, done on status 0x25")
v("boot_setup_button_held","new","high","PE3 (Setup) low at power-on -> force UART loader")
v("boot_should_enter_uart","new","high","app image invalid (SP/reset vector check) or Setup held")
v("boot_update_flag_set","new","high","settings[4] in {1,2} -> run XMODEM update")
v("boot_uart_init","new","high","UART0 115200 8N1 for the serial loader")
v("boot_flash_range_valid","renamed","high","DOWNLOAD allowed only at 0x1400 or the settings page")
v("boot_uart_serial_loader","renamed","high","TI serial boot loader: PING/DOWNLOAD/RUN/GET_STATUS/SEND_DATA/RESET, status 0x40-0x44")
v("boot_uart_send_ack","renamed","high","send 2-byte ACK")
v("boot_uart_recv_packet","renamed","high","receive [size][csum][data], NAK on checksum error")
v("boot_uart_send_packet","renamed","high","send packet, wait for 0xCC")
v("boot_uart_flush","renamed","high","wait for UART0 TX idle (was boot_uart_putc)")
v("boot_uart_send","renamed","high","UART0 blocking send")
v("boot_uart_recv","renamed","high","UART0 blocking receive")
v("boot_settings_read","confirmed","high","read byte of settings page 0xFC00")
v("boot_settings_write","renamed","high","BUG: erases settings page, writes back 32 uninitialised stack bytes")
v("boot_GPIOPinRead","confirmed","high","inline GPIO read")
v("boot_GPIOPinWrite","renamed","high","inline GPIO write")
v("boot_ssi_xfer","confirmed","high","polled SSI0 byte transfer with timeout")
v("boot_bco_send_escaped","renamed","high","module SPI byte with 0x27 escaping")
v("boot_bco_recv_escaped","renamed","high","module SPI receive with unescaping")
v("boot_bco_wait_response","renamed","high","poll module for non-0xFF response, 2000 tries")
v("boot_bco_send_cmd","renamed","high","module type-0 command (no callers: dead)")
v("boot_bco_recv_packet","confirmed","high","module type-1 request + read reply / payload")
v("boot_bco_read_reg","renamed","high","module register read")
v("boot_bco_send","confirmed","high","module type-2 block write")
v("boot_bco_read_block","renamed","high","module type-3 read (no callers: dead)")
v("boot_bco_set_fw_source","renamed","high","write CNE FirmwareDownload/Source2 (no callers: dead)")
# ---------------- app startup / runtime glue ----------------
for n,p in [("app_vector_table","app vector table at 0x1400"),("app_Reset_Handler","app reset -> __scatterload"),
            ("app_NMI_Handler","infinite loop"),("app_HardFault_Handler","infinite loop"),
            ("app_Default_Handler_28vecs","unused IRQs, infinite loop"),("app_entry","scatterload + rt_entry"),
            ("rt_scatterload","Keil __scatterload: decompress RW (0xd370->0x20000000, 0x160 B) + zero-init 0x868 B"),
            ("rt_entry","heap init, lib init, main()")]:
    v(n,"confirmed","high",p)
# ---------------- application ----------------
app = {
 "main":("confirmed","high","init, warm/cold start decision, main loop: BCO machine, module_poll (only if g_sys_ready), status task, keys, sleep"),
 "boot_banner_and_hw_init":("confirmed","high","HW init; cold boot: clear g_sys_ready + module reset (PB1); prints Power On + reset cause"),
 "gpio_init_all":("confirmed","high","full pin config incl. PC5 pull-DOWN, PB4-6 pull-ups, PD4/PE0/PB7 outputs high"),
 "i2c_bus_idle_init":("confirmed","high","PB2/PB3 outputs high (I2C idle)"),
 "flash_timing_init":("renamed","high","FlashUsecSet(clock/1MHz) (was flash_settings_init)"),
 "IntMasterEnable":("renamed","high","enable interrupts (was bss_clear)"),
 "ir_receiver_init":("renamed","high","PE1 both-edge IRQ, pull-up, INT_GPIOE"),
 "ir_decode_edge":("renamed","high","IR pulse-width decoder (NEC-style timing) (was gpioe_isr_body)"),
 "ir_code_to_key":("renamed","high","IR code -> key event (source/power/mute/vol/transport)"),
 "app_GPIOE_Handler":("confirmed","high","IR edge timestamp via Timer1 -> ir_decode_edge; wake flag"),
 "app_GPIOB_Handler":("confirmed","high","wake-flag ISR; GPIO-B IRQ never enabled: dead"),
 "app_GPIOD_Handler":("confirmed","high","wake-flag ISR; GPIO-D IRQ never enabled: dead"),
 "app_I2C0_Handler":("confirmed","high","clears I2C0 int; I2C0 hardware unused (bit-banged bus)"),
 "app_SSI0_Handler":("confirmed","high","IRQ-driven SSI transfer; SSI0 IRQ never enabled: dead"),
 "app_SysTick_Handler":("confirmed","high","1 ms tick, sw timers, UART activity countdown"),
 "app_Timer0A_Handler":("confirmed","high","100 Hz -> button scan"),
 "app_Timer1A_Handler":("confirmed","high","clear int only (Timer1 free-runs for IR timing)"),
 "app_UART0_Handler":("confirmed","high","buffers RX bytes; nothing ever reads them"),
 "timer0a_periodic_task":("confirmed","high","button scan: PE3 Setup, PE4 Power, PD5 Reset, PE3+PE4 combo"),
 "key_event_handler":("confirmed","high","key dispatcher: source switch, volume, mute, power/standby, WPS, factory reset, factory test mode"),
 "status_led_and_aux_task":("renamed","high","LED state machine (PC6 amber/PC7 green), beep, PE2-high in source 1 -> queue key 3 (AUX) (was buttons_porte_scan)"),
 "led_amber_on":("renamed","high","amber on, green off (was led_set_idle)"),
 "led_blink_a":("confirmed","high","LED blink pattern"),"led_blink_b":("confirmed","high","LED blink pattern"),
 "enter_low_power":("confirmed","high","gate clocks, arm PE3/PE4 wake, deep sleep"),
 "stub_nop":("renamed","high","empty placeholder (planned power-rail control)"),
 "bco_init_state_machine":("confirmed","high","module bring-up: gated on PB6; wait PC5 high; status '!'; state 7 sets g_sys_ready, dsp_boot, unmute"),
 "bco_configure_properties":("confirmed","high","sets g_sys_ready=1, reads/writes module CNE properties"),
 "bco_reset_pulse":("confirmed","high","module reset pulse on PB1"),
 "module_poll":("confirmed","high","every 200 ms: DSP verify, module status reg 0x11 -> LED state / update / reboot"),
 "bco_message_handler":("confirmed","high","state 8: read module message when PC5 high; AirPlay volume/state, iAP tunnel"),
 "bco_read_register":("confirmed","high","module type-1 register read, aborts if PB6 low"),
 "bco_read_string":("confirmed","high","module type-3 read, aborts if PB6 low"),
 "bco_read_byte":("confirmed","high","SPI read with unescaping"),
 "bco_send_cmd":("confirmed","high","module type-0 command, only if g_sys_ready"),
 "bco_send_block":("confirmed","high","module type-2 block write, only if g_sys_ready"),
 "bco_wait_reg_e3":("renamed","high","poll module reg 0xE3 until it equals arg (was bco_send_value)"),
 "bco_spi_byte_escaped":("confirmed","high","wrapper"),"bco_spi_escape":("confirmed","high","0xFF->27 01, 0x27->27 27"),
 "bco_get_cne":("confirmed","high","read module CNE property via reg 0x45 'R'"),
 "bco_write_cne":("confirmed","high","write module CNE property via reg 0x45 'W'"),
 "auto_switch_to_airplay":("confirmed","high","switch to source 1 when module reports AirPlay playing"),
 "set_airplay_volume":("confirmed","high","send volume to module (source 1 only)"),
 "enter_bootloader_update":("confirmed","high","disable IRQs, SVC into bootloader"),
 "iap_rx_byte":("renamed","high","assemble FF 55 iAP frames"),
 "iap_frame_dispatch":("renamed","high","verify iAP checksum, ack, dispatch"),
 "iap_state_machine":("confirmed","high","iAP replies incl. identity 'HAV/DS9800W/12'"),
 "iap_report_settings":("renamed","high","report volume/EQ to phone app"),
 "iap_report_capabilities":("renamed","high","report capabilities to phone app"),
 "iap_send_packet":("confirmed","high","build/send iAP packet via module reg 0x79"),
 "iap_send_ack":("confirmed","high","iAP ack"),"iap_checksum":("confirmed","high","two's-complement sum"),
 "remote_settings_cmd":("confirmed","high","settings from phone app: volume, DSC EQ, DBB, FullSound"),
 "dsp_boot":("confirmed","high","PB0 amp reset low, PD1 DSP reset, handshake + upload 13,744 B image, source block, FullSound, volume, amp init"),
 "dsp_upload":("renamed","high","upload N BYTES in 4-byte transactions (was dsp_send_words)"),
 "dsp_reset_pulse":("confirmed","high","PD1 low 10 ms, high, 20 ms"),
 "dsp_send_cmd5":("confirmed","high","5-byte DSP command"),
 "dsp_write_cmd":("renamed","high","DSP write cmd+value; returns ok if g_sys_ready==0"),
 "dsp_read_status_cmp":("confirmed","high","wait PD2 (SCP_IRQ) low, read 4 status bytes, compare"),
 "dsp_wait_handshake":("confirmed","high","PD3 (SCP_BSY) high or PD2 (SCP_IRQ) low, 500 ms, sticky error"),
 "dsp_verify_or_reset":("confirmed","high","write volume; on failure DSP_reset + clear g_sys_ready"),
 "set_master_volume":("confirmed","high","gain table 0xcce0 -> 3 DSP addresses"),
 "fullsound_set":("confirmed","high","apply stored FullSound setting (default off)"),
 "eq_settings_apply":("confirmed","high","EQ presets by mode/DBB/volume (only from phone app)"),
 "dsp_loudness_by_volume":("confirmed","medium","volume-dependent EQ coefficients"),
 "dsp_set_eq_4band":("confirmed","medium","write band coefficients"),"dsp_set_eq_2band":("confirmed","medium","write band coefficients"),
 "amp_init_tas5710":("confirmed","high","PB0 pulse, 10 I2C writes to 0x36, ends muted (07=ff)"),
 "amp_set_unmuted":("renamed","high","TAS reg 7 on 0x36 (0x30) and 0x34 (0); mute = 0xff"),
 "i2c_write_reg":("confirmed","high","bit-banged I2C write, ACK ignored"),
 "i2c_bb_start":("renamed","high","START"),"i2c_bb_stop":("renamed","high","STOP"),
 "i2c_bb_write_byte":("renamed","high","shift out 8 bits"),"i2c_bb_read_ack":("renamed","high","clock ACK bit (result ignored)"),
 "delay_short":("confirmed","high","busy loop for I2C timing"),"delay_ms":("confirmed","high","ms delay"),
 "delay_poll_ms":("confirmed","high","poll g_ms_tick"),"systick_init_1ms":("renamed","high","SysTick = clock/1000"),
 "settings_init":("confirmed","high","load settings, defaults if marker != 0xd7, clamp volume 19..32"),
 "settings_read_u8":("confirmed","high","read settings byte"),"settings_write_u8":("confirmed","high","write if changed"),
 "settings_read_block":("renamed","high","read block"),"settings_page_rmw":("renamed","high","correct 1 KB read-modify-write"),
 "settings_save_eq_volume":("renamed","high","persist EQ + volumes"),"eeprom_clear":("confirmed","high","factory defaults"),
 "ssi_init":("confirmed","high","SSI0 mode 3, 800 kHz, PA2/4/5 (PA3 manual CS)"),
 "ssi_xfer_byte":("confirmed","high","polled transfer"),"ssi_xfer_wrap":("confirmed","high","wrapper"),
 "ssi_write_buf":("confirmed","high","write N bytes"),"ssi_read_byte":("confirmed","high","read"),"ssi_write_byte":("confirmed","high","write"),
 "uart0_init":("confirmed","high","UART0 115200 8N1, RX int"),"uart_printf":("confirmed","high","sprintf to buffer + uart_write"),
 "uart_write":("renamed","high","send buffer (was uart_putc)"),"uart_activity_countdown":("confirmed","high","SysTick countdown"),
 "sw_timer_tick":("renamed","medium","IR repeat timeout countdown"),
 "timers_init":("confirmed","high","Timer0 100 Hz, Timer1 free-run"),
 "driverlib_assert_fail":("confirmed","high","prints assert"),
 "strcmp":("renamed","high","strcmp"),"strcpy":("renamed","high","strcpy"),
 "strlen":("renamed","high","strlen"),"strcpy_len":("renamed","high","copy, return length"),
 "cpu_wfi":("confirmed","high","WFI"),"cpu_enable_irq":("renamed","high","cpsie i (was rt_memclr)"),
 "SysCtlDelay":("renamed","high","delay loop (was rt_internal_1660)"),
}
for n,(a,b,c) in app.items(): v(n,a,b,c)

# ---------------- pass 3 (2026-11-04): new functions, corrections, added detail ----------------
for n,p in [("boot_call_uart_loader","trampoline to RAM copy of the UART serial loader (0x75e)"),
            ("boot_call_xmodem_loop","trampoline to RAM copy of the XMODEM update loop (0x436)"),
            ("boot_systick_led_tick","bootloader SysTick: blink PC7 green (and PC6 in phase 2) during update"),
            ("boot_flash_erase","FMA = addr, FMC = erase key, wait"),
            ("boot_flash_program","program N bytes word by word (FMA/FMD/FMC)"),
            ("boot_flash_size","flash size from DC0: (FLASHSZ+1)*2 KB"),
            ("boot_flash_int_clear","clear flash controller interrupt (FCMISC)"),
            ("boot_flash_error","flash access error flag (FCRIS bit 0)"),
            ("boot_checksum8","8-bit additive checksum of serial-loader packets"),
            ("boot_uart_send_nak","send 2-byte NAK (no direct callers in the decompile)")]:
    v(n,"new","high",p+" (pass 3)")
for n,p in [("rt_decompress","Keil RW-data decompressor, replicated by rwdata.py"),
            ("rt_zeroinit","Keil zero-init of BSS"),("rt_printf_getc","printf format-string reader")]:
    v(n,"new","high",p+" (pass 3)")
P3 = {
 "strcat_len":("renamed","high","append src to dst, return resulting LENGTH (not a pointer); pass 3, was strcat"),
 "ir_decode_edge":("corrected","high","Philips RC-5 decoder: half-bit 655-1065 us, full-bit 1556-1966 us at 7.3728 MHz Timer1; vol +/- auto-repeat (was gpioe_isr_body; pass 2 wrongly said NEC)"),
 "ir_code_to_key":("confirmed","high","RC-5 address*128+command -> key (standby, mute, vol, AUX, AirPlay, transport)"),
 "main":("corrected","high","init, main loop (BCO machine, module_poll if g_sys_ready, status task, keys, sleep). Warm-restart branch is unreachable: its trigger 0x200000c5 is never set"),
 "boot_banner_and_hw_init":("corrected","high","HW init, DSP reset pulse, 1 s; 'cold' branch (always taken in practice): clear g_sys_ready, 1 s, module reset (PB1); prints Power On + reset cause"),
 "ssi_init":("corrected","high","SSI0 mode 3, requests 800 kHz, gets 921.6 kHz (7.3728 MHz / 8); PA2/4/5 (PA3 manual CS)"),
 "gpio_init_all":("confirmed","high","full pin config: PC5 pull-DOWN, PB4-6 + PD0/2/3/5 + PE3/4 pull-ups, PD4/PE0 8 mA; PD4/PE0/PB7 high; then RX-low-at-boot check lights green LED"),
 "bco_init_state_machine":("confirmed","high","module bring-up: gated on PB6; wait PC5 high; status '!'; state 7 (3 s, 6 s if ad-hoc) sets g_sys_ready, dsp_boot, unmute. State 1 delay check is inverted (advances only if <=1 s elapsed)"),
 "bco_read_register":("confirmed","high","module type-1 register read, aborts if PB6 low; retry counter (r6) never initialised"),
 "dsp_send_cmd5":("confirmed","high","CS485xx boot command: 0x80 + SLAVE_BOOT 0x80000000 / SOFT_RESET 0x40000000. Typo stores two bytes at offset 3; harmless because callers pass zeros"),
 "dsp_read_status_cmp":("confirmed","high","wait PD2 (SCP_IRQ) low, 0x81 + read 4 bytes, compare with BOOT_START 1 / BOOT_SUCCESS 2 / APP_START 4"),
 "dsp_boot":("confirmed","high","PB0 amp reset low, PD1 DSP reset; CS485xx slave boot of two .ULD overlays + SOFT_RESET (matches DS734UM7 fig. 2-2); 3 config blocks, source block, FullSound, volume, amp init"),
 "dsp_verify_or_reset":("confirmed","high","every 200 ms from module_poll: write volume; on handshake failure print 'DSP reset', rerun dsp_boot, back to BCO state 0 with g_sys_ready=0"),
 "enter_low_power":("confirmed","high","gate Timer0/1, UART0, SSI0; arm PE3/PE4 falling edge; deep sleep. PE1 (IR) interrupt stays armed, so remote activity also wakes"),
 "iap_report_settings":("confirmed","high","report volume/EQ to phone app; missing breaks: case 2 falls into 1 and then into the band reports"),
 "amp_init_tas5710":("confirmed","high","PB0 pulse, 10 I2C writes to 0x36, ends muted (07=ff); no 50 ms wait after 1b=00 trim write (datasheet asks for one)"),
}
for n,(a,b,c) in P3.items(): v(n,a,b,c)

rows = list(csv.DictReader(open("firmware/ghidra/functions.tsv"), delimiter="\t"))
missing = []
out = open("firmware/audit.tsv","w")
out.write("address\tname\tverdict\tconfidence\tpurpose\n")
DRV = ("GPIO","SSI","Timer","UART","SysCtl","Flash","IntEnable","I2CMaster","SysTick","FlashUsecSet")
for r in rows:
    n = r["name"]
    if n in V: verdict,conf,purpose = V[n]
    elif n.startswith(DRV):
        verdict,conf,purpose = "confirmed","high","TI StellarisWare driverlib (register offsets + assert line numbers)"
    elif n.startswith("rt_") or n=="vprintf_core":
        verdict,conf,purpose = "confirmed","low","Keil C library internal (printf / float formatting / locale / exit)"
    else:
        missing.append(n); verdict,conf,purpose = "?","?","?"
    out.write(f"{r['address']}\t{n}\t{verdict}\t{conf}\t{purpose}\n")
out.close()
from collections import Counter
c = Counter((V.get(r['name'],("x","x"))[1]) for r in rows)
print(f"{len(rows)} rows written; missing explicit verdict: {missing}")
