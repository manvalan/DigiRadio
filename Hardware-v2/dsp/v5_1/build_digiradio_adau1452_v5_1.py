"""Costruisce DigiRadio_ADAU1452_v5_1.ssprj (catena potenziata, funzioni extra e suono adattivo) per la scheda v2 reale via scripting SigmaStudio+ (porta 9090), senza download.
Collegamento: TCP/IP verso il bridge dell'ESP32 (porta 8086) sulla porta SPI slave dell'ADAU1452, senza scheda di valutazione.
Uso: python build_digiradio_adau1452_v5_1.py [--ip 192.168.x.y] [--compile]
Richiede il client Python di Examples/ScriptingClient/Python/PythonClient in sys.path e `pip install thrift`."""
import sys, os, re
from thrift.transport import TSocket
from thrift.protocol import TBinaryProtocol
from PythonClient.SdkScripting.SdkScripting import Client
from PythonClient.SdkScripting.ttypes import Position

OUT = os.path.dirname(os.path.abspath(__file__)).replace(os.sep, '/') 
PROJECT = OUT + '/DigiRadio_ADAU1452_v5_1.ssprj'
IP = sys.argv[sys.argv.index('--ip') + 1] if '--ip' in sys.argv else '192.168.4.1'
sock = TSocket.TSocket('127.0.0.1', 9090); sock.setTimeout(300000)
c = Client(TBinaryProtocol.TBinaryProtocol(sock)); sock.open()
CANVAS = 'ADAU145xSchematic_0'

def must(r):
    if not r.IsSuccess: raise RuntimeError(r.Message)
    return r

def add(shape, label, x, y, canvas=CANVAS, **props):
    r = must(c.AddShapeV2(canvasName=canvas, shapeName=shape, position=Position(x=float(x), y=float(y))))
    uid = [m for m in r.Message if m.startswith('Uid:')][0][4:]
    must(c.UpdateLabel(uid, label))
    for k, v in props.items(): setp(uid, k, v)
    return uid

def setp(uid, k, v):
    if isinstance(v, bool): must(c.UpdateBooleanProperty(uid, k, v))
    # Con Windows in it-IT UpdateNumericProperty scambia il separatore (1.452 diventa 1452): si passa la stringa col punto
    elif isinstance(v, (int, float)): must(c.UpdatePropertiesV2(uid, k, repr(v)))
    elif isinstance(v, list): must(c.UpdateListProperty(uid, k, v))
    else: must(c.UpdateStringProperty(uid, k, v))

def wire(a, ap, b, bp): must(c.AddConnectionV2(sourceUid=a, sourcePin=ap, targetUid=b, targetPin=bp))

r = must(c.CreateNewProject('DigiRadio_ADAU1452_v5_1'))
# Con altri progetti aperti nella sessione i nomi diventano PC_1, Diagram_1, ...
PC, DIAG = re.search(r'Controller Uid is :(\S+) and Canvas Uid is (\S+)', ' '.join(r.Message)).groups()
# Scheda v2: ADAU1452 nudo (U13), controllato dall'ESP32 sulla porta SPI slave (CS GPIO20).
# SigmaStudio+ parla col bridge TCP del firmware sulla porta 8086; l'indirizzo e' quello della radio in rete.
tc = add('AnalogDevices.Plugins.Communication.TCPIP_v1.0.0.0', 'ESP32_Bridge', 200, 100, canvas=DIAG)
must(c.UpdateStringProperty(tc, 'IPAddress', IP))
setp(tc, 'Port', 8086)
# Il chip nudo (Processors.ADAU1452) non si collega via scripting: AddConnectionV2 verso 'SPI Slave Port' da' un errore
# interno di SigmaStudio+ 3.4. Si usa la piattaforma, che contiene lo stesso ADAU1452 con gli stessi default dei registri
# (verificato con GetPluginProperties): il programma compilato e' identico e l'ESP32 vede le stesse scritture SPI.
r = must(c.AddShapeV2(canvasName=DIAG, shapeName='AnalogDevices.Plugins.Platforms.EVALADAU1452MINIZ_v1.0.0.0', position=Position(x=500.0, y=100.0)))
BOARD = [m for m in r.Message if m.startswith('Uid:')][0][4:] if any(m.startswith('Uid:') for m in r.Message) else 'EVALADAU1452MINIZ_0'
IC = 'ADAU1452_0'
wire(PC, 'USB', tc, 'USB')
wire(tc, 'SPI', BOARD, 'SPI')

# Registri (mappa pin: Hardware-v2/kicad/audio-dommain.kicad_sch)
regs = {
    # Radio: SDATA_IN0, il DSP genera i clock sui pin BCLK_IN0/LRCLK_IN0
    'SERIAL_BYTE_0_0_reg_BCLK_SRC': 'BCLK is master', 'SERIAL_BYTE_0_0_reg_LRCLK_SRC': 'LRCLK is master',
    # BT ed ESP32: i pin IN1/IN2 sono sullo stesso net di BCLK_OUT0/BCLK_OUT1, che li pilotano
    'SERIAL_BYTE_1_0_reg_BCLK_SRC': 'Slave from CLK domain 1', 'SERIAL_BYTE_1_0_reg_LRCLK_SRC': 'Slave from CLK domain 1',
    'SERIAL_BYTE_2_0_reg_BCLK_SRC': 'Slave from CLK domain 2', 'SERIAL_BYTE_2_0_reg_LRCLK_SRC': 'Slave from CLK domain 2',
    'SERIAL_BYTE_4_0_reg_BCLK_SRC': 'BCLK is master', 'SERIAL_BYTE_4_0_reg_LRCLK_SRC': 'LRCLK is master',
    'SERIAL_BYTE_5_0_reg_BCLK_SRC': 'BCLK is master', 'SERIAL_BYTE_5_0_reg_LRCLK_SRC': 'LRCLK is master',
    # Porte senza pin collegati
    'POWER_ENABLE0_reg_SIN3_PWR': 'Disable serial input power',
    'POWER_ENABLE0_reg_SOUT2_PWR': 'Disable serial output power',
    'POWER_ENABLE0_reg_SOUT3_PWR': 'Disable serial output power',
    'POWER_ENABLE1_reg_RX_PWR': 'Disable S/PDIF receiver power',
    'POWER_ENABLE1_reg_ADC_PWR': 'Disable ADC power',
    'POWER_ENABLE1_reg_PDM0_PWR': 'PDM power disable', 'POWER_ENABLE1_reg_PDM1_PWR': 'PDM power disable',
    # S/PDIF verso il TOSLINK J5
    'SPDIFTX_INPUT_reg_SPDIFTX_SOURCE': 'From DSP core program',
    'SPDIF_TX_EN_reg_TXEN': 'Enabled',
}
for k, v in regs.items(): setp(IC, k, v)

# Catena v3: quella dell'ADAU1701 v2 con i potenziamenti dell'ADAU1452.
# Il firmware controlla tutto via SPI con safeload; i nomi delle celle sono in export/*_PARAM.h.
A = 'AnalogDevices.Plugins.Algorithms.'

def stereo(shape, label, x, y, **props):
    return [add(shape, f'{label}_{s}', x, y + n * 90, **props) for n, s in enumerate('LR')]

def meter(name, src, pin, x, y):
    # Lettura dal firmware: MOD_METER_<nome>_VALUE_ADDR
    lv = add(A + 'BasicAlgorithms.Sigma300.Sample.SingleLevelDetector_v1.0.0.0', f'Level_{name}', x, y)
    rb = add('BasicAlgorithms.Sigma300.Sample.DSPReadBack', f'Meter_{name}', x + 130, y)
    wire(src, pin, lv, 'Input0'); wire(lv, 'Output0', rb, 'Input')

# A. Ingressi: blocco DC, trim di livello per sorgente (pareggia DAB, BT, web radio), misuratori
inR = add('IO.Sigma300.Sample.Input0to15', 'Radio_In', 0, 0)
inB = add('IO.Sigma300.Sample.Input16to31', 'BT_In', 0, 260)
inE = add('IO.Sigma300.Sample.Input32to39', 'ESP32_In', 0, 520)
sources = {}
for i, (name, uid, ch) in enumerate([('Radio', inR, (0, 1)), ('BT', inB, (16, 17)), ('ESP32', inE, (32, 33))]):
    sources[name] = []
    for j, side in enumerate('LR'):
        y = i * 260 + j * 110
        d = add('Filters.Sigma300.Sample.DCBlocking', f'DC_{name}_{side}', 180, y)
        t = add('Gain.Sigma300.Sample.Gain', f'Trim_{name}_{side}', 330, y, Gain=1.0)
        wire(uid, f'Ch{ch[j]}_out', d, 'Input0'); wire(d, 'Output0', t, 'Input')
        meter(f'{name}_{side}', t, 'Output', 470, y + 40)
        sources[name].append(t)
beep = add('Sources.Sigma300.Sample.BeepSource', 'Beep', 180, 800, Frequency=440)
split = add('MixersAndSplitters.Sigma300.Sample.SingleControlSplitter', 'Beep_Split', 330, 800, Gain=8)
wire(beep, 'Output', split, 'Input')

# Selettore come prima: 0 radio, 1 BT, 2 beep, 3 ESP32. Il click si evita con la rampa di SourceMute:
# il firmware abbassa SourceMute, cambia indice, lo rialza.
mux = add('MuxesAndDemuxes.Sigma300.Sample.StereoSwitchNx2', 'Source_Select', 650, 300, NumStereoChannels=4, SelectedVal=0)
for k, a in enumerate(sources['Radio'] + sources['BT']): wire(a, 'Output', mux, f'Input{k}')
wire(split, 'Output0', mux, 'Input4'); wire(split, 'Output1', mux, 'Input5')
for k, a in enumerate(sources['ESP32']): wire(a, 'Output', mux, f'Input{6 + k}')
smute = stereo(A + 'Gain.Sigma300.Sample.Mute_v1.0.0.0', 'SourceMute', 820, 300, SlewType='HW Slew')
wire(mux, 'Output0', smute[0], 'Input0'); wire(mux, 'Output1', smute[1], 'Input0')

# Livellamento automatico (AVC, pesato B): fra stazioni e fra sorgenti, base per una modalita' notte
avc = add(A + 'ADIAlgorithms.Sigma300.Sample.AutomaticVolumeControl_v1.0.0.0', 'AutoLevel', 980, 300)
wire(smute[0], 'Output0', avc, 'Input0'); wire(smute[1], 'Output0', avc, 'Input1')

# C. Compressore multibanda: il blocco della libreria Sigma300 ha 4 bande, tagli a 150 Hz, 1,5 kHz e 6 kHz.
# Ogni banda usa la curva del compressore dell'ADAU1701 (53 punti da -153 dB, passo 3 dB).
V1_TABLE = [x / 2**23 for x in (
    0x80661B, 0x80661B, 0x835100, 0x864CDD, 0x895A16, 0x8C790E, 0x8FAA2F, 0x92EDE1, 0x964490, 0x99AEAA, 0x9D2CA2,
    0x9F8E54, 0x9DBECA, 0x9BF483, 0x9A2F6F, 0x986F7F, 0x96B4A5, 0x94FED2, 0x93F70D, 0x93DED2, 0x93C69B, 0x93AE68,
    0x939639, 0x937E0E, 0x9365E7, 0x7A851A, 0x61E8C1, 0x4E3DF6, 0x3E8685, 0x31F744, 0x27EDDE, 0x1FE897)]
COMP_TABLE = [V1_TABLE[0]] * 21 + V1_TABLE
mbc = []
for n, s in enumerate('LR'):
    m = add(A + 'DynamicProcessors.Sigma300.Sample.RMS4BandCompressor_v1.0.0.0', f'Compressor4B_{s}', 1150, 250 + n * 120,
            LowFrequency=150, Mid1LowFrequency=150, Mid1HighFrequency=1500, Mid2LowFrequency=1500,
            Mid2HighFrequency=6000, HighFrequency=6000)
    for b in range(4): must(c.UpdateListProperty(m, f'TableValues_{b}', COMP_TABLE))
    wire(avc, f'Output{n}', m, 'Input0')
    mbc.append(m)
makeup = stereo('Gain.Sigma300.Sample.Gain', 'Makeup', 1320, 250, Gain=1.25892541)
for n in range(2): wire(mbc[n], 'Output0', makeup[n], 'Input')

# B. EQ a 10 bande, doppia precisione. Bande 0-5 = Param EQ1 dell'ADAU1701 (base dei preset), 6-9 piatte.
COEF = [
    (0.99815046787262, -1.99630105495453, 0.99815046787262, 1.99629759788513, -0.996304392814636),
    (0.99921977519989, -1.98560345172882, 0.986564874649048, 1.98560345172882, -0.985784649848938),
    (1.00035321712494, -1.95086574554443, 0.952795505523682, 1.95086574554443, -0.953148722648621),
    (0.995041608810425, -1.83803915977478, 0.86321759223938, 1.83803915977478, -0.858259201049805),
    (1.00251352787018, -1.5252513885498, 0.664113402366638, 1.5252513885498, -0.666626930236816),
    (1.01695561408997, -0.80655837059021, 0.41073751449585, 0.80655837059021, -0.427693128585815)] + [(1, 0, 0, 0, 0)] * 4
eq = add(A + 'Filters.Sigma300.Sample.GenSecondOrder_v1.0.0.0', 'EQ', 1480, 300, NumChannels=2, NumStages=10)
setp(eq, 'PrecisionType', 'DoublePrecision')
for s, (b0, b1, b2, a1, a2) in enumerate(COEF):
    setp(eq, f'Stage{s}_FilterType', 13)  # 13 = coefficienti diretti; il tipo 13 inverte il segno di A1/A2
    for k, v in zip(('B0', 'B1', 'B2', 'A1', 'A2'), (b0, b1, b2, -a1, -a2)): setp(eq, f'Stage{s}_{k}', v)
wire(makeup[0], 'Output', eq, 'Input0'); wire(makeup[1], 'Output', eq, 'Input1')

# Bass enhancer attivabile (Super Bass): il firmware scrive Bypass_ON (1 spento, 0 acceso). Acceso di default.

# Suono adattivo (attivabile dal firmware). Il DSP misura, l'ESP32 decide.
# Analizzatore: somma L+R dopo il selettore, 5 passa-banda RBJ (Q 1,4) e misuratori MOD_METER_BAND_<f>_VALUE.
import math
def bandpass(f, q=1.4, fs=48000):
    w = 2 * math.pi * f / fs; al = math.sin(w) / (2 * q); a0 = 1 + al
    return (al / a0, 0.0, -al / a0, 2 * math.cos(w) / a0, -(1 - al) / a0)
asum = add(A + 'MuxesAndDemuxes.Sigma300.Sample.NxMMixerLinear_v1.0.0.0', 'AnalyzerSum', 980, 720, NumInputs=2, NumOutputs=1)
setp(asum, 'GainDB_Output0_Input0', 0.5); setp(asum, 'GainDB_Output0_Input1', 0.5)
wire(smute[0], 'Output0', asum, 'Input0'); wire(smute[1], 'Output0', asum, 'Input1')
for k, f in enumerate((60, 200, 800, 3000, 10000)):
    bp = add(A + 'Filters.Sigma300.Sample.GenSecondOrder_v1.0.0.0', f'Band_{f}', 1150, 720 + k * 120, NumChannels=1, NumStages=1)
    setp(bp, 'PrecisionType', 'DoublePrecision'); setp(bp, 'Stage0_FilterType', 13)
    b0, b1, b2, a1, a2 = bandpass(f)
    for kk, v in zip(('B0', 'B1', 'B2', 'A1', 'A2'), (b0, b1, b2, -a1, -a2)): setp(bp, f'Stage0_{kk}', v)
    wire(asum, 'Output0', bp, 'Input0')
    meter(f'Band_{f}', bp, 'Output0', 1300, 720 + k * 120)

# EQ adattivo a 4 bande (shelf 100 Hz, picco 300 Hz, picco 3 kHz, shelf 8 kHz), piatto finche' la funzione e' spenta.
# Il firmware scrive i coefficienti in MOD_ADAPTIVEEQ_STAGE0..3_*; i preset utente restano in EQ.
aeq = add(A + 'Filters.Sigma300.Sample.GenSecondOrder_v1.0.0.0', 'AdaptiveEQ', 1560, 450, NumChannels=2, NumStages=4)
setp(aeq, 'PrecisionType', 'DoublePrecision')
for s in range(4):
    setp(aeq, f'Stage{s}_FilterType', 13)
    for kk, v in zip(('B0', 'B1', 'B2', 'A1', 'A2'), (1, 0, 0, 0, 0)): setp(aeq, f'Stage{s}_{kk}', v)

sb = add('ADIAlgorithms.Sigma300.Sample.SuperBassStereo', 'BassEnhancer', 1650, 300, Intensity=1.3, XoverFreq=500, Bypass_ON=False)
wire(eq, 'Output0', aeq, 'Input0'); wire(eq, 'Output1', aeq, 'Input1')
wire(aeq, 'Output0', sb, 'Input0'); wire(aeq, 'Output1', sb, 'Input1')
phat = add('ADIAlgorithms.Sigma300.Sample.PhatStereo', 'StereoSpread', 1800, 300, SpreadLevel=-24.03)
wire(sb, 'Output0', phat, 'Input0'); wire(sb, 'Output1', phat, 'Input1')
bb = stereo('ADIAlgorithms.Sigma300.Sample.DynamicBassBoostMono', 'BassBoost', 1950, 250, BassFrequency=60, LowPassFrequency=100,
            LowThreshold=-25, HighThreshold=-18, CompressorRatio=1.11, Boost=5.92)
for n in range(2): wire(phat, f'Output{n}', bb[n], 'Input0')
# v5.1 (piano B): selettore di catena. 0 (default) = uscita di AdaptiveEQ, scavalca Super Bass, Spread e BassBoost;
# 1 = catena completa come la v5.
csel = add('MuxesAndDemuxes.Sigma300.Sample.StereoSwitchNx2', 'Chain_Select', 2050, 450, NumStereoChannels=2, SelectedVal=0)
wire(aeq, 'Output0', csel, 'Input0'); wire(aeq, 'Output1', csel, 'Input1')
wire(bb[0], 'Output0', csel, 'Input2'); wire(bb[1], 'Output0', csel, 'Input3')

# 4. Bilanciamento e mono: matrice 2x2 lineare. Stereo: LL=RR=1, LR=RL=0. Mono: tutte 0,5. Bilanciamento: scala L o R.
mtx = add(A + 'MuxesAndDemuxes.Sigma300.Sample.NxMMixerLinear_v1.0.0.0', 'StereoMatrix', 2150, 600, NumInputs=2, NumOutputs=2)
for k, v in (('GainDB_Output0_Input0', 1), ('GainDB_Output0_Input1', 0), ('GainDB_Output1_Input0', 0), ('GainDB_Output1_Input1', 1)):
    setp(mtx, k, v)
for n in range(2): wire(csel, f'Output{n}', mtx, f'Input{n}')

# 1. Ducking: il programma scende di DuckGain (rampa HW) e il beep si somma invece di sostituire la sorgente.
duck = stereo(A + 'Gain.Sigma300.Sample.SingleVolumeControl_v1.0.0.0', 'Duck', 2300, 600, Gain=0, SlewType='HW Slew')
dmix = stereo(A + 'MuxesAndDemuxes.Sigma300.Sample.NxMMixerLinear_v1.0.0.0', 'DuckMix', 2450, 600, NumInputs=2, NumOutputs=1)
for n in range(2):
    wire(mtx, f'Output{n}', duck[n], 'Input0'); wire(duck[n], 'Output0', dmix[n], 'Input0')
    wire(split, f'Output{n}', dmix[n], 'Input1')

# 7. Segnali di prova: tono sinusoidale e rumore rosa (bianco filtrato -3 dB/ottava), spenti di default.
tone = add(A + 'Sources.Sigma300.Sample.SineTone_v1.0.0.0', 'TestTone', 2300, 820, Frequency=1000, Gain_Channel0=-20)
wn = add(A + 'Sources.Sigma300.Sample.WhiteNoise_v1.0.0.0', 'TestNoise', 2300, 950)
PINK = [(1.0, -0.10798089377134783, 0.0, 0.5559452593713643, 0.0),
        (0.049922035, -0.0906029110418155, 0.04082931568741885, 1.939010742628635, -0.939282044765461)]
pink = add(A + 'Filters.Sigma300.Sample.GenSecondOrder_v1.0.0.0', 'PinkFilter', 2450, 950, NumChannels=1, NumStages=2)
for s, (b0, b1, b2, a1, a2) in enumerate(PINK):
    setp(pink, f'Stage{s}_FilterType', 13)
    for k, v in zip(('B0', 'B1', 'B2', 'A1', 'A2'), (b0, b1, b2, -a1, -a2)): setp(pink, f'Stage{s}_{k}', v)
plev = add('Gain.Sigma300.Sample.Gain', 'PinkLevel', 2600, 950, Gain=0.5)
wire(wn, 'WhiteNoise', pink, 'Input0'); wire(pink, 'Output0', plev, 'Input')
tsel = add('MuxesAndDemuxes.Sigma300.Sample.StereoSwitchNx2', 'Test_Select', 2750, 700, NumStereoChannels=3, SelectedVal=0)
wire(dmix[0], 'Output0', tsel, 'Input0'); wire(dmix[1], 'Output0', tsel, 'Input1')
wire(tone, 'Output0', tsel, 'Input2'); wire(tone, 'Output0', tsel, 'Input3')
wire(plev, 'Output', tsel, 'Input4'); wire(plev, 'Output', tsel, 'Input5')
final = [(tsel, 'Output0'), (tsel, 'Output1')]

# 8. Ritardo regolabile sul TOSLINK, fino a 150 ms (7200 campioni), per allinearsi a TV o soundbar. Default 0.
tdel = stereo(A + 'BasicAlgorithms.Sigma300.Sample.Delay_v1.0.0.0', 'ToslinkDelay', 2900, 1050, MaxDelay=7200, Delay=0)

# F. Uscite separate. BT1058: D. loudness legata al volume ed E. volume con rampa e mute.
# Il firmware scrive in LoudnessLevel lo stesso valore lineare del volume (1,0 = 0 dB).
lvl = add(A + 'Sources.Sigma300.Sample.DCInput_v1.0.0.0', 'LoudnessLevel', 2100, 120, DCValue=0.501187)
loud = stereo(A + 'ADIAlgorithms.Sigma300.Sample.LoudnessLowHighExtCtrl_v1.0.0.0', 'Loudness', 2250, 120)
vol = stereo(A + 'Gain.Sigma300.Sample.SingleVolumeControl_v1.0.0.0', 'MasterVol', 2400, 120, Gain=-6, SlewType='HW Slew')
mute = stereo(A + 'Gain.Sigma300.Sample.Mute_v1.0.0.0', 'Mute', 2550, 120, SlewType='HW Slew')
# G. Limiter finale su ogni uscita
limBT = stereo('DynamicsProcessors.Sigma300.Sample.Limiter', 'Limiter_BT', 2700, 120, Threshold=-1.0, RMSTC=50, Decay=12)
limFix = stereo('DynamicsProcessors.Sigma300.Sample.Limiter', 'Limiter_Line', 2250, 420, Threshold=-1.0, RMSTC=50, Decay=12)
for n, s in enumerate('LR'):
    wire(lvl, 'Output', loud[n], 'Volume')
    wire(*final[n], loud[n], 'Input0'); wire(loud[n], 'Output0', vol[n], 'Input0')
    wire(vol[n], 'Output0', mute[n], 'Input0'); wire(mute[n], 'Output0', limBT[n], 'Input')
    wire(*final[n], limFix[n], 'Input')
    meter(f'OutBT_{s}', limBT[n], 'Output', 2850, 160 + n * 90)
    meter(f'OutLine_{s}', limFix[n], 'Output', 2400, 460 + n * 90)
# OUT0 ch0/1 BT1058 col volume; OUT1 ch16/17 ESP32 e S/PDIF TOSLINK a livello fisso
for s, ch, n in (('L', 'Ch0', 0), ('R', 'Ch1', 1)):
    o = add('Sigma300.Output', f'BT_Out_{s}', 3150, 120 + n * 90, SelectedOPChannel=ch); wire(limBT[n], 'Output', o, 'Input')
for s, ch, n in (('L', 'Ch16', 0), ('R', 'Ch17', 1)):
    o = add('Sigma300.Output', f'ESP32_Out_{s}', 2750, 420 + n * 90, SelectedOPChannel=ch); wire(limFix[n], 'Output', o, 'Input')
for n, s in enumerate('LR'):
    o = add('Sigma300.SPDIFOutput', f'TOSLINK_{s}', 2750, 620 + n * 90, SelectedSPDIFOPChannel=f' {n}')
    wire(limFix[n], 'Output', tdel[n], 'Input0'); wire(tdel[n], 'Output0', o, 'Output')

for u in (asum, aeq, sb):
    p = c.GetPluginProperties(u)
    print(u, {k: v.ParamValue for k, v in p.items() if k in ('SlewType', 'NumChannels', 'Bypass_ON', 'PrecisionType', 'Enable', 'DCValue', 'Value', 'MaxDelay', 'Delay', 'NumOutputs', 'GainDB_Output1_Input1', 'GainDB_Output0_Input1', 'Frequency')})

must(c.SaveProject(PROJECT))
print('Salvato', PROJECT)
print('canvas', c.GetCanvasElements(CANVAS))
if '--compile' in sys.argv:
    print(c.LinkCompileConnect())
    print('\n'.join(c.GetOutputViewEntries()[-40:]))
    os.makedirs(OUT + '/export', exist_ok=True)
    print(c.Export('DigiRadio_ADAU1452_v5_1', OUT + '/export'))
    must(c.SaveProject(PROJECT))
    # Con Windows in it-IT l'header contiene CONVERT(0,5): lo riporta a C valido
    import glob
    for f in glob.glob(OUT + '/export/*PARAM.h'):
        s = open(f, encoding='utf8', errors='replace').read()
        s = re.sub(r'_CONVERT\((-?\d+),(\d+(?:E[-+]?\d+)?)\)', r'_CONVERT(\1.\2)', s)
        open(f, 'w', encoding='utf8').write(s)
sock.close()
