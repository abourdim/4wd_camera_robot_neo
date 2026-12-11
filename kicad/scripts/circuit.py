"""New 4WD camera robot: the circuit as data.
Each part: ref, symbol lib_id, value, footprint, LCSC, {pin number: net}, group, extra fields.
Pins not listed are not connected (a no-connect flag is drawn)."""

R0805 = 'Resistor_SMD:R_0805_2012Metric_Pad1.20x1.40mm_HandSolder'
C0805 = 'Capacitor_SMD:C_0805_2012Metric_Pad1.18x1.45mm_HandSolder'
L0805 = 'LED_SMD:LED_0805_2012Metric_Pad1.15x1.40mm_HandSolder'
SOT23 = 'Package_TO_SOT_SMD:SOT-23_Handsoldering'
SOT236 = 'Package_TO_SOT_SMD:SOT-23-6_Handsoldering'
SOD123 = '4wd_camera_robot:D_SOD-123_HandSolder'
NR = '4wd_camera_robot:'

# LCSC numbers. 'ok' = checked (stock lists of the earlier boards, or LCSC/JLCPCB listing);
# 'check' = proposed, confirm on LCSC before ordering.
LC = {
    '100nF': ('C314285', 'ok', '0805B104J500CT, in stock'),
    '10nF': ('C1710', 'check', 'CL21B103KBANNNC'),
    '1uF': ('C344178', 'ok', 'TCC0805X7R105K500DTS, in stock'),
    '10uF': ('C386085', 'ok', 'TMK212BBJ106KG-T 25 V, in stock'),
    '22uF': ('C45783', 'ok', 'CL21A226MAQNNNE 25 V'),
    '470uF': ('C335982', 'ok', 'RVT1A471M0607 10 V, in stock'),
    '10k': ('C2930231', 'ok', 'FRC0805J103TS, in stock'),
    '1k': ('C95781', 'ok', 'RC0805FR-071KL, in stock'),
    '5.1k': ('C27834', 'ok', '0805W8F5101T5E, in stock'),
    '100R': ('C17408', 'ok', '0805W8F1000T5E'),
    '220R': ('C17557', 'ok', '0805W8F2200T5E'),
    '100k': ('C149504', 'ok', '0805W8F1003T5E'),
    '1.2k': ('C17379', 'check', '0805W8F1201T5E'),
    '4.7k': ('C17673', 'check', '0805W8F4701T5E'),
    '470k': ('C17709', 'check', '0805W8F4703T5E 1 %'),
    '33R': ('C17634', 'check', '0805W8F330JT5E'),
    '0R': ('C17477', 'check', '0805W8F0000T5E jumper'),
}

parts = []
_count = {}


def P(ref, lib, value, fp, lcsc, pins, grp, **kw):
    if ref.endswith('?'):
        pre = ref[:-1]
        _count[pre] = _count.get(pre, 0) + 1
        ref = '%s%d' % (pre, _count[pre])
    d = dict(ref=ref, lib=lib, value=value, fp=fp, pins=pins, grp=grp)
    if isinstance(lcsc, tuple):
        d['lcsc'], d['lcsc_status'], d['mpn'] = lcsc
    else:
        d['lcsc'], d['lcsc_status'], d['mpn'] = lcsc, 'ok' if lcsc.startswith('C') else '', ''
    d.update(kw)
    parts.append(d)
    return d


def R(val, a, b, grp, **kw):
    return P('R?', 'Device:R', val.replace('R', ' Ω') if val.endswith('R') else val, R0805, LC[val], {'1': a, '2': b}, grp, **kw)


def C(val, a, b, grp, **kw):
    lib = 'Device:C_Polarized' if val == '470uF' else 'Device:C'
    fp = NR + 'CP_Elec_6.3x7.7_HandSolder' if val == '470uF' else C0805
    return P('C?', lib, val.replace('u', 'µ'), fp, LC[val], {'1': a, '2': b}, grp, **kw)


def FET(kind, d, g, s, grp, **kw):
    lib = 'Transistor_FET:AO3400A' if kind == 'N' else 'Transistor_FET:AO3401A'
    lc = ('C347475', 'ok', 'AO3400A') if kind == 'N' else ('C347476', 'ok', 'AO3401A')
    return P('Q?', lib, lib.split(':')[1], SOT23, lc, {'1': g, '2': s, '3': d}, grp, **kw)


# ------------------------------------------------------------------ brain
P('U1', 'esp32_cam:ESP32-CAM', 'ESP32-CAM', NR + 'ESP32-CAM', ('', '', 'AI-Thinker ESP32-CAM module + OV2640, on 2 x 8-pin female headers (buy separately)'),
  {'2': 'BUZZ', '3': 'SDA', '4': 'SCL', '5': 'INT_N', '6': 'NEO_IO', '7': 'GND', '9': '+3V3',
   '11': 'IO0', '12': 'GND', '14': 'ESP_RX', '15': 'ESP_TX', '16': 'GND'}, 'esp')
R('4.7k', '+3V3', 'SDA', 'esp'); R('4.7k', '+3V3', 'SCL', 'esp')
R('10k', '+3V3', 'INT_N', 'esp')
R('10k', 'BUZZ', 'GND', 'esp')
R('10k', 'NEO_IO', 'GND', 'esp')
R('33R', 'NEO_IO', 'NEO_DIN', 'esp')
C('10uF', '+3V3', 'GND', 'esp'); C('100nF', '+3V3', 'GND', 'esp')
P('J1', 'Connector:Conn_01x01_Pin', 'EN wire', 'TestPoint:TestPoint_Pad_D1.5mm', ('', '', 'pad for a wire to the module reset (EN) - the ESP32-CAM header has no EN pin'),
  {'1': 'EN'}, 'esp')

# buttons
SW_SMD = NR + 'SW_SPST_Omron_B3FS-100xP_HandSolder'
SWL = ('C412375', 'ok', 'TS665TP 6x6 mm SMD tactile, in stock (check the pads against B3FS)')
P('SW1', 'Switch:SW_Push', 'RESET', SW_SMD, SWL, {'1': 'EN', '2': 'GND'}, 'btn')
P('SW2', 'Switch:SW_Push', 'BOOT', SW_SMD, SWL, {'1': 'IO0', '2': 'GND'}, 'btn')
P('SW3', 'Switch:SW_Push', 'USER1', SW_SMD, SWL, {'1': 'BTN_U1', '2': 'GND'}, 'btn2')
P('SW4', 'Switch:SW_Push', 'USER2', SW_SMD, SWL, {'1': 'BTN_U2', '2': 'GND'}, 'btn2')

# ------------------------------------------------------------------ USB serial
P('U2', 'Interface_USB:CH340C', 'CH340C', NR + 'SOIC-16_3.9x9.9mm_P1.27mm_HandSolder', ('C84681', 'ok', 'CH340C'),
  {'1': 'GND', '2': 'ESP_RX', '3': 'ESP_TX', '4': 'CH_V3', '5': 'USB_DP', '6': 'USB_DM',
   '13': 'DTR_N', '14': 'RTS_N', '16': '+3V3'}, 'usb')
C('100nF', '+3V3', 'GND', 'usb')
R('0R', '+3V3', 'CH_V3', 'usb', note='V3 tied to VCC at 3.3 V supply')
BJT = ('C20526', 'check', 'MMBT3904')
P('Q?', 'Transistor_BJT:MMBT3904', 'MMBT3904', SOT23, BJT, {'1': 'QA_B', '2': 'RTS_N', '3': 'EN'}, 'usb')
R('10k', 'DTR_N', 'QA_B', 'usb')
P('Q?', 'Transistor_BJT:MMBT3904', 'MMBT3904', SOT23, BJT, {'1': 'QB_B', '2': 'DTR_N', '3': 'IO0'}, 'usb')
R('10k', 'RTS_N', 'QB_B', 'usb')
R('10k', '+3V3', 'EN', 'usb')

P('J2', 'Connector:USB_C_Receptacle_USB2.0_16P', 'USB-C', NR + 'USB_C_Receptacle_HRO_TYPE-C-31-M-12_HandSolder',
  ('C165948', 'ok', 'HRO TYPE-C-31-M-12 16P'),
  {'A1': 'GND', 'B1': 'GND', 'A12': 'GND', 'B12': 'GND', 'A4': 'VBUS_DATA', 'A9': 'VBUS_DATA', 'B4': 'VBUS_DATA', 'B9': 'VBUS_DATA',
   'A5': 'CC1', 'B5': 'CC2', 'A6': 'USB_DP', 'B6': 'USB_DP', 'A7': 'USB_DM', 'B7': 'USB_DM', 'S1': 'GND'}, 'usbc')
R('5.1k', 'CC1', 'GND', 'usbc'); R('5.1k', 'CC2', 'GND', 'usbc')
P('U3', 'Power_Protection:USBLC6-2SC6', 'USBLC6-2SC6', SOT236, ('C2827654', 'ok', 'USBLC6-2SC6'),
  {'1': 'USB_DP', '6': 'USB_DP', '3': 'USB_DM', '4': 'USB_DM', '2': 'GND', '5': 'VBUS_DATA'}, 'usbc')
# each USB-C feeds the charger through its own Schottky, so two plugged-in sources never back-feed each other
P('D?', 'Device:D_Schottky', 'B5819W', SOD123, ('C8598', 'ok', 'B5819W'), {'1': 'VBUS', '2': 'VBUS_DATA'}, 'usbc', note='USB-C data port')

# second USB-C, 6-pin power only (as on v5.2): charging only
P('J18', 'Connector:USB_C_Receptacle_PowerOnly_6P', 'USB-C charge', NR + 'USB_C_Receptacle_HRO_TYPE-C-31-M-17_HandSolder',
  ('C283540', 'check', 'HRO TYPE-C-31-M-17 6P power only'),
  {'A5': 'CHG_CC1', 'B5': 'CHG_CC2', 'A9': 'VBUS_CHG', 'B9': 'VBUS_CHG', 'A12': 'GND', 'B12': 'GND', 'S1': 'GND'}, 'usbc2')
R('5.1k', 'CHG_CC1', 'GND', 'usbc2'); R('5.1k', 'CHG_CC2', 'GND', 'usbc2')
P('D?', 'Device:D_Schottky', 'B5819W', SOD123, ('C8598', 'ok', 'B5819W'), {'1': 'VBUS', '2': 'VBUS_CHG'}, 'usbc2', note='USB-C charge port')

# ------------------------------------------------------------------ charger, protection, power path
P('U4', 'Battery_Management:TP4056-42-ESOP8', 'TP4056', NR + 'ESOP-8_EP_HandSolder', ('C16581', 'ok', 'TP4056-42-ESOP8'),
  {'1': 'GND', '2': 'PROG', '3': 'GND', '4': 'VBUS', '5': 'BAT+', '6': 'STDBY_N', '7': 'CHRG_N', '8': 'VBUS', '9': 'GND'}, 'chg')
R('1.2k', 'PROG', 'GND', 'chg', note='1 A charge')
C('10uF', 'VBUS', 'GND', 'chg'); C('10uF', 'BAT+', 'GND', 'chg')
R('1k', 'VBUS', 'LEDR_A', 'chg')
P('D?', 'Device:LED', 'red CHG', L0805, ('C7496834', 'ok', 'red 0805, in stock'), {'1': 'CHRG_N', '2': 'LEDR_A'}, 'chg')
R('1k', 'VBUS', 'LEDG_A', 'chg')
P('D?', 'Device:LED', 'green FULL', L0805, ('C7496832', 'ok', 'green 0805, in stock'), {'1': 'STDBY_N', '2': 'LEDG_A'}, 'chg')

P('U5', 'Battery_Management:DW01A', 'DW01A', SOT236, ('C351410', 'ok', 'DW01A'),
  {'1': 'DW_OD', '2': 'DW_CS', '3': 'DW_OC', '5': 'DW_VCC', '6': 'BAT-'}, 'prot')
R('100R', 'BAT+', 'DW_VCC', 'prot'); C('100nF', 'DW_VCC', 'BAT-', 'prot')
R('1k', 'DW_CS', 'GND', 'prot')
FET('N', 'Q_MID', 'DW_OD', 'BAT-', 'prot', note='discharge switch (FS8205A half)')
FET('N', 'Q_MID', 'DW_OC', 'GND', 'prot', note='charge switch (FS8205A half)')

P('BT1', 'Device:Battery_Cell', '18650', NR + 'BatteryHolder_18650_1x_THT', ('C5339083', 'check', 'MPD BH-18650-PC holder (LCSC often out of stock)'),
  {'1': 'BAT_RAW', '2': 'BAT-'}, 'bat', side='B')
P('J3', 'Connector:Conn_01x02_Pin', 'LiPo JST-PH', 'Connector_JST:JST_PH_S2B-PH-K_1x02_P2.00mm_Horizontal',
  ('C173752', 'ok', 'S2B-PH-K-S, in stock; fit instead of BT1'), {'1': 'BAT_RAW', '2': 'BAT-'}, 'bat2')
FET('P', 'BAT_RAW', 'REV_G', 'BAT+', 'bat2', note='reverse-battery block')
R('10k', 'REV_G', 'BAT-', 'bat2')
R('470k', 'BAT+', 'BAT_SENSE', 'bat2'); R('470k', 'BAT_SENSE', 'GND', 'bat2'); C('100nF', 'BAT_SENSE', 'GND', 'bat2')

# load sharing: USB -> Schottky -> VIN ; battery -> P-FET -> VIN
P('D?', 'Device:D_Schottky', 'B5819W', SOD123, ('C8598', 'ok', 'B5819W'), {'1': 'VIN', '2': 'VBUS'}, 'ls')
FET('P', 'BAT+', 'VBUS_G', 'VIN', 'ls', note='load sharing')
R('100k', 'VBUS_G', 'GND', 'ls')
R('1k', 'VBUS', 'VBUS_G', 'ls')

# soft power
FET('P', 'VSYS', 'PWR_G', 'VIN', 'pwr', note='main power switch')
R('100k', 'VIN', 'PWR_G', 'pwr')
P('D?', 'Diode:1N4148W', '1N4148W', SOD123, ('C81598', 'check', '1N4148W'), {'1': 'PWR_BTN', '2': 'PWR_G'}, 'pwr', note='option A')
P('D?', 'Diode:1N4148W', '1N4148W', SOD123, ('C81598', 'check', '1N4148W'), {'1': 'PWR_BTN', '2': 'PWR_SENSE'}, 'pwr', note='option A')
R('10k', '+3V3', 'PWR_SENSE', 'pwr')
FET('N', 'PWR_G', 'PWR_HOLD', 'GND', 'pwr', note='option A hold')
R('100k', 'PWR_HOLD', 'GND', 'pwr')
P('SW5', 'Switch:SW_Push', 'POWER 12x12', 'Button_Switch_THT:SW_PUSH-12mm_Wuerth-430476085716', ('C17702627', 'check', 'DEALON TC-1212DR-9.5H 12x12 THT (option A)'),
  {'1': 'PWR_BTN', '2': 'GND'}, 'pwrsw')
P('SW6', '02_SK12D07VG4:SK12D07VG4', 'SK12D07VG4', NR + 'SK12D07VG4', ('C393937', 'ok', 'slide switch, in stock (option B)'),
  {'1': 'GND', 'COM': 'PWR_G'}, 'pwrsw2')

# 3.3 V LDO (11 Dec 2026: replaces the TPS63001 buck-boost + 1.5 uH L1, which is leadless and hard to hand-solder).
# AP2112K-3.3: 600 mA, ~0.2 V dropout at 0.5 A, so +3V3 follows the cell below ~3.5 V; firmware cuts off on VSYS_SENSE.
P('U6', 'Regulator_Linear:AP2112K-3.3', 'AP2112K-3.3', 'Package_TO_SOT_SMD:SOT-23-5_HandSoldering', ('C51118', 'ok', 'AP2112K-3.3TRG1 600 mA LDO'),
  {'1': 'VSYS', '2': 'GND', '3': 'VSYS', '5': '+3V3'}, 'bb')
C('10uF', 'VSYS', 'GND', 'bb'); C('100nF', 'VSYS', 'GND', 'bb')
C('22uF', '+3V3', 'GND', 'bb'); C('22uF', '+3V3', 'GND', 'bb')
C('470uF', 'VSYS', 'GND', 'bulk')
R('10k', 'VSYS', 'VSYS_SENSE', 'bb'); R('10k', 'VSYS_SENSE', 'GND', 'bb')

# ------------------------------------------------------------------ I2C devices
def pca(ref, a0, a1, outs, grp, lcgrp):
    pins = {'1': a0, '2': a1, '3': 'GND', '4': 'GND', '5': 'GND', '24': 'GND', '14': 'GND', '23': 'GND',
            '25': 'GND', '26': 'SCL', '27': 'SDA', '28': '+3V3'}
    nums = ['6', '7', '8', '9', '10', '11', '12', '13', '15', '16', '17', '18', '19', '20', '21', '22']
    for n, net in zip(nums, outs):
        if net:
            pins[n] = net
    P(ref, 'Driver_LED:PCA9685PW', 'PCA9685PW', NR + 'TSSOP-28_4.4x9.7mm_P0.65mm_HandSolder', ('C2678753', 'ok', 'PCA9685PW,118'), pins, grp)
    C('100nF', '+3V3', 'GND', lcgrp)


MOT = ['FL', 'FR', 'RL', 'RR']
pca('U7', 'GND', 'GND', ['M_%s_I%s' % (m, ab) for m in MOT for ab in 'AB'] + ['PWM%d' % i for i in range(8, 16)], 'pca1', 'pca1')
for m in MOT:
    for ab in 'AB':
        R('10k', 'M_%s_I%s' % (m, ab), 'GND', 'pca1')
P('J4', 'Connector:Conn_01x10_Pin', 'PWM 8-15', 'Connector_PinHeader_2.54mm:PinHeader_1x10_P2.54mm_Vertical',
  ('C2337', 'check', '2.54 mm male header, cut from a 1x40 strip'),
  dict([(str(i + 1), 'PWM%d' % (8 + i)) for i in range(8)] + [('9', 'VSYS'), ('10', 'GND')]), 'pwmhdr')

P('U10', 'Interface_Expansion:TCA9535PWR', 'TCA9535PWR', NR + 'TSSOP-24_4.4x7.8mm_P0.65mm_HandSolder', ('C130204', 'ok', 'TCA9535PWR'),
  {'1': 'INT_N', '2': 'GND', '3': 'GND', '21': 'GND', '12': 'GND', '22': 'SCL', '23': 'SDA', '24': '+3V3',
   '4': 'BUMP_FL', '5': 'BUMP_FR', '6': 'BUMP_RL', '7': 'BUMP_RR', '8': 'BTN_U1', '9': 'BTN_U2', '10': 'PWR_SENSE', '11': 'IMU_INT',
   '13': 'XSHUT_L', '14': 'XSHUT_C', '15': 'XSHUT_R', '16': 'IR_EN', '17': 'PWR_HOLD'}, 'tca')
C('100nF', '+3V3', 'GND', 'tca')
for n in ['BUMP_FL', 'BUMP_FR', 'BUMP_RL', 'BUMP_RR', 'BTN_U1', 'BTN_U2']:
    R('10k', '+3V3', n, 'tca')

P('U11', 'Analog_DAC:ADS7830', 'ADS7830IPWR', NR + 'TSSOP-16_4.4x5mm_P0.65mm_HandSolder', ('C161747', 'ok', 'ADS7830IPWR'),
  {'1': 'FLOOR1', '2': 'FLOOR2', '3': 'FLOOR3', '4': 'FLOOR4', '5': 'FLOOR5', '7': 'BAT_SENSE', '8': 'VSYS_SENSE',
   '9': 'GND', '10': 'ADC_REF', '11': 'GND', '12': 'GND', '13': 'GND', '14': 'SCL', '15': 'SDA', '16': '+3V3'}, 'adc')
C('100nF', '+3V3', 'GND', 'adc'); C('1uF', 'ADC_REF', 'GND', 'adc')

P('J5', 'Connector:Conn_01x08_Socket', 'GY-521 IMU', NR + 'GY-521_MPU6050_PinSocket_1x08_Vertical', ('', 'check', '1x8 2.54 mm female header; GY-521 module bought separately'),
  {'1': '+3V3', '2': 'GND', '3': 'SCL', '4': 'SDA', '7': 'GND', '8': 'IMU_INT'}, 'imu')
OLED_FP = 'Connector_PinSocket_2.54mm:PinSocket_1x04_P2.54mm_Horizontal'
# Module stands upright in front of the board, header at the bottom (picture turned 180 deg in firmware).
# Seen from the front: SDA SCL VCC GND left to right, so socket pin 1 (robot's right end of each socket) is SDA.
# I2C switch: both OLEDs keep the factory address 0x3C, one per channel
P('U21', '4wd_camera_robot:PCA9546APW', 'PCA9546APW', NR + 'TSSOP-16_4.4x5mm_P0.65mm_HandSolder', ('C149507', 'ok', 'PCA9546APW,118 (NXP), I2C switch at 0x71'),
  {'1': 'GND', '2': 'GND', '13': 'GND', '3': 'MUX_RST_N', '8': 'GND', '16': '+3V3', '14': 'SCL', '15': 'SDA',
   '4': 'OLED_L_SDA', '5': 'OLED_L_SCL', '6': 'OLED_R_SDA', '7': 'OLED_R_SCL'}, 'mux', note='channels 2 and 3 spare')
C('100nF', '+3V3', 'GND', 'mux')
R('10k', '+3V3', 'MUX_RST_N', 'muxr')
for n in ['OLED_L_SDA', 'OLED_L_SCL', 'OLED_R_SDA', 'OLED_R_SCL']:
    R('4.7k', '+3V3', n, 'muxr')
P('J6', 'Connector:Conn_01x04_Socket', 'OLED L 0x3C (ch 0)', OLED_FP, ('', 'check', '1x4 right-angle female header'),
  {'1': 'OLED_L_SDA', '2': 'OLED_L_SCL', '3': '+3V3', '4': 'GND'}, 'oledl')
P('J7', 'Connector:Conn_01x04_Socket', 'OLED R 0x3C (ch 1)', OLED_FP, ('', 'check', '1x4 right-angle female header'),
  {'1': 'OLED_R_SDA', '2': 'OLED_R_SCL', '3': '+3V3', '4': 'GND'}, 'oledr')
P('J8', 'Connector_Generic_MountingPin:Conn_01x04_MountingPin', 'Qwiic', NR + 'JST_SH_BM04B-SRSS-TB_1x04-1MP_P1.00mm_Vertical_HandSolder',
  ('C160390', 'ok', 'JST BM04B-SRSS-TB'), {'1': 'GND', '2': '+3V3', '3': 'SDA', '4': 'SCL', 'MP': 'GND'}, 'qwiic')

# ------------------------------------------------------------------ motors
for i, m in enumerate(MOT):
    P('U%d' % (12 + i), 'l9110s:L9110', 'L9110S', NR + 'so-8_HandSolder', ('C19272815', 'ok', 'L9110S-MS, in stock'),
      {'1': 'MOT_%s_A' % m, '2': 'VSYS', '3': 'VSYS', '4': 'MOT_%s_B' % m, '5': 'GND', '8': 'GND',
       '6': 'M_%s_IA' % m, '7': 'M_%s_IB' % m}, 'drv' + m)
    C('100nF', 'VSYS', 'GND', 'drv' + m); C('10uF', 'VSYS', 'GND', 'drv' + m)
    C('100nF', 'MOT_%s_A' % m, 'MOT_%s_B' % m, 'drv' + m)
    P('J%d' % (9 + i), 'Connector:Conn_01x02_Pin', 'Motor ' + m, 'Connector_PinHeader_2.54mm:PinHeader_1x02_P2.54mm_Vertical',
      ('', '', 'pads only: motor wires soldered next to the driver (or MX128 C5188442 terminal, in stock)'), {'1': 'MOT_%s_A' % m, '2': 'MOT_%s_B' % m}, 'drv' + m)

# ------------------------------------------------------------------ bumpers
for i, m in enumerate(MOT):
    P('SW%d' % (7 + i), 'claude_micro_switch:DS037-01C-30-C', 'bumper ' + m, NR + 'SW_ROCPU_DS037-01C_THT_Horizontal',
      ('C19191548', 'ok', 'DS037-01C-30-C, in stock'), {'2': 'BUMP_' + m, '3': 'GND'}, 'bump' + m)
    C('100nF', 'BUMP_' + m, 'GND', 'bump' + m)

# ------------------------------------------------------------------ LED rings: NeoPixels only (11 Dec 2026)
# Each wheel ring: one NeoPixel on top at the centre, one on the bottom under it, and 4 on top around the centre
# (7.6 mm out, top/right/bottom/left) with a 100 nF on each diagonal. The 3 mm LEDs, their resistors and the
# PCF8574 ring drivers are gone. One chain from IO12, ring by ring:
# FL: top, 4 ring, bottom -> FR: bottom, 4 ring, top -> RR: top, 4 ring, bottom -> RL: bottom, 4 ring, top.
chain = []
for m, first, last in (('FL', 'F', 'B'), ('FR', 'B', 'F'), ('RR', 'F', 'B'), ('RL', 'B', 'F')):
    chain += [(m, first)] + [(m, 'r%d' % k) for k in range(4)] + [(m, last)]
din = 'NEO_DIN'
for i, (m, side) in enumerate(chain):
    dout = 'NEO_D%d' % (i + 1) if i < len(chain) - 1 else None
    pins = {'1': 'VSYS', '3': 'GND', '4': din}
    if dout:
        pins['2'] = dout
    P('D?', '4wd_camera_robot:NeoPixel_5050', 'XL-5050RGBC-2812B', NR + 'led_tx1812cxa_5050_hand_soldering',
      ('C2843785', 'ok', 'XL-5050RGBC-2812B'), pins, 'ring' + m,
      ringpos={'F': 'c', 'B': 'bc'}.get(side, side))
    if side in ('F', 'B'):
        C('100nF', 'VSYS', 'GND', 'ring' + m, ringpos='cap' if side == 'F' else 'bcap')
    else:
        C('100nF', 'VSYS', 'GND', 'ring' + m, ringpos='d' + side)
    din = dout
C('10uF', 'VSYS', 'GND', 'ringFL', ringpos='cap2')

# buzzer
P('BZ1', 'Device:Buzzer', 'PS1240P02BT', 'Buzzer_Beeper:Buzzer_TDK_PS1240P02BT_D12.2mm_H6.5mm', ('C76871', 'ok', 'PS1240P02BT, in stock'),
  {'1': 'BUZZ', '2': 'GND'}, 'buzz')

# ------------------------------------------------------------------ sensor-bar link (main board side)
IDC = {'1': '+3V3', '2': 'GND', '3': 'SDA', '4': 'SCL', '5': 'XSHUT_L', '6': 'XSHUT_C', '7': 'XSHUT_R', '8': 'IR_EN',
       '9': 'FLOOR1', '10': 'FLOOR2', '11': 'FLOOR3', '12': 'FLOOR4', '13': 'FLOOR5', '14': 'GND'}
IDC_FP = 'Connector_PinHeader_1.27mm:PinHeader_2x07_P1.27mm_Vertical'
IDC_LC = ('', 'check', '2x7 1.27 mm header + IDC ribbon cable')
P('J13', 'Connector_Generic:Conn_02x07_Odd_Even', 'to sensor bar', IDC_FP, IDC_LC, IDC, 'idc')

# ------------------------------------------------------------------ front sensor bar (second board)
P('J14', 'Connector_Generic:Conn_02x07_Odd_Even', 'to main board', IDC_FP, IDC_LC, IDC, 'bar_idc', board='bar')
C('10uF', '+3V3', 'GND', 'bar_idc', board='bar'); C('100nF', '+3V3', 'GND', 'bar_idc', board='bar')
for i, s in enumerate('LCR'):
    P('J%d' % (15 + i), 'Connector:Conn_01x06_Socket', 'VL53L0X ' + s, 'Connector_PinSocket_2.54mm:PinSocket_1x06_P2.54mm_Vertical',
      ('', 'check', '1x6 2.54 mm female header; VL53L0X module bought separately'),
      {'1': '+3V3', '2': 'GND', '3': 'SCL', '4': 'SDA', '6': 'XSHUT_' + s}, 'tof', board='bar', tofpos=i)
FET('N', 'IR_K', 'IR_EN', 'GND', 'bar_ir', board='bar', note='IR emitter switch')
R('100k', 'IR_EN', 'GND', 'bar_ir', board='bar')
for i in range(5):
    P('U%d' % (16 + i), '4wd_camera_robot:TCRT5000', 'TCRT5000', 'OptoDevice:Vishay_TCRT5000', ('C2984661', 'ok', 'Vishay TCRT5000'),
      {'3': 'IR_A%d' % (i + 1), '4': 'IR_K', '1': '+3V3', '2': 'FLOOR%d' % (i + 1)}, 'floor', board='bar', floorpos=i)
    R('100R', '+3V3', 'IR_A%d' % (i + 1), 'floor%d' % i, board='bar')
    R('10k', 'FLOOR%d' % (i + 1), 'GND', 'floor%d' % i, board='bar')
    C('10nF', 'FLOOR%d' % (i + 1), 'GND', 'floor%d' % i, board='bar')

# ------------------------------------------------------------------ pin swaps chosen for routing
# pinswap.json (written by gen_pcb.py with OPT_SWAP=1) moves nets between equivalent pins: PCA9685 channels,
# TCA9535 GPIOs, ADS7830 inputs and the sensor-bar cable pins. null = pin left unconnected.
import json as _json, os as _os
_f = _os.path.join(_os.path.dirname(_os.path.abspath(__file__)), 'pinswap.json')
if _os.path.exists(_f):
    _sw = _json.load(open(_f))
    for _p in parts:
        for _n, _net in _sw.get(_p['ref'], {}).items():
            if _net:
                _p['pins'][_n] = _net
            else:
                _p['pins'].pop(_n, None)
    # PWM header nets named after the PCA #1 channel that now drives them (header pin order follows)
    _out = ['15', '16', '17', '18', '19', '20', '21', '22']
    _u7 = next(_p for _p in parts if _p['ref'] == 'U7')
    _ren = {_u7['pins'][_n]: 'PWM%d' % (8 + _i) for _i, _n in enumerate(_out) if _u7['pins'].get(_n, '').startswith('PWM')}
    for _p in parts:
        for _n, _net in list(_p['pins'].items()):
            if _net in _ren:
                _p['pins'][_n] = _ren[_net]
