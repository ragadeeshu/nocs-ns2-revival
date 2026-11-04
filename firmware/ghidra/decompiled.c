// ===== boot_copy_to_ram @ 0x00044  size=46  callers=[boot_Reset_Handler,boot_SVCall_Handler]

void boot_copy_to_ram(void)

{
  undefined *puVar1;
  undefined *puVar2;
  undefined4 *puVar3;
  undefined4 *puVar4;
  undefined4 *puVar5;
  
  puVar1 = PTR_DAT_000000c0;
  puVar3 = (undefined4 *)0x0;
  puVar4 = &DAT_20000000;
  do {
    puVar5 = puVar4 + 1;
    *puVar4 = *puVar3;
    puVar2 = PTR_DAT_000000c4;
    puVar3 = puVar3 + 1;
    puVar4 = puVar5;
  } while ((int)puVar5 < (int)puVar1);
  do {
    puVar3 = puVar5 + 1;
    *puVar5 = 0;
    puVar5 = puVar3;
  } while ((int)puVar3 < (int)puVar2);
  *(undefined4 *)PTR_SCB_VTOR_000000c8 = 0x20000000;
  return;
}



// ===== boot_Reset_Handler @ 0x00072  size=52  callers=[]

void boot_Reset_Handler(void)

{
  int iVar1;
  
  boot_copy_to_ram();
  iVar1 = boot_call_should_enter_uart();
  if (iVar1 != 0) {
    boot_call_uart_init();
    boot_call_uart_loader();
    return;
  }
  iVar1 = boot_call_update_flag_set();
  if (iVar1 == 0) {
    *(undefined ***)PTR_SCB_VTOR_000000c8 = &app_vector_table;
                    /* WARNING: Could not recover jumptable at 0x000000a4. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    (*(code *)PTR_app_Reset_Handler_1_00001404)();
    return;
  }
  boot_call_spi_init();
  boot_call_xmodem_loop();
  return;
}



// ===== boot_SVCall_Handler @ 0x000a6  size=14  callers=[enter_bootloader_update]

void boot_SVCall_Handler(void)

{
  boot_copy_to_ram();
  boot_call_xmodem_loop();
  return;
}



// ===== boot_GPIOA_Handler @ 0x000b8  size=2  callers=[]

void boot_GPIOA_Handler(void)

{
  do {
                    /* WARNING: Do nothing block with infinite loop */
  } while( true );
}



// ===== boot_delay_loop @ 0x000ba  size=6  callers=[boot_delay]

void boot_delay_loop(int param_1)

{
  do {
    param_1 = param_1 + -1;
  } while (param_1 != 0);
  return;
}



// ===== boot_call_should_enter_uart @ 0x000cc  size=10  callers=[boot_Reset_Handler]

void boot_call_should_enter_uart(void)

{
  (*(code *)&LAB_20000600)();
  return;
}



// ===== boot_call_uart_init @ 0x000d6  size=10  callers=[boot_Reset_Handler]

void boot_call_uart_init(void)

{
  (*(code *)&LAB_20000718)();
  return;
}



// ===== boot_call_uart_loader @ 0x000e0  size=10  callers=[boot_Reset_Handler]

void boot_call_uart_loader(void)

{
  (*(code *)&LAB_2000075e)();
  return;
}



// ===== boot_call_update_flag_set @ 0x000ea  size=10  callers=[boot_Reset_Handler]

void boot_call_update_flag_set(void)

{
  (*(code *)&LAB_20000652)();
  return;
}



// ===== boot_call_spi_init @ 0x000f4  size=10  callers=[boot_Reset_Handler]

void boot_call_spi_init(void)

{
  (*(code *)&LAB_2000018a)();
  return;
}



// ===== boot_call_xmodem_loop @ 0x000fe  size=10  callers=[boot_Reset_Handler,boot_SVCall_Handler]

void boot_call_xmodem_loop(void)

{
  (*(code *)&LAB_20000436)();
  return;
}



// ===== boot_systick_led_tick @ 0x00108  size=22  callers=[]

void boot_systick_led_tick(void)

{
  undefined *puVar1;
  undefined *puVar2;
  
  puVar1 = PTR_DAT_00000508;
  *(int *)(PTR_DAT_00000508 + 8) = *(int *)(PTR_DAT_00000508 + 8) + 1;
  if ((uint)(*(int *)(puVar1 + 8) - *(int *)(puVar1 + 0x10)) < *(uint *)(puVar1 + 0x14)) {
    return;
  }
  *(undefined4 *)(puVar1 + 0x10) = *(undefined4 *)(puVar1 + 8);
  puVar2 = PTR_GPIO_PORTC_0000050c;
  if (*puVar1 != '\0') {
    *puVar1 = 0;
    boot_GPIOPinWrite(puVar2,0x80,0);
    boot_GPIOPinWrite(puVar2,0x40,0);
    return;
  }
  *puVar1 = 1;
  if ((byte)puVar1[1] < 2) {
    boot_GPIOPinWrite(puVar2,0x80);
    boot_GPIOPinWrite(puVar2,0x40,0);
    return;
  }
  if (puVar1[1] == 2) {
    boot_GPIOPinWrite(puVar2,0x80);
    boot_GPIOPinWrite(puVar2,0x40);
    return;
  }
  return;
}



// ===== boot_led_toggle @ 0x0011e  size=108  callers=[]

void boot_led_toggle(char *param_1)

{
  undefined *puVar1;
  
  *(undefined4 *)(param_1 + 0x10) = *(undefined4 *)(param_1 + 8);
  puVar1 = PTR_GPIO_PORTC_0000050c;
  if (*param_1 != '\0') {
    *param_1 = '\0';
    boot_GPIOPinWrite(puVar1,0x80,0);
    boot_GPIOPinWrite(puVar1,0x40,0);
    return;
  }
  *param_1 = '\x01';
  if ((byte)param_1[1] < 2) {
    boot_GPIOPinWrite(puVar1,0x80);
    boot_GPIOPinWrite(puVar1,0x40,0);
    return;
  }
  if (param_1[1] == 2) {
    boot_GPIOPinWrite(puVar1,0x80);
    boot_GPIOPinWrite(puVar1,0x40);
    return;
  }
  return;
}



// ===== boot_spi_init @ 0x0018a  size=380  callers=[]

void boot_spi_init(void)

{
  undefined *puVar1;
  undefined *puVar2;
  
  puVar1 = PTR_DAT_00000510;
  *(uint *)(PTR_DAT_00000510 + 4) = *(uint *)(PTR_DAT_00000510 + 4) | 0x1f;
  *(uint *)puVar1 = *(uint *)puVar1 | 0x10;
  boot_delay(5);
  puVar1 = PTR_GPIO_PORTC_0000050c;
  *(uint *)(PTR_GPIO_PORTC_0000050c + 0x400) = *(uint *)(PTR_GPIO_PORTC_0000050c + 0x400) | 0x10;
  *(uint *)(puVar1 + 0x51c) = *(uint *)(puVar1 + 0x51c) | 0x10;
  *(uint *)(puVar1 + 0x500) = *(uint *)(puVar1 + 0x500) | 0x10;
  *(uint *)(puVar1 + 0x528) = *(uint *)(puVar1 + 0x528) & 0xffffffef;
  puVar2 = PTR_GPIO_PORTB_00000514;
  *(uint *)(PTR_GPIO_PORTB_00000514 + 0x400) = *(uint *)(PTR_GPIO_PORTB_00000514 + 0x400) | 2;
  *(uint *)(puVar2 + 0x51c) = *(uint *)(puVar2 + 0x51c) | 2;
  *(uint *)(puVar2 + 0x500) = *(uint *)(puVar2 + 0x500) | 2;
  *(uint *)(puVar2 + 0x528) = *(uint *)(puVar2 + 0x528) & 0xfffffffd;
  *(uint *)(puVar1 + 0x400) = *(uint *)(puVar1 + 0x400) & 0xffffffdf;
  *(uint *)(puVar1 + 0x51c) = *(uint *)(puVar1 + 0x51c) | 0x20;
  *(uint *)(puVar1 + 0x500) = *(uint *)(puVar1 + 0x500) | 0x20;
  *(uint *)(puVar1 + 0x528) = *(uint *)(puVar1 + 0x528) & 0xffffffdf;
  *(uint *)(puVar1 + 0x514) = *(uint *)(puVar1 + 0x514) | 0x20;
  *(uint *)(puVar1 + 0x400) = *(uint *)(puVar1 + 0x400) | 0x40;
  *(uint *)(puVar1 + 0x51c) = *(uint *)(puVar1 + 0x51c) | 0x40;
  *(uint *)(puVar1 + 0x500) = *(uint *)(puVar1 + 0x500) | 0x40;
  *(uint *)(puVar1 + 0x528) = *(uint *)(puVar1 + 0x528) & 0xffffffbf;
  *(uint *)(puVar1 + 0x400) = *(uint *)(puVar1 + 0x400) | 0x80;
  *(uint *)(puVar1 + 0x51c) = *(uint *)(puVar1 + 0x51c) | 0x80;
  *(uint *)(puVar1 + 0x500) = *(uint *)(puVar1 + 0x500) | 0x80;
  *(uint *)(puVar1 + 0x528) = *(uint *)(puVar1 + 0x528) & 0xffffff7f;
  boot_GPIOPinWrite(puVar1,0x10);
  boot_GPIOPinWrite(puVar2,2);
  boot_GPIOPinWrite(puVar1,0x80);
  boot_GPIOPinWrite(puVar1,0x40,0);
  puVar1 = PTR_DAT_00000518;
  *(uint *)(PTR_DAT_00000518 + -0x8c) = *(uint *)(PTR_DAT_00000518 + -0x8c) | 0x34;
  *(uint *)(puVar1 + 0x70) = *(uint *)(puVar1 + 0x70) | 0x34;
  *(uint *)(puVar1 + 0x5c) = *(uint *)(puVar1 + 0x5c) | 0x34;
  *(uint *)(puVar1 + 0x7c) = *(uint *)(puVar1 + 0x7c) & 0xffffffcb;
  puVar1 = PTR_SSI0_0000051c;
  *(undefined4 *)(PTR_SSI0_0000051c + 4) = 0;
  *(undefined4 *)(puVar1 + 0x10) = 2;
  *(undefined4 *)puVar1 = 0x3c7;
  *(undefined4 *)(puVar1 + 4) = 2;
  return;
}



// ===== boot_crc16_ccitt @ 0x00306  size=52  callers=[]

uint boot_crc16_ccitt(byte *param_1,int param_2)

{
  byte *pbVar1;
  byte bVar2;
  uint uVar3;
  bool bVar4;
  
  uVar3 = 0;
  while (param_2 != 0) {
    param_2 = param_2 + -1;
    pbVar1 = param_1 + 1;
    uVar3 = uVar3 ^ (uint)*param_1 << 8;
    bVar2 = 0;
    do {
      bVar4 = (uVar3 & 0x8000) == 0;
      if (bVar4) {
        uVar3 = uVar3 << 1;
      }
      if (!bVar4) {
        uVar3 = uVar3 << 1 ^ 0x1021;
      }
      bVar2 = bVar2 + 1;
      param_1 = pbVar1;
    } while (bVar2 < 8);
  }
  return uVar3 & 0xffff;
}



// ===== boot_xmodem_write_block @ 0x0033a  size=252  callers=[boot_xmodem_update_loop]

void boot_xmodem_write_block(void)

{
  undefined *puVar1;
  undefined *puVar2;
  undefined4 uVar3;
  char cVar4;
  uint uVar5;
  uint uVar6;
  byte bVar7;
  byte *pbVar8;
  int iVar9;
  undefined **ppuVar10;
  undefined *unaff_r4;
  undefined *puVar11;
  uint unaff_r5;
  uint uVar12;
  bool bVar13;
  bool bVar14;
  
  puVar2 = PTR_DAT_00000524;
  puVar1 = PTR_DAT_00000508;
  if (PTR_DAT_00000520[4] == '\x01') {
    uVar5 = 0;
    iVar9 = 0x7f;
    uVar12 = 0x1021;
    pbVar8 = PTR_DAT_00000520 + 7;
    do {
      uVar5 = uVar5 ^ (uint)*pbVar8 << 8;
      bVar7 = 0;
      do {
        bVar13 = (uVar5 & 0x8000) == 0;
        if (bVar13) {
          uVar5 = uVar5 << 1;
        }
        if (!bVar13) {
          uVar5 = uVar5 << 1 ^ 0x1021;
        }
        bVar7 = bVar7 + 1;
      } while (bVar7 < 8);
      bVar13 = iVar9 != 0;
      iVar9 = iVar9 + -1;
      pbVar8 = pbVar8 + 1;
    } while (bVar13);
    uVar6 = (uint)(byte)PTR_DAT_00000520[5];
    bVar13 = uVar6 == (byte)~PTR_DAT_00000520[6];
    if (bVar13) {
      uVar12 = (uint)(byte)PTR_DAT_00000508[2];
    }
    bVar14 = (uVar5 & 0xffff) != (uint)CONCAT11(PTR_DAT_00000520[0x87],PTR_DAT_00000520[0x88]);
    puVar11 = PTR_DAT_00000520;
    uVar5 = uVar12;
    if ((!bVar13 || uVar6 != uVar12) || bVar14) {
      puVar11 = unaff_r4;
      uVar5 = unaff_r5;
    }
    if ((!bVar13 || uVar6 != uVar12) || bVar14) {
      return;
    }
    uVar12 = *(uint *)(PTR_DAT_00000508 + 0x1c);
    ppuVar10 = &app_vector_table + uVar12 * 0x20;
    if (ppuVar10 < *(undefined ***)(PTR_DAT_00000508 + 0x18)) {
      *(undefined4 *)(PTR_DAT_00000524 + 0x14) = 1;
      if ((uVar12 & 7) == 0) {
        *(undefined ***)puVar2 = ppuVar10;
        *(undefined4 *)(puVar2 + 8) = DAT_00000528;
        do {
        } while ((*(uint *)(puVar2 + 8) & 2) != 0);
        if ((*(uint *)(puVar2 + 0xc) & 1) != 0) {
          return;
        }
      }
      uVar3 = DAT_0000052c;
      uVar6 = 0;
      do {
        *(uint *)puVar2 = (int)ppuVar10 + uVar6;
        *(undefined4 *)(puVar2 + 4) = *(undefined4 *)(puVar11 + uVar6 + 7);
        *(undefined4 *)(puVar2 + 8) = uVar3;
        do {
        } while ((*(uint *)(puVar2 + 8) & 1) != 0);
        uVar6 = uVar6 + 4;
      } while (uVar6 < 0x80);
      if ((*(uint *)(puVar2 + 0xc) & 1) != 0) {
        return;
      }
    }
    *(uint *)(puVar1 + 0x1c) = uVar12 + 1;
    if (uVar5 < 0xff) {
      cVar4 = (char)uVar5 + '\x01';
    }
    else {
      cVar4 = '\0';
    }
    puVar1[2] = cVar4;
  }
  else {
    if (PTR_DAT_00000520[4] != '\x04') {
      return;
    }
    PTR_DAT_00000508[1] = 2;
    *(undefined4 *)(puVar1 + 0x14) = 500;
  }
  puVar1[3] = 6;
  return;
}



// ===== boot_xmodem_update_loop @ 0x00436  size=290  callers=[]

void boot_xmodem_update_loop(void)

{
  char cVar1;
  undefined *puVar2;
  undefined *puVar3;
  undefined *puVar4;
  undefined *puVar5;
  int iVar6;
  uint uVar7;
  bool bVar8;
  
  puVar2 = PTR_DAT_00000508;
  PTR_DAT_00000508[1] = 0;
  *(undefined4 *)(puVar2 + 0x14) = 0x3e;
  iVar6 = boot_settings_read(4);
  if (iVar6 == 1) {
    boot_settings_write(4,0);
  }
  *(undefined4 *)(puVar2 + 8) = 0;
  DAT_e000e014 = 0x1ccb;
  SYSTICK = 7;
  boot_delay(DAT_00000530);
  puVar3 = PTR_GPIO_PORTC_0000050c;
  do {
    iVar6 = boot_GPIOPinRead(puVar3,0x20);
    puVar5 = PTR_DAT_00000534;
    puVar4 = PTR_DAT_00000520;
  } while (iVar6 == 0);
  *(undefined4 *)(puVar2 + 0xc) = *(undefined4 *)(puVar2 + 8);
  do {
    iVar6 = boot_GPIOPinRead(puVar3,0x20);
    if (iVar6 != 0) {
      boot_bco_recv_packet(PTR_DAT_00000520);
      if (puVar4[1] == '*') {
        cVar1 = puVar4[2];
        bVar8 = cVar1 == '$';
        if (bVar8) {
          cVar1 = puVar4[3];
        }
        if (bVar8 && cVar1 == '#') {
          iVar6 = boot_settings_read(4);
          if (iVar6 != 2) {
            boot_settings_write(4,2);
          }
          uVar7 = *(uint *)(PTR_SYSCTL_00000538 + 8);
          *(undefined4 *)(puVar2 + 0x1c) = 0;
          *(uint *)(puVar2 + 0x18) = ((uVar7 & 0xffff) + 1) * 0x800 + -0x400;
          puVar2[2] = 1;
          *puVar5 = 0x43;
          boot_bco_send(0x2d,PTR_DAT_00000534,1);
          puVar2[1] = 1;
          *(undefined4 *)(puVar2 + 0x14) = 500;
          goto LAB_000004f0;
        }
      }
      else {
LAB_000004f0:
        if (puVar4[1] == ',') {
          puVar2[3] = 0x15;
          boot_xmodem_write_block();
          boot_bco_send(0x2d,PTR_DAT_0000053c,1);
        }
      }
      puVar4[1] = 0;
      puVar4[2] = 0;
      puVar4[3] = 0;
    }
    if (200 < (uint)(*(int *)(puVar2 + 8) - *(int *)(puVar2 + 0xc))) {
      *(undefined4 *)(puVar2 + 0xc) = *(undefined4 *)(puVar2 + 8);
      iVar6 = boot_GPIOPinRead(puVar3,0x20);
      if ((iVar6 == 0) && (boot_bco_read_reg(0x11,PTR_DAT_00000594), puVar4[2] == '%')) {
        iVar6 = boot_settings_read(4);
        if (iVar6 == 2) {
          boot_settings_write(4,0);
        }
        boot_delay(DAT_00000598);
        DAT_e000ed0c = DAT_0000059c;
        do {
                    /* WARNING: Do nothing block with infinite loop */
        } while( true );
      }
    }
  } while( true );
}



// ===== boot_setup_button_held @ 0x005a2  size=94  callers=[]

undefined4 boot_setup_button_held(void)

{
  undefined *puVar1;
  
  *(uint *)PTR_DAT_00000668 = *(uint *)PTR_DAT_00000668 | 0x10;
  boot_delay(3);
  puVar1 = PTR_GPIO_PORTE_0000066c;
  *(uint *)(PTR_GPIO_PORTE_0000066c + 0x51c) = *(uint *)(PTR_GPIO_PORTE_0000066c + 0x51c) | 8;
  *(uint *)(puVar1 + 0x500) = *(uint *)(puVar1 + 0x500) | 8;
  *(uint *)(puVar1 + 0x510) = *(uint *)(puVar1 + 0x510) | 8;
  *(uint *)(puVar1 + 0x528) = *(uint *)(puVar1 + 0x528) & 0xfffffff7;
  boot_delay(1000);
  if (*(int *)(puVar1 + 0x20) == 0) {
    *(undefined4 *)PTR_DAT_00000670 = 1;
    return 1;
  }
  return 0;
}



// ===== boot_should_enter_uart @ 0x00600  size=82  callers=[]

undefined4 boot_should_enter_uart(void)

{
  undefined *puVar1;
  
  puVar1 = PTR_SYSCTL_00000674;
  *(undefined4 *)PTR_DAT_00000670 = 0;
  *(uint *)(puVar1 + 0x60) = *(uint *)(puVar1 + 0x60) & 0xfffffffe;
  boot_delay(0x80000);
  *(uint *)(puVar1 + 0x60) = *(uint *)(puVar1 + 0x60) & 0xffffffcf;
  *(undefined4 *)(puVar1 + 0x140) = 7;
  if ((((app_vector_table == (undefined *)0xffffffff) ||
       ((int)puVar1 >> 0x15 != (uint)app_vector_table >> 0x14)) ||
      (PTR_app_Reset_Handler_1_00001404 == (undefined *)0xffffffff)) ||
     (((uint)PTR_app_Reset_Handler_1_00001404 & 0xfff00001) != 1)) {
    return 1;
  }
  *(uint *)PTR_DAT_00000668 = *(uint *)PTR_DAT_00000668 | 0x10;
  boot_delay(3);
  puVar1 = PTR_GPIO_PORTE_0000066c;
  *(uint *)(PTR_GPIO_PORTE_0000066c + 0x51c) = *(uint *)(PTR_GPIO_PORTE_0000066c + 0x51c) | 8;
  *(uint *)(puVar1 + 0x500) = *(uint *)(puVar1 + 0x500) | 8;
  *(uint *)(puVar1 + 0x510) = *(uint *)(puVar1 + 0x510) | 8;
  *(uint *)(puVar1 + 0x528) = *(uint *)(puVar1 + 0x528) & 0xfffffff7;
  boot_delay(1000);
  if (*(int *)(puVar1 + 0x20) == 0) {
    *(undefined4 *)PTR_DAT_00000670 = 1;
    return 1;
  }
  return 0;
}



// ===== boot_update_flag_set @ 0x00652  size=20  callers=[]

bool boot_update_flag_set(void)

{
  int iVar1;
  
  iVar1 = boot_settings_read(4);
  return iVar1 == 1 || iVar1 == 2;
}



// ===== boot_flash_erase @ 0x00678  size=18  callers=[]

void boot_flash_erase(undefined4 param_1)

{
  undefined *puVar1;
  
  puVar1 = PTR_DAT_00000708;
  *(undefined4 *)PTR_DAT_00000708 = param_1;
  *(undefined4 *)(puVar1 + 8) = DAT_0000070c;
  do {
  } while ((*(uint *)(puVar1 + 8) & 2) != 0);
  return;
}



// ===== boot_flash_program @ 0x0068a  size=52  callers=[]

void boot_flash_program(int param_1,int param_2,uint param_3)

{
  undefined *puVar1;
  undefined4 uVar2;
  uint uVar3;
  
  uVar2 = DAT_00000710;
  puVar1 = PTR_DAT_00000708;
  uVar3 = 0;
  if (param_3 == 0) {
    return;
  }
  do {
    *(uint *)puVar1 = param_1 + uVar3;
    *(undefined4 *)(puVar1 + 4) = *(undefined4 *)(param_2 + uVar3);
    *(undefined4 *)(puVar1 + 8) = uVar2;
    do {
    } while ((*(uint *)(puVar1 + 8) & 1) != 0);
    uVar3 = uVar3 + 4;
  } while (uVar3 < param_3);
  return;
}



// ===== boot_flash_size @ 0x006be  size=12  callers=[]

int boot_flash_size(void)

{
  return ((*(uint *)(PTR_SYSCTL_00000714 + 8) & 0xffff) + 1) * 0x800;
}



// ===== boot_flash_range_valid @ 0x006ca  size=44  callers=[boot_uart_serial_loader]

undefined4 boot_flash_range_valid(undefined **param_1,int param_2)

{
  uint uVar1;
  bool bVar2;
  
  uVar1 = ((*(uint *)(PTR_SYSCTL_00000714 + 8) & 0xffff) + 1) * 0x800;
  if (param_1 == (undefined **)(uVar1 - 0x400) || param_1 == &app_vector_table) {
    bVar2 = param_2 + (int)param_1 == uVar1;
    if ((uint)(param_2 + (int)param_1) <= uVar1) {
      bVar2 = ((uint)param_1 & 3) == 0;
    }
    if (bVar2) {
      return 1;
    }
  }
  return 0;
}



// ===== boot_flash_int_clear @ 0x006f6  size=8  callers=[]

void boot_flash_int_clear(void)

{
  *(undefined4 *)(PTR_DAT_00000708 + 0x14) = 1;
  return;
}



// ===== boot_flash_error @ 0x006fe  size=10  callers=[]

uint boot_flash_error(void)

{
  return *(uint *)(PTR_DAT_00000708 + 0xc) & 1;
}



// ===== boot_uart_init @ 0x00718  size=70  callers=[]

void boot_uart_init(void)

{
  undefined *puVar1;
  undefined *puVar2;
  
  puVar1 = PTR_DAT_0000094c;
  *(uint *)(PTR_DAT_0000094c + 4) = *(uint *)(PTR_DAT_0000094c + 4) | 1;
  *(uint *)puVar1 = *(uint *)puVar1 | 1;
  puVar2 = PTR_DAT_00000950;
  *(uint *)PTR_DAT_00000950 = *(uint *)PTR_DAT_00000950 | 3;
  *(uint *)(puVar2 + 0xfc) = *(uint *)(puVar2 + 0xfc) | 3;
  puVar2 = PTR_UART0_00000954;
  *(undefined4 *)(PTR_UART0_00000954 + 0x24) = 4;
  *(undefined4 *)(puVar2 + 0x28) = 0;
  *(undefined4 *)(puVar2 + 0x2c) = 0x70;
  *(undefined4 *)(puVar2 + 0x30) = 0x301;
  *(uint *)(puVar1 + 4) = *(uint *)(puVar1 + 4) | 0x16;
  return;
}



// ===== boot_uart_serial_loader @ 0x0075e  size=488  callers=[]

void boot_uart_serial_loader(void)

{
  undefined *puVar1;
  undefined *puVar2;
  undefined4 uVar3;
  undefined *puVar4;
  undefined *puVar5;
  undefined4 uVar6;
  undefined1 uVar7;
  int iVar8;
  undefined **ppuVar9;
  uint uVar10;
  uint uVar11;
  uint uVar12;
  uint local_28;
  
  puVar1 = PTR_DAT_0000095c;
  *(undefined **)(PTR_DAT_0000095c + 0xc) = PTR_DAT_00000958;
  puVar4 = PTR_DAT_00000968;
  uVar3 = DAT_00000964;
  puVar2 = PTR_DAT_00000960;
  *(undefined4 *)(puVar1 + 8) = 0xffffffff;
LAB_00000780:
  do {
    local_28 = 0x4d;
    iVar8 = boot_uart_recv_packet(*(undefined4 *)(puVar1 + 0xc),&local_28);
  } while (iVar8 != 0);
  switch(**(undefined1 **)(puVar1 + 0xc)) {
  case 0x20:
    *puVar1 = 0x40;
    boot_uart_send_ack();
    goto LAB_00000780;
  case 0x21:
    *puVar1 = 0x40;
    puVar5 = PTR_SYSCTL_0000096c;
    if (local_28 == 9) {
      uVar11 = *(uint *)(puVar2 + 4);
      uVar11 = uVar11 << 0x18 | (uVar11 >> 8 & 0xff) << 0x10 | (uVar11 >> 0x10 & 0xff) << 8 |
               uVar11 >> 0x18;
      *(uint *)(puVar1 + 8) = uVar11;
      uVar12 = *(uint *)(puVar2 + 8);
      uVar12 = uVar12 << 0x18 | (uVar12 >> 8 & 0xff) << 0x10 | (uVar12 >> 0x10 & 0xff) << 8 |
               uVar12 >> 0x18;
      *(uint *)(puVar1 + 4) = uVar12;
      iVar8 = boot_flash_range_valid
                        (uVar11,uVar12,((*(uint *)(puVar5 + 8) & 0xffff) + 1) * 0x800 + -0x400);
      if (iVar8 == 0) {
        *puVar1 = 0x43;
      }
      else {
        uVar11 = *(uint *)(puVar1 + 8);
        uVar12 = uVar11 + *(int *)(puVar1 + 4);
        *(undefined4 *)(puVar4 + 0x14) = 1;
        uVar6 = DAT_00000970;
        for (; uVar11 < uVar12; uVar11 = uVar11 + 0x400) {
          *(uint *)puVar4 = uVar11;
          *(undefined4 *)(puVar4 + 8) = uVar6;
          do {
          } while ((*(uint *)(puVar4 + 8) & 2) != 0);
        }
        if ((*(uint *)(puVar4 + 0xc) & 1) == 0) {
          if (*puVar1 == '@') break;
        }
        else {
          *puVar1 = 0x44;
        }
      }
    }
    else {
      *puVar1 = 0x42;
    }
    *(undefined4 *)(puVar1 + 4) = 0;
    break;
  case 0x22:
    boot_uart_send_ack();
    puVar5 = PTR_SYSCTL_0000096c;
    if (local_28 != 5) {
      uVar7 = 0x42;
      goto LAB_00000836;
    }
    uVar11 = *(uint *)(puVar2 + 4);
    uVar11 = uVar11 << 0x18 | (uVar11 >> 8 & 0xff) << 0x10 | (uVar11 >> 0x10 & 0xff) << 8 |
             uVar11 >> 0x18;
    *(uint *)(puVar1 + 8) = uVar11;
    if (uVar11 < ((*(uint *)(puVar5 + 8) & 0xffff) + 1) * 0x800) {
      boot_uart_flush();
      puVar2 = PTR_SYSCTL_0000096c;
      *(uint *)(PTR_SYSCTL_0000096c + 0x104) = *(uint *)(PTR_SYSCTL_0000096c + 0x104) & 0xfffffffe;
      *(undefined4 *)(puVar2 + 0x44) = 1;
      *(uint *)(puVar2 + 0x104) = *(uint *)(puVar2 + 0x104) & 0xffffffef;
      *(undefined4 *)(puVar2 + 0x44) = 0x10;
      *(undefined4 *)(puVar2 + 0x44) = 0;
      (**(code **)(puVar1 + 8))();
      DAT_e000ed0c = DAT_00000974;
      do {
                    /* WARNING: Do nothing block with infinite loop */
      } while( true );
    }
    *puVar1 = 0x43;
    goto LAB_00000780;
  case 0x23:
    goto switchD_0000079c_caseD_23;
  case 0x24:
    *puVar1 = 0x40;
    if (*(int *)(puVar1 + 8) == 0) {
      *(undefined4 *)(puVar4 + 0x14) = 1;
      uVar6 = DAT_00000970;
      ppuVar9 = (undefined **)0x0;
      do {
        *(undefined ***)puVar4 = ppuVar9;
        *(undefined4 *)(puVar4 + 8) = uVar6;
        do {
        } while ((*(uint *)(puVar4 + 8) & 2) != 0);
        ppuVar9 = ppuVar9 + 0x100;
      } while (ppuVar9 < &app_vector_table);
      if ((*(uint *)(puVar4 + 0xc) & 1) != 0) {
        *(undefined4 *)(puVar1 + 4) = 0;
        *puVar1 = 0x44;
      }
    }
    uVar11 = local_28 - 1;
    uVar12 = *(uint *)(puVar1 + 4);
    if (uVar12 < uVar11) {
      *puVar1 = 0x43;
      local_28 = uVar11;
    }
    else {
      uVar10 = 0;
      if ((local_28 + 2 & 0xfffffffc) != 0) {
        iVar8 = *(int *)(puVar1 + 8);
        do {
          *(uint *)puVar4 = iVar8 + uVar10;
          *(undefined4 *)(puVar4 + 4) = *(undefined4 *)(puVar2 + uVar10 + 4);
          *(undefined4 *)(puVar4 + 8) = uVar3;
          do {
          } while ((*(uint *)(puVar4 + 8) & 1) != 0);
          uVar10 = uVar10 + 4;
        } while (uVar10 < (local_28 + 2 & 0xfffffffc));
      }
      if ((*(uint *)(puVar4 + 0xc) & 1) == 0) {
        *(uint *)(puVar1 + 4) = uVar12 - uVar11;
        *(uint *)(puVar1 + 8) = *(int *)(puVar1 + 8) + uVar11;
        local_28 = uVar11;
      }
      else {
        *puVar1 = 0x44;
        local_28 = uVar11;
      }
    }
    break;
  case 0x25:
    boot_uart_send_ack();
    boot_uart_flush();
    *(undefined4 *)PTR_DAT_00000978 = DAT_00000974;
    do {
                    /* WARNING: Do nothing block with infinite loop */
    } while( true );
  default:
    boot_uart_send_ack();
    uVar7 = 0x41;
LAB_00000836:
    *puVar1 = uVar7;
    goto LAB_00000780;
  }
  boot_uart_send_ack();
  goto LAB_00000780;
switchD_0000079c_caseD_23:
  boot_uart_send_ack();
  boot_uart_send_packet(PTR_DAT_0000095c,1);
  goto LAB_00000780;
}



// ===== boot_checksum8 @ 0x0097c  size=20  callers=[]

char boot_checksum8(char *param_1,int param_2)

{
  char cVar1;
  
  cVar1 = '\0';
  for (; param_2 != 0; param_2 = param_2 + -1) {
    cVar1 = cVar1 + *param_1;
    param_1 = param_1 + 1;
  }
  return cVar1;
}



// ===== boot_uart_send_ack @ 0x00990  size=8  callers=[boot_uart_serial_loader]

void boot_uart_send_ack(void)

{
  boot_uart_send(PTR_DAT_00000a80,2);
  return;
}



// ===== boot_uart_send_nak @ 0x00998  size=8  callers=[]

void boot_uart_send_nak(void)

{
  boot_uart_send(PTR_DAT_00000a84,2);
  return;
}



// ===== boot_uart_recv_packet @ 0x009a0  size=134  callers=[boot_uart_serial_loader]

undefined4 boot_uart_recv_packet(char *param_1,uint *param_2)

{
  byte bVar1;
  uint uVar2;
  uint local_14;
  uint local_10;
  
  local_10 = 0;
  do {
    boot_uart_recv(&local_10,1);
  } while (local_10 == 0);
  local_10 = local_10 - 2;
  boot_uart_recv(&local_14,1);
  if (*param_2 < local_10) {
    while (local_10 != 0) {
      local_10 = local_10 - 1;
      boot_uart_recv(param_1,1);
    }
    return 0xffffffff;
  }
  boot_uart_recv(param_1);
  bVar1 = 0;
  for (uVar2 = local_10; uVar2 != 0; uVar2 = uVar2 - 1) {
    bVar1 = bVar1 + *param_1;
    param_1 = param_1 + 1;
  }
  if ((uint)bVar1 == (local_14 & 0xff)) {
    *param_2 = local_10;
    return 0;
  }
  boot_uart_send(PTR_DAT_00000a84,2);
  return 0xffffffff;
}



// ===== boot_uart_send_packet @ 0x00a26  size=90  callers=[boot_uart_serial_loader]

undefined4 boot_uart_send_packet(char *param_1,int param_2)

{
  char *pcVar1;
  undefined4 uVar2;
  byte bVar3;
  int iVar4;
  uint local_14;
  char *pcStack_10;
  int local_c;
  
  bVar3 = 0;
  pcVar1 = param_1;
  for (iVar4 = param_2; iVar4 != 0; iVar4 = iVar4 + -1) {
    bVar3 = bVar3 + *pcVar1;
    pcVar1 = pcVar1 + 1;
  }
  local_14 = (uint)bVar3;
  local_c = param_2 + 2;
  pcStack_10 = param_1;
  boot_uart_send(&local_c,1);
  boot_uart_send(&local_14,1);
  boot_uart_send(param_1,local_c + -2);
  local_14 = 0;
  do {
    boot_uart_recv(&local_14,1);
  } while (local_14 == 0);
  uVar2 = 0;
  if (local_14 != 0xcc) {
    uVar2 = 0xffffffff;
  }
  return uVar2;
}



// ===== boot_uart_flush @ 0x00a88  size=20  callers=[boot_uart_serial_loader]

void boot_uart_flush(void)

{
  do {
  } while ((*(uint *)(PTR_UART0_00000aec + 0x18) & 0x80) == 0);
  do {
  } while ((*(uint *)(PTR_UART0_00000aec + 0x18) & 8) != 0);
  return;
}



// ===== boot_uart_send @ 0x00a9c  size=42  callers=[boot_uart_recv_packet,boot_uart_send_ack,boot_uart_send_nak,boot_uart_send_packet]

void boot_uart_send(byte *param_1,int param_2)

{
  undefined *puVar1;
  
  puVar1 = PTR_UART0_00000aec;
  while (param_2 != 0) {
    do {
    } while ((*(uint *)(puVar1 + 0x18) & 0x20) != 0);
    *(uint *)puVar1 = (uint)*param_1;
    param_1 = param_1 + 1;
    param_2 = param_2 + -1;
  }
  do {
  } while ((*(uint *)(puVar1 + 0x18) & 0x80) == 0);
  do {
  } while ((*(uint *)(puVar1 + 0x18) & 8) != 0);
  return;
}



// ===== boot_uart_recv @ 0x00ac6  size=38  callers=[boot_uart_recv_packet,boot_uart_send_packet]

void boot_uart_recv(undefined1 *param_1,int param_2)

{
  undefined *puVar1;
  uint uVar2;
  
  puVar1 = PTR_UART0_00000aec;
  if (param_2 == 0) {
    return;
  }
  do {
    param_2 = param_2 + -1;
    uVar2 = *(uint *)(puVar1 + 0x18);
    while ((uVar2 & 0x10) != 0) {
      uVar2 = *(uint *)(puVar1 + 0x18);
    }
    *param_1 = (char)*(undefined4 *)puVar1;
    param_1 = param_1 + 1;
  } while (param_2 != 0);
  return;
}



// ===== boot_settings_read @ 0x00af0  size=12  callers=[boot_update_flag_set,boot_xmodem_update_loop]

undefined1 boot_settings_read(uint param_1)

{
  return *(undefined1 *)((param_1 & 0x3ff) + 0xfc00);
}



// ===== boot_settings_write @ 0x00afc  size=72  callers=[boot_xmodem_update_loop]

void boot_settings_write(uint param_1,undefined1 param_2)

{
  undefined *puVar1;
  undefined4 uVar2;
  uint uVar3;
  undefined4 auStack_20 [8];
  
  puVar1 = PTR_DAT_00000b44;
  *(undefined4 *)(PTR_DAT_00000b44 + 0x14) = 1;
  *(undefined1 *)((int)auStack_20 + (param_1 & 0x3f)) = param_2;
  *(undefined4 *)puVar1 = 0xfc00;
  *(undefined4 *)(puVar1 + 8) = DAT_00000b48;
  uVar2 = DAT_00000b4c;
  do {
  } while ((*(uint *)(puVar1 + 8) & 2) != 0);
  uVar3 = 0;
  do {
    *(uint *)puVar1 = uVar3 + 0xfc00;
    *(undefined4 *)(puVar1 + 4) = *(undefined4 *)((int)auStack_20 + uVar3);
    *(undefined4 *)(puVar1 + 8) = uVar2;
    do {
    } while ((*(uint *)(puVar1 + 8) & 1) != 0);
    uVar3 = uVar3 + 4;
  } while (uVar3 < 0x20);
  return;
}



// ===== boot_GPIOPinRead @ 0x00b50  size=6  callers=[boot_xmodem_update_loop]

undefined4 boot_GPIOPinRead(int param_1,int param_2)

{
  return *(undefined4 *)(param_1 + param_2 * 4);
}



// ===== boot_GPIOPinWrite @ 0x00b56  size=6  callers=[boot_bco_read_block,boot_bco_read_reg,boot_bco_recv_packet,boot_bco_send,boot_bco_send_cmd,boot_bco_set_fw_source,boot_led_toggle,boot_spi_init]

void boot_GPIOPinWrite(int param_1,int param_2,undefined4 param_3)

{
  *(undefined4 *)(param_1 + param_2 * 4) = param_3;
  return;
}



// ===== boot_ssi_xfer @ 0x00b5c  size=50  callers=[boot_bco_read_block,boot_bco_recv_escaped,boot_bco_recv_packet,boot_bco_send_escaped]

uint boot_ssi_xfer(uint param_1)

{
  undefined *puVar1;
  char cVar2;
  uint uVar3;
  uint *puVar4;
  
  puVar1 = PTR_DAT_00000f58;
  puVar4 = (uint *)(PTR_DAT_00000f58 + -4);
  *puVar4 = param_1;
  do {
  } while ((*(uint *)puVar1 & 1) == 0);
  uVar3 = *(uint *)puVar1;
  cVar2 = '\0';
  while( true ) {
    if ((uVar3 & 4) != 0) {
      return *puVar4 & 0xff;
    }
    cVar2 = cVar2 + '\x01';
    if (cVar2 == -6) break;
    uVar3 = *(uint *)puVar1;
  }
  return 0;
}



// ===== boot_bco_send_escaped @ 0x00b8e  size=44  callers=[boot_bco_read_block,boot_bco_read_reg,boot_bco_recv_packet,boot_bco_send,boot_bco_send_cmd,boot_bco_set_fw_source]

uint boot_bco_send_escaped(uint param_1)

{
  undefined *puVar1;
  char cVar2;
  uint uVar3;
  uint *puVar4;
  
  puVar1 = PTR_DAT_00000f58;
  if (param_1 == 0xff) {
    boot_ssi_xfer(0x27);
    uVar3 = boot_ssi_xfer(1);
    return uVar3;
  }
  if (param_1 == 0x27) {
    boot_ssi_xfer(0x27);
    uVar3 = boot_ssi_xfer(0x27);
    return uVar3;
  }
  puVar4 = (uint *)(PTR_DAT_00000f58 + -4);
  *puVar4 = param_1;
  do {
  } while ((*(uint *)puVar1 & 1) == 0);
  uVar3 = *(uint *)puVar1;
  cVar2 = '\0';
  while( true ) {
    if ((uVar3 & 4) != 0) {
      return *puVar4 & 0xff;
    }
    cVar2 = cVar2 + '\x01';
    if (cVar2 == -6) break;
    uVar3 = *(uint *)puVar1;
  }
  return 0;
}



// ===== boot_bco_recv_escaped @ 0x00bba  size=32  callers=[boot_bco_read_block,boot_bco_read_reg,boot_bco_recv_packet]

int boot_bco_recv_escaped(void)

{
  int iVar1;
  int iVar2;
  int extraout_r12;
  
  iVar1 = boot_ssi_xfer(0xff);
  if ((iVar1 == 0x27) && (iVar2 = boot_ssi_xfer(0xff), iVar1 = extraout_r12, iVar2 == 1)) {
    iVar1 = 0xff;
  }
  return iVar1;
}



// ===== boot_bco_wait_response @ 0x00bda  size=98  callers=[boot_bco_read_block,boot_bco_read_reg,boot_bco_recv_packet]

undefined4 boot_bco_wait_response(undefined1 *param_1)

{
  undefined *puVar1;
  char cVar2;
  ushort uVar3;
  uint uVar4;
  uint *puVar5;
  
  puVar1 = PTR_DAT_00000f58;
  uVar3 = 0;
  puVar5 = (uint *)(PTR_DAT_00000f58 + -4);
  do {
    *puVar5 = 0xff;
    do {
    } while ((*(uint *)puVar1 & 1) == 0);
    cVar2 = '\0';
    uVar4 = *(uint *)puVar1;
    while ((uVar4 & 4) == 0) {
      cVar2 = cVar2 + '\x01';
      if (cVar2 == -6) {
        uVar4 = 0;
        goto LAB_00000c16;
      }
      uVar4 = *(uint *)puVar1;
    }
    uVar4 = *puVar5 & 0xff;
LAB_00000c16:
    if (uVar4 != 0xff) {
      *param_1 = (char)uVar4;
      return 1;
    }
    boot_delay(&DAT_00001388);
    uVar3 = uVar3 + 1;
    if (1999 < uVar3) {
      return 0;
    }
  } while( true );
}



// ===== boot_bco_send_cmd @ 0x00c3c  size=84  callers=[]

void boot_bco_send_cmd(undefined4 param_1,undefined4 param_2,undefined4 param_3)

{
  undefined *puVar1;
  
  boot_delay(&DAT_00001388);
  puVar1 = PTR_GPIO_PORTC_00000f5c;
  boot_GPIOPinWrite(PTR_GPIO_PORTC_00000f5c,0x10,0);
  boot_delay(&DAT_00001388);
  boot_bco_send_escaped(0);
  boot_bco_send_escaped(param_1);
  boot_bco_send_escaped(param_2);
  boot_bco_send_escaped(param_3);
  boot_delay(&DAT_00001388);
  boot_GPIOPinWrite(puVar1,0x10);
  return;
}



// ===== boot_bco_recv_packet @ 0x00c90  size=204  callers=[boot_xmodem_update_loop]

void boot_bco_recv_packet(char *param_1)

{
  ushort uVar1;
  undefined *puVar2;
  char cVar3;
  int iVar4;
  code *pcVar5;
  code *pcVar6;
  uint extraout_r12;
  uint extraout_r12_00;
  uint uVar7;
  
  boot_delay(&DAT_00001388);
  puVar2 = PTR_GPIO_PORTC_00000f5c;
  boot_GPIOPinWrite(PTR_GPIO_PORTC_00000f5c,0x10,0);
  boot_delay(&DAT_00001388);
  boot_bco_send_escaped(1);
  boot_bco_send_escaped(0);
  boot_bco_send_escaped(0);
  boot_bco_send_escaped(0);
  iVar4 = boot_bco_wait_response(param_1);
  if (iVar4 != 0) {
    if (*param_1 == '\x01') {
      cVar3 = boot_bco_recv_escaped();
      param_1[1] = cVar3;
      cVar3 = boot_bco_recv_escaped();
      param_1[2] = cVar3;
      cVar3 = boot_bco_recv_escaped();
      param_1[3] = cVar3;
    }
    else if (*param_1 == '\x03') {
      cVar3 = boot_bco_recv_escaped();
      param_1[1] = cVar3;
      cVar3 = boot_bco_recv_escaped();
      param_1[2] = cVar3;
      cVar3 = boot_bco_recv_escaped();
      param_1[3] = cVar3;
      uVar1 = *(ushort *)(param_1 + 2);
      if (uVar1 != 0) {
        do {
          pcVar5 = (code *)boot_ssi_xfer(0xff);
          pcVar6 = pcVar5;
          uVar7 = extraout_r12;
          if ((pcVar5 == (code *)((int)&Reserved3 + 3)) &&
             (pcVar6 = (code *)boot_ssi_xfer(0xff), uVar7 = extraout_r12_00,
             pcVar6 == (code *)((int)&MasterStackPointer + 1))) {
            pcVar5 = boot_call_xmodem_loop + 1;
          }
          if (uVar7 < 0x9c) {
            pcVar6 = (code *)(param_1 + uVar7);
          }
          if (uVar7 < 0x9c) {
            pcVar6[4] = SUB41(pcVar5,0);
          }
        } while ((uVar7 + 1 & 0xffff) < (uint)uVar1);
      }
    }
  }
  boot_delay(&DAT_00001388);
  boot_GPIOPinWrite(puVar2,0x10);
  return;
}



// ===== boot_bco_read_reg @ 0x00d5c  size=112  callers=[boot_xmodem_update_loop]

void boot_bco_read_reg(undefined4 param_1,char *param_2)

{
  undefined *puVar1;
  char cVar2;
  int iVar3;
  
  boot_delay(&DAT_00001388);
  puVar1 = PTR_GPIO_PORTC_00000f5c;
  boot_GPIOPinWrite(PTR_GPIO_PORTC_00000f5c,0x10,0);
  boot_delay(&DAT_00001388);
  boot_bco_send_escaped(1);
  boot_bco_send_escaped(param_1);
  boot_bco_send_escaped(0);
  boot_bco_send_escaped(0);
  iVar3 = boot_bco_wait_response(param_2);
  if ((iVar3 != 0) && (*param_2 == '\x01')) {
    cVar2 = boot_bco_recv_escaped();
    param_2[1] = cVar2;
    cVar2 = boot_bco_recv_escaped();
    param_2[2] = cVar2;
    cVar2 = boot_bco_recv_escaped();
    param_2[3] = cVar2;
  }
  boot_delay(&DAT_00001388);
  boot_GPIOPinWrite(puVar1,0x10);
  return;
}



// ===== boot_bco_send @ 0x00dcc  size=104  callers=[boot_xmodem_update_loop]

void boot_bco_send(undefined4 param_1,undefined1 *param_2,uint param_3)

{
  undefined *puVar1;
  uint uVar2;
  
  uVar2 = 0;
  boot_delay(&DAT_00001388);
  puVar1 = PTR_GPIO_PORTC_00000f5c;
  boot_GPIOPinWrite(PTR_GPIO_PORTC_00000f5c,0x10,0);
  boot_delay(&DAT_00001388);
  boot_bco_send_escaped(2);
  boot_bco_send_escaped(param_1);
  boot_bco_send_escaped(param_3 & 0xff);
  boot_bco_send_escaped(param_3 >> 8);
  if (param_3 != 0) {
    do {
      boot_bco_send_escaped(*param_2);
      param_2 = param_2 + 1;
      uVar2 = uVar2 + 1;
    } while (uVar2 < param_3);
  }
  boot_delay(&DAT_00001388);
  boot_GPIOPinWrite(puVar1,0x10);
  return;
}



// ===== boot_bco_read_block @ 0x00e34  size=176  callers=[]

void boot_bco_read_block(undefined4 param_1,int param_2)

{
  ushort uVar1;
  undefined *puVar2;
  undefined1 uVar3;
  int iVar4;
  int iVar5;
  uint extraout_r12;
  uint extraout_r12_00;
  uint uVar6;
  
  boot_delay(&DAT_00001388);
  puVar2 = PTR_GPIO_PORTC_00000f5c;
  boot_GPIOPinWrite(PTR_GPIO_PORTC_00000f5c,0x10,0);
  boot_delay(&DAT_00001388);
  boot_bco_send_escaped(3);
  boot_bco_send_escaped(param_1);
  boot_bco_send_escaped(0);
  boot_bco_send_escaped(0);
  iVar4 = boot_bco_wait_response(param_2);
  if (iVar4 != 0) {
    uVar3 = boot_bco_recv_escaped();
    *(undefined1 *)(param_2 + 1) = uVar3;
    uVar3 = boot_bco_recv_escaped();
    *(undefined1 *)(param_2 + 2) = uVar3;
    uVar3 = boot_bco_recv_escaped();
    *(undefined1 *)(param_2 + 3) = uVar3;
    uVar1 = *(ushort *)(param_2 + 2);
    if (uVar1 != 0) {
      do {
        iVar5 = boot_ssi_xfer(0xff);
        iVar4 = iVar5;
        uVar6 = extraout_r12;
        if ((iVar5 == 0x27) && (iVar4 = boot_ssi_xfer(0xff), uVar6 = extraout_r12_00, iVar4 == 1)) {
          iVar5 = 0xff;
        }
        if (uVar6 < 0x9c) {
          iVar4 = param_2 + uVar6;
        }
        if (uVar6 < 0x9c) {
          *(char *)(iVar4 + 4) = (char)iVar5;
        }
      } while ((uVar6 + 1 & 0xffff) < (uint)uVar1);
    }
  }
  boot_delay(&DAT_00001388);
  boot_GPIOPinWrite(puVar2,0x10);
  return;
}



// ===== boot_bco_set_fw_source @ 0x00ee4  size=116  callers=[]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void boot_bco_set_fw_source(void)

{
  undefined *puVar1;
  undefined4 *puVar2;
  uint uVar3;
  undefined4 local_2c;
  char acStack_28 [4];
  char acStack_24 [4];
  char acStack_20 [4];
  char acStack_1c [4];
  char acStack_18 [4];
  undefined4 uStack_14;
  
  local_2c = _DAT_00000f60;
  acStack_28 = (char  [4])s_FirmwareDownload_Source2_00000f62._2_4_;
  acStack_24 = (char  [4])s_FirmwareDownload_Source2_00000f62._6_4_;
  acStack_20 = (char  [4])s_FirmwareDownload_Source2_00000f62._10_4_;
  acStack_1c = (char  [4])s_FirmwareDownload_Source2_00000f62._14_4_;
  acStack_18 = (char  [4])s_FirmwareDownload_Source2_00000f62._18_4_;
  uStack_14 = ram0x00000f78;
  puVar2 = &local_2c;
  uVar3 = 0;
  boot_delay(&DAT_00001388);
  puVar1 = PTR_GPIO_PORTC_00000f5c;
  boot_GPIOPinWrite(PTR_GPIO_PORTC_00000f5c,0x10,0);
  boot_delay(&DAT_00001388);
  boot_bco_send_escaped(2);
  boot_bco_send_escaped(0x45);
  boot_bco_send_escaped(0x1a);
  boot_bco_send_escaped(0);
  do {
    boot_bco_send_escaped(*(undefined1 *)puVar2);
    puVar2 = (undefined4 *)((int)puVar2 + 1);
    uVar3 = uVar3 + 1;
  } while (uVar3 < 0x1a);
  boot_delay(&DAT_00001388);
  boot_GPIOPinWrite(puVar1,0x10);
  boot_delay(s_Beep_switch_enable__x_000061a4 + 4);
  return;
}



// ===== boot_delay @ 0x00f7c  size=10  callers=[boot_bco_read_block,boot_bco_read_reg,boot_bco_recv_packet,boot_bco_send,boot_bco_send_cmd,boot_bco_set_fw_source,boot_bco_wait_response,boot_setup_button_held,boot_should_enter_uart,boot_spi_init,boot_xmodem_update_loop]

void boot_delay(void)

{
  boot_delay_loop();
  return;
}



// ===== app_Reset_Handler @ 0x014b8  size=4  callers=[]

void app_Reset_Handler(void)

{
  int iVar1;
  code *UNRECOVERED_JUMPTABLE;
  int iVar2;
  undefined4 *puVar3;
  
  rt_scatterload();
  rt_entry();
  iVar1 = DAT_000014f8;
  puVar3 = (undefined4 *)((int)&DAT_000014f8 + DAT_000014f8);
  iVar2 = DAT_000014f8 + 0x14f7;
  if (puVar3 == (undefined4 *)((int)&DAT_000014f8 + DAT_000014fc)) {
    rt_entry();
  }
  UNRECOVERED_JUMPTABLE = *(code **)(rt_decompress + iVar1 + 4);
  if (((uint)UNRECOVERED_JUMPTABLE & 1) != 0) {
    UNRECOVERED_JUMPTABLE = (code *)(iVar2 - (int)UNRECOVERED_JUMPTABLE);
  }
                    /* WARNING: Could not recover jumptable at 0x000014f6. Too many branches */
                    /* WARNING: Treating indirect jump as call */
  (*UNRECOVERED_JUMPTABLE)
            (*puVar3,*(undefined4 *)((int)&DAT_000014fc + iVar1),
             *(undefined4 *)(rt_decompress + iVar1));
  return;
}



// ===== app_NMI_Handler @ 0x014bc  size=2  callers=[]

void app_NMI_Handler(void)

{
  do {
                    /* WARNING: Do nothing block with infinite loop */
  } while( true );
}



// ===== app_HardFault_Handler @ 0x014be  size=2  callers=[]

void app_HardFault_Handler(void)

{
  do {
                    /* WARNING: Do nothing block with infinite loop */
  } while( true );
}



// ===== app_Default_Handler_28vecs @ 0x014c0  size=2  callers=[]

void app_Default_Handler_28vecs(void)

{
  do {
                    /* WARNING: Do nothing block with infinite loop */
  } while( true );
}



// ===== app_entry @ 0x014c4  size=8  callers=[]

void app_entry(void)

{
  int iVar1;
  code *UNRECOVERED_JUMPTABLE;
  int iVar2;
  undefined4 *puVar3;
  
  rt_scatterload();
  rt_entry();
  iVar1 = DAT_000014f8;
  puVar3 = (undefined4 *)((int)&DAT_000014f8 + DAT_000014f8);
  iVar2 = DAT_000014f8 + 0x14f7;
  if (puVar3 == (undefined4 *)((int)&DAT_000014f8 + DAT_000014fc)) {
    rt_entry();
  }
  UNRECOVERED_JUMPTABLE = *(code **)(rt_decompress + iVar1 + 4);
  if (((uint)UNRECOVERED_JUMPTABLE & 1) != 0) {
    UNRECOVERED_JUMPTABLE = (code *)(iVar2 - (int)UNRECOVERED_JUMPTABLE);
  }
                    /* WARNING: Could not recover jumptable at 0x000014f6. Too many branches */
                    /* WARNING: Treating indirect jump as call */
  (*UNRECOVERED_JUMPTABLE)
            (*puVar3,*(undefined4 *)((int)&DAT_000014fc + iVar1),
             *(undefined4 *)(rt_decompress + iVar1));
  return;
}



// ===== rt_scatterload @ 0x014cc  size=44  callers=[app_entry]

void rt_scatterload(void)

{
  int iVar1;
  code *UNRECOVERED_JUMPTABLE;
  int iVar2;
  undefined4 *puVar3;
  
  iVar1 = DAT_000014f8;
  puVar3 = (undefined4 *)((int)&DAT_000014f8 + DAT_000014f8);
  iVar2 = DAT_000014f8 + 0x14f7;
  if (puVar3 == (undefined4 *)((int)&DAT_000014f8 + DAT_000014fc)) {
    rt_entry();
  }
  UNRECOVERED_JUMPTABLE = *(code **)(rt_decompress + iVar1 + 4);
  if (((uint)UNRECOVERED_JUMPTABLE & 1) != 0) {
    UNRECOVERED_JUMPTABLE = (code *)(iVar2 - (int)UNRECOVERED_JUMPTABLE);
  }
                    /* WARNING: Could not recover jumptable at 0x000014f6. Too many branches */
                    /* WARNING: Treating indirect jump as call */
  (*UNRECOVERED_JUMPTABLE)
            (*puVar3,*(undefined4 *)((int)&DAT_000014fc + iVar1),
             *(undefined4 *)(rt_decompress + iVar1));
  return;
}



// ===== rt_decompress @ 0x01500  size=90  callers=[]

void rt_decompress(byte *param_1,byte *param_2,int param_3)

{
  byte bVar1;
  byte *pbVar2;
  byte *pbVar3;
  byte *pbVar4;
  uint uVar5;
  uint uVar6;
  int iVar7;
  
  pbVar4 = param_2 + param_3;
  do {
    bVar1 = *param_1;
    uVar5 = bVar1 & 7;
    pbVar2 = param_1 + 1;
    if ((bVar1 & 7) == 0) {
      pbVar2 = param_1 + 2;
      uVar5 = (uint)param_1[1];
    }
    uVar6 = (int)(uint)bVar1 >> 4;
    param_1 = pbVar2;
    if (uVar6 == 0) {
      param_1 = pbVar2 + 1;
      uVar6 = (uint)*pbVar2;
    }
    while (uVar5 = uVar5 - 1, uVar5 != 0) {
      *param_2 = *param_1;
      param_1 = param_1 + 1;
      param_2 = param_2 + 1;
    }
    if ((bVar1 & 8) == 0) {
      while (uVar6 = uVar6 - 1, -1 < (int)uVar6) {
        *param_2 = 0;
        param_2 = param_2 + 1;
      }
    }
    else {
      pbVar3 = param_1 + 1;
      iVar7 = uVar6 + 2;
      pbVar2 = param_2 + -(uint)*param_1;
      while (iVar7 = iVar7 + -1, param_1 = pbVar3, -1 < iVar7) {
        *param_2 = *pbVar2;
        param_2 = param_2 + 1;
        pbVar2 = pbVar2 + 1;
      }
    }
  } while (param_2 < pbVar4);
  return;
}



// ===== rt_zeroinit @ 0x0155c  size=28  callers=[]

void rt_zeroinit(undefined4 param_1,undefined4 *param_2,uint param_3)

{
  uint uVar1;
  
  do {
    uVar1 = param_3;
    if (0xf < uVar1) {
      *param_2 = 0;
      param_2[1] = 0;
      param_2[2] = 0;
      param_2[3] = 0;
      param_2 = param_2 + 4;
    }
    param_3 = uVar1 - 0x10;
  } while (0xf < uVar1 && uVar1 - 0x10 != 0);
  if ((uVar1 & 8) != 0) {
    *param_2 = 0;
    param_2[1] = 0;
    param_2 = param_2 + 2;
  }
  if ((int)(uVar1 << 0x1d) < 0) {
    *param_2 = 0;
  }
  return;
}



// ===== vprintf_core @ 0x01578  size=1578  callers=[rt_printf_dispatch]

undefined4 vprintf_core(uint *param_1,uint param_2,uint *param_3)

{
  uint uVar1;
  char cVar2;
  int *piVar3;
  undefined4 *puVar4;
  char extraout_r1;
  char extraout_r1_00;
  uint *puVar5;
  char extraout_r2;
  code *pcVar6;
  undefined4 uVar7;
  uint uVar8;
  int iVar9;
  uint uVar10;
  int iVar11;
  uint unaff_r5;
  int unaff_r6;
  int iVar12;
  undefined *puVar13;
  int iVar14;
  char *pcVar15;
  char *pcVar16;
  int unaff_r9;
  int unaff_r10;
  bool bVar17;
  longlong lVar18;
  undefined4 local_60;
  int local_5c;
  char local_53 [35];
  int local_30;
  uint local_2c;
  int iStack_28;
  
  if (param_2 == 0x6e) {
    param_3 = (uint *)*param_3;
    uVar10 = *param_1;
    uVar8 = param_1[8];
    if ((int)(uVar10 << 0x15) < 0) {
      *(char *)param_3 = (char)uVar8;
    }
    else if ((int)(uVar10 << 0x17) < 0) {
      *(short *)param_3 = (short)uVar8;
    }
    else if ((int)(uVar10 << 0x18) < 0) {
      *param_3 = uVar8;
      param_3[1] = (int)uVar8 >> 0x1f;
    }
    else {
      *param_3 = uVar8;
    }
    return 1;
  }
  if (param_2 == 0x70) {
    uVar8 = *param_3;
    *param_1 = *param_1 | 0x20;
    param_1[7] = 8;
    uVar10 = 0;
    goto LAB_00001ad0;
  }
  if (((param_2 != 0x66) && (param_2 != 0x65)) && (param_2 != 0x67)) {
    uVar8 = *param_1 >> 8;
    if ((*param_1 >> 7 & 1) != 0) {
      param_2 = param_2 | 0x80;
    }
    if (((param_2 == 0x69) || (param_2 == 100)) || (param_2 == 0x75)) {
      iVar9 = 0;
      puVar13 = (undefined *)0x1890;
      if (param_2 == 0x75) {
        iVar14 = rt_printf_zext(*param_3,param_1,param_3,uVar8);
      }
      else {
        iVar14 = rt_printf_sext();
        if (iVar14 < 0) {
          iVar14 = -iVar14;
          puVar13 = (undefined *)0x1894;
        }
        else if ((int)(*param_1 << 0x1e) < 0) {
          puVar13 = (undefined *)0x1898;
        }
        else {
          if (-1 < (int)(*param_1 << 0x1d)) goto LAB_0000186a;
          puVar13 = (undefined *)0x189c;
        }
        iVar9 = 1;
      }
LAB_0000186a:
      iVar11 = 0;
      while (iVar14 != 0) {
        iVar14 = rt_udiv_by10();
        *(char *)((int)param_1 + iVar11 + 0x24) = extraout_r1 + '0';
        iVar11 = iVar11 + 1;
      }
      goto LAB_00001daa;
    }
    if (param_2 == 0x6f) {
      uVar8 = rt_printf_zext(*param_3,param_1,param_3,uVar8);
      uVar10 = 0;
LAB_00001a48:
      iVar11 = 0;
      for (; iVar9 = 0, uVar8 != 0 || uVar10 != 0; uVar8 = uVar8 >> 3 | uVar1) {
        uVar1 = uVar10 << 0x1d;
        *(byte *)((int)param_1 + iVar11 + 0x24) = ((byte)uVar8 & 7) + 0x30;
        iVar11 = iVar11 + 1;
        uVar10 = uVar10 >> 3;
      }
      puVar13 = (undefined *)0x1ac8;
      if (((int)(*param_1 << 0x1c) < 0) && ((*param_1 & 0x20) != 0 || iVar11 != 0)) {
        iVar9 = 1;
        puVar13 = (undefined *)0x1acc;
        param_1[7] = param_1[7] - 1;
      }
    }
    else {
      if (param_2 == 0x78) {
        uVar8 = rt_printf_zext(*param_3,param_1,param_3,uVar8);
        uVar10 = 0;
      }
      else {
        if (((param_2 == 0xe9) || (param_2 == 0xe4)) || (param_2 == 0xf5)) {
          iVar9 = 0;
          piVar3 = (int *)((int)param_3 + 7U & 0xfffffff8);
          iVar14 = *piVar3;
          iVar11 = piVar3[1];
          puVar13 = (undefined *)0x1a38;
          if (param_2 != 0xf5) {
            if (iVar11 < 0) {
              bVar17 = iVar14 != 0;
              iVar14 = -iVar14;
              iVar11 = -iVar11 - (uint)bVar17;
              puVar13 = (undefined *)0x1a3c;
            }
            else if ((int)(*param_1 << 0x1e) < 0) {
              puVar13 = (undefined *)0x1a40;
            }
            else {
              if (-1 < (int)(*param_1 << 0x1d)) goto LAB_000019fe;
              puVar13 = (undefined *)0x1a44;
            }
            iVar9 = 1;
          }
LAB_000019fe:
          lVar18 = CONCAT44(iVar11,iVar14);
          iVar11 = 0;
          while( true ) {
            if (lVar18 == 0) break;
            lVar18 = rt_udiv64_by10((int)lVar18,(int)((ulonglong)lVar18 >> 0x20));
            *(char *)((int)param_1 + iVar11 + 0x24) = extraout_r2 + '0';
            iVar11 = iVar11 + 1;
          }
          goto LAB_00001daa;
        }
        if (param_2 == 0xef) {
          puVar5 = (uint *)((int)param_3 + 7U & 0xfffffff8);
          uVar8 = *puVar5;
          uVar10 = puVar5[1];
          goto LAB_00001a48;
        }
        if (param_2 != 0xf8) {
          if ((*param_1 >> 6 & 1) != 0) {
            param_2 = param_2 | 0x80;
          }
          if (param_2 == 99) {
            puVar5 = param_1 + 9;
            *(char *)puVar5 = (char)*param_3;
            *(undefined1 *)((int)param_1 + 0x25) = 0;
            uVar7 = 1;
          }
          else {
            if (param_2 != 0x73) {
              if (param_2 == 0xe3) {
                puVar5 = param_1 + 9;
                *(short *)(param_1 + 9) = (short)*param_3;
                *(undefined2 *)((int)param_1 + 0x26) = 0;
                uVar7 = 1;
              }
              else {
                if (param_2 != 0xf3) {
                  return 0;
                }
                puVar5 = (uint *)*param_3;
                uVar7 = 0xffffffff;
              }
              if (param_1[5] == 0) {
                rt_printf_wstr(param_1,puVar5,uVar7);
              }
              return 1;
            }
            puVar5 = (uint *)*param_3;
            uVar7 = 0xffffffff;
          }
          if (param_1[5] == 0) {
            rt_printf_str(param_1,puVar5,uVar7);
          }
          return 1;
        }
        puVar5 = (uint *)((int)param_3 + 7U & 0xfffffff8);
        uVar8 = *puVar5;
        uVar10 = puVar5[1];
      }
LAB_00001ad0:
      if ((int)(*param_1 << 0x14) < 0) {
        puVar13 = PTR_DAT_00001b7c + 0x1ae8;
      }
      else {
        puVar13 = PTR_DAT_00001b7c + 0x1afc;
      }
      iVar11 = 0;
      for (; iVar9 = 0, uVar8 != 0 || uVar10 != 0; uVar8 = uVar8 >> 4 | uVar1) {
        uVar1 = uVar10 << 0x1c;
        uVar10 = uVar10 >> 4;
        *(undefined *)((int)param_1 + iVar11 + 0x24) = puVar13[uVar8 & 0xf];
        iVar11 = iVar11 + 1;
      }
      if ((int)(*param_1 << 0x1c) < 0) {
        if (param_2 == 0x70) {
          puVar13 = puVar13 + 0x10;
          iVar9 = 1;
        }
        else if (iVar11 != 0) {
          puVar13 = puVar13 + 0x11;
          iVar9 = 2;
        }
      }
    }
LAB_00001daa:
    if ((int)(*param_1 << 0x1a) < 0) {
      uVar8 = param_1[7];
      *param_1 = *param_1 & 0xffffffef;
    }
    else {
      uVar8 = 1;
    }
    iVar14 = 0;
    if (iVar11 < (int)uVar8) {
      iVar14 = uVar8 - iVar11;
    }
    param_1[6] = param_1[6] - (iVar14 + iVar11 + iVar9);
    if (-1 < (int)(*param_1 << 0x1b)) {
      rt_printf_pad_left(param_1);
    }
    for (iVar12 = 0; iVar12 < iVar9; iVar12 = iVar12 + 1) {
      (*(code *)param_1[1])(puVar13[iVar12],param_1[2]);
      param_1[8] = param_1[8] + 1;
    }
    if ((int)(*param_1 << 0x1b) < 0) {
      rt_printf_pad_left(param_1);
    }
    for (; 0 < iVar14; iVar14 = iVar14 + -1) {
      (*(code *)param_1[1])(0x30,param_1[2]);
      param_1[8] = param_1[8] + 1;
    }
    for (; 0 < iVar11; iVar11 = iVar11 + -1) {
      (*(code *)param_1[1])(*(undefined1 *)((int)param_1 + iVar11 + 0x23),param_1[2]);
      param_1[8] = param_1[8] + 1;
    }
    rt_printf_pad_right(param_1);
    uVar7 = 2;
    if (-1 < (int)(*param_1 << 0x18)) {
      uVar7 = 1;
    }
    return uVar7;
  }
  puVar4 = (undefined4 *)((int)param_3 + 7U & 0xfffffff8);
  local_60 = *puVar4;
  local_5c = puVar4[1];
  iVar9 = rt_fpclassify(local_60,local_5c);
  iVar14 = 0x2d;
  if (-1 < local_5c) {
    iVar14 = 0x2b;
    if (-1 < (int)(*param_1 << 0x1e)) {
      iVar14 = (*param_1 & 4) << 3;
    }
  }
  if ((iVar9 == 3) || (6 < iVar9)) {
    rt_fp_naninf(param_1,param_2,iVar9,iVar14);
    return 2;
  }
  if ((int)(*param_1 << 0x1a) < 0) {
    uVar8 = param_1[7];
  }
  else {
    uVar8 = 6;
  }
  uVar10 = 0x11;
  if (param_2 == 0x65) {
    if ((int)uVar8 < 0x11) {
      uVar10 = uVar8 + 1;
    }
    rt_fp_format(&local_30,local_53 + 3,&local_60,uVar10,0);
    unaff_r5 = uVar8 + 1;
LAB_0000214c:
    unaff_r6 = 0;
    unaff_r10 = 1;
  }
  else {
    if (param_2 == 0x66) {
      unaff_r9 = -0x80000000;
      rt_fp_format(&local_30,local_53 + 3,&local_60,uVar8,1);
      unaff_r6 = 0;
      unaff_r5 = local_2c;
      if (iStack_28 == 0) {
        unaff_r5 = local_30 + uVar8 + 1;
      }
      iVar9 = uVar8 - unaff_r5;
      if (-1 < iVar9) {
        unaff_r5 = uVar8 + 1;
        unaff_r6 = -1 - iVar9;
      }
      unaff_r10 = unaff_r5 - uVar8;
      goto LAB_00002176;
    }
    if (param_2 != 0x67) goto LAB_00002176;
    if ((int)uVar8 < 1) {
      uVar8 = 1;
    }
    if ((int)uVar8 < 0x12) {
      uVar10 = uVar8;
    }
    rt_fp_format(&local_30,local_53 + 3,&local_60,uVar10,0);
    unaff_r6 = 0;
    unaff_r5 = uVar8;
    if (-1 < (int)(*param_1 << 0x1c)) {
      if ((int)local_2c < (int)uVar8) {
        unaff_r5 = local_2c;
      }
      for (; (1 < (int)unaff_r5 && (local_53[unaff_r5 + 2] == '0')); unaff_r5 = unaff_r5 - 1) {
      }
    }
    if (((int)uVar8 <= local_30) || (local_30 < -4)) goto LAB_0000214c;
    if (local_30 < 1) {
      unaff_r5 = unaff_r5 - local_30;
      unaff_r6 = local_30;
    }
    else if ((int)unaff_r5 < local_30 + 1) {
      unaff_r5 = local_30 + 1;
    }
    unaff_r10 = (local_30 - unaff_r6) + 1;
    local_30 = -0x80000000;
  }
  unaff_r9 = local_30;
LAB_00002176:
  if ((-1 < (int)(*param_1 << 0x1c)) && ((int)unaff_r5 <= unaff_r10)) {
    unaff_r10 = -1;
  }
  pcVar15 = local_53 + 2;
  local_53[2] = 0;
  if (unaff_r9 != -0x80000000) {
    cVar2 = '+';
    iVar9 = 2;
    if (unaff_r9 < 0) {
      unaff_r9 = -unaff_r9;
      cVar2 = '-';
    }
    while ((0 < iVar9 || (unaff_r9 != 0))) {
      unaff_r9 = rt_udiv_by10(unaff_r9);
      pcVar15 = pcVar15 + -1;
      *pcVar15 = extraout_r1_00 + '0';
      iVar9 = iVar9 + -1;
    }
    pcVar15[-1] = cVar2;
    cVar2 = 'E';
    if (-1 < (int)(*param_1 << 0x14)) {
      cVar2 = 'e';
    }
    pcVar15 = pcVar15 + -2;
    *pcVar15 = cVar2;
  }
  pcVar16 = local_53 + (2 - (int)pcVar15);
  param_1[6] = (param_1[6] - (int)(pcVar16 + (iVar14 != 0) + unaff_r5 + (unaff_r10 >> 0x1f))) - 1;
  if (-1 < (int)(*param_1 << 0x1b)) {
    rt_printf_pad_left(param_1);
  }
  if (iVar14 != 0) {
    (*(code *)param_1[1])(iVar14,param_1[2]);
    param_1[8] = param_1[8] + 1;
  }
  if ((int)(*param_1 << 0x1b) < 0) {
    rt_printf_pad_left(param_1);
  }
  while (uVar8 = unaff_r5 - 1, 0 < (int)unaff_r5) {
    if ((unaff_r6 < 0) || ((int)local_2c <= unaff_r6)) {
      pcVar6 = (code *)param_1[1];
      uVar10 = param_1[2];
      cVar2 = '0';
    }
    else {
      pcVar6 = (code *)param_1[1];
      uVar10 = param_1[2];
      cVar2 = local_53[unaff_r6 + 3];
    }
    (*pcVar6)(cVar2,uVar10);
    param_1[8] = param_1[8] + 1;
    unaff_r6 = unaff_r6 + 1;
    unaff_r10 = unaff_r10 + -1;
    unaff_r5 = uVar8;
    if (unaff_r10 == 0) {
      iVar9 = rt_libspace();
      (*(code *)param_1[1])
                (*(undefined1 *)((int)*(int **)(iVar9 + 0xc) + **(int **)(iVar9 + 0xc)),param_1[2]);
      param_1[8] = param_1[8] + 1;
    }
  }
  for (; 0 < (int)pcVar16; pcVar16 = pcVar16 + -1) {
    (*(code *)param_1[1])(*pcVar15,param_1[2]);
    param_1[8] = param_1[8] + 1;
    pcVar15 = pcVar15 + 1;
  }
  rt_printf_pad_right(param_1);
  return 2;
}



// ===== rt_lib_init @ 0x01608  size=36  callers=[rt_entry]

undefined8 rt_lib_init(undefined4 param_1,undefined4 param_2)

{
  int iVar1;
  int iVar2;
  undefined4 uVar3;
  
  iVar1 = rt_libspace();
  iVar2 = rt_locale_init_b(0,0);
  *(int *)(iVar1 + 4) = iVar2 + 1;
  uVar3 = rt_locale_init_a(0,0);
  *(undefined4 *)(iVar1 + 0xc) = uVar3;
  return CONCAT44(param_2,param_1);
}



// ===== rt_exit_hook @ 0x0162c  size=4  callers=[rt_exit]

void rt_exit_hook(void)

{
  return;
}



// ===== rt_entry @ 0x01630  size=18  callers=[app_entry,rt_scatterload]

void rt_entry(void)

{
  bool bVar1;
  undefined4 uVar2;
  undefined4 extraout_r2;
  
  uVar2 = rt_heap_init();
  rt_lib_init(uVar2,extraout_r2);
  main();
  rt_exit_wrapper();
  rt_exit_hook();
  rt_sys_exit_semihost();
  do {
    bVar1 = (bool)isCurrentModePrivileged();
    if (bVar1) {
      isIRQinterruptsEnabled();
    }
    disableIRQinterrupts();
  } while( true );
}



// ===== rt_exit @ 0x01642  size=18  callers=[rt_exit_wrapper]

void rt_exit(void)

{
  bool bVar1;
  
  rt_exit_hook();
  rt_sys_exit_semihost();
  do {
    bVar1 = (bool)isCurrentModePrivileged();
    if (bVar1) {
      isIRQinterruptsEnabled();
    }
    disableIRQinterrupts();
  } while( true );
}



// ===== cpu_enable_irq @ 0x01654  size=8  callers=[IntMasterEnable]

undefined4 cpu_enable_irq(void)

{
  bool bVar1;
  undefined4 uVar2;
  
  uVar2 = 0;
  bVar1 = (bool)isCurrentModePrivileged();
  if (bVar1) {
    uVar2 = isIRQinterruptsEnabled();
  }
  enableIRQinterrupts();
  return uVar2;
}



// ===== cpu_wfi @ 0x0165c  size=4  callers=[SysCtlDeepSleep]

void cpu_wfi(void)

{
  WaitForInterrupt();
  return;
}



// ===== SysCtlDelay @ 0x01660  size=6  callers=[SysCtlClockSet]

void SysCtlDelay(int param_1)

{
  do {
    param_1 = param_1 + -1;
  } while (param_1 != 0);
  return;
}



// ===== rt_initial_stackheap @ 0x01668  size=10  callers=[rt_heap_init]

undefined8 rt_initial_stackheap(void)

{
  return CONCAT44(PTR_DAT_00001678,PTR_DAT_00001674);
}



// ===== rt_sprintf @ 0x01680  size=34  callers=[uart_printf]

undefined4 rt_sprintf(undefined4 param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4)

{
  undefined4 uVar1;
  undefined4 local_10;
  undefined4 uStack_c;
  
  local_10 = param_1;
  uStack_c = param_4;
  uVar1 = rt_vfprintf(param_2,DAT_000016a4 + 0x168e,&local_10,param_3);
  rt_sprintf_putc(0,&local_10);
  return uVar1;
}



// ===== rt_strlen_fast @ 0x016a8  size=62  callers=[uart_printf]

int rt_strlen_fast(uint *param_1)

{
  uint *puVar1;
  uint *puVar2;
  int iVar3;
  uint uVar4;
  
  puVar2 = param_1;
  while (((uint)puVar2 & 3) != 0) {
    puVar1 = (uint *)((int)puVar2 + 1);
    uVar4 = *puVar2;
    puVar2 = puVar1;
    if ((char)uVar4 == '\0') {
      return (int)puVar1 - ((int)param_1 + 1);
    }
  }
  do {
    uVar4 = *puVar2;
    puVar2 = puVar2 + 1;
    uVar4 = uVar4 + 0xfefefeff & ~uVar4;
  } while ((uVar4 & 0x80808080) == 0);
  iVar3 = (int)puVar2 - (int)((int)param_1 + 1);
  if ((uVar4 & 0x80) != 0) {
    return iVar3 + -3;
  }
  if ((uVar4 & 0x8080) == 0) {
    if ((uVar4 & 0x808080) != 0) {
      return iVar3 + -1;
    }
  }
  else {
    iVar3 = iVar3 + -2;
  }
  return iVar3;
}



// ===== rt_strcmp_fast @ 0x016e8  size=126  callers=[rt_locale_init_a,rt_locale_init_b]

int rt_strcmp_fast(uint *param_1,uint *param_2)

{
  uint *puVar1;
  uint uVar2;
  uint *puVar3;
  uint uVar4;
  uint uVar5;
  uint uVar6;
  
  while( true ) {
    uVar4 = *param_1;
    uVar5 = *param_2;
    if (uVar4 != uVar5) break;
    if ((uVar4 + 0xfefefeff & ~uVar4 & 0x80808080) != 0) {
      return 0;
    }
    puVar1 = param_1 + 2;
    uVar4 = param_1[1];
    puVar3 = param_2 + 2;
    uVar5 = param_2[1];
    if (uVar4 != uVar5) break;
    if ((uVar4 + 0xfefefeff & ~uVar4 & 0x80808080) != 0) {
      return 0;
    }
    param_1 = param_1 + 3;
    uVar4 = *puVar1;
    param_2 = param_2 + 3;
    uVar5 = *puVar3;
    if (uVar4 != uVar5) break;
    if ((uVar4 + 0xfefefeff & ~uVar4 & 0x80808080) != 0) {
      return 0;
    }
  }
  uVar2 = uVar4 - uVar5;
  uVar2 = LZCOUNT(uVar2 * 0x1000000 | (uVar2 >> 8 & 0xff) << 0x10 | (uVar2 >> 0x10 & 0xff) << 8 |
                  uVar2 >> 0x18) & 0x18;
  uVar6 = 0x1010101 >> (0x20 - uVar2 & 0xff);
  if ((uVar4 - uVar6 & ~uVar4 & uVar6 << 7) == 0) {
    return (uVar4 >> uVar2 & 0xff) - (uVar5 >> uVar2 & 0xff);
  }
  return 0;
}



// ===== rt_printf_pad_left @ 0x0176e  size=42  callers=[rt_fp_naninf,rt_printf_str,rt_printf_wstr,vprintf_core]

void rt_printf_pad_left(uint *param_1)

{
  uint uVar1;
  undefined4 uVar2;
  
  uVar1 = param_1[6];
  uVar2 = 0x30;
  if (-1 < (int)(*param_1 << 0x1b)) {
    uVar2 = 0x20;
  }
  if ((*param_1 & 1) == 0) {
    while (uVar1 = uVar1 - 1, -1 < (int)uVar1) {
      (*(code *)param_1[1])(uVar2,param_1[2]);
      param_1[8] = param_1[8] + 1;
    }
  }
  return;
}



// ===== rt_printf_pad_right @ 0x01798  size=34  callers=[rt_fp_naninf,rt_printf_str,rt_printf_wstr,vprintf_core]

void rt_printf_pad_right(uint *param_1)

{
  uint uVar1;
  
  uVar1 = param_1[6];
  if ((*param_1 & 1) != 0) {
    while (uVar1 = uVar1 - 1, -1 < (int)uVar1) {
      (*(code *)param_1[1])(0x20,param_1[2]);
      param_1[8] = param_1[8] + 1;
    }
  }
  return;
}



// ===== rt_printf_sext @ 0x017ba  size=18  callers=[vprintf_core]

int rt_printf_sext(int param_1,int *param_2)

{
  if (*param_2 << 0x15 < 0) {
    param_1 = (int)(char)param_1;
  }
  else if (*param_2 << 0x17 < 0) {
    return (int)(short)param_1;
  }
  return param_1;
}



// ===== rt_printf_zext @ 0x017cc  size=18  callers=[vprintf_core]

uint rt_printf_zext(uint param_1,int *param_2)

{
  if (*param_2 << 0x15 < 0) {
    param_1 = param_1 & 0xff;
  }
  else if (*param_2 << 0x17 < 0) {
    return param_1 & 0xffff;
  }
  return param_1;
}



// ===== rt_printf_str @ 0x017de  size=82  callers=[vprintf_core]

void rt_printf_str(int *param_1,undefined1 *param_2,uint param_3)

{
  uint uVar1;
  undefined1 *puVar2;
  
  if (param_3 == 1) {
    uVar1 = 1;
  }
  else {
    if (*param_1 << 0x1a < 0) {
      param_3 = param_1[7];
    }
    for (uVar1 = 0; (uVar1 < param_3 && (param_2[uVar1] != '\0')); uVar1 = uVar1 + 1) {
    }
  }
  puVar2 = param_2 + uVar1;
  param_1[6] = param_1[6] - uVar1;
  param_1[8] = param_1[8] + uVar1;
  rt_printf_pad_left(param_1);
  for (; param_2 < puVar2; param_2 = param_2 + 1) {
    (*(code *)param_1[1])(*param_2,param_1[2]);
  }
  rt_printf_pad_right(param_1);
  return;
}



// ===== rt_printf_getc @ 0x018c8  size=10  callers=[]

undefined1 rt_printf_getc(int param_1)

{
  undefined1 *puVar1;
  
  puVar1 = *(undefined1 **)(param_1 + 0x10);
  *(undefined1 **)(param_1 + 0x10) = puVar1 + 1;
  return *puVar1;
}



// ===== rt_vfprintf @ 0x018d2  size=34  callers=[rt_sprintf]

void rt_vfprintf(undefined4 param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4)

{
  undefined1 auStack_44 [4];
  undefined4 local_40;
  undefined4 uStack_3c;
  int local_38;
  undefined4 uStack_34;
  undefined4 local_30;
  
  local_30 = 0;
  local_38 = DAT_000018f4 + 0x18e8;
  local_40 = param_2;
  uStack_3c = param_3;
  uStack_34 = param_1;
  rt_printf_dispatch(auStack_44,param_4);
  return;
}



// ===== rt_sprintf_putc @ 0x018f8  size=10  callers=[rt_sprintf]

void rt_sprintf_putc(undefined1 param_1,undefined4 *param_2)

{
  undefined1 *puVar1;
  
  puVar1 = (undefined1 *)*param_2;
  *puVar1 = param_1;
  *param_2 = puVar1 + 1;
  return;
}



// ===== rt_printf_wstr @ 0x01904  size=178  callers=[vprintf_core]

undefined8 rt_printf_wstr(int *param_1,int param_2,int param_3)

{
  undefined *puVar1;
  int iVar2;
  uint uVar3;
  uint uVar4;
  int iVar5;
  int iVar6;
  undefined4 *puVar7;
  int *local_38;
  int iStack_34;
  undefined4 local_30;
  undefined4 uStack_2c;
  
  puVar1 = PTR_DAT_000019b8;
  puVar7 = (undefined4 *)(PTR_DAT_000019b8 + 0x1916);
  iVar6 = 0;
  local_30 = *puVar7;
  uStack_2c = *(undefined4 *)(PTR_DAT_000019b8 + 0x191a);
  iVar5 = 0;
  local_38 = param_1;
  iStack_34 = param_2;
  do {
    if (((*param_1 << 0x1a < 0) && (param_1[7] <= iVar6)) ||
       ((param_3 <= iVar5 && (*(short *)(param_2 + iVar5 * 2) == 0)))) goto LAB_0000195c;
    iVar2 = rt_wctomb(&local_38,*(undefined2 *)(param_2 + iVar5 * 2),&local_30);
    if (iVar2 != -1) {
      if ((*param_1 << 0x1a < 0) && ((uint)param_1[7] < (uint)(iVar6 + iVar2))) {
LAB_0000195c:
        param_1[6] = param_1[6] - iVar6;
        rt_printf_pad_left(param_1);
        local_30 = *puVar7;
        uStack_2c = *(undefined4 *)(puVar1 + 0x191a);
        for (iVar2 = 0; iVar2 < iVar5; iVar2 = iVar2 + 1) {
          uVar3 = rt_wctomb(&local_38,*(undefined2 *)(param_2 + iVar2 * 2),&local_30);
          if (uVar3 != 0xffffffff) {
            for (uVar4 = 0; uVar4 < uVar3; uVar4 = uVar4 + 1) {
              (*(code *)param_1[1])(*(undefined1 *)((int)&local_38 + uVar4),param_1[2]);
            }
          }
        }
        param_1[8] = param_1[8] + iVar6;
        rt_printf_pad_right(param_1);
        return CONCAT44(iStack_34,local_38);
      }
      iVar6 = iVar6 + iVar2;
    }
    iVar5 = iVar5 + 1;
  } while( true );
}



// ===== rt_printf_dispatch @ 0x01b80  size=410  callers=[rt_vfprintf]

uint rt_printf_dispatch(uint *param_1,uint *param_2)

{
  undefined *puVar1;
  uint uVar2;
  uint uVar3;
  uint uVar4;
  uint uVar5;
  code *pcVar6;
  int iVar7;
  uint *puVar8;
  
  param_1[8] = 0;
  while (uVar2 = (*(code *)param_1[3])(param_1), puVar1 = PTR_DAT_00001d1c, uVar2 != 0) {
    if (uVar2 == 0x25) {
      uVar5 = 0;
      while (((uVar2 = (*(code *)param_1[3])(param_1), 0x1f < (int)uVar2 && (uVar2 < 0x31)) &&
             ((byte)puVar1[uVar2 + 0x1b90] != 0))) {
        uVar5 = uVar5 | (byte)puVar1[uVar2 + 0x1b90];
      }
      if ((int)(uVar5 << 0x1e) < 0) {
        uVar5 = uVar5 & 0xfffffffb;
      }
      param_1[7] = 0;
      iVar7 = 0;
      param_1[6] = 0;
      do {
        if (uVar2 == 0x2a) {
          puVar8 = param_2 + 1;
          param_1[iVar7 + 6] = *param_2;
          uVar2 = (*(code *)param_1[3])(param_1);
          param_2 = puVar8;
          if (iVar7 == 1) {
            if ((int)param_1[7] < 0) {
              uVar5 = uVar5 & 0xffffffdf;
            }
            break;
          }
        }
        else {
          if (uVar2 - 0x30 < 10) {
            param_1[iVar7 + 6] = uVar2 - 0x30;
            while (uVar2 = (*(code *)param_1[3])(param_1), uVar2 - 0x30 < 10) {
              param_1[iVar7 + 6] = (uVar2 + param_1[iVar7 + 6] * 10) - 0x30;
            }
          }
          if (iVar7 == 1) break;
        }
        if (uVar2 != 0x2e) break;
        uVar2 = (*(code *)param_1[3])(param_1);
        iVar7 = iVar7 + 1;
        uVar5 = uVar5 | 0x20;
      } while (iVar7 < 2);
      if ((int)param_1[6] < 0) {
        uVar5 = uVar5 | 1;
        param_1[6] = -param_1[6];
      }
      if ((uVar5 & 1) != 0) {
        uVar5 = uVar5 & 0xffffffef;
      }
      if ((uVar2 == 0x6c) || (uVar2 == 0x68)) {
        uVar3 = (*(code *)param_1[3])(param_1);
        if (uVar3 == uVar2) {
          uVar3 = 0x80;
          if (uVar2 != 0x6c) {
            uVar3 = 0x400;
          }
          goto LAB_00001c92;
        }
        uVar4 = 0x40;
        if (uVar2 != 0x6c) {
          uVar4 = 0x100;
        }
        uVar5 = uVar5 | uVar4;
        uVar2 = uVar3;
      }
      else if (((uVar2 == 0x4c) || (uVar2 == 0x6a)) || ((uVar2 == 0x74 || (uVar2 == 0x7a)))) {
        uVar3 = 0;
        if ((uVar2 != 0x4c) && (uVar3 = 0x80, uVar2 != 0x6a)) {
          uVar3 = 0;
        }
LAB_00001c92:
        uVar5 = uVar5 | uVar3;
        uVar2 = (*(code *)param_1[3])(param_1);
      }
      if (uVar2 == 0) break;
      if (uVar2 - 0x41 < 0x1a) {
        uVar2 = uVar2 + 0x20;
        uVar5 = uVar5 | 0x800;
      }
      *param_1 = uVar5;
      iVar7 = vprintf_core(param_1,uVar2,param_2);
      if (iVar7 == 0) {
        pcVar6 = (code *)param_1[1];
        uVar5 = param_1[2];
        goto LAB_00001d0a;
      }
      if (iVar7 == 1) {
        param_2 = param_2 + 1;
      }
      else {
        param_2 = (uint *)(((int)param_2 + 7U & 0xfffffff8) + 8);
      }
    }
    else {
      pcVar6 = (code *)param_1[1];
      uVar5 = param_1[2];
LAB_00001d0a:
      (*pcVar6)(uVar2,uVar5);
      param_1[8] = param_1[8] + 1;
    }
  }
  return param_1[8];
}



// ===== rt_udiv64_by10 @ 0x01d20  size=138  callers=[rt_fp_format,vprintf_core]

undefined8 rt_udiv64_by10(uint param_1,uint param_2)

{
  uint uVar1;
  uint uVar2;
  uint uVar3;
  uint uVar4;
  
  uVar3 = param_1 >> 2 | param_2 << 0x1e;
  uVar1 = param_1 - uVar3;
  uVar2 = (param_2 - (param_2 >> 2)) - (uint)(param_1 < uVar3);
  uVar4 = uVar1 >> 4 | uVar2 * 0x10000000;
  uVar3 = uVar1 + uVar4;
  uVar2 = uVar2 + (uVar2 >> 4) + (uint)CARRY4(uVar1,uVar4);
  uVar4 = uVar3 >> 8 | uVar2 * 0x1000000;
  uVar1 = uVar3 + uVar4;
  uVar2 = uVar2 + (uVar2 >> 8) + (uint)CARRY4(uVar3,uVar4);
  uVar4 = uVar1 >> 0x10 | uVar2 * 0x10000;
  uVar3 = uVar1 + uVar4;
  uVar2 = uVar2 + (uVar2 >> 0x10) + (uint)CARRY4(uVar1,uVar4);
  uVar4 = uVar2 + CARRY4(uVar3,uVar2);
  uVar1 = uVar3 + uVar2 >> 3 | uVar4 * 0x20000000;
  uVar3 = uVar4 >> 3;
  if ((int)(((param_2 - (param_1 < 10)) -
            (((uVar3 << 2 | (uVar4 & 7) >> 1) + uVar3 + CARRY4(uVar1,uVar1 * 4)) * 2 +
            (uint)CARRY4(uVar1 * 5,uVar1 * 5))) - (uint)(param_1 - 10 < uVar1 * 10)) < 0) {
    return CONCAT44(uVar3,uVar1);
  }
  return CONCAT44(uVar3 + (0xfffffffe < uVar1),uVar1 + 1);
}



// ===== rt_fp_format @ 0x01e5a  size=486  callers=[vprintf_core]

/* WARNING: Removing unreachable block (ram,0x00001ea2) */

void rt_fp_format(uint *param_1,char *param_2,int *param_3,uint param_4,uint param_5)

{
  char cVar1;
  bool bVar2;
  int iVar3;
  int iVar4;
  char extraout_r2;
  char extraout_r2_00;
  undefined4 extraout_r2_01;
  undefined4 extraout_r2_02;
  uint uVar5;
  undefined4 uVar6;
  undefined4 uVar7;
  uint uVar8;
  undefined8 uVar9;
  longlong lVar10;
  undefined8 local_68;
  int local_5c [3];
  uint local_50;
  uint local_4c;
  int local_48;
  uint local_44;
  int local_40;
  undefined4 local_3c;
  uint *local_34;
  char *pcStack_30;
  int *piStack_2c;
  uint uStack_28;
  
  local_48 = *param_3;
  local_44 = param_3[1];
  uVar5 = (local_44 & 0x7fffffff) >> 0x14;
  if (uVar5 == 0) {
    uVar5 = 0xffffffff;
  }
  if (local_48 == 0 && (local_44 & 0x7fffffff) == 0) {
    if (param_5 == 1) {
      uVar5 = ~param_4;
      param_4 = 0;
    }
    else {
      for (iVar3 = 0; iVar3 < (int)param_4; iVar3 = iVar3 + 1) {
        param_2[iVar3] = '0';
      }
      uVar5 = 0;
    }
    param_2[param_4] = '\0';
    param_1[1] = param_4;
    param_1[2] = param_5;
    *param_1 = uVar5;
    return;
  }
  local_3c = 0;
  uVar5 = (int)((uVar5 - 0x3ff) * 0x4d10) >> 0x10;
  local_34 = param_1;
  pcStack_30 = param_2;
  piStack_2c = param_3;
  uStack_28 = param_4;
LAB_00001ef2:
  do {
    if (param_5 == 0) {
      iVar3 = (uVar5 - param_4) + 1;
    }
    else {
      iVar3 = -param_4;
    }
    uVar6 = local_3c;
    if (iVar3 < 1) {
      uVar6 = 0;
    }
    iVar4 = iVar3;
    if (iVar3 < 0) {
      iVar4 = -iVar3;
    }
    rt_fp_scale_pow10(local_5c,iVar4,uVar6);
    uVar9 = rt_fp_d2ext(local_44,local_48);
    local_68._4_4_ = (undefined4)((ulonglong)uVar9 >> 0x20);
    local_68._0_4_ = (int)uVar9 + -0x201f;
    if (iVar3 < 1) {
      local_5c[0] = local_5c[0] + -0x201f;
      local_68 = rt_internal_2a30(&local_68,local_5c,0);
      uVar6 = extraout_r2_02;
    }
    else {
      local_5c[0] = local_5c[0] + 0x201f;
      local_68 = rt_internal_2a08(&local_68,local_5c,0);
      uVar6 = extraout_r2_01;
    }
    uVar7 = (undefined4)(local_68 >> 0x20);
    if ((local_68 & 0xffff) != 0) {
      uVar6 = 0xffffffff;
      uVar7 = 0x7fffffff;
    }
    lVar10 = CONCAT44(uVar7,uVar6);
    if (param_5 != 0) {
      local_40 = 0;
      uVar8 = 0;
      while( true ) {
        if ((lVar10 == 0) || (0x10 < (int)uVar8)) break;
        lVar10 = rt_udiv64_by10((int)lVar10,(int)((ulonglong)lVar10 >> 0x20));
        param_2[uVar8] = extraout_r2_00 + '0';
        uVar8 = uVar8 + 1;
      }
      if (lVar10 != 0) {
        if (local_40 != 0) goto LAB_0000202a;
        param_4 = 0x11;
        param_5 = 0;
        goto LAB_00001ef2;
      }
      uVar5 = uVar8;
      for (iVar3 = 0; uVar5 = uVar5 - 1, iVar3 < (int)uVar5; iVar3 = iVar3 + 1) {
        cVar1 = param_2[iVar3];
        param_2[iVar3] = param_2[uVar5];
        param_2[uVar5] = cVar1;
      }
      local_50 = (uVar8 - param_4) - 1;
      local_4c = uVar8;
LAB_0000202a:
      param_2[local_4c] = '\0';
      local_34[2] = param_5;
      local_34[1] = local_4c;
      *local_34 = local_50;
      return;
    }
    uVar8 = param_4;
    while( true ) {
      uVar8 = uVar8 - 1;
      if ((int)uVar8 < 0) break;
      lVar10 = rt_udiv64_by10((int)lVar10,(int)((ulonglong)lVar10 >> 0x20));
      param_2[uVar8] = extraout_r2 + '0';
    }
    bVar2 = true;
    if (lVar10 == 0) {
      if (*param_2 == '0') {
        uVar5 = uVar5 - 1;
        goto LAB_00001fb4;
      }
    }
    else {
      uVar5 = uVar5 + 1;
LAB_00001fb4:
      bVar2 = false;
    }
    local_50 = uVar5;
    local_4c = param_4;
    if (bVar2) goto LAB_0000202a;
  } while( true );
}



// ===== rt_wctomb @ 0x022f8  size=64  callers=[rt_printf_wstr]

undefined4 rt_wctomb(undefined1 *param_1,uint param_2,undefined4 param_3)

{
  int *piVar1;
  int iVar2;
  undefined4 uVar3;
  
  piVar1 = (int *)rt_locale_ctype();
  iVar2 = *piVar1;
  if (*(char *)(iVar2 + 0x101) == '\x01') {
                    /* WARNING: Could not recover jumptable at 0x00002322. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    uVar3 = (*(code *)(iVar2 + *(int *)(iVar2 + 0x107) + 0x107))(param_1,param_2,param_3);
    return uVar3;
  }
  if ((param_2 < 0x100) && (*(char *)(iVar2 + param_2) != '\0')) {
    *param_1 = (char)param_2;
    return 1;
  }
  return 0xffffffff;
}



// ===== rt_udiv_by10 @ 0x02338  size=16  callers=[vprintf_core]

undefined8 rt_udiv_by10(uint param_1)

{
  return CONCAT44(param_1 % 10,param_1 / 10);
}



// ===== rt_heap_init @ 0x02348  size=74  callers=[rt_entry]

void rt_heap_init(void)

{
  uint uVar1;
  undefined4 *puVar2;
  undefined4 unaff_lr;
  uint *puVar3;
  
  uVar1 = rt_user_libspace();
  *(undefined4 *)((uVar1 & 0xfffffff8) + 0x5c) = unaff_lr;
  puVar3 = (uint *)((uVar1 & 0xfffffff8) + 0x58);
  *puVar3 = uVar1;
  rt_initial_stackheap();
  puVar2 = (undefined4 *)*puVar3;
  *puVar2 = 0;
  puVar2[1] = 0;
  puVar2[2] = 0;
  puVar2[3] = 0;
  puVar2[4] = 0;
  puVar2[5] = 0;
  puVar2[6] = 0;
  puVar2[7] = 0;
  puVar2[8] = 0;
  puVar2[9] = 0;
  puVar2[10] = 0;
  puVar2[0xb] = 0;
  puVar2[0xc] = 0;
  puVar2[0xd] = 0;
  puVar2[0xe] = 0;
  puVar2[0xf] = 0;
  return;
}



// ===== rt_locale_ctype @ 0x02394  size=10  callers=[rt_wctomb]

int rt_locale_ctype(void)

{
  int iVar1;
  
  iVar1 = rt_libspace();
  return iVar1 + 4;
}



// ===== rt_libspace @ 0x023a4  size=4  callers=[rt_lib_init,rt_locale_ctype,vprintf_core]

undefined * rt_libspace(void)

{
  return PTR_DAT_000023ac;
}



// ===== rt_fp_naninf @ 0x023b0  size=108  callers=[vprintf_core]

void rt_fp_naninf(uint *param_1,undefined4 param_2,int param_3,int param_4)

{
  uint uVar1;
  undefined1 *puVar2;
  int iVar3;
  bool bVar4;
  
  iVar3 = 3;
  uVar1 = *param_1 & 0x800;
  if (param_3 < 7) {
    puVar2 = (undefined1 *)0x2424;
    if (uVar1 == 0) {
      puVar2 = (undefined1 *)0x2428;
    }
  }
  else {
    puVar2 = (undefined1 *)0x241c;
    if (uVar1 == 0) {
      puVar2 = &DAT_00002420;
    }
  }
  *param_1 = *param_1 & 0xffffffef;
  uVar1 = param_1[6];
  param_1[6] = uVar1 - 3;
  if (param_4 != 0) {
    param_1[6] = uVar1 - 4;
  }
  rt_printf_pad_left(param_1);
  if (param_4 == 0) {
    uVar1 = param_1[8];
  }
  else {
    (*(code *)param_1[1])(param_4,param_1[2]);
    uVar1 = param_1[8] + 1;
    param_1[8] = uVar1;
  }
  param_1[8] = uVar1 + 3;
  while (bVar4 = iVar3 != 0, iVar3 = iVar3 + -1, bVar4) {
    (*(code *)param_1[1])(*puVar2,param_1[2]);
    puVar2 = puVar2 + 1;
  }
  rt_printf_pad_right(param_1);
  return;
}



// ===== rt_fp_scale_pow10 @ 0x0242c  size=202  callers=[rt_fp_format]

/* WARNING: Type propagation algorithm not settling */

void rt_fp_scale_pow10(undefined8 *param_1,int param_2,int param_3)

{
  undefined *puVar1;
  undefined *puVar2;
  undefined4 *puVar3;
  undefined4 extraout_r2;
  undefined4 extraout_r2_00;
  undefined4 extraout_r2_01;
  undefined4 extraout_r2_02;
  undefined4 uVar4;
  undefined8 *puVar5;
  uint uVar6;
  uint uVar7;
  int iVar8;
  bool bVar9;
  undefined1 auVar10 [8];
  undefined8 uVar11;
  undefined4 local_44;
  undefined4 uStack_40;
  int local_3c;
  undefined8 local_38;
  undefined4 uStack_30;
  undefined1 local_2c [8];
  undefined4 uStack_24;
  
  puVar1 = PTR_DAT_000024f8;
  auVar10 = *(undefined1 (*) [8])(PTR_DAT_000024f8 + 0x243c);
  uStack_24 = *(undefined4 *)(PTR_DAT_000024f8 + 0x2444);
  puVar5 = *(undefined8 **)(PTR_DAT_000024f8 + 0x2448);
  local_38._4_4_ = *(undefined4 *)(PTR_DAT_000024f8 + 0x244c);
  uStack_30 = *(undefined4 *)(PTR_DAT_000024f8 + 0x2450);
  uVar7 = (param_2 + 0x1b9b) / 0x37 - 0x80;
  uVar6 = (param_2 + 0x1b9b) % 0x37 - 0x1b;
  bVar9 = -1 < (int)uVar6;
  if (!bVar9) {
    uVar6 = -uVar6;
  }
  iVar8 = 0;
  local_38._0_4_ = puVar5;
  for (; puVar2 = PTR_DAT_000024f8, uVar11 = CONCAT44(local_38._4_4_,(undefined8 *)local_38),
      uVar6 != 0; uVar6 = (int)uVar6 >> 1) {
    if ((uVar6 & 1) != 0) {
      local_2c = auVar10;
      auVar10 = (undefined1  [8])
                rt_internal_2a30(local_2c,puVar1 + iVar8 * 0xc + 0x23c0,param_3,puVar5);
      puVar5 = (undefined8 *)((int)local_2c + 0xc);
      uStack_24 = extraout_r2;
    }
    iVar8 = iVar8 + 1;
  }
  iVar8 = 0;
  for (; local_2c = auVar10, local_38 = uVar11, uVar7 != 0; uVar7 = (int)uVar7 >> 1) {
    if ((uVar7 & 1) != 0) {
      puVar3 = (undefined4 *)(puVar2 + iVar8 * 0x10 + 0x23fc);
      local_44 = *puVar3;
      uStack_40 = puVar3[1];
      local_3c = puVar3[2];
      if (puVar3[3] + param_3 == 0) {
        local_3c = local_3c + param_3;
      }
      uVar11 = rt_internal_2a30(&local_38,&local_44,param_3);
      puVar5 = (undefined8 *)local_2c;
      uStack_30 = extraout_r2_00;
      auVar10 = local_2c;
    }
    iVar8 = iVar8 + 1;
  }
  if (bVar9) {
    uVar11 = rt_internal_2a30(&local_38,local_2c,param_3,puVar5);
    uVar4 = extraout_r2_02;
  }
  else {
    uVar11 = rt_internal_2a08();
    uVar4 = extraout_r2_01;
  }
  *param_1 = uVar11;
  *(undefined4 *)(param_1 + 1) = uVar4;
  return;
}



// ===== rt_exit_wrapper @ 0x024fc  size=12  callers=[rt_entry]

undefined * rt_exit_wrapper(undefined4 param_1)

{
  rt_exit(param_1);
  return PTR_DAT_0000250c;
}



// ===== rt_user_libspace @ 0x02508  size=4  callers=[rt_heap_init]

undefined * rt_user_libspace(void)

{
  return PTR_DAT_0000250c;
}



// ===== rt_sys_exit_semihost @ 0x02510  size=10  callers=[rt_exit]

undefined8 rt_sys_exit_semihost(void)

{
  software_bkpt(0xab);
  return CONCAT44(DAT_00002520,0x18);
}



// ===== rt_fp_d2ext @ 0x02526  size=228  callers=[rt_fp_format]

undefined8 rt_fp_d2ext(uint param_1,uint param_2)

{
  uint uVar1;
  uint uVar2;
  uint uVar3;
  uint uVar4;
  int iVar5;
  
  iVar5 = param_1 << 1;
  uVar4 = param_2 << 0xb;
  uVar2 = param_1 << 0xb | param_2 >> 0x15;
  uVar1 = (param_1 & 0x7fffffff) >> 0x13;
  if (iVar5 != 0 || param_2 != 0) {
    uVar1 = uVar1 + 0x7800;
  }
  uVar1 = (uint)((param_1 & 0x80000000) != 0) << 0x1f | uVar1 >> 1;
  if (iVar5 != 0 || param_2 != 0) {
    uVar2 = uVar2 | 0x80000000;
  }
  if (iVar5 >> 0x15 != 0) {
    if (iVar5 >> 0x15 == -1) {
      uVar1 = uVar1 | 0x40000000;
    }
    return CONCAT44(uVar2,uVar1);
  }
  if ((uVar2 & 0x80000000) == 0) {
    return CONCAT44(uVar2,uVar1);
  }
  uVar3 = uVar2 & 0x7fffffff;
  if (uVar3 != 0) {
    if (uVar3 >> 0x10 == 0) {
      uVar3 = uVar2 << 0x10;
      iVar5 = 0x10;
    }
    else {
      iVar5 = 0;
    }
    if (uVar3 >> 0x18 == 0) {
      uVar3 = uVar3 << 8;
      iVar5 = iVar5 + 8;
    }
    if (uVar3 >> 0x1c == 0) {
      uVar3 = uVar3 << 4;
      iVar5 = iVar5 + 4;
    }
    if (uVar3 >> 0x1e == 0) {
      uVar3 = uVar3 << 2;
      iVar5 = iVar5 + 2;
    }
    if (-1 < (int)uVar3) {
      uVar3 = uVar3 << 1;
      iVar5 = iVar5 + 1;
    }
    return CONCAT44(uVar3 | uVar4 >> (0x20U - iVar5 & 0xff),(uVar1 - iVar5) + 1);
  }
  if ((param_2 & 0x1fffff) >> 5 == 0) {
    uVar4 = param_2 << 0x1b;
    iVar5 = 0x10;
  }
  else {
    iVar5 = 0;
  }
  if (uVar4 >> 0x18 == 0) {
    uVar4 = uVar4 << 8;
    iVar5 = iVar5 + 8;
  }
  if (uVar4 >> 0x1c == 0) {
    uVar4 = uVar4 << 4;
    iVar5 = iVar5 + 4;
  }
  if (uVar4 >> 0x1e == 0) {
    uVar4 = uVar4 << 2;
    iVar5 = iVar5 + 2;
  }
  if (-1 < (int)uVar4) {
    uVar4 = uVar4 << 1;
    iVar5 = iVar5 + 1;
  }
  return CONCAT44(uVar4,(uVar1 - 0x1f) - iVar5);
}



// ===== rt_fp_digits_a @ 0x0260a  size=696  callers=[rt_internal_2a08]

ulonglong rt_fp_digits_a(uint param_1,uint param_2,uint param_3,uint param_4)

{
  bool bVar1;
  uint uVar2;
  uint uVar3;
  uint uVar4;
  uint uVar5;
  uint uVar6;
  uint uVar7;
  uint uVar8;
  uint unaff_r4;
  uint unaff_r5;
  uint uVar9;
  uint uVar10;
  int iVar11;
  uint uVar12;
  uint uVar13;
  uint uVar14;
  uint uVar15;
  uint uVar16;
  uint uVar17;
  uint uVar18;
  uint uVar19;
  uint uVar20;
  uint uVar21;
  uint uVar22;
  bool bVar23;
  bool bVar24;
  bool bVar25;
  bool bVar26;
  bool bVar27;
  
  param_1 = param_1 ^ param_4;
  uVar2 = param_1 & 0x80000000;
  uVar17 = unaff_r5 >> 0x10;
  uVar8 = unaff_r4 >> 0x10;
  uVar22 = unaff_r5 & ~(uVar17 << 0x10);
  uVar16 = unaff_r4 & ~(uVar8 << 0x10);
  uVar10 = (uint)*(byte *)((unaff_r4 >> 0x18) + 0x2844);
  uVar3 = (uint)((param_2 & 1) != 0) << 0x1f | param_3 >> 1;
  iVar11 = ((0x800000 - (uVar8 * uVar10 + uVar10)) * uVar10 >> 0x13) + 2;
  uVar18 = 0x20000000 - ((unaff_r4 >> 0xd) * iVar11 + iVar11);
  uVar10 = uVar18 >> 0x10;
  uVar10 = uVar10 * iVar11 + ((uVar18 & ~(uVar10 << 0x10)) * iVar11 >> 0x10) >> 6;
  if ((param_3 & 1) == 0) {
    uVar2 = 0;
  }
  if ((param_3 & 1) != 0) {
    uVar2 = 0x80000000;
  }
  uVar19 = uVar10 * (param_2 >> 0x10) >> 0x10;
  uVar4 = uVar3 - uVar19 * uVar17;
  uVar18 = uVar19 * uVar22;
  bVar23 = uVar18 * 0x10000 <= uVar2;
  uVar2 = uVar2 + uVar18 * -0x10000;
  uVar18 = uVar18 >> 0x10;
  bVar1 = uVar4 - uVar18 < (uint)bVar23;
  bVar24 = uVar18 < uVar4 || bVar1;
  uVar5 = (uVar4 - uVar18) - (uint)!bVar23;
  uVar12 = uVar19 * uVar16;
  if (uVar18 < uVar4 || bVar1) {
    bVar24 = uVar12 * 0x10000 <= uVar5;
  }
  uVar5 = uVar5 + uVar12 * -0x10000;
  uVar18 = ((((param_2 >> 1) - uVar8 * uVar19) - (uint)(uVar3 < uVar19 * uVar17)) - (uVar12 >> 0x10)
           ) - (uint)!bVar24;
  uVar20 = uVar10 * (uVar18 >> 2) >> 0x10;
  uVar3 = uVar20 * uVar17;
  bVar23 = uVar3 * 0x80000 <= uVar2;
  uVar2 = uVar2 + uVar3 * -0x80000;
  uVar3 = uVar3 >> 0xd;
  bVar1 = uVar5 - uVar3 < (uint)bVar23;
  bVar24 = uVar3 < uVar5 || bVar1;
  uVar4 = (uVar5 - uVar3) - (uint)!bVar23;
  uVar12 = uVar8 * uVar20;
  if (uVar3 < uVar5 || bVar1) {
    bVar24 = uVar12 * 0x80000 <= uVar4;
  }
  uVar4 = uVar4 + uVar12 * -0x80000;
  uVar5 = uVar20 * uVar22;
  bVar25 = uVar5 * 8 <= uVar2;
  uVar3 = uVar5 >> 0x1d;
  bVar1 = uVar4 - uVar3 < (uint)bVar25;
  bVar23 = uVar3 < uVar4 || bVar1;
  uVar6 = (uVar4 - uVar3) - (uint)!bVar25;
  uVar13 = uVar20 * uVar16;
  if (uVar3 < uVar4 || bVar1) {
    bVar23 = uVar13 * 8 <= uVar6;
  }
  uVar6 = uVar6 + uVar13 * -8;
  uVar3 = ((((uVar18 - (uVar12 >> 0xd)) - (uint)!bVar24) - (uVar13 >> 0x1d)) - (uint)!bVar23) *
          0x4000000 | uVar6 >> 6;
  uVar13 = uVar10 * (uVar3 >> 0xf);
  uVar18 = uVar6 * 0x4000000 | uVar2 + uVar5 * -8 >> 6;
  uVar5 = uVar5 * -0x20000000;
  uVar21 = uVar13 >> 0x10;
  uVar4 = uVar18 - uVar21 * uVar17;
  uVar2 = uVar21 * uVar22;
  bVar23 = uVar2 * 0x10000 <= uVar5;
  uVar5 = uVar5 + uVar2 * -0x10000;
  uVar2 = uVar2 >> 0x10;
  bVar1 = uVar4 - uVar2 < (uint)bVar23;
  bVar24 = uVar2 < uVar4 || bVar1;
  uVar12 = (uVar4 - uVar2) - (uint)!bVar23;
  uVar6 = uVar21 * uVar16;
  if (uVar2 < uVar4 || bVar1) {
    bVar24 = uVar6 * 0x10000 <= uVar12;
  }
  uVar12 = uVar12 + uVar6 * -0x10000;
  uVar3 = (((uVar3 - uVar8 * uVar21) - (uint)(uVar18 < uVar21 * uVar17)) - (uVar6 >> 0x10)) -
          (uint)!bVar24;
  uVar6 = uVar10 * (uVar3 >> 2) >> 0x10;
  uVar2 = uVar6 * uVar17;
  bVar23 = uVar2 * 0x80000 <= uVar5;
  uVar5 = uVar5 + uVar2 * -0x80000;
  uVar2 = uVar2 >> 0xd;
  bVar1 = uVar12 - uVar2 < (uint)bVar23;
  bVar24 = uVar2 < uVar12 || bVar1;
  uVar18 = (uVar12 - uVar2) - (uint)!bVar23;
  uVar4 = uVar8 * uVar6;
  if (uVar2 < uVar12 || bVar1) {
    bVar24 = uVar4 * 0x80000 <= uVar18;
  }
  uVar18 = uVar18 + uVar4 * -0x80000;
  uVar12 = uVar6 * uVar22;
  bVar25 = uVar12 * 8 <= uVar5;
  uVar2 = uVar12 >> 0x1d;
  bVar1 = uVar18 - uVar2 < (uint)bVar25;
  bVar23 = uVar2 < uVar18 || bVar1;
  uVar7 = (uVar18 - uVar2) - (uint)!bVar25;
  uVar14 = uVar6 * uVar16;
  if (uVar2 < uVar18 || bVar1) {
    bVar23 = uVar14 * 8 <= uVar7;
  }
  uVar7 = uVar7 + uVar14 * -8;
  uVar9 = uVar21 * 0x400000 + uVar6 * 0x200;
  uVar18 = ((((uVar3 - (uVar4 >> 0xd)) - (uint)!bVar24) - (uVar14 >> 0x1d)) - (uint)!bVar23) *
           0x4000000 | uVar7 >> 6;
  uVar4 = uVar7 * 0x4000000 | uVar5 + uVar12 * -8 >> 6;
  uVar10 = uVar10 * (uVar18 >> 0xf);
  uVar12 = uVar12 * -0x20000000;
  uVar14 = uVar10 >> 0x10;
  uVar5 = uVar4 - uVar14 * uVar17;
  uVar3 = uVar14 * uVar22;
  bVar23 = uVar3 * 0x10000 <= uVar12;
  uVar2 = uVar3 >> 0x10;
  bVar1 = uVar5 - uVar2 < (uint)bVar23;
  bVar24 = uVar2 < uVar5 || bVar1;
  uVar7 = (uVar5 - uVar2) - (uint)!bVar23;
  uVar15 = uVar14 * uVar16;
  if (uVar2 < uVar5 || bVar1) {
    bVar24 = uVar15 * 0x10000 <= uVar7;
  }
  uVar7 = uVar7 + uVar15 * -0x10000;
  uVar10 = uVar10 >> 0x14;
  uVar5 = uVar9 + uVar10;
  uVar4 = ((((uVar18 - uVar8 * uVar14) - (uint)(uVar4 < uVar14 * uVar17)) - (uVar15 >> 0x10)) -
          (uint)!bVar24) * 0x4000 | uVar7 >> 0x12;
  uVar2 = uVar7 * 0x4000 | uVar12 + uVar3 * -0x10000 >> 0x12;
  uVar18 = uVar3 * -0x40000000;
  uVar14 = uVar14 << 0x1c;
  uVar16 = uVar16 | uVar8 << 0x10;
  uVar22 = uVar22 | uVar17 << 0x10;
  bVar1 = uVar4 - uVar16 < (uint)(uVar22 <= uVar2);
  uVar8 = uVar4;
  if (uVar16 < uVar4 || bVar1) {
    uVar8 = (uVar4 - uVar16) - (uint)(uVar22 > uVar2);
    uVar2 = uVar2 - uVar22;
  }
  uVar3 = uVar3 * -0x80000000;
  bVar23 = CARRY4(uVar2,uVar2) || CARRY4(uVar2 * 2,(uint)CARRY4(uVar18,uVar18));
  uVar2 = uVar2 * 2 + (uint)CARRY4(uVar18,uVar18);
  bVar24 = CARRY4(uVar8 * 2,(uint)bVar23);
  bVar25 = CARRY4(uVar8,uVar8) || bVar24;
  uVar17 = uVar8 * 2 + (uint)bVar23;
  bVar23 = bVar25 < (uVar16 < uVar17 || uVar17 - uVar16 < (uint)(uVar22 <= uVar2));
  if ((CARRY4(uVar8,uVar8) || bVar24) || bVar23) {
    uVar17 = (uVar17 - uVar16) - (uint)(uVar22 > uVar2);
    uVar2 = uVar2 - uVar22;
  }
  bVar26 = CARRY4(uVar2,uVar2) || CARRY4(uVar2 * 2,(uint)CARRY4(uVar3,uVar3));
  uVar2 = uVar2 * 2 + (uint)CARRY4(uVar3,uVar3);
  bVar24 = CARRY4(uVar17 * 2,(uint)bVar26);
  bVar27 = CARRY4(uVar17,uVar17) || bVar24;
  uVar3 = uVar17 * 2 + (uint)bVar26;
  bVar26 = bVar27 < (uVar16 < uVar3 || uVar3 - uVar16 < (uint)(uVar22 <= uVar2));
  if ((CARRY4(uVar17,uVar17) || bVar24) || bVar26) {
    uVar3 = (uVar3 - uVar16) - (uint)(uVar22 > uVar2);
    uVar2 = uVar2 - uVar22;
  }
  if (uVar3 != 0 || uVar2 != 0) {
    uVar14 = uVar14 | 1;
  }
  uVar2 = (((uint)(uVar16 < uVar4 || bVar1) * 2 + (uint)(bVar25 || bVar23)) * 2 +
          (uint)(bVar27 || bVar26)) * 0x10000000;
  uVar3 = uVar5 + CARRY4(uVar14,uVar2);
  iVar11 = uVar19 * 0x10000 + uVar20 * 8 + (uVar13 >> 0x1a) +
           (uint)CARRY4(uVar21 * 0x400000,uVar6 * 0x200) + (uint)CARRY4(uVar9,uVar10) +
           (uint)CARRY4(uVar5,(uint)CARRY4(uVar14,uVar2));
  if (iVar11 < 0) {
    return CONCAT44(iVar11,param_1) & 0xffffffff80000000;
  }
  return CONCAT44(iVar11 * 2 +
                  (uint)(CARRY4(uVar3,uVar3) ||
                        CARRY4(uVar3 * 2,(uint)CARRY4(uVar14 + uVar2,uVar14 + uVar2))),param_1) &
         0xffffffff80000000;
}



// ===== rt_bignum_mul @ 0x02942  size=198  callers=[rt_internal_2a08,rt_internal_2a30]

undefined8 rt_bignum_mul(uint param_1,uint param_2,uint param_3,uint param_4)

{
  uint uVar1;
  uint uVar2;
  uint unaff_r6;
  int unaff_r11;
  bool bVar3;
  
  if ((int)param_4 < 0) {
    unaff_r6 = (unaff_r6 | unaff_r6 << 0x10) >> 0x10;
    if ((int)param_4 < -0x3f) {
      unaff_r6 = (unaff_r6 | param_3 | (unaff_r6 | param_3) << 0x10) >> 0x10 | param_2;
      if ((int)param_4 < -0x40) {
        unaff_r6 = (unaff_r6 | unaff_r6 << 0x10) >> 0x10;
      }
      param_4 = 0;
      param_3 = 0;
      param_2 = 0;
    }
    else {
      uVar2 = param_4;
      if ((int)param_4 < -0x1f) {
        unaff_r6 = unaff_r6 | param_3;
        uVar2 = param_4 + 0x20;
        param_2 = 0;
        param_3 = param_2;
      }
      uVar1 = -uVar2;
      param_4 = 0;
      if (uVar1 != 0) {
        unaff_r6 = (unaff_r6 | unaff_r6 << 0x10) >> 0x10 | param_3 << (uVar2 + 0x20 & 0xff);
        uVar2 = param_2 << (uVar2 + 0x20 & 0xff);
        param_2 = param_2 >> (uVar1 & 0xff);
        param_4 = 0;
        param_3 = param_3 >> (uVar1 & 0xff) | uVar2;
      }
    }
  }
  if (((unaff_r6 & 0x7fffffff) != 0) || ((unaff_r6 & 0x80000000) != 0)) {
    bVar3 = unaff_r11 != -1 && 0xfffffffe < param_3;
    if (unaff_r11 != -1 && 0xfffffffe < param_3) {
      bVar3 = 0xfffffffe < param_2;
      param_2 = param_2 + 1;
    }
    if (bVar3 != false) {
      param_2 = 0x80000000;
    }
    param_4 = param_4 + bVar3;
  }
  return CONCAT44(param_2,param_4 | param_1 & 0x80000000);
}



// ===== rt_internal_2a08 @ 0x02a08  size=40  callers=[rt_fp_format,rt_fp_scale_pow10]

void rt_internal_2a08(int *param_1,int *param_2)

{
  if ((param_1[1] & ~(*param_1 << 1)) < 0 && (param_2[1] & ~(*param_2 << 1)) < 0) {
    rt_fp_digits_a(*param_1,param_1[1],param_1[2]);
    rt_bignum_mul();
  }
  return;
}



// ===== rt_internal_2a30 @ 0x02a30  size=40  callers=[rt_fp_format,rt_fp_scale_pow10]

void rt_internal_2a30(uint *param_1,uint *param_2)

{
  if ((*param_1 & 0x40000000) == 0 && (*param_2 & 0x40000000) == 0) {
    rt_fp_digits_b(*param_1,param_1[1],param_1[2]);
    rt_bignum_mul();
  }
  return;
}



// ===== rt_fp_digits_b @ 0x02a58  size=580  callers=[rt_internal_2a30]

ulonglong rt_fp_digits_b(uint param_1,uint param_2,uint param_3,uint param_4)

{
  uint uVar1;
  uint uVar2;
  uint uVar3;
  uint unaff_r4;
  uint unaff_r5;
  uint uVar4;
  uint uVar5;
  uint uVar6;
  uint uVar7;
  int iVar8;
  uint uVar9;
  uint uVar10;
  uint uVar11;
  uint uVar12;
  uint uVar13;
  uint uVar14;
  uint uVar15;
  uint uVar16;
  uint uVar17;
  bool bVar18;
  bool bVar19;
  
  param_1 = param_1 ^ param_4;
  if (param_3 == 0) {
    if (unaff_r5 == 0) {
      uVar5 = unaff_r4 >> 0x10;
      uVar6 = param_2 >> 0x10;
      uVar14 = unaff_r4 & ~(uVar5 << 0x10);
      param_2 = param_2 & ~(uVar6 << 0x10);
      uVar7 = uVar14 * uVar6;
      uVar14 = param_2 * uVar14;
      param_2 = uVar5 * param_2;
      uVar3 = uVar7 * 0x10000;
      uVar1 = uVar14 + uVar3;
      uVar2 = param_2 * 0x10000;
      uVar4 = uVar1 + uVar2;
      iVar8 = uVar5 * uVar6 + (uVar7 >> 0x10) + (uint)CARRY4(uVar14,uVar3) +
              (param_2 >> 0x10) + (uint)CARRY4(uVar1,uVar2);
      if (iVar8 < 0) {
        return CONCAT44(iVar8,param_1) & 0xffffffff80000000;
      }
      return CONCAT44(iVar8 * 2 + (uint)CARRY4(uVar4,uVar4),param_1) & 0xffffffff80000000;
    }
    uVar4 = param_2 >> 0x10;
    uVar12 = unaff_r4 >> 0x10;
    param_2 = param_2 & ~(uVar4 << 0x10);
    uVar15 = unaff_r4 & ~(uVar12 << 0x10);
    uVar5 = uVar15 * param_2;
    uVar15 = uVar4 * uVar15;
    uVar3 = param_2 * uVar12 * 0x10000;
    uVar6 = uVar5 + uVar3;
    uVar13 = unaff_r5 >> 0x10;
    uVar2 = uVar15 * 0x10000;
    uVar7 = uVar6 + uVar2;
    uVar16 = unaff_r5 & ~(uVar13 << 0x10);
    uVar9 = uVar16 * param_2;
    uVar16 = uVar4 * uVar16;
    uVar14 = param_2 * uVar13 * 0x10000;
    uVar10 = uVar9 + uVar14;
    uVar1 = uVar16 * 0x10000;
    uVar11 = uVar10 + uVar1;
    uVar14 = uVar4 * uVar13 + (param_2 * uVar13 >> 0x10) + (uint)CARRY4(uVar9,uVar14) +
             (uVar16 >> 0x10) + (uint)CARRY4(uVar10,uVar1);
    uVar1 = uVar14 + uVar7;
    iVar8 = uVar4 * uVar12 + (param_2 * uVar12 >> 0x10) + (uint)CARRY4(uVar5,uVar3) +
            (uVar15 >> 0x10) + (uint)CARRY4(uVar6,uVar2) + (uint)CARRY4(uVar14,uVar7);
    if (iVar8 < 0) {
      return CONCAT44(iVar8,param_1) & 0xffffffff80000000;
    }
    return CONCAT44(iVar8 * 2 +
                    (uint)(CARRY4(uVar1,uVar1) || CARRY4(uVar1 * 2,(uint)CARRY4(uVar11,uVar11))),
                    param_1) & 0xffffffff80000000;
  }
  if (unaff_r5 == 0) {
    uVar7 = unaff_r4 >> 0x10;
    uVar13 = param_2 >> 0x10;
    uVar9 = unaff_r4 & ~(uVar7 << 0x10);
    param_2 = param_2 & ~(uVar13 << 0x10);
    uVar4 = param_2 * uVar9;
    param_2 = uVar7 * param_2;
    uVar3 = uVar9 * uVar13 * 0x10000;
    uVar5 = uVar4 + uVar3;
    uVar15 = param_3 >> 0x10;
    uVar2 = param_2 * 0x10000;
    uVar6 = uVar5 + uVar2;
    param_3 = param_3 & ~(uVar15 << 0x10);
    uVar10 = param_3 * uVar9;
    param_3 = uVar7 * param_3;
    uVar14 = uVar9 * uVar15 * 0x10000;
    uVar11 = uVar10 + uVar14;
    uVar1 = param_3 * 0x10000;
    uVar12 = uVar11 + uVar1;
    uVar1 = uVar7 * uVar15 + (uVar9 * uVar15 >> 0x10) + (uint)CARRY4(uVar10,uVar14) +
            (param_3 >> 0x10) + (uint)CARRY4(uVar11,uVar1);
    uVar14 = uVar1 + uVar6;
    iVar8 = uVar7 * uVar13 + (uVar9 * uVar13 >> 0x10) + (uint)CARRY4(uVar4,uVar3) +
            (param_2 >> 0x10) + (uint)CARRY4(uVar5,uVar2) + (uint)CARRY4(uVar1,uVar6);
    if (iVar8 < 0) {
      return CONCAT44(iVar8,param_1) & 0xffffffff80000000;
    }
    return CONCAT44(iVar8 * 2 +
                    (uint)(CARRY4(uVar14,uVar14) || CARRY4(uVar14 * 2,(uint)CARRY4(uVar12,uVar12))),
                    param_1) & 0xffffffff80000000;
  }
  uVar1 = param_2 >> 0x10;
  uVar4 = unaff_r4 >> 0x10;
  uVar11 = param_2 & ~(uVar1 << 0x10);
  uVar9 = unaff_r4 & ~(uVar4 << 0x10);
  uVar5 = uVar11 * uVar4;
  uVar11 = uVar9 * uVar11;
  uVar9 = uVar1 * uVar9;
  uVar3 = uVar5 * 0x10000;
  uVar12 = uVar11 + uVar3;
  uVar15 = param_3 >> 0x10;
  uVar2 = uVar9 * 0x10000;
  uVar13 = uVar12 + uVar2;
  uVar6 = unaff_r5 >> 0x10;
  uVar16 = param_3 & ~(uVar15 << 0x10);
  uVar10 = unaff_r5 & ~(uVar6 << 0x10);
  uVar7 = uVar16 * uVar6;
  uVar16 = uVar10 * uVar16;
  uVar10 = uVar15 * uVar10;
  uVar14 = uVar7 * 0x10000;
  uVar17 = uVar16 + uVar14;
  uVar7 = uVar15 * uVar6 + (uVar7 >> 0x10) + (uint)CARRY4(uVar16,uVar14);
  iVar8 = 0;
  uVar14 = uVar10 * 0x10000;
  uVar15 = uVar17 + uVar14;
  uVar6 = uVar7 + (uVar10 >> 0x10) + (uint)CARRY4(uVar17,uVar14);
  uVar14 = uVar13 + uVar6;
  uVar2 = uVar1 * uVar4 + (uVar5 >> 0x10) + (uint)CARRY4(uVar11,uVar3) +
          (uVar9 >> 0x10) + (uint)CARRY4(uVar12,uVar2) + (uint)CARRY4(uVar13,uVar6);
  uVar4 = uVar14 + uVar15;
  uVar1 = uVar14 + uVar2 + CARRY4(uVar14,uVar15);
  bVar19 = param_3 <= param_2;
  param_2 = param_2 - param_3;
  bVar18 = param_2 == 0;
  uVar3 = 0;
  if (!bVar19) {
    uVar3 = 0xffffffff;
    iVar8 = unaff_r4 - unaff_r5;
  }
  if (!bVar18) {
    bVar19 = unaff_r4 <= unaff_r5;
    uVar7 = unaff_r5 - unaff_r4;
    bVar18 = uVar7 == 0;
  }
  if (bVar18) {
    uVar3 = 0;
  }
  if (!bVar19) {
    uVar3 = ~uVar3;
    iVar8 = iVar8 - param_2;
  }
  uVar9 = param_2 >> 0x10;
  param_2 = param_2 & ~(uVar9 << 0x10);
  uVar12 = uVar7 >> 0x10;
  uVar7 = uVar7 & ~(uVar12 << 0x10);
  uVar13 = param_2 * uVar12;
  param_2 = uVar7 * param_2;
  uVar7 = uVar9 * uVar7;
  uVar5 = uVar13 * 0x10000;
  uVar10 = param_2 + uVar5;
  uVar6 = uVar7 * 0x10000;
  uVar11 = uVar10 + uVar6;
  uVar5 = uVar9 * uVar12 + iVar8 + (uVar13 >> 0x10) + (uint)CARRY4(param_2,uVar5) +
          (uVar7 >> 0x10) + (uint)CARRY4(uVar10,uVar6);
  uVar6 = uVar1 + uVar5 + CARRY4(uVar4,uVar11);
  iVar8 = uVar3 + uVar2 + (CARRY4(uVar14,uVar2) ||
                          CARRY4(uVar14 + uVar2,(uint)CARRY4(uVar14,uVar15))) +
          (uint)(CARRY4(uVar1,uVar5) || CARRY4(uVar1 + uVar5,(uint)CARRY4(uVar4,uVar11)));
  uVar3 = uVar4 + uVar11 | (uVar15 | uVar15 * 4) >> 2;
  if (iVar8 < 0) {
    return CONCAT44(iVar8,param_1) & 0xffffffff80000000;
  }
  return CONCAT44(iVar8 * 2 +
                  (uint)(CARRY4(uVar6,uVar6) || CARRY4(uVar6 * 2,(uint)CARRY4(uVar3,uVar3))),param_1
                 ) & 0xffffffff80000000;
}



// ===== amp_set_unmuted @ 0x02c9c  size=76  callers=[bco_init_state_machine,main]

void amp_set_unmuted(int param_1)

{
  if (param_1 == 1) {
    i2c_write_reg(0x34,7,0);
    i2c_write_reg(0x36,7,0x30);
    *PTR_DAT_00002ce8 = 0;
  }
  else {
    if (*PTR_DAT_00002ce8 == '\0') {
      set_master_volume(0);
      *PTR_DAT_00002ce8 = 1;
    }
    i2c_write_reg(0x34,7,0xff);
    i2c_write_reg(0x36,7,0xff);
  }
  return;
}



// ===== amp_init_tas5710 @ 0x02cec  size=68  callers=[dsp_boot]

void amp_init_tas5710(void)

{
  uint uVar1;
  
  GPIOPinWrite(PTR_GPIO_PORTB_00002d30,1,0);
  delay_ms(0x14);
  GPIOPinWrite(PTR_GPIO_PORTB_00002d30,1);
  delay_ms(0x14);
  for (uVar1 = 0; uVar1 < 10; uVar1 = uVar1 + 1 & 0xff) {
    i2c_write_reg(0x36,PTR_PTR_00002d34[uVar1 * 2],PTR_PTR_00002d34[uVar1 * 2 + 1]);
  }
  return;
}



// ===== bco_configure_properties @ 0x02d38  size=176  callers=[bco_init_state_machine]

void bco_configure_properties(void)

{
  int iVar1;
  undefined1 auStack_24 [2];
  undefined1 auStack_22 [2];
  undefined1 local_20;
  char acStack_18 [20];
  
  *PTR_g_sys_ready_00002de8 = 1;
  *PTR_DAT_00002dec = 0;
  *PTR_g_pending_key_00002df0 = 0;
  if (*PTR_DAT_00002df4 == '\0') {
    *PTR_DAT_00002df4 = 1;
    bco_get_cne(&DAT_00002df8,acStack_18);
    iVar1 = strcmp(acStack_18,&DAT_00002e20);
    if (iVar1 == 0) {
      strcpy_len(&DAT_00002e24,auStack_24);
    }
    else {
      iVar1 = strcmp(acStack_18,&DAT_00002e28);
      if (iVar1 == 0) {
        strcpy_len(&DAT_00002e2c,auStack_24);
      }
      else {
        iVar1 = strcmp(acStack_18,&DAT_00002e30);
        if (iVar1 == 0) {
          strcpy_len(&DAT_00002e34,auStack_24);
        }
      }
    }
    bco_get_cne(PTR_DAT_00002e38,acStack_18);
    iVar1 = strcmp(acStack_18,s_UART1_00002e3c);
    if (iVar1 == 0) {
      strcpy_len(&DAT_00002e44,auStack_22);
    }
    else {
      iVar1 = strcmp(acStack_18,s_TELNET_00002e48);
      if (iVar1 == 0) {
        strcpy_len(&DAT_00002e50,auStack_22);
      }
    }
    local_20 = 0;
    bco_write_cne(s_cneGroup_VendorVersion_00002e54,auStack_24);
    bco_write_cne(s_SystemHost_HostVersion_00002e70,PTR_DAT_00002e6c);
  }
  return;
}



// ===== bco_reset_pulse @ 0x02e88  size=36  callers=[boot_banner_and_hw_init,key_event_handler]

void bco_reset_pulse(void)

{
  GPIOPinWrite(PTR_GPIO_PORTB_00002eac,2,0);
  delay_ms(0x14);
  GPIOPinWrite(PTR_GPIO_PORTB_00002eac,2);
  delay_ms(0x14);
  return;
}



// ===== bco_init_state_machine @ 0x02eb0  size=892  callers=[main]

void bco_init_state_machine
               (undefined4 param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4)

{
  ushort uVar1;
  undefined *puVar2;
  undefined1 uVar3;
  char cVar4;
  int iVar5;
  uint uVar6;
  
  iVar5 = GPIOPinRead(PTR_GPIO_PORTB_00003238,0x40,param_3,param_4,param_3,param_4);
  if (iVar5 == 0) {
    GPIOPinWrite(PTR_GPIO_PORTC_0000323c,0x10);
  }
  else {
    switch(*PTR_g_bco_state_00003240) {
    case 0:
      amp_set_unmuted(0);
      iVar5 = GPIOPinRead(PTR_GPIO_PORTC_0000323c,0x20);
      if (iVar5 != 0) {
        uart_printf(&DAT_00003244);
        *(undefined4 *)PTR_g_bco_t0_00003268 = *(undefined4 *)PTR_g_ms_tick_00003264;
        *PTR_g_bco_state_00003240 = 1;
      }
    default:
      break;
    case 1:
      if ((uint)(*(int *)PTR_g_ms_tick_00003264 - *(int *)PTR_g_bco_t0_00003268) < 0x3e9) {
        *PTR_g_bco_state_00003240 = 2;
      }
      break;
    case 2:
      delay_ms(2);
      GPIOPinWrite(PTR_GPIO_PORTC_0000323c,0x10,0);
      *PTR_g_module_cs_idle_0000326c = 0;
      delay_ms(2);
      bco_spi_byte_escaped(1);
      bco_spi_byte_escaped(0);
      bco_spi_byte_escaped(0);
      bco_spi_byte_escaped(0);
      *PTR_g_bco_state_00003240 = 3;
      puVar2 = PTR_g_bco_t0_00003268;
      PTR_g_bco_t0_00003268[-4] = 0;
      *(undefined4 *)(puVar2 + -8) = *(undefined4 *)PTR_g_ms_tick_00003264;
      break;
    case 3:
      if (PTR_g_bco_t0_00003268[-4] == '\0') {
        if (15000 < (uint)(*(int *)PTR_g_ms_tick_00003264 - *(int *)(PTR_g_bco_t0_00003268 + -8))) {
          PTR_g_bco_t0_00003268[-4] = 1;
          uart_printf(&DAT_0000327c);
        }
        uVar3 = bco_read_byte();
        puVar2 = PTR_g_spi_rx_buf_00003290;
        *PTR_g_spi_rx_buf_00003290 = uVar3;
        if (*puVar2 != -1) {
          if (*PTR_g_spi_rx_buf_00003290 == '\x01') {
            uVar3 = bco_read_byte();
            PTR_g_spi_rx_buf_00003290[1] = uVar3;
            uVar3 = bco_read_byte();
            PTR_g_spi_rx_buf_00003290[2] = uVar3;
            uVar3 = bco_read_byte();
            PTR_g_spi_rx_buf_00003290[3] = uVar3;
          }
          else if (*PTR_g_spi_rx_buf_00003290 == '\x03') {
            uVar3 = bco_read_byte();
            PTR_g_spi_rx_buf_00003290[1] = uVar3;
            uVar3 = bco_read_byte();
            PTR_g_spi_rx_buf_00003290[2] = uVar3;
            uVar3 = bco_read_byte();
            puVar2 = PTR_g_spi_rx_buf_00003290;
            PTR_g_spi_rx_buf_00003290[3] = uVar3;
            uVar1 = *(ushort *)(puVar2 + 2);
            if (0x255 < uVar1) {
              GPIOPinWrite(PTR_GPIO_PORTC_0000323c,0x10);
              return;
            }
            for (uVar6 = 0; uVar6 < uVar1; uVar6 = uVar6 + 1) {
              uVar3 = bco_read_byte();
              if (uVar6 < 0xf0) {
                PTR_g_spi_rx_buf_00003290[uVar6 + 4] = uVar3;
              }
            }
          }
          iVar5 = GPIOPinRead(PTR_GPIO_PORTC_0000323c,0x20);
          if (iVar5 == 0) {
            *PTR_g_bco_state_00003240 = 5;
          }
          else {
            *PTR_g_bco_state_00003240 = 2;
          }
          delay_ms(2);
          GPIOPinWrite(PTR_GPIO_PORTC_0000323c,0x10);
          *PTR_g_module_cs_idle_0000326c = 1;
          *(undefined4 *)(PTR_g_bco_t0_00003268 + -8) = *(undefined4 *)PTR_g_ms_tick_00003264;
        }
      }
      else {
        GPIOPinWrite(PTR_GPIO_PORTC_0000323c,0x10);
        iVar5 = GPIOPinRead(PTR_GPIO_PORTC_0000323c,0x20);
        if (iVar5 == 0) {
          *PTR_g_bco_state_00003240 = 0;
          *PTR_g_sys_ready_00003270 = 0;
          *PTR_g_led_state_00003274 = 0;
          *(undefined4 *)PTR_g_led_period_ms_00003278 = 0x3e;
        }
      }
      break;
    case 5:
      delay_ms(2);
      GPIOPinWrite(PTR_GPIO_PORTC_0000323c,0x10,0);
      *PTR_g_module_cs_idle_0000326c = 0;
      delay_ms(2);
      bco_spi_byte_escaped(1);
      bco_spi_byte_escaped(0x11);
      bco_spi_byte_escaped(0);
      bco_spi_byte_escaped(0);
      *PTR_g_bco_state_00003240 = 6;
      PTR_g_bco_t0_00003268[-4] = 0;
      break;
    case 6:
      if (PTR_g_bco_t0_00003268[-4] == '\0') {
        if (15000 < (uint)(*(int *)PTR_g_ms_tick_00003264 - *(int *)(PTR_g_bco_t0_00003268 + -8))) {
          PTR_g_bco_t0_00003268[-4] = 1;
          uart_printf(&DAT_00003294);
        }
        iVar5 = bco_read_byte();
        if (iVar5 != 0xff) {
          bco_read_byte();
          cVar4 = bco_read_byte();
          bco_read_byte();
          delay_ms(2);
          GPIOPinWrite(PTR_GPIO_PORTC_0000323c,0x10);
          *PTR_g_module_cs_idle_0000326c = 1;
          if (cVar4 == '!') {
            *(undefined4 *)PTR_g_bco_t0_00003268 = *(undefined4 *)PTR_g_ms_tick_00003264;
            *PTR_g_bco_state_00003240 = 7;
          }
          else {
            *PTR_g_bco_state_00003240 = 5;
          }
        }
      }
      else {
        GPIOPinWrite(PTR_GPIO_PORTC_0000323c,0x10);
        iVar5 = GPIOPinRead(PTR_GPIO_PORTC_0000323c,0x20);
        if (iVar5 == 0) {
          *PTR_g_bco_state_00003240 = 0;
          *PTR_g_sys_ready_00003270 = 0;
          *PTR_g_led_state_00003274 = 0;
          *(undefined4 *)PTR_g_led_period_ms_00003278 = 0x3e;
        }
      }
      break;
    case 7:
      if (*PTR_g_adhoc_request_000032a8 == '\0') {
        uVar6 = 3000;
      }
      else {
        uVar6 = 6000;
      }
      if (uVar6 < (uint)(*(int *)PTR_g_ms_tick_00003264 - *(int *)PTR_g_bco_t0_00003268)) {
        uart_printf(&DAT_000032ac);
        *PTR_g_bco_state_00003240 = 8;
        *PTR_g_sys_ready_00003270 = 1;
        *PTR_DAT_000032c0 = 0;
        *(undefined4 *)PTR_DAT_000032c4 = *(undefined4 *)PTR_g_ms_tick_00003264;
        *(undefined4 *)PTR_g_led_period_ms_00003278 = 500;
        iVar5 = dsp_boot();
        if (iVar5 != 0) {
          uart_printf(&DAT_000032c8);
        }
        set_master_volume(PTR_g_volume_per_source_000032d8[(byte)*PTR_g_source_index_000032dc]);
        amp_set_unmuted(1);
        bco_configure_properties();
      }
      break;
    case 8:
      bco_message_handler();
      *(undefined4 *)PTR_DAT_000032c4 = *(undefined4 *)PTR_g_ms_tick_00003264;
    }
  }
  return;
}



// ===== ssi_xfer_wrap @ 0x032e0  size=16  callers=[bco_read_byte,bco_spi_escape]

undefined4 ssi_xfer_wrap(undefined4 param_1)

{
  undefined4 uVar1;
  
  uVar1 = ssi_xfer_byte(param_1);
  return uVar1;
}



// ===== dsp_verify_or_reset @ 0x032f0  size=104  callers=[module_poll]

bool dsp_verify_or_reset(void)

{
  int iVar1;
  undefined1 local_8;
  undefined1 local_7;
  undefined1 local_6;
  undefined1 local_5;
  
  _local_8 = CONCAT13((char)*(undefined4 *)
                             (PTR_volume_gain_table_00003358 +
                             (uint)(byte)*PTR_g_volume_index_0000335c * 4),
                      CONCAT12((char)((uint)*(undefined4 *)
                                             (PTR_volume_gain_table_00003358 +
                                             (uint)(byte)*PTR_g_volume_index_0000335c * 4) >> 8),
                               CONCAT11((char)((uint)*(undefined4 *)
                                                      (PTR_volume_gain_table_00003358 +
                                                      (uint)(byte)*PTR_g_volume_index_0000335c * 4)
                                              >> 0x10),
                                        (char)((uint)*(undefined4 *)
                                                      (PTR_volume_gain_table_00003358 +
                                                      (uint)(byte)*PTR_g_volume_index_0000335c * 4)
                                              >> 0x18))));
  iVar1 = dsp_write_cmd(PTR_DAT_00003360,&local_8);
  if (iVar1 != 0) {
    uart_printf(s_DSP_reset_00003364);
    dsp_boot();
    *PTR_g_bco_state_00003370 = 0;
    *PTR_g_sys_ready_00003374 = 0;
  }
  return iVar1 != 0;
}



// ===== iap_frame_dispatch @ 0x03378  size=172  callers=[iap_rx_byte]

void iap_frame_dispatch(void)

{
  undefined *puVar1;
  uint uVar2;
  char cVar3;
  
  puVar1 = PTR_g_iap_rx_00003424;
  cVar3 = PTR_g_iap_rx_00003424[2];
  for (uVar2 = 0; uVar2 < (byte)PTR_g_iap_rx_00003424[2]; uVar2 = uVar2 + 1 & 0xff) {
    cVar3 = PTR_g_iap_rx_00003424[uVar2 + 3] + cVar3;
  }
  if ((PTR_g_iap_rx_00003424[(byte)PTR_g_iap_rx_00003424[2] + 3] == -cVar3) &&
     (PTR_g_iap_rx_00003424[3] == '\0')) {
    if (PTR_g_iap_rx_00003424[4] == '?') {
      PTR_g_iap_rx_00003424[0x108] = PTR_g_iap_rx_00003424[5];
      puVar1[0x109] = puVar1[6];
      puVar1[0x106] = puVar1[7];
      puVar1[0x107] = puVar1[8];
      *(undefined2 *)(puVar1 + 0x104) = 0;
      iap_send_ack(0x3f);
    }
    else if (PTR_g_iap_rx_00003424[4] == 'C') {
      PTR_g_iap_rx_00003424[0x108] = PTR_g_iap_rx_00003424[5];
      puVar1[0x109] = puVar1[6];
      puVar1[0x106] = puVar1[7];
      puVar1[0x107] = puVar1[8];
      iap_send_ack(0x43);
      iap_state_machine();
    }
  }
  return;
}



// ===== bco_get_cne @ 0x03428  size=98  callers=[bco_configure_properties,bco_write_cne]

ushort bco_get_cne(char *param_1,int param_2)

{
  ushort uVar1;
  size_t sVar2;
  int iVar3;
  undefined1 local_64;
  byte local_63;
  char acStack_62 [78];
  
  local_64 = 0x52;
  sVar2 = strlen(param_1);
  local_63 = (byte)sVar2;
  strcpy(acStack_62,param_1);
  bco_send_block(0x45,&local_64,local_63 + 2);
  delay_ms(0x32);
  bco_read_string(0x45,param_2);
  uVar1 = *(ushort *)(param_2 + 2);
  for (iVar3 = 0; iVar3 < (int)(uint)uVar1; iVar3 = iVar3 + 1) {
    *(undefined1 *)(param_2 + iVar3) = *(undefined1 *)(param_2 + iVar3 + 4);
  }
  *(undefined1 *)(param_2 + iVar3) = 0;
  return uVar1;
}



// ===== bco_write_cne @ 0x0348c  size=94  callers=[bco_configure_properties,key_event_handler]

bool bco_write_cne(char *param_1,char *param_2)

{
  undefined2 uVar1;
  int iVar2;
  size_t sVar3;
  char local_60;
  undefined1 local_5f;
  char acStack_5e [78];
  
  bco_get_cne(param_1,&local_60);
  iVar2 = strcmp(param_2,&local_60);
  if (iVar2 != 0) {
    local_60 = 'W';
    sVar3 = strlen(param_1);
    local_5f = (undefined1)sVar3;
    strcpy(acStack_5e,param_1);
    uVar1 = strcat_len(&local_60,param_2);
    bco_send_block(0x45,&local_60,uVar1);
    uart_printf(s_write_cne__s____s_000034ec,param_1,param_2);
  }
  return iVar2 != 0;
}



// ===== dsp_upload @ 0x03500  size=126  callers=[auto_switch_to_airplay,dsp_boot,eq_settings_apply,key_event_handler,status_led_and_aux_task]

undefined4 dsp_upload(int param_1,int param_2,undefined4 param_3)

{
  uint uVar1;
  uint uVar2;
  undefined4 local_20;
  undefined4 local_1c;
  
  local_1c = 0x80;
  uVar1 = 0;
  local_20 = param_3;
  if (*PTR_g_sys_ready_00003580 != '\0') {
    for (; 0 < param_2; param_2 = param_2 + -4) {
      for (uVar2 = 0; uVar2 < 4; uVar2 = uVar2 + 1 & 0xffff) {
        *(undefined1 *)((int)&local_20 + uVar2) = *(undefined1 *)(param_1 + uVar2 + uVar1 * 4);
      }
      dsp_wait_handshake(1);
      GPIOPinWrite(PTR_GPIO_PORTC_00003584,0x10);
      GPIOPinWrite(&GPIO_PORTA,8,0);
      ssi_write_buf(&local_1c,1);
      ssi_write_buf(&local_20,4);
      GPIOPinWrite(&GPIO_PORTA,8);
      dsp_wait_handshake(1);
      uVar1 = uVar1 + 1 & 0xffff;
    }
  }
  return 0;
}



// ===== dsp_reset_pulse @ 0x03588  size=48  callers=[boot_banner_and_hw_init,dsp_boot]

void dsp_reset_pulse(void)

{
  GPIOPinWrite(PTR_GPIO_PORTD_000035b8,2,0);
  GPIOPinWrite(&GPIO_PORTA,8);
  delay_ms(10);
  GPIOPinWrite(PTR_GPIO_PORTD_000035b8,2);
  delay_ms(0x14);
  return;
}



// ===== dsp_send_cmd5 @ 0x035bc  size=104  callers=[dsp_boot]

undefined4
dsp_send_cmd5(undefined1 param_1,undefined1 param_2,undefined4 param_3,undefined4 param_4)

{
  undefined4 local_20;
  undefined4 uStack_1c;
  
  if (*PTR_g_sys_ready_00003624 != '\0') {
    local_20 = param_3;
    uStack_1c = param_4;
    dsp_wait_handshake(1);
    GPIOPinWrite(PTR_GPIO_PORTC_00003628,0x10);
    GPIOPinWrite(&GPIO_PORTA,8,0);
    local_20 = CONCAT13((char)param_4,CONCAT12(param_2,CONCAT11(param_1,0x80)));
    ssi_write_buf(&local_20,5);
    GPIOPinWrite(&GPIO_PORTA,8);
    dsp_wait_handshake(1);
  }
  return 0;
}



// ===== dsp_write_cmd @ 0x0362c  size=114  callers=[dsp_loudness_by_volume,dsp_set_eq_2band,dsp_set_eq_4band,dsp_verify_or_reset,fullsound_set,set_master_volume]

bool dsp_write_cmd(undefined4 param_1,undefined4 param_2)

{
  int iVar1;
  int iVar2;
  int iVar3;
  bool bVar4;
  undefined4 local_18;
  
  local_18 = 0x80;
  if (*PTR_g_sys_ready_000036a0 == '\0') {
    bVar4 = false;
  }
  else {
    iVar1 = dsp_wait_handshake(1);
    GPIOPinWrite(PTR_GPIO_PORTC_000036a4,0x10);
    GPIOPinWrite(&GPIO_PORTA,8,0);
    ssi_write_buf(&local_18,1);
    ssi_write_buf(param_1,4);
    iVar2 = dsp_wait_handshake(1);
    ssi_write_buf(param_2,4);
    GPIOPinWrite(&GPIO_PORTA,8);
    iVar3 = dsp_wait_handshake(1);
    bVar4 = iVar3 != 0 || (iVar2 != 0 || iVar1 != 0);
  }
  return bVar4;
}



// ===== dsp_boot @ 0x036a8  size=264  callers=[bco_init_state_machine,dsp_verify_or_reset]

undefined4 dsp_boot(void)

{
  undefined4 uVar1;
  int iVar2;
  
  if (*PTR_g_dsp_boot_skip_000037b0 == '\0') {
    GPIOPinWrite(PTR_GPIO_PORTB_000037b4,1,0);
    *PTR_g_dsp_error_latched_000037b8 = 0;
    dsp_reset_pulse();
    dsp_send_cmd5(0x80,0,0);
    iVar2 = dsp_read_status_cmp(0,0,0,1);
    if (iVar2 == 1) {
      uVar1 = 1;
    }
    else {
      dsp_upload(PTR_dsp_program_block1_000037bc,0x928);
      iVar2 = dsp_read_status_cmp(0,0,0,2);
      if (iVar2 == 1) {
        uVar1 = 1;
      }
      else {
        dsp_send_cmd5(0x80,0,0);
        iVar2 = dsp_read_status_cmp(0,0,0,1);
        if (iVar2 == 1) {
          uVar1 = 1;
        }
        else {
          dsp_upload(PTR_dsp_program_block2_000037c0,0x2590);
          iVar2 = dsp_read_status_cmp(0,0,0,2);
          if (iVar2 == 1) {
            uVar1 = 1;
          }
          else {
            dsp_send_cmd5(0x40,0,0);
            iVar2 = dsp_read_status_cmp(0,0,0,4);
            if (iVar2 == 1) {
              uVar1 = 1;
            }
            else {
              dsp_upload(PTR_DAT_000037c4,0x98);
              dsp_upload(PTR_DAT_000037c8,0x658);
              dsp_upload(PTR_DAT_000037c4 + 0x98,8);
              if (*PTR_g_source_index_000037cc == '\0') {
                dsp_upload(PTR_dsp_source_switch_block_000037d0 + 0x10,0x10);
              }
              else {
                dsp_upload(PTR_dsp_source_switch_block_000037d0,0x10);
              }
              fullsound_set(1);
              if (*PTR_g_muted_000037d4 == '\0') {
                set_master_volume(PTR_g_volume_per_source_000037d8
                                  [(byte)*PTR_g_source_index_000037cc]);
              }
              amp_init_tas5710();
              uVar1 = 0;
            }
          }
        }
      }
    }
  }
  else {
    uVar1 = 0;
  }
  return uVar1;
}



// ===== dsp_read_status_cmp @ 0x037dc  size=166  callers=[dsp_boot]

undefined4 dsp_read_status_cmp(uint param_1,uint param_2,uint param_3,uint param_4)

{
  uint uVar1;
  uint uVar2;
  undefined1 uVar3;
  int iVar4;
  undefined4 uVar5;
  uint uVar6;
  uint uVar7;
  uint local_20;
  
  if ((*PTR_g_sys_ready_00003884 == '\0') ||
     (local_20 = param_4, iVar4 = dsp_wait_handshake(0), iVar4 != 0)) {
    uVar5 = 1;
  }
  else {
    GPIOPinWrite(PTR_GPIO_PORTC_00003888,0x10);
    GPIOPinWrite(&GPIO_PORTA,8,0);
    ssi_write_byte(0x81);
    for (uVar7 = 0; uVar7 < 4; uVar7 = uVar7 + 1 & 0xff) {
      uVar3 = ssi_read_byte();
      *(undefined1 *)((int)&local_20 + uVar7) = uVar3;
    }
    uVar6 = local_20 & 0xff;
    uVar7 = local_20 >> 8;
    uVar1 = local_20 >> 0x10;
    uVar2 = local_20 >> 0x18;
    GPIOPinWrite(&GPIO_PORTA,8);
    if (uVar2 == param_4 &&
        ((uVar1 & 0xff) == param_3 && ((uVar7 & 0xff) == param_2 && uVar6 == param_1))) {
      uVar5 = 0;
    }
    else {
      uVar5 = 1;
    }
  }
  return uVar5;
}



// ===== dsp_wait_handshake @ 0x0388c  size=112  callers=[dsp_read_status_cmp,dsp_send_cmd5,dsp_upload,dsp_write_cmd]

undefined4 dsp_wait_handshake(int param_1)

{
  int iVar1;
  int iVar2;
  
  iVar2 = *(int *)PTR_g_ms_tick_000038fc;
  if (*PTR_g_dsp_error_latched_00003900 == '\0') {
    if (param_1 == 1) {
      do {
        iVar1 = GPIOPinRead(PTR_GPIO_PORTD_00003904,8);
        if (iVar1 != 0) {
          return 0;
        }
      } while ((uint)(*(int *)PTR_g_ms_tick_000038fc - iVar2) < 0x1f5);
      *PTR_g_dsp_error_latched_00003900 = 1;
    }
    else {
      do {
        iVar1 = GPIOPinRead(PTR_GPIO_PORTD_00003904,4);
        if (iVar1 == 0) {
          return 0;
        }
      } while ((uint)(*(int *)PTR_g_ms_tick_000038fc - iVar2) < 0x1f5);
      *PTR_g_dsp_error_latched_00003900 = 1;
    }
  }
  return 1;
}



// ===== enter_low_power @ 0x03908  size=74  callers=[key_event_handler,main]

void enter_low_power(void)

{
  SysTickDisable();
  SysCtlPeripheralDisable(DAT_00003954);
  SysCtlPeripheralDisable(DAT_00003954 + 1);
  SysCtlPeripheralDisable(DAT_00003958);
  SysCtlPeripheralDisable(DAT_00003958 + 0xf);
  GPIOPinIntEnable(PTR_GPIO_PORTE_0000395c,0x18);
  GPIOIntTypeSet(PTR_GPIO_PORTE_0000395c,8,0);
  GPIOIntTypeSet(PTR_GPIO_PORTE_0000395c,0x10,0);
  *PTR_g_wake_flag_00003960 = 1;
  SysCtlDeepSleep();
  return;
}



// ===== delay_ms @ 0x03964  size=12  callers=[amp_init_tas5710,auto_switch_to_airplay,bco_get_cne,bco_init_state_machine,bco_message_handler,bco_read_register,bco_read_string,bco_reset_pulse,bco_send_block,bco_send_cmd,bco_wait_reg_e3,boot_banner_and_hw_init,dsp_reset_pulse,fullsound_set,key_event_handler,led_blink_a,led_blink_b,module_poll,status_led_and_aux_task]

void delay_ms(undefined4 param_1)

{
  delay_poll_ms(param_1);
  return;
}



// ===== delay_short @ 0x03970  size=24  callers=[i2c_bb_read_ack,i2c_bb_start,i2c_bb_stop,i2c_bb_write_byte]

void delay_short(uint param_1)

{
  ushort uVar1;
  
  for (uVar1 = 0; uVar1 < 4; uVar1 = uVar1 + 1) {
    for (; param_1 != 0; param_1 = param_1 - 1 & 0xff) {
    }
  }
  return;
}



// ===== iap_send_packet @ 0x03988  size=180  callers=[iap_report_capabilities,iap_report_settings,iap_state_machine]

void iap_send_packet(int param_1,int param_2)

{
  undefined1 uVar1;
  uint uVar2;
  undefined1 local_38;
  undefined1 local_37;
  byte local_36 [4];
  undefined1 local_32;
  undefined1 local_31;
  undefined1 local_30;
  undefined1 auStack_2f [31];
  
  local_38 = 0xff;
  local_37 = 0x55;
  local_36[0] = (char)param_2 + 6;
  local_36[1] = 0;
  local_36[2] = 0x42;
  local_36[3] = (byte)((ushort)*(undefined2 *)(PTR_g_iap_rx_00003a3c + 0x104) >> 8);
  local_32 = (undefined1)*(undefined2 *)(PTR_g_iap_rx_00003a3c + 0x104);
  local_31 = PTR_g_iap_rx_00003a3c[0x106];
  local_30 = PTR_g_iap_rx_00003a3c[0x107];
  for (uVar2 = 0; (int)uVar2 < param_2; uVar2 = uVar2 + 1 & 0xff) {
    auStack_2f[uVar2] = *(undefined1 *)(param_1 + uVar2);
  }
  uVar1 = iap_checksum(local_36,local_36[0] + 1);
  auStack_2f[uVar2] = uVar1;
  bco_send_block(0x79,&local_38,local_36[0] + 4);
  *(short *)(PTR_g_iap_rx_00003a3c + 0x104) = *(short *)(PTR_g_iap_rx_00003a3c + 0x104) + 1;
  return;
}



// ===== settings_init @ 0x03a40  size=272  callers=[boot_banner_and_hw_init]

void settings_init(void)

{
  undefined *puVar1;
  undefined1 uVar2;
  int iVar3;
  
  iVar3 = settings_read_u8(0x13);
  if (iVar3 != 0xd7) {
    eeprom_clear();
  }
  uVar2 = settings_read_u8(7);
  puVar1 = PTR_g_eq_settings_00003b50;
  PTR_g_eq_settings_00003b50[3] = uVar2;
  if (0xc < (byte)puVar1[3]) {
    puVar1[3] = 6;
  }
  uVar2 = settings_read_u8(8);
  puVar1 = PTR_g_eq_settings_00003b50;
  PTR_g_eq_settings_00003b50[4] = uVar2;
  if (0xc < (byte)puVar1[4]) {
    puVar1[4] = 6;
  }
  uVar2 = settings_read_u8(9);
  puVar1 = PTR_g_eq_settings_00003b50;
  PTR_g_eq_settings_00003b50[5] = uVar2;
  if (0xc < (byte)puVar1[5]) {
    puVar1[5] = 6;
  }
  uVar2 = settings_read_u8(10);
  puVar1 = PTR_g_eq_settings_00003b50;
  PTR_g_eq_settings_00003b50[6] = uVar2;
  if (0xc < (byte)puVar1[6]) {
    puVar1[6] = 6;
  }
  uVar2 = settings_read_u8(0xb);
  puVar1 = PTR_g_eq_settings_00003b50;
  PTR_g_eq_settings_00003b50[7] = uVar2;
  if (0xc < (byte)puVar1[7]) {
    puVar1[7] = 6;
  }
  uVar2 = settings_read_u8(0xd);
  puVar1 = PTR_g_eq_settings_00003b50;
  *PTR_g_eq_settings_00003b50 = uVar2;
  if (5 < (byte)*puVar1) {
    *puVar1 = 1;
  }
  uVar2 = settings_read_u8(0xc);
  puVar1 = PTR_g_eq_settings_00003b50;
  PTR_g_eq_settings_00003b50[1] = uVar2;
  if (2 < (byte)puVar1[1]) {
    puVar1[1] = 0;
  }
  uVar2 = settings_read_u8(0xe);
  puVar1 = PTR_g_eq_settings_00003b50;
  PTR_g_eq_settings_00003b50[2] = uVar2;
  if (1 < (byte)puVar1[2]) {
    puVar1[2] = 0;
  }
  uVar2 = settings_read_u8(0);
  PTR_g_volume_per_source_00003b54[1] = uVar2;
  uVar2 = settings_read_u8(5);
  puVar1 = PTR_g_volume_per_source_00003b54;
  *PTR_g_volume_per_source_00003b54 = uVar2;
  if ((byte)*puVar1 < 0x21) {
    if ((byte)*PTR_g_volume_per_source_00003b54 < 0x13) {
      *PTR_g_volume_per_source_00003b54 = 0x13;
    }
  }
  else {
    *puVar1 = 0x20;
  }
  if ((byte)PTR_g_volume_per_source_00003b54[1] < 0x21) {
    if ((byte)PTR_g_volume_per_source_00003b54[1] < 0x13) {
      PTR_g_volume_per_source_00003b54[1] = 0x13;
    }
  }
  else {
    PTR_g_volume_per_source_00003b54[1] = 0x20;
  }
  return;
}



// ===== settings_save_eq_volume @ 0x03b58  size=120  callers=[key_event_handler]

void settings_save_eq_volume(void)

{
  settings_write_u8(7,PTR_g_eq_settings_00003bd0[3]);
  settings_write_u8(8,PTR_g_eq_settings_00003bd0[4]);
  settings_write_u8(9,PTR_g_eq_settings_00003bd0[5]);
  settings_write_u8(10,PTR_g_eq_settings_00003bd0[6]);
  settings_write_u8(0xb,PTR_g_eq_settings_00003bd0[7]);
  settings_write_u8(0xc,PTR_g_eq_settings_00003bd0[1]);
  settings_write_u8(0xd,*PTR_g_eq_settings_00003bd0);
  settings_write_u8(0xe,PTR_g_eq_settings_00003bd0[2]);
  if ((byte)PTR_g_volume_per_source_00003bd4[1] < 0x40) {
    settings_write_u8(0,PTR_g_volume_per_source_00003bd4[1]);
  }
  if ((byte)*PTR_g_volume_per_source_00003bd4 < 0x40) {
    settings_write_u8(5,*PTR_g_volume_per_source_00003bd4);
  }
  return;
}



// ===== eeprom_clear @ 0x03bd8  size=74  callers=[key_event_handler,settings_init]

void eeprom_clear(void)

{
  undefined *puVar1;
  
  uart_printf(s_EEPRom_clear_00003c24);
  settings_write_u8(0xc,1);
  settings_write_u8(0xd,1);
  settings_write_u8(0xe,0);
  puVar1 = PTR_g_volume_per_source_00003c34;
  PTR_g_volume_per_source_00003c34[1] = 0x18;
  settings_write_u8(0,puVar1[1]);
  puVar1 = PTR_g_volume_per_source_00003c34;
  *PTR_g_volume_per_source_00003c34 = 0x18;
  settings_write_u8(5,*puVar1);
  settings_write_u8(0x13,0xd7);
  return;
}



// ===== eq_settings_apply @ 0x03c38  size=808  callers=[remote_settings_cmd]

void eq_settings_apply(void)

{
  uint uVar1;
  
  if (*PTR_g_dsp_boot_skip_00003f68 == '\0') {
    uart_printf(&DAT_00003f70,*PTR_g_eq_settings_00003f6c);
    uart_printf(s_EQsettingmode_DBB_value___0x_x_00003f94,PTR_g_eq_settings_00003f6c[1]);
    switch(*PTR_g_eq_settings_00003f6c) {
    case 0:
      if (PTR_g_eq_settings_00003f6c[1] == '\0') {
        if ((byte)PTR_g_volume_per_source_00003fb8[(byte)*PTR_g_source_index_00003fbc] < 0x35) {
          dsp_set_eq_4band(0,6,6,5);
        }
        else {
          dsp_set_eq_4band(1,6,6,5);
        }
      }
      else if (PTR_g_eq_settings_00003f6c[1] == '\x01') {
        dsp_set_eq_4band(4,6,6,5);
      }
      else if (PTR_g_eq_settings_00003f6c[1] == '\x02') {
        dsp_set_eq_4band(6,6,6);
      }
      break;
    case 1:
      if (PTR_g_eq_settings_00003f6c[1] == '\0') {
        if ((byte)PTR_g_volume_per_source_00003fb8[(byte)*PTR_g_source_index_00003fbc] < 0x35) {
          dsp_set_eq_4band(2,6,6);
        }
        else {
          dsp_set_eq_4band(3,6,6);
        }
      }
      else if (PTR_g_eq_settings_00003f6c[1] == '\x01') {
        if ((byte)PTR_g_volume_per_source_00003fb8[(byte)*PTR_g_source_index_00003fbc] < 0x35) {
          dsp_set_eq_4band(6,6,6);
        }
        else {
          dsp_set_eq_4band(6,6,6);
        }
      }
      else if (PTR_g_eq_settings_00003f6c[1] == '\x02') {
        if ((byte)PTR_g_volume_per_source_00003fb8[(byte)*PTR_g_source_index_00003fbc] < 0x35) {
          dsp_set_eq_4band(8,6,6);
        }
        else {
          dsp_set_eq_4band(7,6,6);
        }
      }
      break;
    case 2:
      if (PTR_g_eq_settings_00003f6c[1] == '\0') {
        if ((byte)PTR_g_volume_per_source_00003fb8[(byte)*PTR_g_source_index_00003fbc] < 0x35) {
          dsp_set_eq_4band(4,8,8);
        }
        else if ((byte)PTR_g_volume_per_source_00003fb8[(byte)*PTR_g_source_index_00003fbc] < 0x3b)
        {
          dsp_set_eq_4band(5,8,8);
        }
        else {
          dsp_set_eq_4band(5,8,8,7);
        }
      }
      else if (PTR_g_eq_settings_00003f6c[1] == '\x01') {
        if ((byte)PTR_g_volume_per_source_00003fb8[(byte)*PTR_g_source_index_00003fbc] < 0x35) {
          dsp_set_eq_4band(8,8,8);
        }
        else if ((byte)PTR_g_volume_per_source_00003fb8[(byte)*PTR_g_source_index_00003fbc] < 0x3b)
        {
          dsp_set_eq_4band(7,8,8);
        }
        else {
          dsp_set_eq_4band(7,8);
        }
      }
      else if (PTR_g_eq_settings_00003f6c[1] == '\x02') {
        if ((byte)PTR_g_volume_per_source_00003fb8[(byte)*PTR_g_source_index_00003fbc] < 0x35) {
          dsp_set_eq_4band(10,8,8);
        }
        else if ((byte)PTR_g_volume_per_source_00003fb8[(byte)*PTR_g_source_index_00003fbc] < 0x3b)
        {
          dsp_set_eq_4band(9,8,8);
        }
        else {
          dsp_set_eq_4band(8,8,8,7);
        }
      }
      break;
    case 3:
      if (PTR_g_eq_settings_00003f6c[1] == '\0') {
        if ((byte)PTR_g_volume_per_source_00003fb8[(byte)*PTR_g_source_index_00003fbc] < 0x35) {
          dsp_set_eq_4band(0,6,8,5);
        }
        else {
          dsp_set_eq_4band(1,6,8,5);
        }
      }
      else if (PTR_g_eq_settings_00003f6c[1] == '\x01') {
        dsp_set_eq_4band(4,6,8,5);
      }
      else if (PTR_g_eq_settings_00003f6c[1] == '\x02') {
        dsp_set_eq_4band(6,6,8,5);
      }
      break;
    case 4:
      if (PTR_g_eq_settings_00003f6c[1] == '\0') {
        if ((byte)PTR_g_volume_per_source_00003fb8[(byte)*PTR_g_source_index_00003fbc] < 0x35) {
          dsp_set_eq_4band(1,8,6);
        }
        else {
          dsp_set_eq_4band(2,8,6);
        }
      }
      else if (PTR_g_eq_settings_00003f6c[1] == '\x01') {
        dsp_set_eq_4band(5,8,6);
      }
      else if (PTR_g_eq_settings_00003f6c[1] == '\x02') {
        dsp_set_eq_4band(7,8,6);
      }
      break;
    case 5:
      dsp_loudness_by_volume();
    }
    if ((byte)PTR_g_volume_per_source_00003fb8[(byte)*PTR_g_source_index_00003fbc] < 0x19) {
      dsp_set_eq_2band(0xb);
    }
    else if ((byte)PTR_g_volume_per_source_00003fb8[(byte)*PTR_g_source_index_00003fbc] < 0x25) {
      dsp_set_eq_2band(10);
    }
    else if ((byte)PTR_g_volume_per_source_00003fb8[(byte)*PTR_g_source_index_00003fbc] < 0x2f) {
      dsp_set_eq_2band(9);
    }
    else if ((byte)PTR_g_volume_per_source_00003fb8[(byte)*PTR_g_source_index_00003fbc] < 0x37) {
      dsp_set_eq_2band(8);
    }
    else {
      dsp_set_eq_2band(7);
    }
    for (uVar1 = 0; uVar1 < 0xe; uVar1 = uVar1 + 1 & 0xff) {
      dsp_upload(PTR_DAT_00003fc0 + uVar1 * 8,8);
    }
  }
  return;
}



// ===== dsp_loudness_by_volume @ 0x03fc4  size=650  callers=[eq_settings_apply]

void dsp_loudness_by_volume(void)

{
  if ((PTR_g_eq_settings_00004250[2] == '\x01') || (*PTR_DAT_00004254 == '\0')) {
    dsp_set_eq_4band(6,6,6);
  }
  else {
    if ((byte)PTR_g_volume_per_source_00004258[(byte)*PTR_g_source_index_0000425c] < 0x29) {
      *(undefined **)(PTR_DAT_00004254 + 0xe) = PTR_DAT_00004260;
    }
    else if ((byte)PTR_g_volume_per_source_00004258[(byte)*PTR_g_source_index_0000425c] < 0x35) {
      *(undefined **)(PTR_DAT_00004254 + 0xe) = PTR_DAT_00004260 + -0x34;
    }
    else if ((byte)PTR_g_volume_per_source_00004258[(byte)*PTR_g_source_index_0000425c] < 0x3b) {
      *(undefined **)(PTR_DAT_00004254 + 0xe) = PTR_DAT_00004260 + -0x68;
    }
    else {
      *(undefined **)(PTR_DAT_00004254 + 0xe) = PTR_DAT_00004260 + -0x9c;
    }
    dsp_write_cmd(PTR_DAT_00004264,
                  *(int *)(PTR_DAT_00004254 + 0xe) + (uint)(byte)PTR_g_eq_settings_00004250[3] * 4);
    dsp_write_cmd(PTR_DAT_00004264 + 4,
                  *(int *)(PTR_DAT_00004254 + 0xe) + (uint)(byte)PTR_g_eq_settings_00004250[3] * 4);
    if ((byte)PTR_g_volume_per_source_00004258[(byte)*PTR_g_source_index_0000425c] < 0x29) {
      *(undefined **)(PTR_DAT_00004254 + 0xe) = PTR_DAT_00004264 + 0x28;
    }
    else if ((byte)PTR_g_volume_per_source_00004258[(byte)*PTR_g_source_index_0000425c] < 0x35) {
      *(undefined **)(PTR_DAT_00004254 + 0xe) = PTR_DAT_00004260;
    }
    else if ((byte)PTR_g_volume_per_source_00004258[(byte)*PTR_g_source_index_0000425c] < 0x3b) {
      *(undefined **)(PTR_DAT_00004254 + 0xe) = PTR_DAT_00004260 + -0x34;
    }
    else {
      *(undefined **)(PTR_DAT_00004254 + 0xe) = PTR_DAT_00004260 + -0x68;
    }
    dsp_write_cmd(PTR_DAT_00004264 + 8,
                  *(int *)(PTR_DAT_00004254 + 0xe) + (uint)(byte)PTR_g_eq_settings_00004250[4] * 4);
    dsp_write_cmd(PTR_DAT_00004264 + 0xc,
                  *(int *)(PTR_DAT_00004254 + 0xe) + (uint)(byte)PTR_g_eq_settings_00004250[4] * 4);
    if ((byte)PTR_g_volume_per_source_00004258[(byte)*PTR_g_source_index_0000425c] < 0x29) {
      *(undefined **)(PTR_DAT_00004254 + 0xe) = PTR_DAT_00004264 + 0x28;
    }
    else if ((byte)PTR_g_volume_per_source_00004258[(byte)*PTR_g_source_index_0000425c] < 0x35) {
      *(undefined **)(PTR_DAT_00004254 + 0xe) = PTR_DAT_00004264 + 0x28;
    }
    else if ((byte)PTR_g_volume_per_source_00004258[(byte)*PTR_g_source_index_0000425c] < 0x3b) {
      *(undefined **)(PTR_DAT_00004254 + 0xe) = PTR_DAT_00004260;
    }
    else {
      *(undefined **)(PTR_DAT_00004254 + 0xe) = PTR_DAT_00004260 + -0x34;
    }
    dsp_write_cmd(PTR_DAT_00004264 + 0x10,
                  *(int *)(PTR_DAT_00004254 + 0xe) + (uint)(byte)PTR_g_eq_settings_00004250[5] * 4);
    dsp_write_cmd(PTR_DAT_00004264 + 0x14,
                  *(int *)(PTR_DAT_00004254 + 0xe) + (uint)(byte)PTR_g_eq_settings_00004250[5] * 4);
    if ((byte)PTR_g_volume_per_source_00004258[(byte)*PTR_g_source_index_0000425c] < 0x29) {
      *(undefined **)(PTR_DAT_00004254 + 0xe) = PTR_DAT_00004264 + 0x28;
    }
    else if ((byte)PTR_g_volume_per_source_00004258[(byte)*PTR_g_source_index_0000425c] < 0x35) {
      *(undefined **)(PTR_DAT_00004254 + 0xe) = PTR_DAT_00004260;
    }
    else if ((byte)PTR_g_volume_per_source_00004258[(byte)*PTR_g_source_index_0000425c] < 0x3b) {
      *(undefined **)(PTR_DAT_00004254 + 0xe) = PTR_DAT_00004260 + -0x34;
    }
    else {
      *(undefined **)(PTR_DAT_00004254 + 0xe) = PTR_DAT_00004260 + -0x68;
    }
    dsp_write_cmd(PTR_DAT_00004264 + 0x18,
                  *(int *)(PTR_DAT_00004254 + 0xe) + (uint)(byte)PTR_g_eq_settings_00004250[6] * 4);
    dsp_write_cmd(PTR_DAT_00004264 + 0x1c,
                  *(int *)(PTR_DAT_00004254 + 0xe) + (uint)(byte)PTR_g_eq_settings_00004250[6] * 4);
    if ((byte)PTR_g_volume_per_source_00004258[(byte)*PTR_g_source_index_0000425c] < 0x29) {
      *(undefined **)(PTR_DAT_00004254 + 0xe) = PTR_DAT_00004264 + 0x28;
    }
    else if ((byte)PTR_g_volume_per_source_00004258[(byte)*PTR_g_source_index_0000425c] < 0x35) {
      *(undefined **)(PTR_DAT_00004254 + 0xe) = PTR_DAT_00004260;
    }
    else if ((byte)PTR_g_volume_per_source_00004258[(byte)*PTR_g_source_index_0000425c] < 0x3b) {
      *(undefined **)(PTR_DAT_00004254 + 0xe) = PTR_DAT_00004260 + -0x34;
    }
    else {
      *(undefined **)(PTR_DAT_00004254 + 0xe) = PTR_DAT_00004260 + -0x68;
    }
    dsp_write_cmd(PTR_DAT_00004264 + 0x20,
                  *(int *)(PTR_DAT_00004254 + 0xe) + (uint)(byte)PTR_g_eq_settings_00004250[7] * 4);
    dsp_write_cmd(PTR_DAT_00004264 + 0x24,
                  *(int *)(PTR_DAT_00004254 + 0xe) + (uint)(byte)PTR_g_eq_settings_00004250[7] * 4);
  }
  return;
}



// ===== dsp_set_eq_4band @ 0x04268  size=188  callers=[dsp_loudness_by_volume,eq_settings_apply]

void dsp_set_eq_4band(int param_1,int param_2,int param_3,int param_4)

{
  undefined *puVar1;
  
  puVar1 = PTR_g_eq_settings_00004324;
  if ((PTR_g_eq_settings_00004324[2] == '\x01') || (*PTR_DAT_00004328 == '\0')) {
    param_1 = 6;
    param_2 = 6;
    param_3 = 6;
    param_4 = 6;
  }
  if ((*PTR_DAT_00004328 != '\0') && (PTR_g_eq_settings_00004324[2] == '\0')) {
    PTR_g_eq_settings_00004324[3] = (char)param_1;
    puVar1[4] = (char)param_2;
    puVar1 = PTR_g_eq_settings_00004324;
    PTR_g_eq_settings_00004324[5] = 6;
    puVar1[6] = (char)param_3;
    puVar1[7] = (char)param_4;
  }
  dsp_write_cmd(PTR_DAT_0000432c + -0x28,PTR_DAT_0000432c + param_1 * 4);
  dsp_write_cmd(PTR_DAT_0000432c + -0x24,PTR_DAT_0000432c + param_1 * 4);
  dsp_write_cmd(PTR_DAT_0000432c + -0x20,PTR_DAT_0000432c + param_2 * 4);
  dsp_write_cmd(PTR_DAT_0000432c + -0x1c,PTR_DAT_0000432c + param_2 * 4);
  dsp_write_cmd(PTR_DAT_0000432c + -0x18);
  dsp_write_cmd(PTR_DAT_0000432c + -0x14);
  dsp_write_cmd(PTR_DAT_0000432c + -0x10,PTR_DAT_0000432c + param_3 * 4);
  dsp_write_cmd(PTR_DAT_0000432c + -0xc,PTR_DAT_0000432c + param_3 * 4);
  dsp_write_cmd(PTR_DAT_0000432c + -8,PTR_DAT_0000432c + param_4 * 4);
  dsp_write_cmd(PTR_DAT_0000432c + -4,PTR_DAT_0000432c + param_4 * 4);
  return;
}



// ===== dsp_set_eq_2band @ 0x04330  size=74  callers=[eq_settings_apply]

void dsp_set_eq_2band(int param_1,int param_2)

{
  if ((PTR_g_eq_settings_0000437c[2] == '\x01') || (*PTR_DAT_00004380 == '\0')) {
    param_1 = 6;
    param_2 = 6;
  }
  dsp_write_cmd(PTR_DAT_00004384 + 0x34,PTR_DAT_00004384 + param_1 * 4);
  dsp_write_cmd(PTR_DAT_00004384 + 0x38,PTR_DAT_00004384 + param_1 * 4);
  dsp_write_cmd(PTR_DAT_00004384 + 0x3c,PTR_DAT_00004384 + param_2 * 4);
  dsp_write_cmd(PTR_DAT_00004384 + 0x40,PTR_DAT_00004384 + param_2 * 4);
  return;
}



// ===== flash_timing_init @ 0x04388  size=20  callers=[boot_banner_and_hw_init]

void flash_timing_init(void)

{
  uint uVar1;
  
  uVar1 = SysCtlClockGet();
  FlashUsecSet(uVar1 / DAT_0000439c);
  return;
}



// ===== settings_read_u8 @ 0x043a0  size=14  callers=[boot_banner_and_hw_init,main,settings_init,settings_read_block,settings_write_u8]

undefined1 settings_read_u8(uint param_1)

{
  return *(undefined1 *)((param_1 & 0x3ff) + 0xfc00);
}



// ===== settings_read_block @ 0x043ae  size=36  callers=[settings_page_rmw]

void settings_read_block(int param_1,int param_2,int param_3)

{
  undefined1 uVar1;
  int extraout_r3;
  uint uVar2;
  
  if (0 < param_3) {
    for (uVar2 = 0; (int)uVar2 < param_3; uVar2 = uVar2 + 1 & 0xffff) {
      uVar1 = settings_read_u8(param_1 + uVar2 & 0xffff);
      *(undefined1 *)(param_2 + uVar2) = uVar1;
      param_1 = extraout_r3;
    }
  }
  return;
}



// ===== settings_write_u8 @ 0x043d4  size=36  callers=[eeprom_clear,main,module_poll,settings_save_eq_volume]

void settings_write_u8(undefined4 param_1,int param_2)

{
  int iVar1;
  
  iVar1 = settings_read_u8(param_1);
  if (iVar1 != param_2) {
    uart_printf(s_FlashEEPROM_Write__d_____d_000043f8,param_1,param_2);
    settings_page_rmw(param_1,param_2);
  }
  return;
}



// ===== settings_page_rmw @ 0x04418  size=60  callers=[settings_write_u8]

void settings_page_rmw(uint param_1,undefined1 param_2)

{
  undefined1 auStack_410 [1024];
  
  settings_read_block(0,auStack_410,0x400);
  auStack_410[param_1 & 0x3ff] = param_2;
  FlashErase(0xfc00);
  FlashProgram(auStack_410,0xfc00,0x400);
  return;
}



// ===== FlashErase @ 0x04454  size=64  callers=[settings_page_rmw]

undefined4 FlashErase(uint param_1)

{
  undefined *puVar1;
  undefined4 uVar2;
  
  if ((param_1 & 0x3ff) != 0) {
    driverlib_assert_fail(s____driverlib_flash_c_00004494,0x84);
  }
  puVar1 = PTR_DAT_000044ac;
  *(undefined4 *)(PTR_DAT_000044ac + 0x14) = 1;
  *(uint *)puVar1 = param_1;
  *(undefined4 *)(puVar1 + 8) = DAT_000044b0;
  do {
  } while ((*(uint *)(PTR_DAT_000044ac + 8) & 2) != 0);
  if ((*(uint *)(PTR_DAT_000044ac + 0xc) & 1) == 0) {
    uVar2 = 0;
  }
  else {
    uVar2 = 0xffffffff;
  }
  return uVar2;
}



// ===== FlashProgram @ 0x044b4  size=180  callers=[settings_page_rmw]

undefined4 FlashProgram(undefined4 *param_1,uint param_2,uint param_3)

{
  undefined *puVar1;
  undefined4 uVar2;
  
  if ((param_2 & 3) != 0) {
    driverlib_assert_fail(s____driverlib_flash_c_00004568,200);
  }
  if ((param_3 & 3) != 0) {
    driverlib_assert_fail(s____driverlib_flash_c_00004568,0xc9);
  }
  *(undefined4 *)(PTR_DAT_00004580 + 0x14) = 1;
  if ((*(uint *)PTR_DAT_00004584 & 1) == 0) {
    for (; param_3 != 0; param_3 = param_3 - 4) {
      *(uint *)PTR_DAT_00004580 = param_2;
      puVar1 = PTR_DAT_00004580;
      *(undefined4 *)(PTR_DAT_00004580 + 4) = *param_1;
      *(undefined4 *)(puVar1 + 8) = DAT_00004588;
      do {
      } while ((*(uint *)(PTR_DAT_00004580 + 8) & 1) != 0);
      param_1 = param_1 + 1;
      param_2 = param_2 + 4;
    }
  }
  else {
    while (param_3 != 0) {
      *(uint *)PTR_DAT_00004580 = param_2 & 0xffffff80;
      for (; (((param_2 & 0x7c) != 0 || (*(int *)(PTR_DAT_00004580 + 0x30) == 0)) && (param_3 != 0))
          ; param_3 = param_3 - 4) {
        uVar2 = *param_1;
        param_1 = param_1 + 1;
        *(undefined4 *)(PTR_DAT_00004580 + (param_2 & 0x7c) + 0x100) = uVar2;
        param_2 = param_2 + 4;
      }
      *(undefined4 *)(PTR_DAT_00004580 + 0x20) = DAT_00004588;
      do {
      } while ((*(uint *)(PTR_DAT_00004580 + 0x20) & 1) != 0);
    }
  }
  if ((*(uint *)(PTR_DAT_00004580 + 0xc) & 1) == 0) {
    uVar2 = 0;
  }
  else {
    uVar2 = 0xffffffff;
  }
  return uVar2;
}



// ===== FlashUsecSet @ 0x0458c  size=8  callers=[flash_timing_init]

void FlashUsecSet(int param_1)

{
  *(int *)PTR_DAT_00004594 = param_1 + -1;
  return;
}



// ===== fullsound_set @ 0x04598  size=94  callers=[dsp_boot,remote_settings_cmd]

void fullsound_set(void)

{
  uint in_r3;
  undefined4 local_10;
  
  if (*PTR_g_dsp_boot_skip_000045f8 == '\0') {
    local_10 = in_r3;
    if (*PTR_g_muted_000045fc == '\0') {
      set_master_volume(PTR_g_volume_per_source_00004600[(byte)*PTR_g_source_index_00004604]);
    }
    local_10 = local_10 & 0xff000000;
    if (PTR_g_eq_settings_00004608[2] == '\x01') {
      uart_printf(&DAT_0000460c);
      local_10 = local_10 & 0xffffff;
    }
    else {
      uart_printf(s_Fullsound_Off_0000461c);
      local_10 = CONCAT13(1,(undefined3)local_10);
    }
    dsp_write_cmd(PTR_DAT_0000462c,&local_10);
    delay_ms(100);
  }
  return;
}



// ===== GPIOBaseValid_tbl @ 0x04630  size=120  callers=[GPIODirModeSet,GPIOIntTypeSet,GPIOPadConfigSet,GPIOPinIntClear,GPIOPinIntEnable,GPIOPinIntStatus,GPIOPinRead,GPIOPinTypeGPIOInput,GPIOPinTypeGPIOOutput,GPIOPinTypeSSI,GPIOPinTypeUART,GPIOPinWrite]

undefined1 GPIOBaseValid_tbl(undefined *param_1)

{
  undefined1 uVar1;
  
  if (((((((param_1 == &GPIO_PORTA) || (param_1 == PTR_DAT_000046a8)) ||
         (param_1 == PTR_GPIO_PORTB_000046ac)) ||
        ((param_1 == PTR_DAT_000046b0 || (param_1 == PTR_GPIO_PORTC_000046b4)))) ||
       ((param_1 == PTR_DAT_000046b8 ||
        ((param_1 == PTR_GPIO_PORTD_000046bc || (param_1 == PTR_DAT_000046c0)))))) ||
      (param_1 == PTR_GPIO_PORTE_000046c4)) ||
     (((((param_1 == PTR_DAT_000046c8 || (param_1 == PTR_GPIO_PORTF_000046cc)) ||
        (param_1 == PTR_DAT_000046d0)) ||
       (((param_1 == PTR_GPIO_PORTG_000046d4 || (param_1 == PTR_DAT_000046d8)) ||
        ((param_1 == PTR_DAT_000046dc ||
         ((param_1 == PTR_DAT_000046e0 || (param_1 == PTR_DAT_000046e4)))))))) ||
      (param_1 == PTR_DAT_000046e8)))) {
    uVar1 = 1;
  }
  else {
    uVar1 = 0;
  }
  return uVar1;
}



// ===== GPIODirModeSet @ 0x046ec  size=92  callers=[GPIOPinTypeGPIOInput,GPIOPinTypeGPIOOutput,GPIOPinTypeSSI,GPIOPinTypeUART]

void GPIODirModeSet(int param_1,uint param_2,uint param_3)

{
  int iVar1;
  uint uVar2;
  
  iVar1 = GPIOBaseValid_tbl(param_1);
  if (iVar1 == 0) {
    driverlib_assert_fail(s____driverlib_gpio_c_00004748,0xe5);
  }
  if (((param_3 != 0) && (param_3 != 1)) && (param_3 != 2)) {
    driverlib_assert_fail(s____driverlib_gpio_c_00004748,0xe6);
  }
  if ((param_3 & 1) == 0) {
    uVar2 = *(uint *)(param_1 + 0x400) & ~param_2;
  }
  else {
    uVar2 = *(uint *)(param_1 + 0x400) | param_2;
  }
  *(uint *)(param_1 + 0x400) = uVar2;
  if ((param_3 & 2) == 0) {
    param_2 = *(uint *)(param_1 + 0x420) & ~param_2;
  }
  else {
    param_2 = *(uint *)(param_1 + 0x420) | param_2;
  }
  *(uint *)(param_1 + 0x420) = param_2;
  return;
}



// ===== GPIOIntTypeSet @ 0x0475c  size=128  callers=[enter_low_power,ir_receiver_init]

void GPIOIntTypeSet(int param_1,uint param_2,uint param_3)

{
  int iVar1;
  uint uVar2;
  
  iVar1 = GPIOBaseValid_tbl(param_1);
  if (iVar1 == 0) {
    driverlib_assert_fail(s____driverlib_gpio_c_000047dc,0x147);
  }
  if ((((param_3 != 0) && (param_3 != 4)) && (param_3 != 1)) && ((param_3 != 2 && (param_3 != 7))))
  {
    driverlib_assert_fail(s____driverlib_gpio_c_000047dc,0x148);
  }
  if ((param_3 & 1) == 0) {
    uVar2 = *(uint *)(param_1 + 0x408) & ~param_2;
  }
  else {
    uVar2 = *(uint *)(param_1 + 0x408) | param_2;
  }
  *(uint *)(param_1 + 0x408) = uVar2;
  if ((param_3 & 2) == 0) {
    uVar2 = *(uint *)(param_1 + 0x404) & ~param_2;
  }
  else {
    uVar2 = *(uint *)(param_1 + 0x404) | param_2;
  }
  *(uint *)(param_1 + 0x404) = uVar2;
  if ((param_3 & 4) == 0) {
    param_2 = *(uint *)(param_1 + 0x40c) & ~param_2;
  }
  else {
    param_2 = *(uint *)(param_1 + 0x40c) | param_2;
  }
  *(uint *)(param_1 + 0x40c) = param_2;
  return;
}



// ===== gpio_init_all @ 0x047f0  size=646  callers=[boot_banner_and_hw_init]

void gpio_init_all(void)

{
  undefined *puVar1;
  int iVar2;
  uint uVar3;
  
  SysCtlPeripheralEnable(PTR_DAT_20000000_1_00004a78);
  SysCtlPeripheralEnable(PTR_DAT_20000000_1_00004a78 + 1);
  SysCtlPeripheralEnable(PTR_DAT_20000000_1_00004a78 + 3);
  SysCtlPeripheralEnable(PTR_DAT_20000000_1_00004a78 + 7);
  SysCtlPeripheralEnable(PTR_DAT_20000000_1_00004a78 + 0xf);
  GPIOPinTypeGPIOInput(PTR_GPIO_PORTD_00004a7c,1);
  GPIOPinTypeGPIOOutput(PTR_GPIO_PORTD_00004a7c,2);
  GPIOPinTypeGPIOInput(PTR_GPIO_PORTD_00004a7c,4);
  GPIOPinTypeGPIOInput(PTR_GPIO_PORTD_00004a7c,8);
  GPIOPinTypeGPIOOutput(&GPIO_PORTA,8);
  GPIOPinTypeGPIOInput(PTR_GPIO_PORTD_00004a7c,0x20);
  GPIOPinTypeGPIOOutput(PTR_GPIO_PORTD_00004a7c,0x10);
  GPIOPinTypeGPIOOutput(PTR_GPIO_PORTB_00004a80,1);
  GPIOPinTypeGPIOOutput(PTR_GPIO_PORTB_00004a80,2);
  GPIOPinTypeGPIOOutput(PTR_GPIO_PORTB_00004a80,4);
  GPIOPinTypeGPIOOutput(PTR_GPIO_PORTB_00004a80,8);
  GPIOPinTypeGPIOOutput(PTR_GPIO_PORTB_00004a80,0x80);
  GPIOPinTypeGPIOInput(PTR_GPIO_PORTB_00004a80,0x10);
  GPIOPinTypeGPIOInput(PTR_GPIO_PORTB_00004a80,0x20);
  GPIOPinTypeGPIOInput(PTR_GPIO_PORTB_00004a80,0x40);
  GPIOPinWrite(PTR_GPIO_PORTB_00004a80,0x80);
  GPIOPinTypeGPIOOutput(PTR_GPIO_PORTE_00004a84,1);
  GPIOPinTypeGPIOInput(PTR_GPIO_PORTE_00004a84,2);
  GPIOPinTypeGPIOOutput(PTR_GPIO_PORTC_00004a88,0x40);
  *(uint *)(PTR_GPIO_PORTC_00004a88 + 0x510) = *(uint *)PTR_DAT_00004a8c | 0x40;
  GPIOPinTypeGPIOOutput(PTR_GPIO_PORTC_00004a88,0x80);
  *(uint *)(PTR_GPIO_PORTC_00004a88 + 0x510) = *(uint *)(PTR_GPIO_PORTC_00004a88 + 0x510) | 0x80;
  GPIOPinWrite(PTR_GPIO_PORTC_00004a88,0x80,0);
  GPIOPinTypeGPIOInput(PTR_GPIO_PORTE_00004a84,0x10);
  GPIOPinTypeGPIOInput(PTR_GPIO_PORTE_00004a84,8);
  GPIOPinTypeGPIOInput(PTR_GPIO_PORTE_00004a84,4);
  GPIOPinTypeGPIOInput(PTR_GPIO_PORTD_00004a7c,0x20);
  GPIOPinWrite(PTR_GPIO_PORTC_00004a88,0x10);
  GPIOPinTypeGPIOInput(PTR_GPIO_PORTC_00004a88,0x20);
  GPIOPinTypeGPIOOutput(PTR_GPIO_PORTC_00004a88,0x10);
  *(uint *)(PTR_GPIO_PORTD_00004a7c + 0x510) = *(uint *)PTR_DAT_00004a90 | 0x3d;
  *(uint *)(PTR_GPIO_PORTE_00004a84 + 0x510) = *(uint *)(PTR_GPIO_PORTE_00004a84 + 0x510) | 0x19;
  *(uint *)(PTR_GPIO_PORTB_00004a80 + 0x510) = *(uint *)(PTR_GPIO_PORTB_00004a80 + 0x510) | 0x70;
  *(uint *)(PTR_GPIO_PORTC_00004a88 + 0x514) = *(uint *)(PTR_GPIO_PORTC_00004a88 + 0x514) | 0x20;
  puVar1 = PTR_GPIO_PORTD_00004a7c;
  *(uint *)(PTR_GPIO_PORTD_00004a7c + 0x508) = *(uint *)(PTR_GPIO_PORTD_00004a7c + 0x508) | 0x10;
  *(uint *)(puVar1 + 0x518) = *(uint *)(puVar1 + 0x518) | 0x10;
  puVar1 = PTR_GPIO_PORTE_00004a84;
  *(uint *)(PTR_GPIO_PORTE_00004a84 + 0x508) = *(uint *)(PTR_GPIO_PORTE_00004a84 + 0x508) | 1;
  *(uint *)(puVar1 + 0x518) = *(uint *)(puVar1 + 0x518) | 1;
  GPIOPinWrite(PTR_GPIO_PORTC_00004a88,0x10);
  GPIOPinWrite(&GPIO_PORTA,8);
  GPIOPinWrite(PTR_GPIO_PORTD_00004a7c,2);
  GPIOPinWrite(&GPIO_PORTA,8);
  GPIOPinWrite(PTR_GPIO_PORTB_00004a80,1,0);
  GPIOPinWrite(PTR_GPIO_PORTB_00004a80,2);
  GPIOPinWrite(PTR_GPIO_PORTE_00004a84,1);
  GPIOPinWrite(PTR_GPIO_PORTD_00004a7c,0x10);
  GPIOPinWrite(PTR_GPIO_PORTC_00004a88,0x10);
  SysCtlPeripheralDisable(DAT_00004a94);
  GPIOPinTypeGPIOInput(&GPIO_PORTA,1);
  uVar3 = DAT_40004510;
  DAT_40004510 = uVar3 | 1;
  GPIOPinTypeGPIOOutput(&GPIO_PORTA,2);
  uVar3 = DAT_40004510;
  DAT_40004510 = uVar3 | 2;
  GPIOPinWrite(&GPIO_PORTA,2,0);
  iVar2 = GPIOPinRead(&GPIO_PORTA,1);
  for (uVar3 = 0; (iVar2 == 0 && (uVar3 < 10000)); uVar3 = uVar3 + 1) {
    GPIOPinWrite(PTR_GPIO_PORTC_00004a88,0x80);
  }
  return;
}



// ===== GPIOPadConfigSet @ 0x04a98  size=308  callers=[GPIOPinTypeGPIOInput,GPIOPinTypeGPIOOutput,GPIOPinTypeSSI,GPIOPinTypeUART]

void GPIOPadConfigSet(int param_1,uint param_2,uint param_3,uint param_4)

{
  int iVar1;
  uint uVar2;
  
  iVar1 = GPIOBaseValid_tbl(param_1);
  if (iVar1 == 0) {
    driverlib_assert_fail(s____driverlib_gpio_c_00004bcc,0x1bb);
  }
  if ((((param_3 != 1) && (param_3 != 2)) && (param_3 != 4)) && (param_3 != 0xc)) {
    driverlib_assert_fail(s____driverlib_gpio_c_00004bcc,0x1bc);
  }
  if (((((param_4 != 8) && (param_4 != 10)) &&
       ((param_4 != 0xc && ((param_4 != 9 && (param_4 != 0xb)))))) && (param_4 != 0xd)) &&
     (param_4 != 0)) {
    driverlib_assert_fail(s____driverlib_gpio_c_00004bcc,0x1c0);
  }
  if ((param_3 & 1) == 0) {
    uVar2 = *(uint *)(param_1 + 0x500) & ~param_2;
  }
  else {
    uVar2 = *(uint *)(param_1 + 0x500) | param_2;
  }
  *(uint *)(param_1 + 0x500) = uVar2;
  if ((param_3 & 2) == 0) {
    uVar2 = *(uint *)(param_1 + 0x504) & ~param_2;
  }
  else {
    uVar2 = *(uint *)(param_1 + 0x504) | param_2;
  }
  *(uint *)(param_1 + 0x504) = uVar2;
  if ((param_3 & 4) == 0) {
    uVar2 = *(uint *)(param_1 + 0x508) & ~param_2;
  }
  else {
    uVar2 = *(uint *)(param_1 + 0x508) | param_2;
  }
  *(uint *)(param_1 + 0x508) = uVar2;
  if ((param_3 & 8) == 0) {
    uVar2 = *(uint *)(param_1 + 0x518) & ~param_2;
  }
  else {
    uVar2 = *(uint *)(param_1 + 0x518) | param_2;
  }
  *(uint *)(param_1 + 0x518) = uVar2;
  if ((param_4 & 1) == 0) {
    uVar2 = *(uint *)(param_1 + 0x50c) & ~param_2;
  }
  else {
    uVar2 = *(uint *)(param_1 + 0x50c) | param_2;
  }
  *(uint *)(param_1 + 0x50c) = uVar2;
  if ((param_4 & 2) == 0) {
    uVar2 = *(uint *)(param_1 + 0x510) & ~param_2;
  }
  else {
    uVar2 = *(uint *)(param_1 + 0x510) | param_2;
  }
  *(uint *)(param_1 + 0x510) = uVar2;
  if ((param_4 & 4) == 0) {
    uVar2 = *(uint *)(param_1 + 0x514) & ~param_2;
  }
  else {
    uVar2 = *(uint *)(param_1 + 0x514) | param_2;
  }
  *(uint *)(param_1 + 0x514) = uVar2;
  if ((param_4 & 8) == 0) {
    uVar2 = *(uint *)(param_1 + 0x51c) & ~param_2;
  }
  else {
    uVar2 = *(uint *)(param_1 + 0x51c) | param_2;
  }
  *(uint *)(param_1 + 0x51c) = uVar2;
  if (param_4 == 0) {
    param_2 = *(uint *)(param_1 + 0x528) | param_2;
  }
  else {
    param_2 = *(uint *)(param_1 + 0x528) & ~param_2;
  }
  *(uint *)(param_1 + 0x528) = param_2;
  return;
}



// ===== GPIOPinIntClear @ 0x04be0  size=30  callers=[app_GPIOB_Handler,app_GPIOD_Handler,app_GPIOE_Handler]

void GPIOPinIntClear(int param_1,undefined4 param_2)

{
  int iVar1;
  
  iVar1 = GPIOBaseValid_tbl(param_1);
  if (iVar1 == 0) {
    driverlib_assert_fail(s____driverlib_gpio_c_00004c00,0x2ad);
  }
  *(undefined4 *)(param_1 + 0x41c) = param_2;
  return;
}



// ===== GPIOPinIntEnable @ 0x04c14  size=36  callers=[enter_low_power,ir_receiver_init]

void GPIOPinIntEnable(int param_1,uint param_2)

{
  int iVar1;
  
  iVar1 = GPIOBaseValid_tbl(param_1);
  if (iVar1 == 0) {
    driverlib_assert_fail(s____driverlib_gpio_c_00004c38,0x242);
  }
  *(uint *)(param_1 + 0x410) = *(uint *)(param_1 + 0x410) | param_2;
  return;
}



// ===== GPIOPinIntStatus @ 0x04c4c  size=38  callers=[app_GPIOB_Handler,app_GPIOD_Handler,app_GPIOE_Handler]

undefined4 GPIOPinIntStatus(int param_1,int param_2)

{
  int iVar1;
  undefined4 uVar2;
  
  iVar1 = GPIOBaseValid_tbl(param_1);
  if (iVar1 == 0) {
    driverlib_assert_fail(s____driverlib_gpio_c_00004c74,0x27f);
  }
  if (param_2 == 0) {
    uVar2 = *(undefined4 *)(param_1 + 0x414);
  }
  else {
    uVar2 = *(undefined4 *)(param_1 + 0x418);
  }
  return uVar2;
}



// ===== GPIOPinRead @ 0x04c88  size=34  callers=[app_GPIOE_Handler,bco_init_state_machine,bco_message_handler,bco_read_register,bco_read_string,dsp_wait_handshake,gpio_init_all,i2c_bb_read_ack,key_event_handler,module_poll,status_led_and_aux_task,timer0a_periodic_task]

undefined4 GPIOPinRead(int param_1,int param_2)

{
  int iVar1;
  
  iVar1 = GPIOBaseValid_tbl(param_1);
  if (iVar1 == 0) {
    driverlib_assert_fail(s____driverlib_gpio_c_00004cac,0x325);
  }
  return *(undefined4 *)(param_1 + param_2 * 4);
}



// ===== GPIOPinTypeGPIOInput @ 0x04cc0  size=48  callers=[gpio_init_all,i2c_bb_read_ack,i2c_bb_stop,ir_receiver_init,key_event_handler]

void GPIOPinTypeGPIOInput(undefined4 param_1,undefined4 param_2)

{
  int iVar1;
  
  iVar1 = GPIOBaseValid_tbl(param_1);
  if (iVar1 == 0) {
    driverlib_assert_fail(s____driverlib_gpio_c_00004cf0,0x367);
  }
  GPIODirModeSet(param_1,param_2,0);
  GPIOPadConfigSet(param_1,param_2,1,8);
  return;
}



// ===== GPIOPinTypeGPIOOutput @ 0x04d04  size=48  callers=[gpio_init_all,i2c_bb_start,i2c_bb_stop,i2c_bb_write_byte,i2c_bus_idle_init,key_event_handler]

void GPIOPinTypeGPIOOutput(undefined4 param_1,undefined4 param_2)

{
  int iVar1;
  
  iVar1 = GPIOBaseValid_tbl(param_1);
  if (iVar1 == 0) {
    driverlib_assert_fail(s____driverlib_gpio_c_00004d34,0x38d);
  }
  GPIODirModeSet(param_1,param_2,1);
  GPIOPadConfigSet(param_1,param_2,1,8);
  return;
}



// ===== GPIOPinTypeSSI @ 0x04d48  size=48  callers=[ssi_init]

void GPIOPinTypeSSI(undefined4 param_1,undefined4 param_2)

{
  int iVar1;
  
  iVar1 = GPIOBaseValid_tbl(param_1);
  if (iVar1 == 0) {
    driverlib_assert_fail(s____driverlib_gpio_c_00004d78,0x456);
  }
  GPIODirModeSet(param_1,param_2,2);
  GPIOPadConfigSet(param_1,param_2,4,8);
  return;
}



// ===== GPIOPinTypeUART @ 0x04d8c  size=48  callers=[uart0_init]

void GPIOPinTypeUART(undefined4 param_1,undefined4 param_2)

{
  int iVar1;
  
  iVar1 = GPIOBaseValid_tbl(param_1);
  if (iVar1 == 0) {
    driverlib_assert_fail(s____driverlib_gpio_c_00004dbc,0x4a8);
  }
  GPIODirModeSet(param_1,param_2,2);
  GPIOPadConfigSet(param_1,param_2,1,8);
  return;
}



// ===== GPIOPinWrite @ 0x04dd0  size=36  callers=[amp_init_tas5710,bco_init_state_machine,bco_message_handler,bco_read_register,bco_read_string,bco_reset_pulse,bco_send_block,bco_send_cmd,dsp_boot,dsp_read_status_cmp,dsp_reset_pulse,dsp_send_cmd5,dsp_upload,dsp_write_cmd,gpio_init_all,i2c_bb_read_ack,i2c_bb_start,i2c_bb_stop,i2c_bb_write_byte,i2c_bus_idle_init,key_event_handler,led_amber_on,led_blink_a,led_blink_b,status_led_and_aux_task]

void GPIOPinWrite(int param_1,int param_2,undefined4 param_3)

{
  int iVar1;
  
  iVar1 = GPIOBaseValid_tbl(param_1);
  if (iVar1 == 0) {
    driverlib_assert_fail(s____driverlib_gpio_c_00004df4,0x345);
  }
  *(undefined4 *)(param_1 + param_2 * 4) = param_3;
  return;
}



// ===== ssi_write_buf @ 0x04e08  size=28  callers=[dsp_send_cmd5,dsp_upload,dsp_write_cmd]

void ssi_write_buf(int param_1,uint param_2)

{
  uint uVar1;
  
  for (uVar1 = 0; uVar1 < param_2; uVar1 = uVar1 + 1 & 0xff) {
    ssi_xfer_byte(*(undefined1 *)(param_1 + uVar1));
  }
  return;
}



// ===== ssi_read_byte @ 0x04e24  size=14  callers=[dsp_read_status_cmp]

undefined4 ssi_read_byte(void)

{
  undefined4 uVar1;
  
  uVar1 = ssi_xfer_byte(0);
  return uVar1;
}



// ===== ssi_write_byte @ 0x04e32  size=12  callers=[dsp_read_status_cmp]

void ssi_write_byte(undefined4 param_1)

{
  ssi_xfer_byte(param_1);
  return;
}



// ===== I2CMasterIntClear @ 0x04e40  size=34  callers=[app_I2C0_Handler]

void I2CMasterIntClear(undefined *param_1)

{
  if ((param_1 != PTR_I2C0_MASTER_00004e64) && (param_1 != PTR_I2C1_MASTER_00004e68)) {
    driverlib_assert_fail(&DAT_00004e6c,0x29b);
  }
  *(undefined4 *)(param_1 + 0x1c) = 1;
  *(undefined4 *)(param_1 + 0x18) = 1;
  return;
}



// ===== i2c_bb_read_ack @ 0x04e80  size=76  callers=[i2c_write_reg]

bool i2c_bb_read_ack(void)

{
  int iVar1;
  
  GPIOPinWrite(PTR_GPIO_PORTB_00004ecc,8);
  GPIOPinTypeGPIOInput(PTR_GPIO_PORTB_00004ecc,8);
  delay_short(1);
  GPIOPinWrite(PTR_GPIO_PORTB_00004ecc,4);
  delay_short(1);
  iVar1 = GPIOPinRead(PTR_GPIO_PORTB_00004ecc,8);
  GPIOPinWrite(PTR_GPIO_PORTB_00004ecc,4,0);
  delay_short(1);
  return iVar1 != 0;
}



// ===== i2c_bus_idle_init @ 0x04ed0  size=40  callers=[boot_banner_and_hw_init]

void i2c_bus_idle_init(void)

{
  GPIOPinTypeGPIOOutput(PTR_GPIO_PORTB_00004ef8,4);
  GPIOPinTypeGPIOOutput(PTR_GPIO_PORTB_00004ef8,8);
  GPIOPinWrite(PTR_GPIO_PORTB_00004ef8,8);
  GPIOPinWrite(PTR_GPIO_PORTB_00004ef8,4);
  return;
}



// ===== app_I2C0_Handler @ 0x04efc  size=10  callers=[]

void app_I2C0_Handler(void)

{
  I2CMasterIntClear(PTR_I2C0_MASTER_00004f08);
  return;
}



// ===== i2c_bb_start @ 0x04f0c  size=78  callers=[i2c_write_reg]

void i2c_bb_start(void)

{
  GPIOPinTypeGPIOOutput(PTR_GPIO_PORTB_00004f5c,8);
  GPIOPinTypeGPIOOutput(PTR_GPIO_PORTB_00004f5c,4);
  GPIOPinWrite(PTR_GPIO_PORTB_00004f5c,8);
  GPIOPinWrite(PTR_GPIO_PORTB_00004f5c,4);
  delay_short(1);
  GPIOPinWrite(PTR_GPIO_PORTB_00004f5c,8,0);
  delay_short(1);
  GPIOPinWrite(PTR_GPIO_PORTB_00004f5c,4,0);
  delay_short(1);
  return;
}



// ===== i2c_bb_stop @ 0x04f60  size=76  callers=[i2c_write_reg]

void i2c_bb_stop(void)

{
  GPIOPinTypeGPIOOutput(PTR_GPIO_PORTB_00004fac,8);
  GPIOPinWrite(PTR_GPIO_PORTB_00004fac,8,0);
  GPIOPinWrite(PTR_GPIO_PORTB_00004fac,4);
  delay_short(1);
  GPIOPinWrite(PTR_GPIO_PORTB_00004fac,8);
  delay_short(1);
  GPIOPinTypeGPIOInput(PTR_GPIO_PORTB_00004fac,4);
  GPIOPinTypeGPIOInput(PTR_GPIO_PORTB_00004fac,8);
  delay_short(200);
  return;
}



// ===== i2c_bb_write_byte @ 0x04fb0  size=106  callers=[i2c_write_reg]

void i2c_bb_write_byte(uint param_1)

{
  byte bVar1;
  
  GPIOPinTypeGPIOOutput(PTR_GPIO_PORTB_0000501c,8);
  GPIOPinWrite(PTR_GPIO_PORTB_0000501c,4,0);
  for (bVar1 = 0; bVar1 < 8; bVar1 = bVar1 + 1) {
    if ((param_1 & 0x80) == 0) {
      GPIOPinWrite(PTR_GPIO_PORTB_0000501c,8,0);
    }
    else {
      GPIOPinWrite(PTR_GPIO_PORTB_0000501c,8);
    }
    delay_short(1);
    GPIOPinWrite(PTR_GPIO_PORTB_0000501c,4);
    delay_short(1);
    GPIOPinWrite(PTR_GPIO_PORTB_0000501c,4,0);
    delay_short(1);
    param_1 = (param_1 & 0x7f) << 1;
  }
  return;
}



// ===== i2c_write_reg @ 0x05020  size=48  callers=[amp_init_tas5710,amp_set_unmuted,key_event_handler,module_poll]

void i2c_write_reg(undefined4 param_1,undefined4 param_2,undefined4 param_3)

{
  i2c_bb_start();
  i2c_bb_write_byte(param_1);
  i2c_bb_read_ack();
  i2c_bb_write_byte(param_2);
  i2c_bb_read_ack();
  i2c_bb_write_byte(param_3);
  i2c_bb_read_ack();
  i2c_bb_stop();
  return;
}



// ===== boot_banner_and_hw_init @ 0x05050  size=226  callers=[key_event_handler,main,module_poll]

void boot_banner_and_hw_init(void)

{
  uint uVar1;
  int iVar2;
  
  uVar1 = SysCtlResetCause_read();
  SysCtlClockGet();
  systick_init_1ms();
  gpio_init_all();
  i2c_bus_idle_init();
  flash_timing_init();
  dsp_reset_pulse();
  iVar2 = settings_read_u8(0x11);
  delay_ms(1000);
  if (((uVar1 & 0x18) == 0) || (iVar2 != 1)) {
    *PTR_g_sys_ready_00005134 = 0;
    delay_ms(1000);
    bco_reset_pulse();
    *PTR_DAT_00005138 = 1;
    *PTR_DAT_0000513c = 1;
  }
  else {
    *PTR_DAT_0000513c = 0;
    *PTR_DAT_00005138 = 0;
  }
  *(undefined4 *)PTR_g_led_period_ms_00005140 = 0x3e;
  if (1 < (byte)*PTR_g_source_index_00005144) {
    *PTR_g_source_index_00005144 = 0;
  }
  timers_init();
  IntMasterEnable();
  uart0_init();
  settings_init();
  ir_receiver_init();
  ssi_init();
  uart_printf(&DAT_00005148);
  uart_printf(s_SysCtlResetCauseReason___0x_x_00005154,uVar1 & 0x18);
  *PTR_DAT_00005174 = 2;
  *PTR_DAT_00005178 = 0;
  *PTR_g_adhoc_request_0000517c = 0;
  *(undefined2 *)PTR_g_volume_u16_00005180 = 0x1ff;
  *PTR_g_pending_key_00005184 = 0;
  *PTR_g_vol_key_enable_00005188 = 1;
  *PTR_DAT_0000518c = 0;
  *PTR_g_muted_00005190 = 0;
  PTR_DAT_0000513c[0x3e] = 1;
  *PTR_g_status25_count_00005194 = 0;
  *PTR_g_led_state_00005198 = 0;
  *PTR_g_dsp_boot_skip_0000519c = 0;
  return;
}



// ===== ir_receiver_init @ 0x051a0  size=56  callers=[boot_banner_and_hw_init]

void ir_receiver_init(void)

{
  GPIOPinTypeGPIOInput(PTR_GPIO_PORTE_000051d8,2);
  GPIOIntTypeSet(PTR_GPIO_PORTE_000051d8,2,1);
  *(uint *)(PTR_GPIO_PORTE_000051d8 + 0x510) = *(uint *)PTR_DAT_000051dc | 2;
  IntEnable(0x14);
  GPIOPinIntEnable(PTR_GPIO_PORTE_000051d8,2);
  PTR_DAT_000051e0[3] = 0;
  return;
}



// ===== ir_code_to_key @ 0x051e4  size=212  callers=[key_event_handler]

undefined4 ir_code_to_key(void)

{
  int iVar1;
  uint uVar2;
  
  uVar2 = (uint)*(ushort *)(PTR_DAT_000052b8 + 0x10);
  iVar1 = uVar2 - 0x757;
  if (uVar2 == 0x757) {
    return 0;
  }
  if (uVar2 < 0x758) {
    if (uVar2 == 0x735) {
      return 0xb;
    }
    if (uVar2 < 0x736) {
      if (uVar2 == 0x721) {
        return 10;
      }
      if (uVar2 < 0x722) {
        if (uVar2 == 0x70c) {
          return 0xf;
        }
        if (uVar2 == 0x720) {
          return 9;
        }
      }
      else {
        if (uVar2 == 0x732) {
          return 9;
        }
        if (uVar2 == 0x734) {
          return 10;
        }
      }
    }
    else {
      if (uVar2 == 0x73f) {
        return 2;
      }
      if (uVar2 == 0x750) {
        return 0;
      }
      if (uVar2 == 0x751) {
        return 0;
      }
      if (uVar2 == 0x752) {
        return 0;
      }
    }
  }
  else {
    if (iVar1 == 0xef) {
      return 0;
    }
    if (iVar1 < 0xf0) {
      if (iVar1 == 0xb6) {
        return 1;
      }
      if (iVar1 == 0xb9) {
        return 0xd;
      }
      if (iVar1 == 0xba) {
        return 0xe;
      }
      if (iVar1 == 0xd3) {
        return 0;
      }
    }
    else {
      if (iVar1 == 0xf8) {
        return 0;
      }
      if (uVar2 == 0x8a0) {
        return 0;
      }
      if (uVar2 == 0x8a1) {
        return 0;
      }
      if (uVar2 == 0xabf) {
        return 3;
      }
    }
  }
  return 0;
}



// ===== app_GPIOE_Handler @ 0x052bc  size=108  callers=[]

void app_GPIOE_Handler(void)

{
  undefined *puVar1;
  byte bVar2;
  int iVar3;
  int iVar4;
  
  *(undefined4 *)PTR_DAT_0000532c = *(undefined4 *)PTR_g_ms_tick_00005328;
  bVar2 = GPIOPinIntStatus(PTR_GPIO_PORTE_00005330,1);
  GPIOPinIntClear(PTR_GPIO_PORTE_00005330,bVar2);
  if ((*PTR_g_wake_flag_00005334 == '\x01') || (*PTR_g_wake_flag_00005334 == '\x02')) {
    *PTR_g_wake_flag_00005334 = 2;
  }
  else if ((bVar2 & 2) == 2) {
    iVar3 = GPIOPinRead(PTR_GPIO_PORTE_00005330,2);
    puVar1 = PTR_DAT_0000533c;
    iVar4 = *(int *)(PTR_TIMER1_00005338 + 0x48);
    *(int *)(PTR_DAT_0000533c + 0x1c) = *(int *)(PTR_DAT_0000533c + 0x18) - iVar4;
    *(int *)(puVar1 + 0x18) = iVar4;
    ir_decode_edge(*(undefined4 *)(puVar1 + 0x1c),iVar3 == 0);
  }
  return;
}



// ===== IntEnable @ 0x05340  size=148  callers=[ir_receiver_init,timers_init,uart0_init]

void IntEnable(uint param_1)

{
  uint uVar1;
  
  if (0x46 < param_1) {
    driverlib_assert_fail(s____driverlib_interrupt_c_000053d4,0x1ac);
  }
  if (param_1 == 4) {
    DAT_e000ed24 = *(uint *)PTR_DAT_000053f0 | 0x10000;
  }
  else if (param_1 == 5) {
    DAT_e000ed24 = *(uint *)PTR_DAT_000053f0 | 0x20000;
  }
  else if (param_1 == 6) {
    DAT_e000ed24 = *(uint *)PTR_DAT_000053f0 | 0x40000;
  }
  else if (param_1 == 0xf) {
    uVar1 = SYSTICK;
    SYSTICK = uVar1 | 2;
  }
  else if ((param_1 < 0x10) || (0x2f < param_1)) {
    if (0x2f < param_1) {
      *(int *)(PTR_DAT_000053f4 + 4) = 1 << (param_1 - 0x30 & 0xff);
    }
  }
  else {
    *(int *)PTR_DAT_000053f4 = 1 << (param_1 - 0x10 & 0xff);
  }
  return;
}



// ===== IntMasterEnable @ 0x053f8  size=10  callers=[boot_banner_and_hw_init]

undefined1 IntMasterEnable(void)

{
  undefined1 uVar1;
  
  uVar1 = cpu_enable_irq();
  return uVar1;
}



// ===== key_event_handler @ 0x05404  size=1996  callers=[main]

void key_event_handler(void)

{
  uint uVar1;
  undefined *puVar2;
  int iVar3;
  char local_1c [10];
  char local_12;
  char local_11;
  char local_10;
  char local_f;
  char local_e;
  char local_d;
  
  if (*PTR_DAT_00005808 == '\0') {
    if (*PTR_g_pending_key_0000580c == '\0') {
      if (PTR_DAT_00005810[10] == '\x01') {
        PTR_DAT_00005810[10] = 0;
        local_1c[0] = ir_code_to_key();
      }
      else {
        local_1c[0] = '\0';
      }
    }
    else {
      local_1c[0] = *PTR_g_pending_key_0000580c;
      *PTR_g_pending_key_0000580c = 0;
    }
    if ((local_1c[0] != '\0') && (*PTR_g_powered_on_00005814 == '\0')) {
      if (local_1c[0] == '\x03') {
        *PTR_g_source_index_00005818 = 1;
      }
      else if (local_1c[0] == '\x02') {
        *PTR_g_source_index_00005818 = 1;
      }
      local_1c[0] = '\x0f';
    }
    switch(local_1c[0]) {
    case '\x01':
      if (((*PTR_g_vol_key_enable_0000581c != '\0') &&
          (0x95 < (uint)(*(int *)PTR_g_ms_tick_00005820 - *(int *)PTR_DAT_00005824))) ||
         (*PTR_g_source_index_00005818 == '\0')) {
        *PTR_g_vol_key_enable_0000581c = 0;
        puVar2 = PTR_DAT_00005824;
        *(undefined4 *)(PTR_DAT_00005824 + -4) = *(undefined4 *)PTR_g_ms_tick_00005820;
        *(undefined4 *)puVar2 = *(undefined4 *)PTR_g_ms_tick_00005820;
        if (*PTR_g_muted_00005828 == '\0') {
          *PTR_g_muted_00005828 = 1;
          set_master_volume(0);
          set_airplay_volume(0);
        }
        else {
          *PTR_g_muted_00005828 = 0;
          set_master_volume(PTR_g_volume_per_source_0000582c[(byte)*PTR_g_source_index_00005818]);
          set_airplay_volume(PTR_g_volume_per_source_0000582c[(byte)*PTR_g_source_index_00005818]);
        }
      }
    default:
      break;
    case '\x02':
      if (*PTR_g_source_index_00005818 == '\0') {
        set_master_volume();
        *PTR_g_source_index_00005818 = 1;
        delay_ms(200);
        dsp_upload(PTR_dsp_source_switch_block_00005830,0x10);
        bco_send_cmd(0x48,0xdf,0);
        bco_wait_reg_e3(0);
        bco_send_cmd(0x48,0xe2,0);
        bco_wait_reg_e3(5);
        if (*PTR_g_muted_00005828 == '\0') {
          set_master_volume(PTR_g_volume_per_source_0000582c[(byte)*PTR_g_source_index_00005818]);
        }
        *PTR_g_airplay_playing_00005834 = 1;
        uart_printf(&DAT_00005838);
      }
      break;
    case '\x03':
      if (*PTR_g_source_index_00005818 == '\x01') {
        set_master_volume(0);
        if (*PTR_g_sys_ready_00005850 != '\0') {
          delay_ms(200);
          delay_ms(200);
          bco_send_cmd(0x48,0xde,0);
          bco_wait_reg_e3(1);
          bco_send_cmd(0x48,0xe1,0);
          bco_wait_reg_e3(4);
          bco_send_cmd(0x48,0xdf,0);
          bco_wait_reg_e3(0);
        }
        *PTR_g_source_index_00005818 = 0;
        dsp_upload(PTR_dsp_source_switch_block_00005830 + 0x10,0x10);
        delay_ms(100);
        if (*PTR_g_muted_00005828 == '\0') {
          set_master_volume(PTR_g_volume_per_source_0000582c[(byte)*PTR_g_source_index_00005818]);
        }
        *PTR_g_airplay_playing_00005834 = 0;
        *(undefined4 *)PTR_DAT_00005854 = *(undefined4 *)PTR_g_ms_tick_00005820;
        uart_printf(&DAT_00005858);
      }
      break;
    case '\x04':
      break;
    case '\x05':
      break;
    case '\x06':
      break;
    case '\a':
      break;
    case '\b':
      break;
    case '\t':
      if (*PTR_g_source_index_00005818 == '\x01') {
        bco_send_cmd(0x48,0xb0,0);
      }
      break;
    case '\n':
      if (*PTR_g_source_index_00005818 == '\x01') {
        bco_send_cmd(0x48,0xb1,0);
      }
      break;
    case '\v':
      if (*PTR_g_source_index_00005818 == '\x01') {
        bco_send_cmd(0x48,0xb3,0);
      }
      break;
    case '\r':
      if (((*PTR_g_vol_key_enable_0000581c != '\0') &&
          (0x95 < (uint)(*(int *)PTR_g_ms_tick_00005820 - *(int *)PTR_DAT_00005824))) ||
         (*PTR_g_source_index_00005818 == '\0')) {
        *PTR_g_muted_00005828 = 0;
        *PTR_g_vol_key_enable_0000581c = 0;
        puVar2 = PTR_DAT_00005824;
        *(undefined4 *)(PTR_DAT_00005824 + -4) = *(undefined4 *)PTR_g_ms_tick_00005820;
        *(undefined4 *)puVar2 = *(undefined4 *)PTR_g_ms_tick_00005820;
        if ((byte)PTR_g_volume_per_source_0000582c[(byte)*PTR_g_source_index_00005818] < 0x3f) {
          PTR_g_volume_per_source_0000582c[(byte)*PTR_g_source_index_00005818] =
               PTR_g_volume_per_source_0000582c[(byte)*PTR_g_source_index_00005818] + '\x01';
        }
        if (*PTR_g_source_index_00005818 == '\0') {
          set_master_volume(PTR_g_volume_per_source_0000582c[(byte)*PTR_g_source_index_00005818]);
        }
        set_airplay_volume(PTR_g_volume_per_source_0000582c[(byte)*PTR_g_source_index_00005818]);
      }
      break;
    case '\x0e':
      if (((*PTR_g_vol_key_enable_0000581c != '\0') &&
          (0x95 < (uint)(*(int *)PTR_g_ms_tick_00005820 - *(int *)PTR_DAT_00005824))) ||
         (*PTR_g_source_index_00005818 == '\0')) {
        *PTR_g_muted_00005828 = 0;
        *PTR_g_vol_key_enable_0000581c = 0;
        puVar2 = PTR_DAT_00005824;
        *(undefined4 *)(PTR_DAT_00005824 + -4) = *(undefined4 *)PTR_g_ms_tick_00005820;
        *(undefined4 *)puVar2 = *(undefined4 *)PTR_g_ms_tick_00005820;
        if (PTR_g_volume_per_source_0000582c[(byte)*PTR_g_source_index_00005818] != '\0') {
          PTR_g_volume_per_source_0000582c[(byte)*PTR_g_source_index_00005818] =
               PTR_g_volume_per_source_0000582c[(byte)*PTR_g_source_index_00005818] + -1;
        }
        if (*PTR_g_source_index_00005818 == '\0') {
          set_master_volume(PTR_g_volume_per_source_0000582c[(byte)*PTR_g_source_index_00005818]);
        }
        set_airplay_volume(PTR_g_volume_per_source_0000582c[(byte)*PTR_g_source_index_00005818]);
      }
      break;
    case '\x0f':
      if (*PTR_g_powered_on_00005814 == '\0') {
        GPIOPinWrite(PTR_GPIO_PORTC_00005868,0x40);
        stub_nop(0);
        boot_banner_and_hw_init();
        *PTR_g_powered_on_00005814 = 1;
        *PTR_g_wake_flag_0000586c = 0;
        *PTR_g_led_state_00005870 = 0;
        *PTR_g_bco_state_00005874 = 0;
        *PTR_g_sys_ready_00005850 = 0;
      }
      else if (*PTR_g_powered_on_00005814 != '\0') {
        uart_printf(&DAT_00005878);
        *PTR_g_powered_on_00005814 = 0;
        i2c_write_reg(0x34,5,0x9c);
        settings_save_eq_volume();
        GPIOPinWrite(PTR_GPIO_PORTC_00005868,0x40,0);
        GPIOPinWrite(PTR_GPIO_PORTC_00005868,0x80,0);
        bco_send_cmd(0xe2,0);
        delay_ms(400);
        bco_send_cmd(0x48,0x9f,0);
        delay_ms(200);
        GPIOPinWrite(PTR_GPIO_PORTE_00005888,1,0);
        GPIOPinWrite(PTR_GPIO_PORTD_0000588c,0x10,0);
        *PTR_g_led_state_00005870 = 0xd;
        *PTR_g_sys_ready_00005850 = 0;
        *(undefined4 *)PTR_DAT_00005890 = 0x20;
        GPIOPinWrite(PTR_GPIO_PORTB_00005894,8,0);
        GPIOPinWrite(PTR_GPIO_PORTB_00005894,4,0);
        GPIOPinWrite(&GPIO_PORTA,4,0);
        GPIOPinWrite(&GPIO_PORTA,0x10,0);
        GPIOPinWrite(&GPIO_PORTA,0x20,0);
        GPIOPinWrite(PTR_GPIO_PORTD_00005c7c,2,0);
        GPIOPinWrite(&GPIO_PORTA,8,0);
        GPIOPinWrite(PTR_GPIO_PORTB_00005c80,1,0);
        GPIOPinWrite(PTR_GPIO_PORTB_00005c80,2,0);
        GPIOPinWrite(PTR_GPIO_PORTE_00005c84,1,0);
        GPIOPinWrite(PTR_GPIO_PORTD_00005c7c,0x10,0);
        GPIOPinWrite(PTR_GPIO_PORTC_00005c88,0x10,0);
        stub_nop(1);
        enter_low_power();
      }
      break;
    case '\x10':
      if (*PTR_g_sys_ready_00005c8c != '\0') {
        bco_read_string(0x38,local_1c);
        if ((((local_1c[4] == '1') && (local_1c[5] == '9')) && (local_1c[6] == '2')) &&
           (((((local_1c[7] == '.' && (local_1c[8] == '1')) &&
              ((local_1c[9] == '6' && ((local_12 == '8' && (local_11 == '.')))))) &&
             (local_10 == '1')) && (((local_f == '.' && (local_e == '1')) && (local_d == '\0'))))))
        {
          bco_send_cmd(0x48,0x9f,0);
          delay_ms(200);
        }
        builtin_strncpy(local_1c,"\x01PB_CFG",7);
        bco_send_block(0x6c,local_1c,7);
        *PTR_DAT_00005c90 = 1;
        led_blink_a(1,500);
        *PTR_DAT_00005c94 = 0;
        *PTR_g_led_state_00005c98 = 6;
        uart_printf(&DAT_00005c9c);
        *(undefined4 *)(PTR_DAT_00005c90 + -0x1c) = *(undefined4 *)PTR_g_ms_tick_00005cb0;
        *PTR_DAT_00005cb4 = 0;
      }
      uart_printf(&DAT_00005cb8);
      break;
    case '\x11':
      if (*PTR_g_sys_ready_00005c8c != '\0') {
        *PTR_DAT_00005c90 = 1;
        i2c_write_reg(0x34,5,0x9c);
        bco_send_cmd(0x48,0x9e,0);
        led_blink_b(1,500);
        bco_send_cmd(0xe2,0);
        led_blink_b(1,500);
        bco_reset_pulse();
        led_blink_b(2,500);
        *PTR_DAT_00005c94 = 2;
        *PTR_g_led_state_00005c98 = 0;
        *PTR_g_bco_state_00005ccc = 0;
        *PTR_g_sys_ready_00005c8c = 0;
        *PTR_g_adhoc_request_00005cd0 = 1;
        uart_printf(&DAT_00005cd4);
      }
      uart_printf(s_JB_key_enable1_00005ce4);
      break;
    case '\x12':
      break;
    case '\x13':
      break;
    case '\x14':
      break;
    case '\x15':
      if (*PTR_g_sys_ready_00005c8c != '\0') {
        led_amber_on();
        eeprom_clear();
        set_master_volume(PTR_g_volume_per_source_00005d1c[(byte)*PTR_g_source_index_00005d20]);
        bco_send_cmd(0x48,0x9e,0);
        delay_ms(400);
        bco_send_cmd(0x28,0x24,0x21);
        delay_ms(400);
        led_blink_a(2,0xfa);
        bco_send_cmd(0xe2,0);
        delay_ms(400);
        bco_send_cmd(0x48,0x9f,0);
        delay_ms(400);
        *PTR_g_led_state_00005c98 = 0;
        boot_banner_and_hw_init();
        *PTR_g_bco_state_00005ccc = 0;
        *PTR_g_sys_ready_00005c8c = 0;
        uart_printf(&DAT_00005d24);
      }
      uart_printf(s_Reset1_00005d2c);
      break;
    case '\x16':
      if (*PTR_g_sys_ready_00005c8c != '\0') {
        dsp_upload(PTR_DAT_00005cf8,0x48);
        set_master_volume(0x3f);
        builtin_strncpy(local_1c,"NONE",4);
        bco_send_block(0x5c,local_1c,4);
        delay_ms(100);
        builtin_strncpy(local_1c,"HStest2AP",9);
        bco_send_block(0x5e,local_1c,9);
        led_amber_on();
        delay_ms(400);
        bco_send_cmd(0xe2,0);
        delay_ms(400);
        *PTR_g_dsp_boot_skip_00005cfc = 1;
        *PTR_g_bco_state_00005ccc = 0;
        *PTR_g_sys_ready_00005c8c = 0;
        *(undefined4 *)PTR_g_led_period_ms_00005d00 = 0x3e;
        *PTR_g_led_state_00005c98 = 0;
        bco_reset_pulse();
        delay_ms(400);
        uart_printf(&DAT_00005d04);
        SysCtlPeripheralDisable(DAT_00005d14);
        GPIOPinTypeGPIOInput(&GPIO_PORTA,1);
        DAT_40004510 = *(uint *)PTR_DAT_00005d18 | 1;
        GPIOPinTypeGPIOOutput(&GPIO_PORTA,2);
        uVar1 = DAT_40004510;
        DAT_40004510 = uVar1 | 2;
        GPIOPinWrite(&GPIO_PORTA,2,0);
        iVar3 = GPIOPinRead(&GPIO_PORTA,1);
        while (iVar3 != 0) {
          GPIOPinWrite(PTR_GPIO_PORTC_00005c88,0x80);
        }
        uart0_init();
      }
      break;
    case '\x17':
      break;
    case '\x18':
      bco_write_cne(PTR_DAT_00005d40,s_TELNET_00005d38);
      delay_ms(200);
      bco_reset_pulse();
      *PTR_g_led_state_00005c98 = 0;
      *(undefined4 *)PTR_g_led_period_ms_00005d00 = 0x3e;
      *PTR_g_bco_state_00005ccc = 0;
      *PTR_g_sys_ready_00005c8c = 0;
      *PTR_DAT_00005d44 = 1;
    }
  }
  return;
}



// ===== status_led_and_aux_task @ 0x05d48  size=1154  callers=[main]

void status_led_and_aux_task(void)

{
  undefined *puVar1;
  int iVar2;
  
  if (1000 < (uint)(*(int *)PTR_g_ms_tick_0000613c - *(int *)PTR_DAT_00006140)) {
    *PTR_g_vol_key_enable_00006144 = 1;
  }
  iVar2 = GPIOPinRead(PTR_GPIO_PORTE_00006148,4);
  if ((iVar2 != 0) && (*PTR_g_source_index_0000614c == '\x01')) {
    if (*PTR_g_airplay_playing_00006150 == '\0') {
      *PTR_g_pending_key_00006154 = 3;
    }
    else if (*PTR_g_led_state_00006158 != '\x02') {
      *PTR_g_pending_key_00006154 = 3;
    }
  }
  if ((*PTR_DAT_0000615c == '\x01') &&
     (DAT_00006160 < (uint)(*(int *)PTR_g_ms_tick_0000613c - *(int *)(PTR_DAT_00006140 + 0x28)))) {
    *PTR_DAT_0000615c = 0;
    *PTR_g_led_state_00006158 = 0xc;
    *(undefined4 *)PTR_g_led_period_ms_00006164 = 0x3e;
  }
  puVar1 = PTR_DAT_00006140;
  if (s_Beep_switch_enable__x_000061a4 + 4 <
      (char *)(*(int *)PTR_g_ms_tick_0000613c - *(int *)(PTR_DAT_00006140 + -8))) {
    PTR_DAT_00006140[0x18] = 1;
    *(undefined4 *)(puVar1 + -8) = *(undefined4 *)PTR_g_ms_tick_0000613c;
  }
  if (10000 < (uint)(*(int *)PTR_g_ms_tick_0000613c - *(int *)(PTR_DAT_00006140 + -4))) {
    *PTR_DAT_00006168 = 2;
    *(undefined4 *)(PTR_DAT_00006140 + -4) = *(undefined4 *)PTR_g_ms_tick_0000613c;
  }
  if ((uint)(*(int *)PTR_g_ms_tick_0000613c - *(int *)(PTR_DAT_00006140 + -0x10)) <
      *(uint *)PTR_g_led_period_ms_00006164) {
    return;
  }
  *(undefined4 *)(PTR_DAT_00006140 + -0x10) = *(undefined4 *)PTR_g_ms_tick_0000613c;
  switch(*PTR_g_led_state_00006158) {
  case 0:
  case 1:
  case 9:
    *PTR_g_led_beep_state_00006174 = 0;
    if (*PTR_DAT_000061c8 == '\0') {
      if (PTR_DAT_00006140[0x19] == '\0') {
        GPIOPinWrite(PTR_GPIO_PORTD_0000616c,0x80,0);
        GPIOPinWrite(PTR_GPIO_PORTC_00006170,0x40,0);
        GPIOPinWrite(PTR_GPIO_PORTC_00006170,0x80,0);
        PTR_DAT_00006140[0x19] = 1;
      }
      else {
        GPIOPinWrite(PTR_GPIO_PORTD_0000616c,0x80,0);
        GPIOPinWrite(PTR_GPIO_PORTC_00006170,0x40);
        GPIOPinWrite(PTR_GPIO_PORTC_00006170,0x80,0);
        PTR_DAT_00006140[0x19] = 0;
      }
    }
    else if (PTR_DAT_00006140[0x60] == '\0') {
      GPIOPinWrite(PTR_GPIO_PORTD_0000616c,0x80,0);
      GPIOPinWrite(PTR_GPIO_PORTC_00006170,0x40);
      GPIOPinWrite(PTR_GPIO_PORTC_00006170,0x80,0);
      PTR_DAT_00006140[0x60] = 2;
    }
    else {
      GPIOPinWrite(PTR_GPIO_PORTD_0000616c,0x80,0);
      GPIOPinWrite(PTR_GPIO_PORTC_00006170,0x40,0);
      GPIOPinWrite(PTR_GPIO_PORTC_00006170,0x80);
      PTR_DAT_00006140[0x60] = 0;
    }
    break;
  case 2:
  case 5:
  case 8:
  case 0xb:
    GPIOPinWrite(PTR_GPIO_PORTD_0000616c,0x80,0);
    GPIOPinWrite(PTR_GPIO_PORTC_00006170,0x40);
    GPIOPinWrite(PTR_GPIO_PORTC_00006170,0x80,0);
    if (*PTR_g_led_beep_state_00006174 != '\x02') {
      uart_printf(&DAT_00006178);
      uart_printf(s_LED_State__x_00006194,*PTR_g_led_state_00006158);
      uart_printf(s_Beep_switch_enable__x_000061a4,PTR_DAT_00006140[0x18]);
      if (PTR_DAT_00006140[0x18] != '\0') {
        PTR_DAT_00006140[0x56] = 0;
        set_master_volume();
        delay_ms(100);
        dsp_upload(PTR_DAT_000061bc,0x10);
        delay_ms(100);
        if (*PTR_g_muted_000061c0 == '\0') {
          set_master_volume(0x1e);
        }
        delay_ms(200);
        set_master_volume(0);
        delay_ms(100);
        PTR_DAT_00006140[0x56] = 1;
        if (*PTR_g_source_index_0000614c == '\0') {
          dsp_upload(PTR_DAT_000061bc + -0x10,0x10);
        }
        else {
          dsp_upload(PTR_DAT_000061bc + -0x20,0x10);
        }
        delay_ms(100);
        if (*PTR_g_muted_000061c0 == '\0') {
          set_master_volume(PTR_g_volume_per_source_000061c4[(byte)*PTR_g_source_index_0000614c]);
        }
        puVar1 = PTR_DAT_00006140;
        PTR_DAT_00006140[0x18] = 0;
        *(undefined4 *)(puVar1 + -8) = *(undefined4 *)PTR_g_ms_tick_0000613c;
      }
      *PTR_g_led_beep_state_00006174 = 2;
    }
    break;
  case 3:
    *PTR_g_led_beep_state_00006174 = 0;
    if (PTR_DAT_00006140[0x19] == '\0') {
      GPIOPinWrite(PTR_GPIO_PORTD_0000616c,0x80,0);
      GPIOPinWrite(PTR_GPIO_PORTC_00006170,0x40,0);
      GPIOPinWrite(PTR_GPIO_PORTC_00006170,0x80,0);
      PTR_DAT_00006140[0x19] = 1;
    }
    else {
      GPIOPinWrite(PTR_GPIO_PORTD_0000616c,0x80,0);
      GPIOPinWrite(PTR_GPIO_PORTC_00006170,0x40);
      GPIOPinWrite(PTR_GPIO_PORTC_00006170,0x80);
      PTR_DAT_00006140[0x19] = 0;
    }
    break;
  case 4:
    goto LAB_00006104;
  case 6:
    *PTR_g_led_beep_state_00006174 = 0;
    if (PTR_DAT_00006140[0x60] == '\0') {
      GPIOPinWrite(PTR_GPIO_PORTD_0000616c,0x80,0);
      GPIOPinWrite(PTR_GPIO_PORTC_00006170,0x40);
      GPIOPinWrite(PTR_GPIO_PORTC_00006170,0x80,0);
      PTR_DAT_00006140[0x60] = 1;
    }
    else if (PTR_DAT_00006140[0x60] == '\x01') {
      GPIOPinWrite(PTR_GPIO_PORTD_0000616c,0x80,0);
      GPIOPinWrite(PTR_GPIO_PORTC_00006170,0x40,0);
      GPIOPinWrite(PTR_GPIO_PORTC_00006170,0x80);
      PTR_DAT_00006140[0x60] = 2;
    }
    else {
      GPIOPinWrite(PTR_GPIO_PORTD_0000616c,0x80,0);
      GPIOPinWrite(PTR_GPIO_PORTC_00006170,0x40,0);
      GPIOPinWrite(PTR_GPIO_PORTC_00006170,0x80);
      PTR_DAT_00006140[0x60] = 0;
    }
    break;
  case 7:
LAB_00006104:
    *PTR_g_led_beep_state_00006174 = 0;
    if (PTR_DAT_00006140[0x19] == '\0') {
      GPIOPinWrite(PTR_GPIO_PORTD_00006268,0x80,0);
      GPIOPinWrite(PTR_GPIO_PORTC_0000626c,0x40,0);
      GPIOPinWrite(PTR_GPIO_PORTC_0000626c,0x80);
      *PTR_DAT_00006270 = 1;
    }
    else {
      GPIOPinWrite(PTR_GPIO_PORTD_0000616c,0x80,0);
      GPIOPinWrite(PTR_GPIO_PORTC_00006170,0x40,0);
      GPIOPinWrite(PTR_GPIO_PORTC_00006170,0x80);
      PTR_DAT_00006140[0x19] = 0;
    }
    if (10000 < (uint)(*(int *)PTR_g_ms_tick_00006274 - *(int *)PTR_DAT_00006278)) {
      *PTR_g_led_state_0000627c = 0;
    }
    break;
  case 10:
    goto LAB_0000620c;
  case 0xc:
LAB_0000620c:
    *PTR_g_led_beep_state_00006280 = 0;
    if (*PTR_DAT_00006270 == '\0') {
      GPIOPinWrite(PTR_GPIO_PORTD_00006268,0x80,0);
      GPIOPinWrite(PTR_GPIO_PORTC_0000626c,0x40,0);
      GPIOPinWrite(PTR_GPIO_PORTC_0000626c,0x80,0);
      *PTR_DAT_00006270 = 1;
    }
    else {
      GPIOPinWrite(PTR_GPIO_PORTD_00006268,0x80,0);
      GPIOPinWrite(PTR_GPIO_PORTC_0000626c,0x40);
      GPIOPinWrite(PTR_GPIO_PORTC_0000626c,0x80);
      *PTR_DAT_00006270 = 0;
    }
    break;
  case 0xd:
    GPIOPinWrite(PTR_GPIO_PORTD_0000616c,0x80,0);
    GPIOPinWrite(PTR_GPIO_PORTC_00006170,0x40,0);
    GPIOPinWrite(PTR_GPIO_PORTC_00006170,0x80,0);
  }
  return;
}



// ===== led_amber_on @ 0x06284  size=34  callers=[key_event_handler]

void led_amber_on(void)

{
  GPIOPinWrite(PTR_GPIO_PORTD_000062a8,0x80,0);
  GPIOPinWrite(PTR_GPIO_PORTC_000062ac,0x40);
  GPIOPinWrite(PTR_GPIO_PORTC_000062ac,0x80,0);
  return;
}



// ===== led_blink_a @ 0x062b0  size=128  callers=[key_event_handler]

void led_blink_a(int param_1,undefined2 param_2)

{
  uint uVar1;
  
  for (uVar1 = 0; (int)uVar1 < param_1; uVar1 = uVar1 + 1 & 0xff) {
    GPIOPinWrite(PTR_GPIO_PORTD_00006330,0x80,0);
    GPIOPinWrite(PTR_GPIO_PORTC_00006334,0x40,0);
    GPIOPinWrite(PTR_GPIO_PORTC_00006334,0x80);
    delay_ms(param_2);
    GPIOPinWrite(PTR_GPIO_PORTD_00006330,0x80,0);
    GPIOPinWrite(PTR_GPIO_PORTC_00006334,0x40);
    GPIOPinWrite(PTR_GPIO_PORTC_00006334,0x80,0);
    delay_ms(param_2);
    GPIOPinWrite(PTR_GPIO_PORTD_00006330,0x80,0);
    GPIOPinWrite(PTR_GPIO_PORTC_00006334,0x40,0);
    GPIOPinWrite(PTR_GPIO_PORTC_00006334,0x80);
    delay_ms(param_2);
  }
  return;
}



// ===== led_blink_b @ 0x06338  size=92  callers=[key_event_handler]

void led_blink_b(int param_1,undefined2 param_2)

{
  uint uVar1;
  
  for (uVar1 = 0; (int)uVar1 < param_1; uVar1 = uVar1 + 1 & 0xff) {
    GPIOPinWrite(PTR_GPIO_PORTD_00006394,0x80,0);
    GPIOPinWrite(PTR_GPIO_PORTC_00006398,0x40,0);
    GPIOPinWrite(PTR_GPIO_PORTC_00006398,0x80);
    delay_ms(param_2);
    GPIOPinWrite(PTR_GPIO_PORTD_00006394,0x80,0);
    GPIOPinWrite(PTR_GPIO_PORTC_00006398,0x40);
    GPIOPinWrite(PTR_GPIO_PORTC_00006398,0x80,0);
    delay_ms(param_2);
  }
  return;
}



// ===== app_GPIOB_Handler @ 0x0639c  size=36  callers=[]

void app_GPIOB_Handler(void)

{
  undefined1 uVar1;
  
  uVar1 = GPIOPinIntStatus(PTR_GPIO_PORTB_000063c0,1);
  if (*PTR_g_wake_flag_000063c4 == '\x01') {
    *PTR_g_wake_flag_000063c4 = 2;
  }
  GPIOPinIntClear(PTR_GPIO_PORTB_000063c0,uVar1);
  return;
}



// ===== iap_state_machine @ 0x063c8  size=288  callers=[iap_frame_dispatch]

void iap_state_machine(void)

{
  undefined1 local_18;
  undefined1 local_17;
  undefined1 local_16;
  undefined1 local_15;
  undefined1 local_14;
  undefined1 local_13;
  undefined1 local_12;
  undefined1 local_11;
  undefined1 local_10;
  undefined1 local_f;
  undefined1 local_e;
  undefined1 local_d;
  undefined1 local_c;
  undefined1 local_b;
  undefined1 local_a;
  undefined1 local_9;
  
  switch(PTR_g_iap_rx_00006500[10]) {
  case 0:
    local_18 = 3;
    local_17 = 1;
    local_16 = 1;
    local_15 = 2;
    iap_send_packet(&local_18,4);
    break;
  case 2:
    break;
  case 5:
    break;
  case 6:
    local_18 = 9;
    local_17 = 7;
    local_16 = 0;
    local_15 = 0;
    local_14 = 0;
    local_13 = 0;
    local_12 = 1;
    local_11 = 0x93;
    local_10 = 0xe0;
    local_f = 0x27;
    iap_send_packet(&local_18,10);
    break;
  case 8:
    local_18 = 0xf;
    local_17 = 9;
    local_16 = 0x48;
    local_15 = 0x41;
    local_14 = 0x56;
    local_13 = 0x2f;
    local_12 = 0x44;
    local_11 = 0x53;
    local_10 = 0x39;
    local_f = 0x38;
    local_e = 0x30;
    local_d = 0x30;
    local_c = 0x57;
    local_b = 0x2f;
    local_a = 0x31;
    local_9 = 0x32;
    iap_send_packet(&local_18,0x10);
    break;
  case 0xb:
    break;
  case 0xc:
    break;
  case 0xe:
    break;
  case 0x10:
    iap_report_capabilities(PTR_g_iap_rx_00006500[0xb]);
    break;
  case 0x12:
    iap_report_settings(PTR_g_iap_rx_00006500[0xb]);
    break;
  case 0x14:
    remote_settings_cmd(PTR_g_iap_rx_00006500 + 0xb);
    if ((PTR_g_iap_rx_00006500[0xb] != '\x01') || (PTR_g_iap_rx_00006500[0xd] != '\x05')) {
      iap_report_settings(PTR_g_iap_rx_00006500[0xb]);
    }
  }
  return;
}



// ===== bco_read_register @ 0x06504  size=166  callers=[bco_wait_reg_e3,module_poll]

void bco_read_register(undefined4 param_1,char *param_2)

{
  char cVar1;
  int iVar2;
  byte unaff_r6;
  
  delay_ms(2);
  GPIOPinWrite(PTR_GPIO_PORTC_000065ac,0x10,0);
  *PTR_g_module_cs_idle_000065b0 = 0;
  delay_ms(2);
  bco_spi_byte_escaped(1);
  bco_spi_byte_escaped(param_1);
  bco_spi_byte_escaped(0);
  bco_spi_byte_escaped(0);
  do {
    cVar1 = bco_read_byte();
    *param_2 = cVar1;
    unaff_r6 = unaff_r6 + 1;
    delay_ms(1);
    if (0x40 < unaff_r6) break;
    iVar2 = GPIOPinRead(PTR_GPIO_PORTB_000065b4,0x40);
    if (iVar2 == 0) {
      GPIOPinWrite(PTR_GPIO_PORTC_000065ac,0x10);
      return;
    }
  } while (*param_2 == -1);
  *param_2 = *param_2;
  cVar1 = bco_read_byte();
  param_2[1] = cVar1;
  cVar1 = bco_read_byte();
  param_2[2] = cVar1;
  cVar1 = bco_read_byte();
  param_2[3] = cVar1;
  delay_ms(2);
  GPIOPinWrite(PTR_GPIO_PORTC_000065ac,0x10);
  *PTR_g_module_cs_idle_000065b0 = 1;
  return;
}



// ===== bco_message_handler @ 0x065b8  size=1008  callers=[bco_init_state_machine]

void bco_message_handler(void)

{
  ushort uVar1;
  bool bVar2;
  bool bVar3;
  undefined *puVar4;
  undefined1 uVar5;
  int iVar6;
  undefined4 uVar7;
  uint uVar8;
  int iVar9;
  uint uVar10;
  uint uVar11;
  
  uVar8 = 0;
  bVar3 = true;
  bVar2 = false;
  iVar9 = 0;
  uVar10 = 0;
  iVar6 = GPIOPinRead(PTR_GPIO_PORTC_000069a8,0x20);
  if (iVar6 != 0) {
    delay_ms(2);
    GPIOPinWrite(PTR_GPIO_PORTC_000069a8,0x10,0);
    *PTR_g_module_cs_idle_000069ac = 0;
    delay_ms(2);
    bco_spi_byte_escaped(1);
    bco_spi_byte_escaped(0);
    bco_spi_byte_escaped(0);
    bco_spi_byte_escaped(0);
    do {
      uVar5 = bco_read_byte();
      *PTR_g_spi_rx_buf_000069b0 = uVar5;
      uVar8 = uVar8 + 1;
      delay_ms(2);
      if (0x40 < uVar8) break;
      iVar6 = GPIOPinRead(PTR_GPIO_PORTB_000069b4,0x40);
      if (iVar6 == 0) {
        GPIOPinWrite(PTR_GPIO_PORTC_000069a8,0x10);
        return;
      }
    } while (*PTR_g_spi_rx_buf_000069b0 == -1);
    if (*PTR_g_spi_rx_buf_000069b0 == '\x01') {
      uVar5 = bco_read_byte();
      PTR_g_spi_rx_buf_000069b0[1] = uVar5;
      uVar5 = bco_read_byte();
      PTR_g_spi_rx_buf_000069b0[2] = uVar5;
      uVar5 = bco_read_byte();
      puVar4 = PTR_g_spi_rx_buf_000069b0;
      PTR_g_spi_rx_buf_000069b0[3] = uVar5;
      uart_printf(&DAT_000069b8,puVar4[1],puVar4[2],puVar4[3]);
      if (((PTR_g_spi_rx_buf_000069b0[1] != '\x11') && (PTR_g_spi_rx_buf_000069b0[1] == 'j')) &&
         ((uart_printf(s_WPS_JB_State__d_000069ec,PTR_g_spi_rx_buf_000069b0[3]),
          PTR_g_spi_rx_buf_000069b0[3] != '@' && (PTR_g_spi_rx_buf_000069b0[3] != '0')))) {
        if (((byte)PTR_g_spi_rx_buf_000069b0[3] < 0x31) ||
           (0x35 < (byte)PTR_g_spi_rx_buf_000069b0[3])) {
          if ((PTR_g_spi_rx_buf_000069b0[3] == 'A') || (PTR_g_spi_rx_buf_000069b0[3] == 'B')) {
            *PTR_DAT_00006a0c = 0;
          }
        }
        else {
          *PTR_g_led_state_00006a00 = 7;
          *(undefined4 *)PTR_DAT_00006a08 = *(undefined4 *)PTR_g_ms_tick_00006a04;
        }
      }
    }
    else if (*PTR_g_spi_rx_buf_000069b0 == '\x03') {
      uVar5 = bco_read_byte();
      PTR_g_spi_rx_buf_000069b0[1] = uVar5;
      uVar5 = bco_read_byte();
      PTR_g_spi_rx_buf_000069b0[2] = uVar5;
      uVar5 = bco_read_byte();
      puVar4 = PTR_g_spi_rx_buf_000069b0;
      PTR_g_spi_rx_buf_000069b0[3] = uVar5;
      uVar1 = *(ushort *)(puVar4 + 2);
      if (0x255 < uVar1) {
        GPIOPinWrite(PTR_GPIO_PORTC_000069a8,0x10);
        return;
      }
      if (PTR_g_spi_rx_buf_000069b0[1] != 'G') {
        uart_printf(&DAT_00006a10,PTR_g_spi_rx_buf_000069b0[1],PTR_g_spi_rx_buf_000069b0[2]);
      }
      for (uVar8 = 0; uVar8 < uVar1; uVar8 = uVar8 + 1) {
        uVar7 = bco_read_byte();
        if (uVar8 < 0xf0) {
          PTR_g_spi_rx_buf_000069b0[uVar8 + 4] = (char)uVar7;
        }
        if (PTR_g_spi_rx_buf_000069b0[1] == 'x') {
          if (uVar10 < 0xf0) {
            uVar10 = uVar10 + 1;
          }
        }
        else if (PTR_g_spi_rx_buf_000069b0[1] != 'G') {
          uart_printf(s_VR__d__0x_x__00006a28,uVar8,uVar7);
        }
      }
      if (PTR_g_spi_rx_buf_000069b0[1] != 'G') {
        uart_printf(&DAT_00006a38);
      }
      if (uVar8 < 0xf1) {
        PTR_g_spi_rx_buf_000069b0[uVar8 + 4] = 0;
      }
      puVar4 = PTR_g_volume_per_source_00006a44;
      if (PTR_g_spi_rx_buf_000069b0[1] == '@') {
        if ((((PTR_g_spi_rx_buf_000069b0[4] == '\x03') && (PTR_g_spi_rx_buf_000069b0[5] == '\x03'))
            && (PTR_g_spi_rx_buf_000069b0[6] == '\x01')) && (*PTR_DAT_00006a3c != '\0')) {
          if ((byte)PTR_g_spi_rx_buf_000069b0[7] < 0xf0) {
            if ((byte)PTR_g_spi_rx_buf_000069b0[7] < 0x24) {
              PTR_g_volume_per_source_00006a44[1] =
                   (char)((int)(0x24 - (uint)(byte)PTR_g_spi_rx_buf_000069b0[7]) / 3) + '3';
              uart_printf(&DAT_00006a4c,puVar4[1]);
              bVar2 = true;
            }
            else {
              PTR_g_volume_per_source_00006a44[1] =
                   (char)(((0xf0 - (uint)(byte)PTR_g_spi_rx_buf_000069b0[7]) +
                           ((uint)((int)(0xf0 - (uint)(byte)PTR_g_spi_rx_buf_000069b0[7]) >> 0x1f)
                           >> 0x1e) & 0x3ff) >> 2);
              uart_printf(&DAT_00006a4c,puVar4[1]);
              bVar2 = true;
            }
          }
          else if (*PTR_g_muted_00006a40 == '\0') {
            PTR_g_volume_per_source_00006a44[1] = 0;
            bVar2 = true;
          }
          else {
            *PTR_g_vol_key_enable_00006a48 = 1;
          }
          *PTR_DAT_00006a3c = 0;
          uart_printf(s_AirPlay_Get_Volume_data__x_00006a68,PTR_g_spi_rx_buf_000069b0[7]);
        }
        if (((PTR_g_spi_rx_buf_000069b0[4] == '\x03') && (PTR_g_spi_rx_buf_000069b0[5] == '\x01'))
           && (PTR_g_spi_rx_buf_000069b0[6] == '\x01')) {
          if (PTR_g_spi_rx_buf_000069b0[7] == '\0') {
            iVar9 = 1;
            *PTR_DAT_00006a3c = 1;
          }
          else if (PTR_g_spi_rx_buf_000069b0[7] == '\x03') {
            iVar9 = 2;
          }
        }
      }
      else if (PTR_g_spi_rx_buf_000069b0[1] == 'G') {
        for (uVar8 = 0; uVar8 < 0x28; uVar8 = uVar8 + 1) {
          if (PTR_DAT_00006a3c[uVar8 - 0x2e] != PTR_g_spi_rx_buf_000069b0[uVar8 + 4]) {
            bVar3 = false;
            break;
          }
        }
        if (bVar3) {
          for (uVar11 = 0; bVar3 = true, uVar11 < 4; uVar11 = uVar11 + 1) {
            if (PTR_DAT_00006a3c[uVar11 - 6] != PTR_g_spi_rx_buf_000069b0[uVar8 + 4 + uVar11]) {
              bVar3 = false;
              break;
            }
          }
          if (bVar3) {
            *PTR_DAT_00006a88 = 1;
            *PTR_g_airplay_playing_00006a8c = 1;
            uart_printf(&DAT_00006a90);
          }
          else {
            *PTR_DAT_00006a88 = 1;
            *PTR_g_airplay_playing_00006a8c = 0;
            uart_printf(s____________AirPlay_Stop__________00006ab8);
          }
        }
      }
    }
    else {
      uart_printf(s_BCo_SPI_Crashed_00006adc);
    }
    delay_ms(2);
    GPIOPinWrite(PTR_GPIO_PORTC_000069a8,0x10);
    *PTR_g_module_cs_idle_000069ac = 1;
  }
  if ((bVar2) && (*PTR_g_source_index_00006af0 != '\0')) {
    if ((*PTR_g_muted_00006a40 != '\0') ||
       ((ushort)(byte)PTR_g_volume_per_source_00006a44[1] != *(ushort *)PTR_g_volume_u16_00006af4))
    {
      set_master_volume(PTR_g_volume_per_source_00006a44[1]);
      *PTR_g_muted_00006a40 = 0;
      uart_printf(&DAT_00006af8);
    }
    *PTR_g_vol_key_enable_00006a48 = 1;
  }
  if (*PTR_g_airplay_playing_00006a8c != '\0') {
    auto_switch_to_airplay();
  }
  puVar4 = PTR_g_spi_rx_buf_000069b0;
  if (iVar9 == 1) {
    *PTR_g_spi_rx_buf_000069b0 = 3;
    puVar4[1] = 1;
    puVar4[2] = 1;
    puVar4[3] = 2;
    bco_send_block(0x40,puVar4,4);
  }
  else if (iVar9 == 2) {
    *PTR_g_spi_rx_buf_000069b0 = 3;
    puVar4[1] = 1;
    puVar4[2] = 1;
    puVar4[3] = 4;
    bco_send_block(0x40,puVar4,4);
  }
  iVar6 = 0;
  for (; uVar10 != 0; uVar10 = uVar10 - 1) {
    iap_rx_byte(PTR_g_spi_rx_buf_000069b0[iVar6 + 4]);
    iVar6 = iVar6 + 1;
  }
  return;
}



// ===== bco_read_string @ 0x06b0c  size=210  callers=[bco_get_cne,iap_report_settings,key_event_handler,module_poll]

void bco_read_string(undefined1 param_1,char *param_2)

{
  char cVar1;
  uint uVar2;
  int iVar3;
  uint unaff_r8;
  uint uVar4;
  
  delay_ms(2);
  GPIOPinWrite(PTR_GPIO_PORTC_00006be0,0x10,0);
  *PTR_g_module_cs_idle_00006be4 = 0;
  delay_ms(2);
  bco_spi_byte_escaped(3);
  bco_spi_byte_escaped(param_1);
  bco_spi_byte_escaped(0);
  bco_spi_byte_escaped(0);
  do {
    cVar1 = bco_read_byte();
    *param_2 = cVar1;
    unaff_r8 = unaff_r8 + 1;
    delay_ms(2);
    if (0x40 < unaff_r8) break;
    iVar3 = GPIOPinRead(PTR_GPIO_PORTB_00006be8,0x40);
    if (iVar3 == 0) {
      GPIOPinWrite(PTR_GPIO_PORTC_00006be0,0x10);
      return;
    }
  } while (*param_2 == -1);
  cVar1 = bco_read_byte();
  param_2[1] = cVar1;
  uVar2 = bco_read_byte();
  param_2[2] = (char)uVar2;
  iVar3 = bco_read_byte();
  param_2[3] = (char)iVar3;
  uVar2 = uVar2 | iVar3 << 8;
  if (uVar2 < 100) {
    for (uVar4 = 0; uVar4 < uVar2; uVar4 = uVar4 + 1) {
      cVar1 = bco_read_byte();
      param_2[uVar4 + 4] = cVar1;
    }
  }
  delay_ms(2);
  GPIOPinWrite(PTR_GPIO_PORTC_00006be0,0x10);
  *PTR_g_module_cs_idle_00006be4 = 1;
  return;
}



// ===== ir_decode_edge @ 0x06bec  size=518  callers=[app_GPIOE_Handler]

void ir_decode_edge(uint param_1,int param_2)

{
  short sVar1;
  bool bVar2;
  bool bVar3;
  bool bVar4;
  undefined *puVar5;
  undefined *puVar6;
  short sVar7;
  
  puVar5 = PTR_DAT_00006df4;
  bVar4 = false;
  if ((param_1 < 0x12df) || (0x1eab < param_1)) {
    bVar2 = false;
  }
  else {
    bVar2 = true;
  }
  if ((param_1 < 0x2cd3) || (0x389f < param_1)) {
    bVar3 = false;
  }
  else {
    bVar3 = true;
  }
  if (PTR_DAT_00006df4[3] == '\0') {
    if (param_2 == 0) {
      *(undefined4 *)(PTR_DAT_00006df4 + 0xc) = 0;
    }
    else {
      PTR_DAT_00006df4[3] = 1;
    }
  }
  else if (PTR_DAT_00006df4[3] == '\x01') {
    *(undefined2 *)PTR_DAT_00006df4 = 0;
    puVar5[2] = 0;
    puVar5[3] = 2;
    puVar6 = PTR_DAT_00006df8;
    puVar5 = PTR_DAT_00006df4;
    if (bVar2) {
      *(undefined2 *)PTR_DAT_00006df8 = 0;
      puVar6[2] = 0;
    }
    else if (bVar3) {
      *(undefined2 *)PTR_DAT_00006df8 = 1;
      puVar6[2] = 0x40;
    }
    else {
      PTR_DAT_00006df4[3] = 0;
      *(undefined4 *)(puVar5 + 0xc) = 0;
    }
  }
  else {
    if (*(short *)PTR_DAT_00006df8 == 0) {
      if (bVar2) {
        *(undefined2 *)PTR_DAT_00006df8 = 1;
      }
      else {
        bVar4 = true;
      }
    }
    else {
      *(short *)PTR_DAT_00006df4 = *(short *)PTR_DAT_00006df4 << 1;
      if (param_2 == 0) {
        *(ushort *)puVar5 = *(ushort *)puVar5 | 1;
      }
      PTR_DAT_00006df4[2] = PTR_DAT_00006df4[2] + '\x01';
      if (bVar2) {
        *(undefined2 *)PTR_DAT_00006df8 = 0;
      }
      else if (!bVar3) {
        bVar4 = true;
      }
    }
    puVar5 = PTR_DAT_00006df4;
    if (((PTR_DAT_00006df4[2] == '\f') && (param_2 == 0)) && (*(short *)PTR_DAT_00006df8 != 0)) {
      *(short *)PTR_DAT_00006df4 = *(short *)PTR_DAT_00006df4 << 1;
      puVar5[2] = 0xd;
    }
    puVar5 = PTR_DAT_00006df4;
    if (bVar4) {
      PTR_DAT_00006df4[3] = 0;
      if (param_2 != 0) {
        puVar5[3] = 1;
      }
    }
    else if (PTR_DAT_00006df4[2] == '\r') {
      sVar7 = (*(ushort *)PTR_DAT_00006df4 & 0x7c0) * 2;
      sVar1 = *(short *)(PTR_DAT_00006df4 + 0x14);
      *(short *)(PTR_DAT_00006df4 + 0x14) = (short)((*(ushort *)PTR_DAT_00006df4 & 0xfff) >> 0xb);
      puVar6 = PTR_DAT_00006df4;
      if ((*(short *)(puVar5 + 0x14) == sVar1) &&
         ((ushort)((*(ushort *)puVar5 & 0x3f) + (ushort)(byte)PTR_DAT_00006df8[2] + sVar7) ==
          *(short *)(PTR_DAT_00006df4 + 0x10))) {
        if ((*(short *)(PTR_DAT_00006df4 + 0x10) == 0x810) ||
           (*(short *)(PTR_DAT_00006df4 + 0x10) == 0x811)) {
          *(short *)(PTR_DAT_00006df4 + 0x16) = *(short *)(PTR_DAT_00006df4 + 0x16) + 1;
          if (3 < *(ushort *)(puVar6 + 0x16)) {
            *(undefined2 *)(puVar6 + 0x16) = 4;
            puVar6[10] = 1;
          }
        }
      }
      else {
        *(ushort *)(PTR_DAT_00006df4 + 0x10) =
             (*(ushort *)PTR_DAT_00006df4 & 0x3f) + (ushort)(byte)PTR_DAT_00006df8[2] + sVar7;
        puVar6[10] = 1;
        *(undefined2 *)(puVar6 + 0x16) = 0;
      }
      PTR_DAT_00006df4[3] = 0;
    }
  }
  return;
}



// ===== iap_report_settings @ 0x06dfc  size=988  callers=[iap_state_machine]

void iap_report_settings(undefined4 param_1)

{
  undefined1 local_1c;
  undefined1 local_1b;
  undefined1 local_1a;
  undefined1 local_19;
  char local_18;
  undefined1 local_17;
  char local_16;
  undefined1 local_15;
  undefined1 local_14;
  undefined1 local_13;
  undefined1 local_12;
  undefined1 local_11;
  undefined1 local_10;
  undefined1 local_f;
  undefined1 local_e;
  
  switch(param_1) {
  case 0:
    local_1c = 4;
    local_1b = 0x13;
    local_1a = 0;
    local_19 = 0;
    local_18 = PTR_g_volume_per_source_000071f0[1];
    iap_send_packet(&local_1c,5);
    break;
  case 2:
    local_1c = 4;
    local_1b = 0x13;
    local_1a = 2;
    local_19 = 0;
    local_18 = PTR_g_eq_settings_000071f4[1];
    iap_send_packet(&local_1c,5);
  case 1:
    local_1c = 4;
    local_1b = 0x13;
    local_1a = 1;
    local_19 = 0;
    local_18 = *PTR_g_eq_settings_000071f4;
    iap_send_packet(&local_1c,5);
  case 0xd:
  case 0xe:
  case 0xf:
  case 0x10:
  case 0x11:
    if ((byte)PTR_g_eq_settings_000071f4[3] < 6) {
      local_17 = 0xff;
      local_16 = ('\x06' - PTR_g_eq_settings_000071f4[3]) * -2;
    }
    else {
      local_17 = 0;
      local_16 = (PTR_g_eq_settings_000071f4[3] + -6) * '\x02';
    }
    local_1c = 4;
    local_1b = 0x13;
    local_1a = 0xd;
    local_19 = local_17;
    local_18 = local_16;
    iap_send_packet(&local_1c,5);
    uart_printf(s_EQ1__x__x_0000720c,local_19,local_18);
    if ((byte)PTR_g_eq_settings_000071f4[4] < 6) {
      local_17 = 0xff;
      local_16 = ('\x06' - PTR_g_eq_settings_000071f4[4]) * -2;
    }
    else {
      local_17 = 0;
      local_16 = (PTR_g_eq_settings_000071f4[4] + -6) * '\x02';
    }
    local_1c = 4;
    local_1b = 0x13;
    local_1a = 0xe;
    local_19 = local_17;
    local_18 = local_16;
    iap_send_packet(&local_1c,5);
    uart_printf(s_EQ2__x__x_00007218,local_19,local_18);
    if ((byte)PTR_g_eq_settings_000071f4[5] < 6) {
      local_17 = 0xff;
      local_16 = ('\x06' - PTR_g_eq_settings_000071f4[5]) * -2;
    }
    else {
      local_17 = 0;
      local_16 = (PTR_g_eq_settings_000071f4[5] + -6) * '\x02';
    }
    local_1c = 4;
    local_1b = 0x13;
    local_1a = 0xf;
    local_19 = local_17;
    local_18 = local_16;
    iap_send_packet(&local_1c,5);
    uart_printf(s_EQ3__x__x_00007224,local_19,local_18);
    if ((byte)PTR_g_eq_settings_000071f4[6] < 6) {
      local_17 = 0xff;
      local_16 = ('\x06' - PTR_g_eq_settings_000071f4[6]) * -2;
    }
    else {
      local_17 = 0;
      local_16 = (PTR_g_eq_settings_000071f4[6] + -6) * '\x02';
    }
    local_1c = 4;
    local_1b = 0x13;
    local_1a = 0x10;
    local_19 = local_17;
    local_18 = local_16;
    iap_send_packet(&local_1c,5);
    uart_printf(s_EQ4__x__x_00007230,local_19,local_18);
    if ((byte)PTR_g_eq_settings_000071f4[7] < 6) {
      local_17 = 0xff;
      local_16 = ('\x06' - PTR_g_eq_settings_000071f4[7]) * -2;
    }
    else {
      local_17 = 0;
      local_16 = (PTR_g_eq_settings_000071f4[7] + -6) * '\x02';
    }
    local_1c = 4;
    local_1b = 0x13;
    local_1a = 0x11;
    local_19 = local_17;
    local_18 = local_16;
    iap_send_packet(&local_1c,5);
    uart_printf(s_EQ5__x__x_0000723c,local_19,local_18);
    break;
  case 3:
    break;
  case 4:
    break;
  case 5:
    local_1c = 4;
    local_1b = 0x13;
    local_1a = 5;
    local_19 = 0;
    local_18 = PTR_g_eq_settings_000071f4[2];
    uart_printf(&DAT_000071f8,local_18);
    iap_send_packet(&local_1c,5);
    break;
  case 6:
    break;
  case 7:
    break;
  case 8:
    break;
  case 9:
    break;
  case 10:
    break;
  case 0xb:
    break;
  case 0xc:
    break;
  case 0x12:
    break;
  case 0x13:
    break;
  case 0x14:
    local_1c = 4;
    local_1b = 0x13;
    local_1a = 0x14;
    local_19 = 0;
    local_18 = PTR_g_volume_per_source_000071f0[1];
    iap_send_packet(&local_1c,5);
    break;
  case 0x15:
    break;
  case 0x16:
    break;
  case 0x17:
    bco_read_string(0x25,PTR_g_module_status_00007248);
    uart_printf(&DAT_0000724c,PTR_g_module_status_00007248 + 4);
    local_1c = 0xe;
    local_1b = 0x13;
    local_1a = 0x17;
    local_19 = PTR_g_module_status_00007248[5];
    local_18 = PTR_g_module_status_00007248[6];
    local_17 = PTR_g_module_status_00007248[7];
    local_16 = PTR_g_module_status_00007248[8];
    local_15 = PTR_g_module_status_00007248[9];
    local_14 = PTR_g_module_status_00007248[10];
    local_13 = PTR_g_module_status_00007248[0xb];
    local_12 = PTR_g_module_status_00007248[0xc];
    local_11 = PTR_g_module_status_00007248[0xd];
    local_10 = PTR_g_module_status_00007248[0xe];
    local_f = PTR_g_module_status_00007248[0xf];
    local_e = PTR_g_module_status_00007248[0x10];
    iap_send_packet(&local_1c,0xf);
  }
  return;
}



// ===== iap_report_capabilities @ 0x07268  size=674  callers=[iap_state_machine]

void iap_report_capabilities(undefined4 param_1)

{
  undefined1 local_1c;
  undefined1 local_1b;
  undefined1 local_1a;
  undefined1 local_19;
  undefined1 local_18;
  undefined1 local_17;
  undefined1 local_16;
  undefined1 local_15;
  undefined1 local_14;
  
  switch(param_1) {
  case 0:
    local_1c = 8;
    local_1b = 0x11;
    local_1a = 0;
    local_19 = 0;
    local_18 = 0;
    local_17 = 0;
    local_16 = 0x3f;
    local_15 = 0;
    local_14 = 1;
    iap_send_packet(&local_1c,9);
    break;
  case 1:
    local_1c = 8;
    local_1b = 0x11;
    local_1a = 1;
    local_19 = 0;
    local_18 = 0;
    local_17 = 0;
    local_16 = 5;
    local_15 = 0;
    local_14 = 1;
    iap_send_packet(&local_1c,9);
    break;
  case 2:
    local_1c = 8;
    local_1b = 0x11;
    local_1a = 2;
    local_19 = 0;
    local_18 = 0;
    local_17 = 0;
    local_16 = 2;
    local_15 = 0;
    local_14 = 1;
    iap_send_packet(&local_1c,9);
    break;
  case 3:
    break;
  case 4:
    break;
  case 5:
    local_1c = 8;
    local_1b = 0x11;
    local_1a = 5;
    local_19 = 0;
    local_18 = 0;
    local_17 = 0;
    local_16 = 1;
    local_15 = 0;
    local_14 = 1;
    iap_send_packet(&local_1c,9);
    break;
  case 6:
    break;
  case 7:
    break;
  case 8:
    break;
  case 9:
    break;
  case 10:
    break;
  case 0xb:
    break;
  case 0xc:
    break;
  case 0xd:
    local_1c = 8;
    local_1b = 0x11;
    local_1a = 0xd;
    local_19 = 0xff;
    local_18 = 0xf4;
    local_17 = 0;
    local_16 = 0xc;
    local_15 = 0;
    local_14 = 1;
    iap_send_packet(&local_1c,9);
    break;
  case 0xe:
    local_1c = 8;
    local_1b = 0x11;
    local_1a = 0xe;
    local_19 = 0xff;
    local_18 = 0xf4;
    local_17 = 0;
    local_16 = 0xc;
    local_15 = 0;
    local_14 = 1;
    iap_send_packet(&local_1c,9);
    break;
  case 0xf:
    local_1c = 8;
    local_1b = 0x11;
    local_1a = 0xf;
    local_19 = 0xff;
    local_18 = 0xf4;
    local_17 = 0;
    local_16 = 0xc;
    local_15 = 0;
    local_14 = 1;
    iap_send_packet(&local_1c,9);
    break;
  case 0x10:
    local_1c = 8;
    local_1b = 0x11;
    local_1a = 0x10;
    local_19 = 0xff;
    local_18 = 0xf4;
    local_17 = 0;
    local_16 = 0xc;
    local_15 = 0;
    local_14 = 1;
    iap_send_packet(&local_1c,9);
    break;
  case 0x11:
    local_1c = 8;
    local_1b = 0x11;
    local_1a = 0x11;
    local_19 = 0xff;
    local_18 = 0xf4;
    local_17 = 0;
    local_16 = 0xc;
    local_15 = 0;
    local_14 = 1;
    iap_send_packet(&local_1c,9);
    break;
  case 0x12:
    break;
  case 0x13:
    break;
  case 0x14:
    local_1c = 8;
    local_1b = 0x11;
    local_1a = 0x14;
    local_19 = 0;
    local_18 = 0;
    local_17 = 0;
    local_16 = 0x3f;
    local_15 = 0;
    local_14 = 1;
    iap_send_packet(&local_1c,9);
    break;
  case 0x15:
    break;
  case 0x16:
  }
  return;
}



// ===== ssi_init @ 0x07524  size=52  callers=[boot_banner_and_hw_init]

void ssi_init(void)

{
  undefined4 uVar1;
  
  SysCtlPeripheralEnable(DAT_00007558);
  GPIOPinTypeSSI(&GPIO_PORTA,0x34);
  uVar1 = SysCtlClockGet();
  SSIConfigSetExpClk(PTR_SSI0_00007560,uVar1,3,0,DAT_0000755c,8);
  SSIEnable(PTR_SSI0_00007560);
  return;
}



// ===== app_SSI0_Handler @ 0x07564  size=254  callers=[]

void app_SSI0_Handler(void)

{
  undefined *puVar1;
  uint uVar2;
  int iVar3;
  undefined4 in_r3;
  undefined4 local_10;
  
  local_10 = in_r3;
  uVar2 = SSIIntStatus(PTR_SSI0_00007664,1);
  if ((uVar2 & 6) != 0) {
    while (iVar3 = SSIDataGetNonBlocking(PTR_SSI0_00007664,&local_10), iVar3 != 0) {
      if (*(int *)PTR_DAT_00007668 == 0) {
        *(int *)(PTR_DAT_00007668 + 4) = *(int *)(PTR_DAT_00007668 + 4) + -1;
      }
      else {
        **(undefined1 **)(PTR_DAT_00007668 + -4) = (char)local_10;
        puVar1 = PTR_DAT_00007668;
        *(int *)(PTR_DAT_00007668 + -4) = *(int *)(PTR_DAT_00007668 + -4) + 1;
        *(int *)puVar1 = *(int *)puVar1 + -1;
      }
    }
    if (*(int *)PTR_DAT_00007668 + *(int *)(PTR_DAT_00007668 + 4) +
        *(int *)(PTR_DAT_00007668 + -0xc) + *(int *)(PTR_DAT_00007668 + -8) == 0) {
      SSIIntClear(PTR_SSI0_00007664,6);
      *PTR_DAT_0000766c = 1;
    }
  }
  if ((uVar2 & 8) != 0) {
    for (uVar2 = 0; uVar2 < 4; uVar2 = uVar2 + 1) {
      if (*(int *)(PTR_DAT_00007668 + -0xc) == 0) {
        if (*(int *)(PTR_DAT_00007668 + -8) == 0) {
          SSIIntClear(PTR_SSI0_00007664,8);
          return;
        }
        iVar3 = SSIDataPutNonBlocking(PTR_SSI0_00007664,0);
        if (iVar3 == 0) {
          return;
        }
        *(int *)(PTR_DAT_00007668 + -8) = *(int *)(PTR_DAT_00007668 + -8) + -1;
      }
      else {
        iVar3 = SSIDataPutNonBlocking(PTR_SSI0_00007664,**(undefined1 **)(PTR_DAT_00007668 + -0x10))
        ;
        puVar1 = PTR_DAT_00007668;
        if (iVar3 == 0) {
          return;
        }
        *(int *)(PTR_DAT_00007668 + -0x10) = *(int *)(PTR_DAT_00007668 + -0x10) + 1;
        *(int *)(puVar1 + -0xc) = *(int *)(puVar1 + -0xc) + -1;
      }
    }
  }
  return;
}



// ===== SSIConfigSetExpClk @ 0x07670  size=248  callers=[ssi_init]

void SSIConfigSetExpClk(uint *param_1,uint param_2,uint param_3,int param_4,uint param_5,
                       uint param_6)

{
  uint uVar1;
  uint uVar2;
  
  if ((param_1 != (uint *)PTR_SSI0_00007768) && (param_1 != (uint *)PTR_DAT_0000776c)) {
    driverlib_assert_fail(&DAT_00007770,0x72,param_3,param_4,param_2,param_3,param_4);
  }
  if (((((param_3 != 0) && (param_3 != 2)) && (param_3 != 1)) &&
      ((param_3 != 3 && (param_3 != 0x10)))) && (param_3 != 0x20)) {
    driverlib_assert_fail(&DAT_00007770,0x73);
  }
  if (((param_4 != 0) && (param_4 != 1)) && (param_4 != 2)) {
    driverlib_assert_fail(&DAT_00007770,0x79);
  }
  if (((param_4 != 0) || (param_2 >> 1 < param_5)) && ((param_4 == 0 || (param_2 / 0xc < param_5))))
  {
    driverlib_assert_fail(&DAT_00007770,0x7c);
  }
  if (0xfe00 < param_2 / param_5) {
    driverlib_assert_fail(&DAT_00007770,0x7e);
  }
  if ((param_6 < 4) || (0x10 < param_6)) {
    driverlib_assert_fail(&DAT_00007770,0x7f);
  }
  if (param_4 == 2) {
    uVar1 = 8;
  }
  else {
    uVar1 = 0;
  }
  if (param_4 == 0) {
    uVar2 = 0;
  }
  else {
    uVar2 = 4;
  }
  param_1[1] = uVar2 | uVar1;
  uVar1 = 0;
  do {
    uVar1 = uVar1 + 2;
    uVar2 = (param_2 / param_5) / uVar1 - 1;
  } while (0xff < uVar2);
  param_1[4] = uVar1;
  *param_1 = param_3 << 6 | uVar2 * 0x100 | param_3 & 0x30 | param_6 - 1;
  return;
}



// ===== SSIDataGetNonBlocking @ 0x07784  size=48  callers=[app_SSI0_Handler]

bool SSIDataGetNonBlocking(undefined *param_1,undefined4 *param_2)

{
  bool bVar1;
  
  if ((param_1 != PTR_SSI0_000077b4) && (param_1 != PTR_DAT_000077b8)) {
    driverlib_assert_fail(&DAT_000077bc,0x251);
  }
  bVar1 = (*(uint *)(param_1 + 0xc) & 4) != 0;
  if (bVar1) {
    *param_2 = *(undefined4 *)(param_1 + 8);
  }
  return bVar1;
}



// ===== SSIDataPutNonBlocking @ 0x077d0  size=72  callers=[app_SSI0_Handler]

bool SSIDataPutNonBlocking(uint *param_1,uint param_2)

{
  bool bVar1;
  
  if ((param_1 != (uint *)PTR_SSI0_00007818) && (param_1 != (uint *)PTR_DAT_0000781c)) {
    driverlib_assert_fail(&DAT_00007820,0x1f5);
  }
  if ((-2 << (*param_1 & 0xf) & param_2) != 0) {
    driverlib_assert_fail(&DAT_00007820,0x1f6);
  }
  bVar1 = (param_1[3] & 2) != 0;
  if (bVar1) {
    param_1[2] = param_2;
  }
  return bVar1;
}



// ===== SSIEnable @ 0x07834  size=34  callers=[ssi_init]

void SSIEnable(undefined *param_1)

{
  if ((param_1 != PTR_SSI0_00007858) && (param_1 != PTR_DAT_0000785c)) {
    driverlib_assert_fail(&DAT_00007860,0xb0);
  }
  *(uint *)(param_1 + 4) = *(uint *)(param_1 + 4) | 2;
  return;
}



// ===== SSIIntClear @ 0x07874  size=36  callers=[app_SSI0_Handler]

void SSIIntClear(undefined *param_1,uint param_2)

{
  if ((param_1 != PTR_SSI0_00007898) && (param_1 != PTR_DAT_0000789c)) {
    driverlib_assert_fail(&DAT_000078a0,0x15a);
  }
  *(uint *)(param_1 + 0x14) = *(uint *)(param_1 + 0x14) & ~param_2;
  return;
}



// ===== SSIIntStatus @ 0x078b4  size=38  callers=[app_SSI0_Handler]

undefined4 SSIIntStatus(undefined *param_1,int param_2)

{
  undefined4 uVar1;
  
  if ((param_1 != PTR_SSI0_000078dc) && (param_1 != PTR_DAT_000078e0)) {
    driverlib_assert_fail(&DAT_000078e4,0x178);
  }
  if (param_2 == 0) {
    uVar1 = *(undefined4 *)(param_1 + 0x18);
  }
  else {
    uVar1 = *(undefined4 *)(param_1 + 0x1c);
  }
  return uVar1;
}



// ===== ssi_xfer_byte @ 0x078f8  size=50  callers=[ssi_read_byte,ssi_write_buf,ssi_write_byte,ssi_xfer_wrap]

uint ssi_xfer_byte(uint param_1)

{
  undefined *puVar1;
  char cVar2;
  uint *puVar3;
  
  puVar1 = PTR_DAT_0000792c;
  puVar3 = (uint *)(PTR_DAT_0000792c + -4);
  *puVar3 = param_1;
  do {
  } while ((*(uint *)puVar1 & 1) == 0);
  cVar2 = '\0';
  do {
    if ((*(uint *)puVar1 & 4) != 0) {
      return *puVar3 & 0xff;
    }
    cVar2 = cVar2 + '\x01';
  } while (cVar2 != -6);
  return 0;
}



// ===== timer0a_periodic_task @ 0x07930  size=542  callers=[app_Timer0A_Handler]

void timer0a_periodic_task(void)

{
  undefined *puVar1;
  int iVar2;
  
  *(undefined4 *)PTR_DAT_00007b54 = *(undefined4 *)PTR_g_ms_tick_00007b50;
  iVar2 = GPIOPinRead(PTR_GPIO_PORTE_00007b58,8);
  if ((iVar2 == 0) && (iVar2 = GPIOPinRead(PTR_GPIO_PORTE_00007b58,0x10), iVar2 == 0)) {
    if ((PTR_DAT_00007b54[0x1d] == '\0') &&
       (3000 < (uint)(*(int *)PTR_g_ms_tick_00007b50 - *(int *)(PTR_DAT_00007b54 + 0x40)))) {
      *PTR_g_pending_key_00007b5c = 0x18;
      PTR_DAT_00007b54[0x1d] = 1;
    }
    if (PTR_DAT_00007b54[0x1d] == '\x01') {
      *(undefined4 *)(PTR_DAT_00007b54 + 0x40) = *(undefined4 *)PTR_g_ms_tick_00007b50;
    }
  }
  else {
    puVar1 = PTR_DAT_00007b54;
    *(undefined4 *)(PTR_DAT_00007b54 + 0x40) = *(undefined4 *)PTR_g_ms_tick_00007b50;
    puVar1[0x1d] = 0;
  }
  puVar1 = PTR_DAT_00007b54;
  PTR_DAT_00007b54[0x1c] = 0;
  *(undefined4 *)(puVar1 + -4) = *(undefined4 *)PTR_g_ms_tick_00007b50;
  iVar2 = GPIOPinRead(PTR_GPIO_PORTE_00007b58,0x10);
  if (iVar2 == 0) {
    *(undefined4 *)PTR_DAT_00007b60 = *(undefined4 *)PTR_g_ms_tick_00007b50;
    if (PTR_DAT_00007b54[0x1a] == '\0') {
      if (&DAT_00001388 <
          (undefined *)(*(int *)PTR_g_ms_tick_00007b50 - *(int *)(PTR_DAT_00007b54 + -0xc))) {
        *PTR_g_pending_key_00007b5c = 0xf;
        puVar1 = PTR_DAT_00007b54;
        PTR_DAT_00007b54[0x1a] = 1;
        *(undefined4 *)(puVar1 + -0xc) = *(undefined4 *)PTR_g_ms_tick_00007b50;
      }
    }
    else {
      *(undefined4 *)(PTR_DAT_00007b54 + -0xc) = *(undefined4 *)PTR_g_ms_tick_00007b50;
    }
  }
  else {
    if (100 < (uint)(*(int *)PTR_g_ms_tick_00007b50 - *(int *)(PTR_DAT_00007b54 + -0xc))) {
      *PTR_g_pending_key_00007b5c = 0xf;
    }
    puVar1 = PTR_DAT_00007b54;
    PTR_DAT_00007b54[0x1a] = 0;
    *(undefined4 *)(puVar1 + -0xc) = *(undefined4 *)PTR_g_ms_tick_00007b50;
  }
  iVar2 = GPIOPinRead(PTR_GPIO_PORTD_00007b64,0x20);
  if (iVar2 == 0) {
    *(undefined4 *)PTR_DAT_00007b60 = *(undefined4 *)PTR_g_ms_tick_00007b50;
    if (*(int *)(PTR_DAT_00007b54 + -0x24) == 0) {
      if (&DAT_00001388 <
          (undefined *)(*(int *)PTR_g_ms_tick_00007b50 - *(int *)(PTR_DAT_00007b54 + -0x28))) {
        *PTR_g_pending_key_00007b5c = 0x16;
        puVar1 = PTR_DAT_00007b54;
        *(undefined4 *)(PTR_DAT_00007b54 + -0x24) = 1;
        *(undefined4 *)(puVar1 + -0x28) = *(undefined4 *)PTR_g_ms_tick_00007b50;
      }
    }
    else {
      *(undefined4 *)(PTR_DAT_00007b54 + -0x28) = *(undefined4 *)PTR_g_ms_tick_00007b50;
    }
  }
  else {
    if (100 < (uint)(*(int *)PTR_g_ms_tick_00007b50 - *(int *)(PTR_DAT_00007b54 + -0x28))) {
      *PTR_g_pending_key_00007b5c = 0x15;
      *(undefined4 *)(PTR_DAT_00007b54 + -0x28) = *(undefined4 *)PTR_g_ms_tick_00007b50;
    }
    puVar1 = PTR_DAT_00007b54;
    *(undefined4 *)(PTR_DAT_00007b54 + -0x24) = 0;
    *(undefined4 *)(puVar1 + -0x28) = *(undefined4 *)PTR_g_ms_tick_00007b50;
  }
  iVar2 = GPIOPinRead(PTR_GPIO_PORTE_00007b58,8);
  if (iVar2 == 0) {
    *(undefined4 *)PTR_DAT_00007b60 = *(undefined4 *)PTR_g_ms_tick_00007b50;
    if (PTR_DAT_00007b54[0x1b] == '\0') {
      if (&DAT_00001388 <
          (undefined *)(*(int *)PTR_g_ms_tick_00007b50 - *(int *)(PTR_DAT_00007b54 + -8))) {
        *PTR_g_pending_key_00007b5c = 0x11;
        puVar1 = PTR_DAT_00007b54;
        PTR_DAT_00007b54[0x1b] = 1;
        *(undefined4 *)(puVar1 + -8) = *(undefined4 *)PTR_g_ms_tick_00007b50;
      }
    }
    else {
      *(undefined4 *)(PTR_DAT_00007b54 + -8) = *(undefined4 *)PTR_g_ms_tick_00007b50;
    }
  }
  else {
    if (100 < (uint)(*(int *)PTR_g_ms_tick_00007b50 - *(int *)(PTR_DAT_00007b54 + -8))) {
      *PTR_g_pending_key_00007b5c = 0x10;
    }
    puVar1 = PTR_DAT_00007b54;
    PTR_DAT_00007b54[0x1b] = 0;
    *(undefined4 *)(puVar1 + -8) = *(undefined4 *)PTR_g_ms_tick_00007b50;
  }
  return;
}



// ===== auto_switch_to_airplay @ 0x07b68  size=110  callers=[bco_message_handler]

void auto_switch_to_airplay(void)

{
  if (*PTR_g_source_index_00007bd8 != '\x01') {
    delay_ms(200);
    bco_send_cmd(0x48,0xdf,0);
    bco_wait_reg_e3(0);
    bco_send_cmd(0x48,0xe2,0);
    bco_wait_reg_e3(5);
    *PTR_g_source_index_00007bd8 = 1;
    set_master_volume(0);
    delay_ms(0x32);
    dsp_upload(PTR_dsp_source_switch_block_00007bdc,0x10);
    delay_ms(500);
    if (*PTR_g_muted_00007be0 == '\0') {
      set_master_volume(PTR_g_volume_per_source_00007be4[1]);
    }
    *PTR_g_vol_key_enable_00007be8 = 1;
    uart_printf(&DAT_00007bec);
  }
  return;
}



// ===== uart_printf @ 0x07c08  size=40  callers=[auto_switch_to_airplay,bco_init_state_machine,bco_message_handler,bco_write_cne,boot_banner_and_hw_init,driverlib_assert_fail,dsp_verify_or_reset,eeprom_clear,eq_settings_apply,fullsound_set,iap_report_settings,key_event_handler,main,module_poll,remote_settings_cmd,set_airplay_volume,set_master_volume,settings_write_u8,status_led_and_aux_task]

void uart_printf(undefined4 param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4)

{
  undefined4 uVar1;
  undefined4 uStack_c;
  undefined4 uStack_8;
  undefined4 uStack_4;
  
  uStack_c = param_2;
  uStack_8 = param_3;
  uStack_4 = param_4;
  rt_sprintf(PTR_g_printf_buf_00007c30,param_1,&uStack_c);
  uVar1 = rt_strlen_fast(PTR_g_printf_buf_00007c30);
  uart_write(PTR_g_printf_buf_00007c30,uVar1);
  return;
}



// ===== remote_settings_cmd @ 0x07c34  size=460  callers=[iap_state_machine]

void remote_settings_cmd(undefined1 *param_1)

{
  undefined *puVar1;
  
  puVar1 = PTR_g_volume_per_source_00007e18;
  switch(*param_1) {
  case 0:
    if ((byte)param_1[2] < 0x40) {
      PTR_g_volume_per_source_00007e18[1] = param_1[2];
      set_master_volume(puVar1[1]);
    }
    break;
  case 1:
    if ((byte)param_1[2] < 6) {
      *PTR_g_eq_settings_00007e1c = param_1[2];
      eq_settings_apply();
      uart_printf(&DAT_00007e20,param_1[2]);
    }
    break;
  case 2:
    if ((byte)param_1[2] < 3) {
      PTR_g_eq_settings_00007e1c[1] = param_1[2];
      uart_printf(s_DBB_value__d_00007e30,param_1[2]);
      eq_settings_apply();
    }
    break;
  case 3:
    break;
  case 4:
    break;
  case 5:
    if ((byte)param_1[2] < 2) {
      PTR_g_eq_settings_00007e1c[2] = param_1[2];
      fullsound_set(0);
    }
    break;
  case 6:
    break;
  case 7:
    break;
  case 8:
    break;
  case 9:
    break;
  case 10:
    break;
  case 0xb:
    break;
  case 0xc:
    break;
  case 0xd:
    if ((byte)param_1[2] < 0xe1) {
      param_1[2] = (char)((int)(uint)(byte)param_1[2] >> 1) + '\x06';
    }
    else {
      param_1[2] = '\x06' - (char)((int)(0x100 - (uint)(byte)param_1[2]) / 2);
    }
    if ((byte)param_1[2] < 0xd) {
      PTR_g_eq_settings_00007e1c[3] = param_1[2];
      uart_printf(s_DSC_Bass_value__d_00007e40,param_1[2]);
      eq_settings_apply();
    }
    break;
  case 0xe:
    if ((byte)param_1[2] < 0xe1) {
      param_1[2] = (char)((int)(uint)(byte)param_1[2] >> 1) + '\x06';
    }
    else {
      param_1[2] = '\x06' - (char)((int)(0x100 - (uint)(byte)param_1[2]) / 2);
    }
    if ((byte)param_1[2] < 0xd) {
      PTR_g_eq_settings_00007e1c[4] = param_1[2];
      uart_printf(s_DSC_Low_value__d_00007e54,param_1[2]);
      eq_settings_apply();
    }
    break;
  case 0xf:
    if ((byte)param_1[2] < 0xe1) {
      param_1[2] = (char)((int)(uint)(byte)param_1[2] >> 1) + '\x06';
    }
    else {
      param_1[2] = '\x06' - (char)((int)(0x100 - (uint)(byte)param_1[2]) / 2);
    }
    if ((byte)param_1[2] < 0xd) {
      PTR_g_eq_settings_00007e1c[5] = param_1[2];
      uart_printf(s_DSC_Middle_value__d_00007e68,param_1[2]);
      eq_settings_apply();
    }
    break;
  case 0x10:
    if ((byte)param_1[2] < 0xe1) {
      param_1[2] = (char)((int)(uint)(byte)param_1[2] >> 1) + '\x06';
    }
    else {
      param_1[2] = '\x06' - (char)((int)(0x100 - (uint)(byte)param_1[2]) / 2);
    }
    if ((byte)param_1[2] < 0xd) {
      PTR_g_eq_settings_00007e1c[6] = param_1[2];
      uart_printf(s_DSC_High_value__d_00007e80,param_1[2]);
      eq_settings_apply();
    }
    break;
  case 0x11:
    if ((byte)param_1[2] < 0xe1) {
      param_1[2] = (char)((int)(uint)(byte)param_1[2] >> 1) + '\x06';
    }
    else {
      param_1[2] = '\x06' - (char)((int)(0x100 - (uint)(byte)param_1[2]) / 2);
    }
    if ((byte)param_1[2] < 0xd) {
      PTR_g_eq_settings_00007e1c[7] = param_1[2];
      uart_printf(s_DSC_Treble_value__d_00007e94,param_1[2]);
      eq_settings_apply();
    }
    break;
  case 0x12:
    break;
  case 0x13:
    break;
  case 0x14:
    break;
  case 0x15:
    break;
  case 0x16:
  }
  return;
}



// ===== SysCtlLDOSet @ 0x07eac  size=8  callers=[main]

void SysCtlLDOSet(void)

{
  *(undefined4 *)(PTR_SYSCTL_00007eb4 + 0x34) = 0x1b;
  return;
}



// ===== systick_init_1ms @ 0x07eb8  size=54  callers=[boot_banner_and_hw_init,main]

void systick_init_1ms(uint param_1)

{
  uint uVar1;
  
  uVar1 = SYSTICK;
  SYSTICK = uVar1 & 0xfffffffc;
  DAT_e000e014 = param_1 / 1000 - 1;
  DAT_e000e018 = 0;
  uVar1 = SYSTICK;
  SYSTICK = uVar1 | 2;
  uVar1 = SYSTICK;
  SYSTICK = uVar1 | 5;
  return;
}



// ===== enter_bootloader_update @ 0x07ef0  size=30  callers=[module_poll]

void enter_bootloader_update(void)

{
  *(undefined4 *)PTR_DAT_00007f10 = 0xffffffff;
  DAT_e000e184 = 0xffffffff;
  SysTickIntDisable();
  (*(code *)SVCall)();
  return;
}



// ===== SysCtlClockGet @ 0x07f14  size=446  callers=[boot_banner_and_hw_init,flash_timing_init,main,ssi_init,timers_init,uart0_init]

uint SysCtlClockGet(void)

{
  uint uVar1;
  uint uVar2;
  uint uVar3;
  uint uVar4;
  
  uVar2 = *(uint *)(PTR_SYSCTL_000080d4 + 0x60);
  uVar3 = *(uint *)(PTR_SYSCTL_000080d4 + 0x70);
  if ((uVar3 & 0x80000000) == 0) {
    uVar1 = uVar2 & 0x30;
  }
  else {
    uVar1 = uVar3 & 0x70;
  }
  if (uVar1 == 0x30) {
    uVar1 = 30000;
  }
  else if (uVar1 < 0x31) {
    if (uVar1 == 0) {
      uVar1 = *(uint *)(PTR_DAT_000080d8 + ((uVar2 & 0x3ff) >> 6) * 4);
    }
    else if (uVar1 == 0x10) {
      uVar1 = DAT_000080e0;
      if (((((*(uint *)PTR_SYSCTL_000080d4 & 0x70000000) != 0) &&
           ((*(uint *)PTR_SYSCTL_000080d4 & DAT_000080dc) != 0x10000000)) &&
          ((uVar1 = DAT_000080ec, (*(uint *)PTR_SYSCTL_000080d4 & DAT_000080dc) != DAT_000080e4 ||
           ((*(uint *)PTR_SYSCTL_000080d4 & 0xffff) != 2)))) &&
         (((*(uint *)PTR_SYSCTL_000080d4 & DAT_000080dc) != DAT_000080e8 ||
          ((*(uint *)PTR_SYSCTL_000080d4 & 0xffff) != 0)))) {
        uVar1 = DAT_000080f0;
      }
    }
    else {
      if (uVar1 != 0x20) {
        return 0;
      }
      uVar1 = DAT_000080f4;
      if (((((*(uint *)PTR_SYSCTL_000080d4 & 0x70000000) != 0) &&
           ((*(uint *)PTR_SYSCTL_000080d4 & DAT_000080dc) != 0x10000000)) &&
          ((uVar1 = DAT_000080f8, (*(uint *)PTR_SYSCTL_000080d4 & DAT_000080dc) != DAT_000080e4 ||
           ((*(uint *)PTR_SYSCTL_000080d4 & 0xffff) != 2)))) &&
         (((*(uint *)PTR_SYSCTL_000080d4 & DAT_000080dc) != DAT_000080e8 ||
          ((*(uint *)PTR_SYSCTL_000080d4 & 0xffff) != 0)))) {
        uVar1 = DAT_000080fc;
      }
    }
  }
  else if (uVar1 == 0x60) {
    uVar1 = 0x400000;
  }
  else {
    if (uVar1 != 0x70) {
      return 0;
    }
    uVar1 = 0x8000;
  }
  if ((((uVar3 & 0x80000000) != 0) && ((uVar3 & 0x800) == 0)) ||
     (((uVar3 & 0x80000000) == 0 && ((uVar2 & 0x800) == 0)))) {
    uVar4 = *(uint *)(PTR_SYSCTL_000080d4 + 100);
    if (((*(uint *)PTR_SYSCTL_000080d4 & 0x70000000) == 0) ||
       ((*(uint *)PTR_SYSCTL_000080d4 & DAT_000080dc) == 0x10000000)) {
      uVar1 = (uVar1 * (((uVar4 & 0x3fff) >> 5) + 2)) / ((uVar4 & 0x1f) + 2);
    }
    else {
      uVar1 = (uVar1 * ((uVar4 & 0x3fff) >> 5)) / (((uVar4 & 0x1f) + 1) * 2);
    }
    if ((uVar4 & 0x4000) != 0) {
      uVar1 = uVar1 >> 1;
    }
    if ((uVar4 & 0x8000) != 0) {
      uVar1 = uVar1 >> 2;
    }
    uVar2 = uVar2 | 0x400000;
  }
  if ((uVar2 & 0x400000) != 0) {
    if ((uVar3 & 0x80000000) == 0) {
      uVar1 = uVar1 / (((uVar2 & 0x7ffffff) >> 0x17) + 1);
    }
    else if (((uVar3 & 0x40000000) == 0) ||
            ((((uVar3 & 0x80000000) == 0 || ((uVar3 & 0x800) != 0)) &&
             (((uVar3 & 0x80000000) != 0 || ((uVar2 & 0x800) != 0)))))) {
      uVar1 = uVar1 / (((uVar3 & 0x1fffffff) >> 0x17) + 1);
    }
    else {
      uVar1 = (uVar1 << 1) / (((uVar3 & 0x1fffffff) >> 0x16) + 1);
    }
  }
  return uVar1;
}



// ===== SysCtlClockSet @ 0x08100  size=310  callers=[main]

void SysCtlClockSet(uint param_1)

{
  undefined *puVar1;
  undefined *puVar2;
  int iVar3;
  uint uVar4;
  uint uVar5;
  uint uVar6;
  
  puVar1 = PTR_SYSCTL_00008238;
  if ((((*(uint *)PTR_SYSCTL_00008238 & 0x70000000) != 0) &&
      ((*(uint *)PTR_SYSCTL_00008238 & DAT_0000823c) != 0x10000000)) ||
     ((param_1 & 0x80000000) == 0)) {
    uVar4 = *(uint *)(PTR_SYSCTL_00008238 + 0x60);
    uVar6 = *(uint *)(PTR_SYSCTL_00008238 + 0x70);
    uVar5 = uVar4 & 0xffbfffff | 0x800;
    *(uint *)(PTR_SYSCTL_00008238 + 0x60) = uVar5;
    *(uint *)(puVar1 + 0x70) = uVar6 | 0x800;
    if ((((uVar4 & 2) != 0) && ((param_1 & 2) == 0)) || (((uVar4 & 1) != 0 && ((param_1 & 1) == 0)))
       ) {
      uVar5 = uVar5 & (param_1 | 0xfffffffc);
      *(uint *)(PTR_SYSCTL_00008238 + 0x60) = uVar5;
      if ((((uVar6 & 0x80000000) == 0) || (((uVar6 & 0x70) != 0x30 && ((uVar6 & 0x70) != 0x70)))) &&
         (((uVar6 & 0x80000000) != 0 || ((uVar5 & 0x30) != 0x30)))) {
        SysCtlDelay(0x80000);
      }
      else {
        SysCtlDelay(0x1000);
      }
    }
    puVar1 = PTR_SYSCTL_00008238;
    uVar5 = uVar5 & 0xffffcc0f | param_1 & 0x33f0;
    uVar6 = (uVar6 | 0x800) & DAT_00008240 | DAT_00008244 & param_1;
    uVar4 = (param_1 & 8) << 3;
    *(undefined4 *)(PTR_SYSCTL_00008238 + 0x58) = 0x40;
    puVar2 = PTR_SYSCTL_00008238;
    if ((uVar6 & 0x80000000) == 0) {
      *(uint *)(PTR_SYSCTL_00008238 + 0x60) = uVar5;
      *(uint *)(puVar2 + 0x70) = uVar6 | uVar4;
    }
    else {
      *(uint *)(puVar1 + 0x70) = uVar6 | uVar4;
      *(uint *)(puVar1 + 0x60) = uVar5;
    }
    SysCtlDelay(0x10);
    puVar1 = PTR_SYSCTL_00008238;
    uVar5 = uVar5 & DAT_00008248 | ~DAT_00008248 & param_1;
    if ((param_1 & 0x40000000) == 0) {
      uVar4 = uVar6 & 0xa07fffff | uVar4 | param_1 & 0x1f800000;
    }
    else {
      uVar5 = uVar5 | 0x400000;
      uVar4 = uVar6 & 0xe03fffff | uVar4 | param_1 & 0x1f800000 | DAT_0000824c & param_1;
    }
    if ((param_1 & 0x800) == 0) {
      iVar3 = 0x8000;
      while ((iVar3 != 0 && ((*(uint *)(PTR_SYSCTL_00008238 + 0x50) & 0x40) == 0))) {
        iVar3 = iVar3 + -1;
      }
      uVar5 = uVar5 & 0xfffff7ff;
      uVar4 = uVar4 & 0xfffff7ff;
    }
    *(uint *)(PTR_SYSCTL_00008238 + 0x60) = uVar5;
    *(uint *)(puVar1 + 0x70) = uVar4;
    SysCtlDelay(0x10);
  }
  return;
}



// ===== SysCtlDeepSleep @ 0x08250  size=44  callers=[enter_low_power]

void SysCtlDeepSleep(void)

{
  uint uVar1;
  
  DAT_e000ed10 = *(uint *)PTR_DAT_0000827c | 4;
  cpu_wfi();
  uVar1 = DAT_e000ed10;
  DAT_e000ed10 = uVar1 & 0xfffffffb;
  return;
}



// ===== SysCtlPeripheralDisable @ 0x08280  size=62  callers=[enter_low_power,gpio_init_all,key_event_handler]

void SysCtlPeripheralDisable(uint param_1)

{
  int iVar1;
  
  iVar1 = SysCtlPeripheralValid(param_1);
  if (iVar1 == 0) {
    driverlib_assert_fail(s____driverlib_sysctl_c_000082c0,0x224);
  }
  **(uint **)(PTR_PTR_000082d8 + (param_1 >> 0x1c) * 4) =
       **(uint **)(PTR_PTR_000082d8 + (param_1 >> 0x1c) * 4) &
       ~((param_1 & 0xffff) << ((param_1 & 0x1fffff) >> 0x10));
  return;
}



// ===== SysCtlPeripheralEnable @ 0x082dc  size=62  callers=[gpio_init_all,ssi_init,timers_init,uart0_init]

void SysCtlPeripheralEnable(uint param_1)

{
  int iVar1;
  
  iVar1 = SysCtlPeripheralValid(param_1);
  if (iVar1 == 0) {
    driverlib_assert_fail(s____driverlib_sysctl_c_0000831c,0x1f9);
  }
  **(uint **)(PTR_PTR_00008334 + (param_1 >> 0x1c) * 4) =
       **(uint **)(PTR_PTR_00008334 + (param_1 >> 0x1c) * 4) |
       (param_1 & 0xffff) << ((param_1 & 0x1fffff) >> 0x10);
  return;
}



// ===== SysCtlPeripheralValid @ 0x08338  size=268  callers=[SysCtlPeripheralDisable,SysCtlPeripheralEnable]

undefined1 SysCtlPeripheralValid(dword *param_1)

{
  undefined1 uVar1;
  
  if (((((param_1 == DAT_00008444) || (param_1 == (dword *)0x100002)) ||
       (param_1 == (dword *)((int)DAT_00008444 + 0xff))) ||
      (((param_1 == DAT_00008448 || (param_1 == DAT_0000844c)) ||
       ((param_1 == DAT_00008450 || ((param_1 == DAT_00008454 || (param_1 == DAT_00008458)))))))) ||
     (((((param_1 == DAT_0000845c ||
         ((((param_1 == DAT_00008460 || (param_1 == (dword *)PTR_DAT_20000000_1_00008464)) ||
           (param_1 == (dword *)((int)&DAT_20000000 + 2))) ||
          ((param_1 == &DAT_20000004 || (param_1 == &DAT_20000008)))))) ||
        ((param_1 == (dword *)&DAT_20000010 ||
         ((param_1 == (dword *)0x20000020 || (param_1 == (dword *)0x20000040)))))) ||
       (param_1 == (dword *)&g_vol_key_enable)) ||
      (((((((param_1 == (dword *)(PTR_DAT_20000000_1_00008464 + 0xff) || (param_1 == &IRQ)) ||
           (param_1 == (dword *)0x10001000)) ||
          ((param_1 == DAT_00008468 || (param_1 == DAT_0000846c)))) ||
         (((param_1 == DAT_00008470 ||
           ((param_1 == (dword *)0x30000080 || (param_1 == (dword *)0x30000010)))) ||
          (param_1 == (dword *)0x100010)))) ||
        (((param_1 == DAT_00008474 || (param_1 == DAT_00008478)) || (param_1 == (dword *)0x10000010)
         ))) || ((((param_1 == (dword *)0x10000020 || (param_1 == (dword *)0x30000020)) ||
                  ((param_1 == (dword *)((int)DAT_00008450 + -0xff) ||
                   ((param_1 == (dword *)((int)DAT_00008450 + -0xfe) ||
                    (param_1 == DAT_00008450 + -0x3f)))))) ||
                 ((param_1 == DAT_00008450 + -0x3e ||
                  (((((param_1 == (dword *)((int)DAT_00008474 + -0xff) ||
                      (param_1 == (dword *)0x10000002)) || (param_1 == (dword *)0x10000004)) ||
                    ((param_1 == (dword *)0x20002000 ||
                     (param_1 == (dword *)((int)DAT_00008470 + -0xff))))) ||
                   ((param_1 == &NMI || (param_1 == DAT_0000847c)))))))))))))) {
    uVar1 = 1;
  }
  else {
    uVar1 = 0;
  }
  return uVar1;
}



// ===== SysCtlReset @ 0x08480  size=10  callers=[main]

void SysCtlReset(void)

{
  *(undefined4 *)PTR_DAT_00008490 = DAT_0000848c;
  do {
                    /* WARNING: Do nothing block with infinite loop */
  } while( true );
}



// ===== SysCtlResetCauseClear @ 0x08494  size=12  callers=[main]

void SysCtlResetCauseClear(uint param_1)

{
  *(uint *)(PTR_SYSCTL_000084a0 + 0x5c) = *(uint *)(PTR_SYSCTL_000084a0 + 0x5c) & ~param_1;
  return;
}



// ===== SysCtlResetCause_read @ 0x084a4  size=6  callers=[boot_banner_and_hw_init,main]

undefined4 SysCtlResetCause_read(void)

{
  return *(undefined4 *)(PTR_SYSCTL_000084ac + 0x5c);
}



// ===== delay_poll_ms @ 0x084b0  size=18  callers=[delay_ms]

void delay_poll_ms(uint param_1)

{
  do {
  } while ((uint)(*(int *)PTR_g_ms_tick_000084c4 - *(int *)PTR_g_ms_tick_000084c4) < param_1);
  return;
}



// ===== SysTickDisable @ 0x084c8  size=18  callers=[enter_low_power]

void SysTickDisable(void)

{
  uint uVar1;
  
  uVar1 = SYSTICK;
  SYSTICK = uVar1 & 0xfffffffe;
  return;
}



// ===== SysTickIntDisable @ 0x084da  size=18  callers=[enter_bootloader_update]

void SysTickIntDisable(void)

{
  uint uVar1;
  
  uVar1 = SYSTICK;
  SYSTICK = uVar1 & 0xfffffffd;
  return;
}



// ===== app_SysTick_Handler @ 0x084ec  size=56  callers=[]

void app_SysTick_Handler(void)

{
  bool bVar1;
  
  *(int *)PTR_g_ms_tick_00008524 = *(int *)PTR_g_ms_tick_00008524 + 1;
  bVar1 = false;
  while (!bVar1) {
    if (*(short *)PTR_DAT_00008528 != 0) {
      *(short *)PTR_DAT_00008528 = *(short *)PTR_DAT_00008528 + -1;
    }
    bVar1 = true;
  }
  sw_timer_tick();
  uart_activity_countdown();
  return;
}



// ===== app_Timer0A_Handler @ 0x0852c  size=16  callers=[]

void app_Timer0A_Handler(void)

{
  TimerIntClear(PTR_TIMER0_0000853c,1);
  timer0a_periodic_task();
  return;
}



// ===== app_Timer1A_Handler @ 0x08540  size=12  callers=[]

void app_Timer1A_Handler(void)

{
  TimerIntClear(PTR_TIMER1_0000854c,1);
  return;
}



// ===== TimerBaseValid @ 0x08550  size=36  callers=[TimerConfigure,TimerEnable,TimerIntClear,TimerIntEnable,TimerLoadSet]

undefined1 TimerBaseValid(undefined *param_1)

{
  undefined1 uVar1;
  
  if ((((param_1 == PTR_TIMER0_00008574) || (param_1 == PTR_TIMER1_00008578)) ||
      (param_1 == PTR_TIMER2_0000857c)) || (param_1 == PTR_DAT_00008580)) {
    uVar1 = 1;
  }
  else {
    uVar1 = 0;
  }
  return uVar1;
}



// ===== TimerConfigure @ 0x08584  size=218  callers=[timers_init]

void TimerConfigure(uint *param_1,uint param_2)

{
  int iVar1;
  
  iVar1 = TimerBaseValid(param_1);
  if (iVar1 == 0) {
    driverlib_assert_fail(s____driverlib_timer_c_00008660,0xab);
  }
  if (((((param_2 != 1) && (param_2 != 0x11)) && (param_2 != 2)) &&
      ((param_2 != 0x12 && (param_2 != 0x1000000)))) && ((param_2 & 0xff000000) != 0x4000000)) {
    driverlib_assert_fail(s____driverlib_timer_c_00008660,0xac);
  }
  if (((param_2 & 0xff000000) == 0x4000000) &&
     ((((((param_2 & 0xff) != 1 && ((param_2 & 0xff) != 0x11)) &&
        (((param_2 & 0xff) != 2 &&
         ((((param_2 & 0xff) != 0x12 && ((param_2 & 0xff) != 3)) && ((param_2 & 0xff) != 7)))))) &&
       ((param_2 & 0xff) != 10)) ||
      (((((param_2 & 0xff00) != 0x100 && ((param_2 & 0xff00) != 0x1100)) &&
        (((param_2 & 0xff00) != 0x200 &&
         (((param_2 & 0xff00) != 0x1200 && ((param_2 & 0xff00) != 0x300)))))) &&
       (((param_2 & 0xff00) != 0x700 && ((param_2 & 0xff00) != 0xa00)))))))) {
    driverlib_assert_fail(s____driverlib_timer_c_00008660,0xb2);
  }
  param_1[3] = param_1[3] & 0xfffffefe;
  *param_1 = param_2 >> 0x18;
  param_1[1] = param_2 & 0xff;
  param_1[2] = (param_2 & 0xffff) >> 8;
  return;
}



// ===== TimerEnable @ 0x08678  size=62  callers=[timers_init]

void TimerEnable(int param_1,uint param_2)

{
  int iVar1;
  
  iVar1 = TimerBaseValid(param_1);
  if (iVar1 == 0) {
    driverlib_assert_fail(s____driverlib_timer_c_000086b8,0x52);
  }
  if (((param_2 != 0xff) && (param_2 != 0xff00)) && (param_2 != 0xffff)) {
    driverlib_assert_fail(s____driverlib_timer_c_000086b8,0x53);
  }
  *(uint *)(param_1 + 0xc) = *(uint *)(param_1 + 0xc) | param_2 & 0x101;
  return;
}



// ===== timers_init @ 0x086d0  size=248  callers=[boot_banner_and_hw_init,main]

void timers_init(void)

{
  undefined *puVar1;
  uint uVar2;
  
  SysCtlPeripheralEnable(DAT_000087c8);
  SysCtlPeripheralEnable(DAT_000087c8 + 1);
  TimerConfigure(PTR_TIMER0_000087cc,2);
  TimerConfigure(PTR_TIMER1_000087d0,2);
  uVar2 = SysCtlClockGet();
  TimerLoadSet(PTR_TIMER0_000087cc,0xff,uVar2 / 100);
  TimerLoadSet(PTR_TIMER1_000087d0,0xff,0xffffffff);
  IntEnable(0x23);
  IntEnable(0x25);
  TimerIntEnable(PTR_TIMER0_000087cc,1);
  TimerIntEnable(PTR_TIMER1_000087d0,1);
  TimerEnable(PTR_TIMER0_000087cc,0xff);
  TimerEnable(PTR_TIMER1_000087d0,0xff);
  puVar1 = PTR_DAT_000087d8;
  *(undefined4 *)PTR_DAT_000087d8 = *(undefined4 *)PTR_g_ms_tick_000087d4;
  *(undefined4 *)(puVar1 + -4) = *(undefined4 *)PTR_g_ms_tick_000087d4;
  *(undefined4 *)(puVar1 + -8) = *(undefined4 *)PTR_g_ms_tick_000087d4;
  *(undefined4 *)(puVar1 + 4) = *(undefined4 *)PTR_g_ms_tick_000087d4;
  *(undefined4 *)(puVar1 + 8) = *(undefined4 *)PTR_g_ms_tick_000087d4;
  *(undefined4 *)(puVar1 + -0x38) = *(undefined4 *)PTR_g_ms_tick_000087d4;
  *(undefined4 *)PTR_DAT_000087dc = *(undefined4 *)PTR_g_ms_tick_000087d4;
  puVar1 = PTR_DAT_000087d8;
  *(undefined4 *)(PTR_DAT_000087d8 + -0x30) = *(undefined4 *)PTR_g_ms_tick_000087d4;
  *(undefined4 *)(puVar1 + -0x2c) = *(undefined4 *)PTR_g_ms_tick_000087d4;
  *(undefined4 *)(puVar1 + 0xc) = *(undefined4 *)PTR_g_ms_tick_000087d4;
  *(int *)PTR_DAT_000087e0 = *(int *)PTR_g_ms_tick_000087d4 + -3000;
  *(undefined4 *)PTR_DAT_000087e4 = *(undefined4 *)PTR_g_ms_tick_000087d4;
  puVar1 = PTR_DAT_000087d8;
  *(undefined4 *)(PTR_DAT_000087d8 + -0x40) = *(undefined4 *)PTR_g_ms_tick_000087d4;
  *(undefined4 *)(puVar1 + 0x28) = *(undefined4 *)PTR_g_ms_tick_000087d4;
  *(undefined4 *)(puVar1 + 0x48) = *(undefined4 *)PTR_g_ms_tick_000087d4;
  *PTR_g_airplay_playing_000087e8 = 0;
  *PTR_DAT_000087ec = 0;
  return;
}



// ===== TimerIntClear @ 0x087f0  size=28  callers=[app_Timer0A_Handler,app_Timer1A_Handler]

void TimerIntClear(int param_1,undefined4 param_2)

{
  int iVar1;
  
  iVar1 = TimerBaseValid(param_1);
  if (iVar1 == 0) {
    driverlib_assert_fail(s____driverlib_timer_c_0000880c,0x43c);
  }
  *(undefined4 *)(param_1 + 0x24) = param_2;
  return;
}



// ===== TimerIntEnable @ 0x08824  size=32  callers=[timers_init]

void TimerIntEnable(int param_1,uint param_2)

{
  int iVar1;
  
  iVar1 = TimerBaseValid(param_1);
  if (iVar1 == 0) {
    driverlib_assert_fail(s____driverlib_timer_c_00008844,0x3d5);
  }
  *(uint *)(param_1 + 0x18) = *(uint *)(param_1 + 0x18) | param_2;
  return;
}



// ===== TimerLoadSet @ 0x0885c  size=72  callers=[timers_init]

void TimerLoadSet(int param_1,uint param_2,undefined4 param_3)

{
  int iVar1;
  
  iVar1 = TimerBaseValid(param_1);
  if (iVar1 == 0) {
    driverlib_assert_fail(s____driverlib_timer_c_000088a4,0x28d);
  }
  if (((param_2 != 0xff) && (param_2 != 0xff00)) && (param_2 != 0xffff)) {
    driverlib_assert_fail(s____driverlib_timer_c_000088a4,0x28e);
  }
  if ((param_2 & 0xff) != 0) {
    *(undefined4 *)(param_1 + 0x28) = param_3;
  }
  if ((param_2 & 0xff00) != 0) {
    *(undefined4 *)(param_1 + 0x2c) = param_3;
  }
  return;
}



// ===== UARTBaseValid @ 0x088bc  size=30  callers=[UARTCharPut,UARTConfigSetExpClk,UARTDisable,UARTEnable,UARTIntEnable]

undefined1 UARTBaseValid(undefined *param_1)

{
  undefined1 uVar1;
  
  if (((param_1 == PTR_UART0_000088dc) || (param_1 == PTR_UART1_000088e0)) ||
     (param_1 == PTR_DAT_000088e4)) {
    uVar1 = 1;
  }
  else {
    uVar1 = 0;
  }
  return uVar1;
}



// ===== UARTCharPut @ 0x088e8  size=40  callers=[uart_write]

undefined4 UARTCharPut(undefined4 *param_1,undefined4 param_2)

{
  int iVar1;
  
  iVar1 = UARTBaseValid(param_1);
  if (iVar1 == 0) {
    driverlib_assert_fail(s____driverlib_uart_c_00008910,0x462);
  }
  do {
  } while ((param_1[6] & 0x20) != 0);
  *param_1 = param_2;
  return 1;
}



// ===== UARTConfigSetExpClk @ 0x08924  size=204  callers=[uart0_init]

void UARTConfigSetExpClk(int param_1,uint param_2,uint param_3,undefined4 param_4)

{
  int iVar1;
  uint uVar2;
  
  iVar1 = UARTBaseValid(param_1);
  if (iVar1 == 0) {
    driverlib_assert_fail(s____driverlib_uart_c_000089f0,0x10d);
  }
  if (param_3 == 0) {
    driverlib_assert_fail(s____driverlib_uart_c_000089f0,0x10e);
  }
  if (((((*(uint *)PTR_SYSCTL_00008a04 & 0x70000000) == 0) ||
       ((*(uint *)PTR_SYSCTL_00008a04 & DAT_00008a08) == 0x10000000)) ||
      (((*(uint *)PTR_SYSCTL_00008a04 & DAT_00008a08) == DAT_00008a0c &&
       ((*(uint *)PTR_SYSCTL_00008a04 & 0xffff) == 2)))) ||
     (((*(uint *)PTR_SYSCTL_00008a04 & DAT_00008a08) == DAT_00008a10 &&
      ((*(uint *)PTR_SYSCTL_00008a04 & 0xffff) == 0)))) {
    iVar1 = 0x10;
  }
  else {
    iVar1 = 8;
  }
  if (param_2 < param_3 * iVar1) {
    driverlib_assert_fail(s____driverlib_uart_c_000089f0,0x10f);
  }
  UARTDisable(param_1);
  if (param_2 < param_3 << 4) {
    *(uint *)(param_1 + 0x30) = *(uint *)(param_1 + 0x30) | 0x20;
    param_3 = param_3 >> 1;
  }
  else {
    *(uint *)(param_1 + 0x30) = *(uint *)(param_1 + 0x30) & 0xffffffdf;
  }
  uVar2 = (param_2 << 3) / param_3 + 1;
  *(uint *)(param_1 + 0x24) = uVar2 >> 7;
  *(uint *)(param_1 + 0x28) = uVar2 >> 1 & 0x3f;
  *(undefined4 *)(param_1 + 0x2c) = param_4;
  *(undefined4 *)(param_1 + 0x18) = 0;
  UARTEnable(param_1);
  return;
}



// ===== UARTDisable @ 0x08a14  size=52  callers=[UARTConfigSetExpClk]

void UARTDisable(int param_1)

{
  int iVar1;
  
  iVar1 = UARTBaseValid(param_1);
  if (iVar1 == 0) {
    driverlib_assert_fail(s____driverlib_uart_c_00008a48,0x1be);
  }
  do {
  } while ((*(uint *)(param_1 + 0x18) & 8) != 0);
  *(uint *)(param_1 + 0x2c) = *(uint *)(param_1 + 0x2c) & 0xffffffef;
  *(uint *)(param_1 + 0x30) = *(uint *)(param_1 + 0x30) & 0xfffffcfe;
  return;
}



// ===== UARTEnable @ 0x08a5c  size=42  callers=[UARTConfigSetExpClk]

void UARTEnable(int param_1)

{
  int iVar1;
  
  iVar1 = UARTBaseValid(param_1);
  if (iVar1 == 0) {
    driverlib_assert_fail(s____driverlib_uart_c_00008a88,0x19e);
  }
  *(uint *)(param_1 + 0x2c) = *(uint *)(param_1 + 0x2c) | 0x10;
  *(uint *)(param_1 + 0x30) = *(uint *)(param_1 + 0x30) | 0x301;
  return;
}



// ===== uart0_init @ 0x08a9c  size=54  callers=[boot_banner_and_hw_init,key_event_handler]

void uart0_init(void)

{
  undefined4 uVar1;
  
  SysCtlPeripheralEnable(DAT_00008ad4);
  uVar1 = SysCtlClockGet();
  UARTConfigSetExpClk(PTR_UART0_00008ad8,uVar1,0x1c200,0x60);
  GPIOPinTypeUART(&GPIO_PORTA,3);
  IntEnable(0x15);
  UARTIntEnable(PTR_UART0_00008ad8,0x50);
  return;
}



// ===== UARTIntEnable @ 0x08adc  size=32  callers=[uart0_init]

void UARTIntEnable(int param_1,uint param_2)

{
  int iVar1;
  
  iVar1 = UARTBaseValid(param_1);
  if (iVar1 == 0) {
    driverlib_assert_fail(s____driverlib_uart_c_00008afc,0x55a);
  }
  *(uint *)(param_1 + 0x38) = *(uint *)(param_1 + 0x38) | param_2;
  return;
}



// ===== app_UART0_Handler @ 0x08b10  size=68  callers=[]

void app_UART0_Handler(void)

{
  byte bVar1;
  undefined *puVar2;
  undefined4 uVar3;
  
  *(uint *)(PTR_UART0_00008b54 + 0x44) = *(uint *)(PTR_UART0_00008b54 + 0x44) | 0x50;
  while (puVar2 = PTR_g_uart0_rx_idx_00008b58, (*(uint *)(PTR_UART0_00008b54 + 0x18) & 0x10) == 0) {
    uVar3 = *(undefined4 *)PTR_UART0_00008b54;
    bVar1 = *PTR_g_uart0_rx_idx_00008b58;
    *PTR_g_uart0_rx_idx_00008b58 = bVar1 + 1;
    PTR_g_uart0_rx_buf_unused_00008b5c[bVar1] = (char)uVar3;
    if (*puVar2 == '2') {
      *puVar2 = 0;
    }
  }
  PTR_g_uart0_rx_idx_00008b58[2] = 5;
  return;
}



// ===== uart_write @ 0x08b60  size=28  callers=[uart_printf]

void uart_write(undefined1 *param_1,int param_2)

{
  bool bVar1;
  
  while (bVar1 = param_2 != 0, param_2 = param_2 + -1, bVar1) {
    UARTCharPut(PTR_UART0_00008b7c,*param_1);
    param_1 = param_1 + 1;
  }
  return;
}



// ===== uart_activity_countdown @ 0x08b80  size=18  callers=[app_SysTick_Handler]

void uart_activity_countdown(void)

{
  if (*PTR_g_uart0_active_countdown_00008b94 != '\0') {
    *PTR_g_uart0_active_countdown_00008b94 = *PTR_g_uart0_active_countdown_00008b94 + -1;
  }
  return;
}



// ===== app_GPIOD_Handler @ 0x08b98  size=36  callers=[]

void app_GPIOD_Handler(void)

{
  undefined1 uVar1;
  
  uVar1 = GPIOPinIntStatus(PTR_GPIO_PORTD_00008bbc,1);
  if (*PTR_g_wake_flag_00008bc0 == '\x01') {
    *PTR_g_wake_flag_00008bc0 = 2;
  }
  GPIOPinIntClear(PTR_GPIO_PORTD_00008bbc,uVar1);
  return;
}



// ===== set_master_volume @ 0x08bc4  size=120  callers=[amp_set_unmuted,auto_switch_to_airplay,bco_init_state_machine,bco_message_handler,dsp_boot,fullsound_set,key_event_handler,main,remote_settings_cmd,status_led_and_aux_task]

void set_master_volume(int param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4)

{
  undefined4 local_10;
  
  local_10 = param_4;
  uart_printf(s_MasterVolume__d_00008c3c,param_1);
  if (0x3f < (byte)PTR_g_volume_per_source_00008c50[(byte)*PTR_g_source_index_00008c54]) {
    PTR_g_volume_per_source_00008c50[(byte)*PTR_g_source_index_00008c54] = 0x27;
  }
  local_10 = CONCAT13((char)*(undefined4 *)(PTR_volume_gain_table_00008c58 + param_1 * 4),
                      CONCAT12((char)((uint)*(undefined4 *)
                                             (PTR_volume_gain_table_00008c58 + param_1 * 4) >> 8),
                               CONCAT11((char)((uint)*(undefined4 *)
                                                      (PTR_volume_gain_table_00008c58 + param_1 * 4)
                                              >> 0x10),
                                        (char)((uint)*(undefined4 *)
                                                      (PTR_volume_gain_table_00008c58 + param_1 * 4)
                                              >> 0x18))));
  *PTR_g_volume_index_00008c5c = (char)param_1;
  *(short *)PTR_g_volume_u16_00008c60 = (short)param_1;
  dsp_write_cmd(PTR_dsp_cmd_templates_00008c64,&local_10);
  dsp_write_cmd(PTR_dsp_cmd_templates_00008c64 + 0xc,&local_10);
  dsp_write_cmd(PTR_dsp_cmd_templates_00008c64 + 4,&local_10);
  return;
}



// ===== module_poll @ 0x08c68  size=720  callers=[main]

void module_poll(void)

{
  undefined *puVar1;
  int iVar2;
  undefined1 auStack_7c [4];
  char local_78;
  char local_77;
  char local_76;
  char local_75;
  char local_74;
  char local_73;
  char local_72;
  char local_71;
  char local_70;
  char local_6f;
  char local_6e;
  char local_6d;
  
  if ((200 < (uint)(*(int *)PTR_g_ms_tick_00008f40 - *(int *)PTR_g_module_poll_ts_00008f44)) &&
     (iVar2 = dsp_verify_or_reset(), iVar2 == 0)) {
    *(undefined4 *)PTR_g_module_poll_ts_00008f44 = *(undefined4 *)PTR_g_ms_tick_00008f40;
    iVar2 = GPIOPinRead(PTR_GPIO_PORTC_00008f48,0x20);
    if (iVar2 == 0) {
      bco_read_register(0x11,PTR_g_module_status_00008f68);
      if (PTR_g_module_status_00008f68[2] != PTR_g_module_poll_ts_00008f44[0x11]) {
        PTR_g_module_poll_ts_00008f44[0x11] = PTR_g_module_status_00008f68[2];
        uart_printf(&DAT_00008f6c,PTR_g_module_status_00008f68[2]);
        uart_printf(s_DMxxxxStatus__Reg_17___3___x_00008f8c,PTR_g_module_status_00008f68[3]);
      }
      if ((PTR_g_module_status_00008f68[2] != '%') && (PTR_g_module_status_00008f68[2] != -1)) {
        *PTR_g_status25_count_00008fac = 0;
      }
      puVar1 = PTR_g_status25_count_00008fac;
      switch(PTR_g_module_status_00008f68[2]) {
      case 0x20:
        *PTR_g_led_state_00008fb8 = 3;
        break;
      case 0x21:
        iVar2 = GPIOPinRead(PTR_GPIO_PORTC_00008f48,0x20);
        if (iVar2 == 0) {
          bco_read_string(0x38,auStack_7c);
          bco_read_register(0x32,PTR_g_module_status_00008f68);
          if (((((((local_78 != '1') || (local_77 != '9')) || (local_76 != '2')) ||
                ((local_75 != '.' || (local_74 != '1')))) || (local_73 != '6')) ||
              (((local_72 != '8' || (local_71 != '.')) ||
               ((local_70 != '1' || (((local_6f != '.' || (local_6e != '1')) || (local_6d != '\0')))
                ))))) &&
             ((((local_78 != '1' || (local_77 != '6')) ||
               ((local_76 != '9' ||
                ((((local_75 != '.' || (local_74 != '2')) ||
                  ((local_73 != '5' ||
                   (((local_72 != '4' || (local_71 != '.')) || (local_70 != '1')))))) ||
                 ((local_6f != '.' || (local_6e != '1')))))))) || (local_6d != '\0')))) {
            if ((((PTR_g_module_status_00008f68[2] == '1') ||
                 (PTR_g_module_status_00008f68[2] == '2')) ||
                (PTR_g_module_status_00008f68[2] == '3')) &&
               ((PTR_g_module_status_00008f68[3] == '2' && (*PTR_DAT_00008fb0 == '\x02')))) {
              *(undefined4 *)PTR_DAT_00008fb4 = *(undefined4 *)PTR_g_ms_tick_00008f40;
              *(undefined4 *)(PTR_g_module_poll_ts_00008f44 + -0x60) =
                   *(undefined4 *)PTR_g_ms_tick_00008f40;
              iVar2 = GPIOPinRead(PTR_GPIO_PORTC_00008f48,0x20);
              if (iVar2 == 0) {
                *PTR_g_led_state_00008fb8 = 2;
                *PTR_DAT_00008fbc = 0;
              }
            }
            else if ((2999 < (uint)(*(int *)PTR_g_ms_tick_00008f40 - *(int *)PTR_DAT_00008fb4)) &&
                    ((*PTR_g_led_state_00008fb8 != '\a' && (*PTR_g_led_state_00008fb8 != '\x06'))))
            {
              *PTR_g_led_state_00008fb8 = 0;
            }
          }
        }
        break;
      default:
        if (*PTR_g_bco_started_00008fe4 != '\0') {
          *PTR_g_led_state_00008fb8 = 2;
        }
        iVar2 = GPIOPinRead(PTR_GPIO_PORTE_00008fe8,0x10);
        if ((iVar2 != 0) && (iVar2 = GPIOPinRead(PTR_GPIO_PORTE_00008fe8,8), iVar2 != 0)) {
          GPIOPinRead(PTR_GPIO_PORTE_00008fe8,2);
        }
        *PTR_g_led_state_00008fb8 = 0xc;
        break;
      case 0x23:
      case 0x26:
        settings_write_u8(4,1);
        enter_bootloader_update();
        break;
      case 0x24:
        *PTR_g_led_state_00008fb8 = 3;
        break;
      case 0x25:
        *PTR_g_status25_count_00008fac = *PTR_g_status25_count_00008fac + '\x01';
        if (2 < (byte)*puVar1) {
          bco_send_cmd(0xe2,0);
          delay_ms(200);
          i2c_write_reg(0x34,5,0x9c);
          uart_printf(&DAT_00008fc0);
          bco_send_cmd(0x48,0x9f,0);
          delay_ms(200);
          delay_ms(200);
          delay_ms(200);
          delay_ms(200);
          boot_banner_and_hw_init();
          *PTR_g_bco_state_00008fdc = 0;
          *PTR_g_sys_ready_00008fe0 = 0;
        }
      }
    }
    else {
      uart_printf(&DAT_00008f4c);
    }
  }
  return;
}



// ===== stub_nop @ 0x08fec  size=2  callers=[key_event_handler]

void stub_nop(void)

{
  return;
}



// ===== bco_send_cmd @ 0x08ff0  size=92  callers=[auto_switch_to_airplay,key_event_handler,main,module_poll]

void bco_send_cmd(undefined4 param_1,undefined4 param_2,undefined4 param_3)

{
  if (*PTR_g_sys_ready_0000904c != '\0') {
    delay_ms(2);
    GPIOPinWrite(PTR_GPIO_PORTC_00009050,0x10,0);
    *PTR_g_module_cs_idle_00009054 = 0;
    delay_ms(2);
    bco_spi_byte_escaped(0);
    bco_spi_byte_escaped(param_1);
    bco_spi_byte_escaped(param_2);
    bco_spi_byte_escaped(param_3);
    delay_ms(2);
    GPIOPinWrite(PTR_GPIO_PORTC_00009050,0x10);
    *PTR_g_module_cs_idle_00009054 = 1;
  }
  return;
}



// ===== bco_send_block @ 0x09058  size=128  callers=[bco_get_cne,bco_message_handler,bco_write_cne,iap_send_ack,iap_send_packet,key_event_handler,set_airplay_volume]

void bco_send_block(undefined4 param_1,undefined1 *param_2,uint param_3)

{
  uint uVar1;
  
  if (*PTR_g_sys_ready_000090d8 != '\0') {
    delay_ms(2);
    GPIOPinWrite(PTR_GPIO_PORTC_000090dc,0x10,0);
    *PTR_g_module_cs_idle_000090e0 = 0;
    delay_ms(2);
    bco_spi_byte_escaped(2);
    bco_spi_byte_escaped(param_1);
    bco_spi_byte_escaped(param_3 & 0xff);
    bco_spi_byte_escaped((param_3 & 0xffff) >> 8);
    for (uVar1 = 0; uVar1 < param_3; uVar1 = uVar1 + 1) {
      bco_spi_byte_escaped(*param_2);
      param_2 = param_2 + 1;
    }
    delay_ms(2);
    GPIOPinWrite(PTR_GPIO_PORTC_000090dc,0x10);
    *PTR_g_module_cs_idle_000090e0 = 1;
  }
  return;
}



// ===== rt_fpclassify @ 0x090e4  size=40  callers=[vprintf_core]

uint rt_fpclassify(int param_1,uint param_2)

{
  uint uVar1;
  
  uVar1 = 0;
  if (param_1 != 0 || (param_2 & 0xfffff) != 0) {
    uVar1 = 4;
  }
  if ((param_2 & 0x7fffffff) >> 0x14 != 0) {
    uVar1 = uVar1 | 1;
  }
  if ((param_2 & 0x7fffffff) >> 0x14 == 0x7ff) {
    uVar1 = uVar1 | 2;
  }
  if (uVar1 == 1) {
    uVar1 = 5;
  }
  return uVar1;
}



// ===== driverlib_assert_fail @ 0x0910c  size=18  callers=[FlashErase,FlashProgram,GPIODirModeSet,GPIOIntTypeSet,GPIOPadConfigSet,GPIOPinIntClear,GPIOPinIntEnable,GPIOPinIntStatus,GPIOPinRead,GPIOPinTypeGPIOInput,GPIOPinTypeGPIOOutput,GPIOPinTypeSSI,GPIOPinTypeUART,GPIOPinWrite,I2CMasterIntClear,IntEnable,SSIConfigSetExpClk,SSIDataGetNonBlocking,SSIDataPutNonBlocking,SSIEnable,SSIIntClear,SSIIntStatus,SysCtlPeripheralDisable,SysCtlPeripheralEnable,TimerConfigure,TimerEnable,TimerIntClear,TimerIntEnable,TimerLoadSet,UARTCharPut,UARTConfigSetExpClk,UARTDisable,UARTEnable,UARTIntEnable]

void driverlib_assert_fail(undefined4 param_1,undefined4 param_2)

{
  uart_printf(s_Assert_error__Line__d__File__s_00009120,param_2,param_1);
  return;
}



// ===== bco_wait_reg_e3 @ 0x09140  size=44  callers=[auto_switch_to_airplay,key_event_handler]

void bco_wait_reg_e3(uint param_1)

{
  byte bVar1;
  uint local_10;
  
  local_10 = 0;
  bVar1 = 0;
  do {
    delay_ms(0x28);
    bVar1 = bVar1 + 1;
    bco_read_register(0xe3,&local_10);
    if ((local_10 >> 0x10 & 0xff) == param_1) {
      return;
    }
  } while (bVar1 < 100);
  return;
}



// ===== bco_read_byte @ 0x0916c  size=44  callers=[bco_init_state_machine,bco_message_handler,bco_read_register,bco_read_string]

int bco_read_byte(void)

{
  int iVar1;
  int iVar2;
  int unaff_r5;
  
  iVar1 = ssi_xfer_wrap(0xff);
  if (iVar1 == 0x27) {
    iVar2 = ssi_xfer_wrap(0xff);
    if (iVar2 == 0x27) {
      iVar1 = 0x27;
    }
    else {
      iVar1 = unaff_r5;
      if (iVar2 == 1) {
        iVar1 = 0xff;
      }
    }
  }
  return iVar1;
}



// ===== bco_spi_byte_escaped @ 0x09198  size=12  callers=[bco_init_state_machine,bco_message_handler,bco_read_register,bco_read_string,bco_send_block,bco_send_cmd]

void bco_spi_byte_escaped(undefined4 param_1)

{
  bco_spi_escape(param_1);
  return;
}



// ===== bco_spi_escape @ 0x091a4  size=56  callers=[bco_spi_byte_escaped]

void bco_spi_escape(int param_1)

{
  if (param_1 == 0xff) {
    ssi_xfer_wrap(0x27);
    ssi_xfer_wrap(1);
  }
  else if (param_1 == 0x27) {
    ssi_xfer_wrap(0x27);
    ssi_xfer_wrap(0x27);
  }
  else {
    ssi_xfer_wrap(param_1);
  }
  return;
}



// ===== strcat_len @ 0x091dc  size=38  callers=[bco_write_cne]

int strcat_len(char *param_1,char *param_2)

{
  int iVar1;
  
  iVar1 = 0;
  for (; *param_1 != '\0'; param_1 = param_1 + 1) {
    iVar1 = iVar1 + 1;
  }
  for (; *param_2 != '\0'; param_2 = param_2 + 1) {
    *param_1 = *param_2;
    iVar1 = iVar1 + 1;
    param_1 = param_1 + 1;
  }
  *param_1 = '\0';
  return iVar1;
}



// ===== strcmp @ 0x09202  size=54  callers=[bco_configure_properties,bco_write_cne]

int strcmp(char *__s1,char *__s2)

{
  int iVar1;
  
  iVar1 = (uint)(byte)*__s1 - (uint)(byte)*__s2;
  while (((iVar1 == 0 && (*__s2 != 0)) && (*__s1 != 0))) {
    __s1 = __s1 + 1;
    __s2 = __s2 + 1;
    iVar1 = (uint)(byte)*__s1 - (uint)(byte)*__s2;
  }
  if (iVar1 < 1) {
    if (iVar1 < 0) {
      iVar1 = -1;
    }
  }
  else {
    iVar1 = 1;
  }
  return iVar1;
}



// ===== strcpy @ 0x09238  size=24  callers=[bco_get_cne,bco_write_cne]

char * strcpy(char *__dest,char *__src)

{
  for (; *__src != '\0'; __src = __src + 1) {
    *__dest = *__src;
    __dest = __dest + 1;
  }
  *__dest = '\0';
  return (char *)((int)&MasterStackPointer + 1);
}



// ===== strlen @ 0x09250  size=18  callers=[bco_get_cne,bco_write_cne]

size_t strlen(char *__s)

{
  size_t sVar1;
  
  sVar1 = 0;
  for (; *__s != '\0'; __s = __s + 1) {
    sVar1 = sVar1 + 1;
  }
  return sVar1;
}



// ===== iap_rx_byte @ 0x09264  size=154  callers=[bco_message_handler]

void iap_rx_byte(int param_1)

{
  byte bVar1;
  undefined1 uVar2;
  undefined *puVar3;
  
  puVar3 = PTR_g_iap_rx_00009300;
  uVar2 = (undefined1)param_1;
  if ((PTR_g_iap_rx_00009300[0x10a] == -1) && (param_1 == 0x55)) {
    PTR_g_iap_rx_00009300[0x102] = 1;
    puVar3[0x100] = 0xf0;
    *puVar3 = 0xff;
    puVar3[1] = 0x55;
    puVar3[0x101] = 2;
  }
  else if (PTR_g_iap_rx_00009300[0x102] != '\0') {
    if ((byte)PTR_g_iap_rx_00009300[0x101] < 0xa0) {
      bVar1 = PTR_g_iap_rx_00009300[0x101];
      PTR_g_iap_rx_00009300[0x101] = PTR_g_iap_rx_00009300[0x101] + '\x01';
      puVar3[bVar1] = uVar2;
    }
    if (PTR_g_iap_rx_00009300[0x101] == '\x03') {
      PTR_g_iap_rx_00009300[0x100] = uVar2;
    }
    if ((byte)PTR_g_iap_rx_00009300[0x100] + 4 <= (uint)(byte)PTR_g_iap_rx_00009300[0x101]) {
      iap_frame_dispatch();
      puVar3 = PTR_g_iap_rx_00009300;
      PTR_g_iap_rx_00009300[0x102] = 0;
      puVar3[0x100] = 0xf0;
      puVar3[0x10a] = 0;
    }
  }
  PTR_g_iap_rx_00009300[0x10a] = uVar2;
  return;
}



// ===== iap_send_ack @ 0x09304  size=94  callers=[iap_frame_dispatch]

void iap_send_ack(undefined1 param_1)

{
  undefined1 local_1c;
  undefined1 local_1b;
  undefined1 local_1a;
  undefined1 local_19;
  undefined1 local_18;
  undefined1 local_17;
  undefined1 local_16;
  undefined1 local_15;
  undefined1 local_14;
  undefined1 local_13;
  
  local_1c = 0xff;
  local_1b = 0x55;
  local_1a = 6;
  local_19 = 0;
  local_18 = 0x41;
  local_17 = PTR_g_iap_rx_00009364[0x108];
  local_16 = PTR_g_iap_rx_00009364[0x109];
  local_15 = 0;
  local_14 = param_1;
  local_13 = iap_checksum(&local_1a,7);
  bco_send_block(0x79,&local_1c,10);
  return;
}



// ===== iap_checksum @ 0x09368  size=30  callers=[iap_send_ack,iap_send_packet]

char iap_checksum(int param_1,int param_2)

{
  uint uVar1;
  char cVar2;
  
  cVar2 = '\0';
  for (uVar1 = 0; (int)uVar1 < param_2; uVar1 = uVar1 + 1 & 0xffff) {
    cVar2 = *(char *)(param_1 + uVar1) + cVar2;
  }
  return -cVar2;
}



// ===== set_airplay_volume @ 0x09388  size=102  callers=[key_event_handler]

void set_airplay_volume(int param_1)

{
  undefined3 local_10;
  char local_d;
  
  if (*PTR_g_source_index_000093f0 != '\0') {
    if (param_1 == 0) {
      local_d = -1;
    }
    else if (param_1 < 0x34) {
      local_d = (char)param_1 * -4 + -0x10;
    }
    else {
      local_d = ((char)param_1 + -0x33) * -3 + '$';
    }
    local_10 = 0x10303;
    uart_printf(&DAT_000093f4,local_d);
    if (*PTR_g_sys_ready_0000940c != '\0') {
      bco_send_block(0x40,&local_10,4);
    }
  }
  return;
}



// ===== sw_timer_tick @ 0x09410  size=30  callers=[app_SysTick_Handler]

void sw_timer_tick(void)

{
  undefined *puVar1;
  
  puVar1 = PTR_DAT_00009430;
  if (*(short *)(PTR_DAT_00009430 + 8) != 0) {
    *(short *)(PTR_DAT_00009430 + 8) = *(short *)(PTR_DAT_00009430 + 8) + -1;
    if (*(short *)(puVar1 + 8) == 0) {
      puVar1[3] = 0;
    }
  }
  return;
}



// ===== main @ 0x09434  size=390  callers=[rt_entry]

void main(void)

{
  uint uVar1;
  int iVar2;
  
  SysCtlClockSet(DAT_000095bc);
  *PTR_g_dsp_error_latched_000095c0 = 0;
  SysCtlLDOSet();
  boot_banner_and_hw_init();
  uart_printf(&DAT_000095c4);
  uart_printf(s_Update_Time_is_2011_11_10_000095e8);
  uVar1 = SysCtlResetCause_read();
  if (((uVar1 & 0x18) == 0) || (iVar2 = settings_read_u8(0x11), iVar2 != 1)) {
    *PTR_g_bco_started_00009604 = 0;
    *PTR_g_bco_state_00009608 = 0;
  }
  else {
    *PTR_g_bco_started_00009604 = 1;
    uart_printf(&DAT_0000960c);
    uart_printf(s_Beep_switch_enable_0__00009628);
    iVar2 = settings_read_u8(0x10);
    if (iVar2 == 0) {
      set_master_volume(PTR_g_volume_per_source_00009640[(byte)*PTR_g_source_index_00009644]);
    }
    iVar2 = settings_read_u8(0x12);
    if (iVar2 == 0) {
      amp_set_unmuted(1);
      *PTR_g_sys_ready_00009648 = 1;
      *(undefined4 *)PTR_g_led_period_ms_0000964c = 500;
      *PTR_g_bco_state_00009608 = 8;
      *PTR_g_led_beep_state_00009650 = 2;
    }
    else {
      *PTR_g_sys_ready_00009648 = 0;
    }
  }
  SysCtlResetCause_read();
  SysCtlResetCauseClear();
  settings_write_u8(0x11,2);
  do {
    if (*PTR_g_powered_on_00009654 != '\0') {
      bco_init_state_machine();
      if (*PTR_g_sys_ready_00009648 == '\0') {
        *PTR_g_status25_count_0000968c = 0;
      }
      else {
        module_poll();
        if (*PTR_g_adhoc_request_00009658 != '\0') {
          bco_send_cmd(0x48,0x9d,0);
          *PTR_g_adhoc_request_00009658 = 0;
          *PTR_DAT_0000965c = 2;
          uart_printf(&DAT_00009660);
        }
      }
      status_led_and_aux_task();
    }
    key_event_handler();
    if (*PTR_g_wake_flag_00009690 == '\x02') {
      SysCtlClockGet();
      systick_init_1ms();
      timers_init();
      *PTR_g_wake_flag_00009690 = 3;
      *(undefined4 *)PTR_DAT_00009698 = *(undefined4 *)PTR_g_ms_tick_00009694;
    }
    if (*PTR_g_wake_flag_00009690 == '\x03') {
      if (200 < (uint)(*(int *)PTR_g_ms_tick_00009694 - *(int *)PTR_DAT_00009698)) {
        enter_low_power();
      }
    }
    if (*PTR_g_wake_flag_00009690 == '\x01') {
      enter_low_power();
    }
    if (*PTR_DAT_0000969c != '\0') {
      *PTR_DAT_0000969c = 0;
      uart_printf(&DAT_000096a0);
      settings_write_u8(0,PTR_g_volume_per_source_00009640[1]);
      settings_write_u8(5,*PTR_g_volume_per_source_00009640);
      settings_write_u8(0x10,*PTR_g_muted_000096b0);
      settings_write_u8(0x11,1);
      settings_write_u8(0x12,*PTR_DAT_000096b4);
      SysCtlReset();
    }
  } while( true );
}



// ===== strcpy_len @ 0x096b8  size=26  callers=[bco_configure_properties]

int strcpy_len(char *param_1,char *param_2)

{
  int iVar1;
  
  iVar1 = 0;
  for (; *param_1 != '\0'; param_1 = param_1 + 1) {
    *param_2 = *param_1;
    param_2 = param_2 + 1;
    iVar1 = iVar1 + 1;
  }
  *param_2 = '\0';
  return iVar1;
}



// ===== rt_locale_init_a @ 0x096d4  size=34  callers=[rt_lib_init]

undefined * rt_locale_init_a(undefined4 param_1,char *param_2)

{
  int iVar1;
  
  if (((param_2 == (char *)0x0) || (*param_2 == '\0')) ||
     (iVar1 = rt_strcmp_fast(PTR_LAB_00003b60_2_000096f8 + 0x96e6), iVar1 == 0)) {
    return PTR_LAB_000096fc + 0x96f6;
  }
  return (undefined *)0x0;
}



// ===== rt_locale_init_b @ 0x09700  size=34  callers=[rt_lib_init]

undefined * rt_locale_init_b(undefined4 param_1,char *param_2)

{
  int iVar1;
  
  if (((param_2 == (char *)0x0) || (*param_2 == '\0')) ||
     (iVar1 = rt_strcmp_fast(PTR_PTR_00009724 + 0x9712), iVar1 == 0)) {
    return PTR_LAB_00009728 + 0x9722;
  }
  return (undefined *)0x0;
}



