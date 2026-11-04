// Ghidra pre-analysis setup for the Nocs NS2 LM3S800 firmware dump.
// Creates the memory map, forces Thumb, seeds functions from the vector tables
// and from every BL target, and applies the names already established in
// FINDINGS.md / ARCHITECTURE.md so the decompiled output reads sensibly.
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.listing.Function;
import ghidra.program.model.lang.Register;
import ghidra.program.model.mem.Memory;
import ghidra.program.model.mem.MemoryBlock;
import ghidra.program.model.symbol.SourceType;
import ghidra.program.model.data.*;
import java.io.*;
import java.math.BigInteger;
import java.util.*;

public class PreSetup extends GhidraScript {
    Address a(long x) { return currentProgram.getAddressFactory().getDefaultAddressSpace().getAddress(x); }

    void block(String name, long start, long size, boolean vol) throws Exception {
        Memory m = currentProgram.getMemory();
        if (m.getBlock(a(start)) != null) return;
        MemoryBlock b = m.createUninitializedBlock(name, a(start), size, false);
        b.setRead(true); b.setWrite(true); b.setExecute(false); b.setVolatile(vol);
    }
    void label(long addr, String name) throws Exception {
        currentProgram.getSymbolTable().createLabel(a(addr), name, SourceType.USER_DEFINED);
    }
    Function func(long addr, String name) throws Exception {
        Address fa = a(addr & ~1L);
        Function f = getFunctionAt(fa);
        if (f == null) { disassemble(fa); f = createFunction(fa, name); }
        if (f != null && name != null) f.setName(name, SourceType.USER_DEFINED);
        return f;
    }

    public void run() throws Exception {
        // --- memory map (flash 0x0-0x10000 is the imported binary) ---
        block("SRAM",   0x20000000L, 0x2000,  false);
        block("PERIPH", 0x40000000L, 0x100000, true);
        block("SCS",    0xE000E000L, 0x1000,  true);

        // --- everything is Thumb ---
        Register tmode = currentProgram.getProgramContext().getRegister("TMode");
        if (tmode != null)
            currentProgram.getProgramContext().setValue(tmode, a(0), a(0xffff), BigInteger.ONE);

        // --- seed functions: vector tables + every BL target ---
        String[] vec = {"SP","Reset","NMI","HardFault","MemManage","BusFault","UsageFault",
            "r7","r8","r9","r10","SVCall","DebugMon","r13","PendSV","SysTick",
            "GPIOA","GPIOB","GPIOC","GPIOD","GPIOE","UART0","UART1","SSI0","I2C0","PWMFault",
            "PWM0","PWM1","PWM2","QEI0","ADC0","ADC1","ADC2","ADC3","WDT","Timer0A","Timer0B",
            "Timer1A","Timer1B","Timer2A","Timer2B","Comp0","Comp1","Comp2","SysCtl","Flash"};
        Memory m = currentProgram.getMemory();
        for (String[] t : new String[][]{{"0","boot"},{"1400","app"}}) {
            long base = Long.parseLong(t[0], 16);
            Map<Long,List<String>> byTarget = new TreeMap<>();
            for (int i = 1; i < vec.length; i++) {
                long v = m.getInt(a(base + 4L*i)) & 0xffffffffL;
                if ((v & 1) == 1 && v >= 0x20 && v < 0x10000)
                    byTarget.computeIfAbsent(v & ~1L, k -> new ArrayList<>()).add(vec[i]);
            }
            for (Map.Entry<Long,List<String>> e : byTarget.entrySet()) {
                List<String> names = e.getValue();
                String nm = names.size() == 1 ? t[1] + "_" + names.get(0) + "_Handler"
                                              : t[1] + "_Default_Handler_" + names.size() + "vecs";
                func(e.getKey(), nm);
            }
            try { createDwords(a(base), vec.length); } catch (Exception ex) {}
            label(base, t[1] + "_vector_table");
        }
        File ents = new File(getSourceFile().getParentFile().getAbsolutePath(), "entries.txt");
        if (ents.exists()) {
            try (BufferedReader r = new BufferedReader(new FileReader(ents))) {
                String line; int n = 0;
                while ((line = r.readLine()) != null) {
                    line = line.trim(); if (line.isEmpty()) continue;
                    if (func(Long.decode(line), null) != null) n++;
                }
                println("seeded " + n + " functions from entries.txt");
            }
        }

        // --- names established by hand in FINDINGS.md / ARCHITECTURE.md ---
        Object[][] fn = {
            {0x2eb0L,"bco_init_state_machine"}, {0x32e0L,"ssi_xfer_wrap"},
            {0x32f0L,"dsp_verify_or_reset"},    {0x3500L,"dsp_upload"},
            {0x3588L,"dsp_reset_pulse"},        {0x35bcL,"dsp_send_cmd5"},
            {0x362cL,"dsp_write_cmd"},         {0x36a8L,"dsp_boot"},
            {0x37dcL,"dsp_read_status_cmp"},    {0x388cL,"dsp_wait_handshake"},
            {0x3964L,"delay_ms"},               {0x3970L,"delay_short"},
            {0x4c88L,"GPIOPinRead"},            {0x4dd0L,"GPIOPinWrite"},
            {0x4d04L,"GPIOPinTypeGPIOOutput"},       {0x4cc0L,"GPIOPinTypeGPIOInput"},
            {0x4e08L,"ssi_write_buf"},          {0x4e24L,"ssi_read_byte"},
            {0x4e32L,"ssi_write_byte"},         {0x4e40L,"I2CMasterIntClear"},
            {0x78f8L,"ssi_xfer_byte"},          {0x7c08L,"uart_printf"},
            {0x84a4L,"SysCtlResetCause_read"},  {0x84b0L,"delay_poll_ms"},
            {0x8bc4L,"set_master_volume"},
            {0x8ff0L,"bco_send_cmd"},           {0x9058L,"bco_send_block"},
            {0x910cL,"driverlib_assert_fail"},  {0x9140L,"bco_wait_reg_e3"},
            {0x916cL,"bco_read_byte"},          {0x9198L,"bco_spi_byte_escaped"},
            {0x9434L,"main"},                   {0x43a0L,"settings_read_u8"},
            {0x43d4L,"settings_write_u8"},      {0x2c9cL,"amp_set_unmuted"},
            {0x14c4L,"app_entry"},              {0x14ccL,"rt_scatterload"},
            {0x1630L,"rt_entry"},               {0x1578L,"vprintf_core"},
            {0x2d38L,"bco_configure_properties"},{0x348cL,"bco_write_cne"},
            {0x3bd8L,"eeprom_clear"},           {0x3c38L,"eq_settings_apply"},
            {0x4598L,"fullsound_set"},          {0x4630L,"GPIOBaseValid_tbl"},
            {0x47f0L,"gpio_init_all"},          {0x5050L,"boot_banner_and_hw_init"},
            {0x51a0L,"ir_receiver_init"},     {0x5d48L,"status_led_and_aux_task"},
            {0x6504L,"bco_read_register"},      {0x65b8L,"bco_message_handler"},
            {0x6becL,"ir_decode_edge"},         {0x7524L,"ssi_init"},
            {0x7930L,"timer0a_periodic_task"},  {0x7b68L,"auto_switch_to_airplay"},
            {0x7eacL,"SysCtlLDOSet"},            {0x7f14L,"SysCtlClockGet"},
            {0x8100L,"SysCtlClockSet"},         {0x86d0L,"timers_init"},
            {0x88bcL,"UARTBaseValid"},          {0x88e8L,"UARTCharPut"},
            {0x8924L,"UARTConfigSetExpClk"},    {0x8a9cL,"uart0_init"},
            {0x8b60L,"uart_write"},              {0x8b80L,"uart_activity_countdown"},
            {0x8c68L,"module_poll"},            {0x5404L,"key_event_handler"},
            {0x51e4L,"ir_code_to_key"},       {0x6b0cL,"bco_read_string"},
            {0x62b0L,"led_blink_a"},            {0x6338L,"led_blink_b"},
            {0x6284L,"led_amber_on"},            {0x5020L,"i2c_write_reg"},
            {0x3908L,"enter_low_power"},        {0x8480L,"SysCtlReset"},
            {0x8494L,"SysCtlResetCauseClear"},    {0x8fecL,"stub_nop"},
            {0x2e88L,"bco_reset_pulse"},        {0x9264L,"iap_rx_byte"},
            {0x3378L,"iap_frame_dispatch"},          {0x78b4L,"SSIIntStatus"},
            {0x7784L,"SSIDataGetNonBlocking"},  {0x77d0L,"SSIDataPutNonBlocking"},
            {0x7874L,"SSIIntClear"},            {0x7670L,"SSIConfigSetExpClk"},
            {0x7834L,"SSIEnable"},              {0x4d48L,"GPIOPinTypeSSI"},
            {0x4d8cL,"GPIOPinTypeUART"},        {0x8280L,"SysCtlPeripheralDisable"},
            {0x82dcL,"SysCtlPeripheralEnable"},{0x5340L,"IntEnable"},
            {0x1654L,"cpu_enable_irq"},              {0x3a40L,"settings_init"},
            {0x4388L,"flash_timing_init"},    {0x53f8L,"IntMasterEnable"},
            {0x7eb8L,"systick_init_1ms"},
            {0x3fc4L,"dsp_loudness_by_volume"}, {0x63c8L,"iap_state_machine"},
            {0x6dfcL,"iap_report_settings"},      {0x7268L,"iap_report_capabilities"},
            {0x7c34L,"remote_settings_cmd"},    {0x7ef0L,"enter_bootloader_update"},
            {0x9304L,"iap_send_ack"},           {0x9410L,"sw_timer_tick"},
            {0x96b8L,"strcpy_len"},             {0x91a4L,"bco_spi_escape"},
            {0x91dcL,"strcat_len"},             {0x9202L,"strcmp"},
            {0x9238L,"strcpy"},                 {0x9250L,"strlen"},
            {0x46ecL,"GPIODirModeSet"},         {0x475cL,"GPIOIntTypeSet"},
            {0x4a98L,"GPIOPadConfigSet"},       {0x4c14L,"GPIOPinIntEnable"},
            {0x458cL,"FlashUsecSet"},           {0x8250L,"SysCtlDeepSleep"},
            {0x8338L,"SysCtlPeripheralValid"},  {0x84c8L,"SysTickDisable"},
            {0x84daL,"SysTickIntDisable"},      {0x8550L,"TimerBaseValid"},
            {0x8584L,"TimerConfigure"},         {0x8678L,"TimerEnable"},
            {0x87f0L,"TimerIntClear"},          {0x8824L,"TimerIntEnable"},
            {0x885cL,"TimerLoadSet"},           {0x8a14L,"UARTDisable"},
            {0x8a5cL,"UARTEnable"},             {0x8adcL,"UARTIntEnable"},
            {0x165cL,"cpu_wfi"},                {0x1680L,"rt_sprintf"},
            {0x18d2L,"rt_vfprintf"},            {0x1b80L,"rt_printf_dispatch"},
            {0x1e5aL,"rt_fp_format"},           {0x260aL,"rt_fp_digits_a"},
            {0x2a58L,"rt_fp_digits_b"},         {0x2942L,"rt_bignum_mul"},
            {0x23b0L,"rt_fp_naninf"},           {0x2348L,"rt_heap_init"},
            {0x1608L,"rt_lib_init"},            {0x0436L,"boot_xmodem_update_loop"},
            {0x0af0L,"boot_settings_read"},     {0x0b50L,"boot_GPIOPinRead"},
            {0x0c90L,"boot_bco_recv_packet"},   {0x0dccL,"boot_bco_send"},
            {0x0b5cL,"boot_ssi_xfer"},          {0x0a88L,"boot_uart_flush"},
            {0x0044L,"boot_copy_to_ram"},
            {0x0e0L,"boot_call_uart_loader"},   {0x0feL,"boot_call_xmodem_loop"},
            {0x108L,"boot_systick_led_tick"},   {0x678L,"boot_flash_erase"},
            {0x68aL,"boot_flash_program"},      {0x6beL,"boot_flash_size"},
            {0x6f6L,"boot_flash_int_clear"},    {0x6feL,"boot_flash_error"},
            {0x97cL,"boot_checksum8"},          {0x998L,"boot_uart_send_nak"},
            {0x1500L,"rt_decompress"},          {0x155cL,"rt_zeroinit"},
            {0x18c8L,"rt_printf_getc"},
            {0x600L,"boot_should_enter_uart"},  {0x5a2L,"boot_setup_button_held"},
            {0x652L,"boot_update_flag_set"},    {0x718L,"boot_uart_init"},
            {0xbaL,"boot_delay_loop"},
            {0xccL,"boot_call_should_enter_uart"},
            {0xd6L,"boot_call_uart_init"},
            {0xeaL,"boot_call_update_flag_set"},
            {0xf4L,"boot_call_spi_init"},
            {0x11eL,"boot_led_toggle"},
            {0x306L,"boot_crc16_ccitt"},
            {0x6caL,"boot_flash_range_valid"},
            {0x990L,"boot_uart_send_ack"},
            {0x9a0L,"boot_uart_recv_packet"},
            {0xa26L,"boot_uart_send_packet"},
            {0xb56L,"boot_GPIOPinWrite"},
            {0xb8eL,"boot_bco_send_escaped"},
            {0xbbaL,"boot_bco_recv_escaped"},
            {0xbdaL,"boot_bco_wait_response"},
            {0xc3cL,"boot_bco_send_cmd"},
            {0xd5cL,"boot_bco_read_reg"},
            {0xe34L,"boot_bco_read_block"},
            {0xee4L,"boot_bco_set_fw_source"},
            {0xf7cL,"boot_delay"},
            {0x162cL,"rt_exit_hook"},
            {0x1642L,"rt_exit"},
            {0x1660L,"SysCtlDelay"},
            {0x1668L,"rt_initial_stackheap"},
            {0x16a8L,"rt_strlen_fast"},
            {0x16e8L,"rt_strcmp_fast"},
            {0x176eL,"rt_printf_pad_left"},
            {0x1798L,"rt_printf_pad_right"},
            {0x17baL,"rt_printf_sext"},
            {0x17ccL,"rt_printf_zext"},
            {0x17deL,"rt_printf_str"},
            {0x18f8L,"rt_sprintf_putc"},
            {0x1904L,"rt_printf_wstr"},
            {0x1d20L,"rt_udiv64_by10"},
            {0x22f8L,"rt_wctomb"},
            {0x2338L,"rt_udiv_by10"},
            {0x2394L,"rt_locale_ctype"},
            {0x23a4L,"rt_libspace"},
            {0x242cL,"rt_fp_scale_pow10"},
            {0x24fcL,"rt_exit_wrapper"},
            {0x2508L,"rt_user_libspace"},
            {0x2510L,"rt_sys_exit_semihost"},
            {0x2526L,"rt_fp_d2ext"},
            {0x2a08L,"rt_internal_2a08"},
            {0x2a30L,"rt_internal_2a30"},
            {0x4ed0L,"i2c_bus_idle_init"},
            {0x90e4L,"rt_fpclassify"},
            {0x96d4L,"rt_locale_init_a"},
            {0x9700L,"rt_locale_init_b"},
            {0x2cecL,"amp_init_tas5710"},       {0x3428L,"bco_get_cne"},
            {0x3988L,"iap_send_packet"},        {0x3b58L,"settings_save_eq_volume"},
            {0x4268L,"dsp_set_eq_4band"},       {0x4330L,"dsp_set_eq_2band"},
            {0x43aeL,"settings_read_block"},    {0x4418L,"settings_page_rmw"},
            {0x4454L,"FlashErase"},             {0x44b4L,"FlashProgram"},
            {0x9368L,"iap_checksum"},           {0x4e80L,"i2c_bb_read_ack"},
            {0x4f0cL,"i2c_bb_start"},               {0x4f60L,"i2c_bb_stop"},
            {0x4fb0L,"i2c_bb_write_byte"},
            {0x9388L,"set_airplay_volume"},     {0x4c4cL,"GPIOPinIntStatus"},
            {0x4be0L,"GPIOPinIntClear"},        {0x18aL,"boot_spi_init"},
            {0x33aL,"boot_xmodem_write_block"},         {0x75eL,"boot_uart_serial_loader"},
            {0xafcL,"boot_settings_write"},         {0xa9cL,"boot_uart_send"},
            {0xac6L,"boot_uart_recv"},
        };
        for (Object[] p : fn) {
            try { Function f = func((Long)p[0], (String)p[1]); if (f == null) println("no func at " + p[0]); }
            catch (Exception ex) { println("name " + p[1] + " failed: " + ex); }
        }

        // --- RAM globals ---
        Object[][] gl = {
            {0x2000005aL,"g_volume_u16"},   {0x2000005cL,"g_volume_index"},
            {0x2000005dL,"g_sys_ready"},     {0x2000005eL,"g_powered_on"},
            {0x2000005fL,"g_source_index"},  {0x20000060L,"g_dsp_boot_skip"},
            {0x20000061L,"g_muted"},        {0x20000068L,"g_led_period_ms"},
            {0x20000080L,"g_vol_key_enable"},        {0x2000008eL,"g_dsp_error_latched"},
            {0x20000090L,"g_led_beep_state"},        {0x20000092L,"g_airplay_playing"},
            {0x200000ccL,"g_module_poll_ts"},   {0x200000e6L,"g_volume_per_source"},
            {0x200000e8L,"g_bco_started"},   {0x200000f0L,"g_ms_tick"},
            {0x20000104L,"g_module_cs_idle"},       {0x20000108L,"g_bco_ts"},
            {0x2000010cL,"g_bco_waitlow_flag"},{0x20000110L,"g_bco_t0"},
            {0x2000015cL,"g_bco_state"},     {0x20000160L,"g_module_status"},
            {0x20000324L,"g_spi_rx_buf"},    {0x20000456L,"g_iap_rx"},
            {0x20000063L,"g_pending_key"},     {0x2000008fL,"g_led_state"},
            {0x200000deL,"g_eq_settings"},     {0x20000062L,"g_status25_count"},
            {0x200000d1L,"g_adhoc_request"},   {0x200001d8L,"g_printf_buf"},
            {0x20000424L,"g_uart0_rx_buf_unused"},{0x2000015dL,"g_uart0_rx_idx"},
            {0x2000015fL,"g_uart0_active_countdown"},{0x20000091L,"g_wake_flag"},
        };
        for (Object[] p : gl) label((Long)p[0], (String)p[1]);

        // --- flash data ---
        Object[][] dl = {
            {0x9730L,"dsp_program_block1"}, {0xa058L,"dsp_program_block2"},
            {0xcce0L,"volume_gain_table"},  {0xcde0L,"dsp_cmd_templates"},
            {0xce0cL,"dsp_source_switch_block"},
        };
        for (Object[] p : dl) label((Long)p[0], (String)p[1]);
        try { createDwords(a(0xcce0L), 64); } catch (Exception ex) {}

        // --- peripheral bases, so decompiled code shows names not numbers ---
        Object[][] pl = {
            {0x40004000L,"GPIO_PORTA"},{0x40005000L,"GPIO_PORTB"},{0x40006000L,"GPIO_PORTC"},
            {0x40007000L,"GPIO_PORTD"},{0x40024000L,"GPIO_PORTE"},{0x40025000L,"GPIO_PORTF"},
            {0x40026000L,"GPIO_PORTG"},{0x40008000L,"SSI0"},{0x40020000L,"I2C0_MASTER"},
            {0x40021000L,"I2C1_MASTER"},{0x4000C000L,"UART0"},{0x4000D000L,"UART1"},
            {0x40030000L,"TIMER0"},{0x40031000L,"TIMER1"},{0x40032000L,"TIMER2"},
            {0x400FE000L,"SYSCTL"},{0xE000ED08L,"SCB_VTOR"},{0xE000E010L,"SYSTICK"},
        };
        for (Object[] p : pl) label((Long)p[0], (String)p[1]);
        println("PreSetup done");
    }
}
