"""Costruisce DigiRadio_ADAU1452_v6.ssprj (v6.1: con sorveglianza delle uscite, LUFS, spettro, suoneria e sweep; mixer di ingresso a 6 canali, EQ a 10 bande su due banchi con sfumatura,
strisce d'uscita con volume e muto per canale, Super Bass tolto) per la scheda v2 reale via scripting SigmaStudio+ (porta 9090), senza download.
Collegamento: TCP/IP verso il bridge dell'ESP32 (porta 8086) sulla porta SPI slave dell'ADAU1452, senza scheda di valutazione.
Uso: python build_digiradio_adau1452_v6.py [--ip 192.168.x.y] [--compile] [--limitatori]
     python build_digiradio_adau1452_v6.py --scopri   (stampa i nomi dei blocchi sulla tela aperta, non crea niente)
Piano: firmware-certified/elementi/programma-dsp-v6.md. Compila soltanto: nessun download sul DSP.
Richiede il client Python di Examples/ScriptingClient/Python/PythonClient in sys.path e `pip install thrift`."""
import sys, os, re
from thrift.transport import TSocket
from thrift.protocol import TBinaryProtocol
from PythonClient.SdkScripting.SdkScripting import Client
from PythonClient.SdkScripting.ttypes import Position

OUT = os.path.dirname(os.path.abspath(__file__)).replace(os.sep, '/') 
PROJECT = OUT + '/DigiRadio_ADAU1452_v6.ssprj'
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

if '--scopri' in sys.argv:
    # Passo S2 del piano: trascinare un esemplare di ogni blocco nuovo su una tela vuota, poi lanciare con --scopri
    print(c.GetCanvasElements(CANVAS)); sock.close(); sys.exit(0)

r = must(c.CreateNewProject('DigiRadio_ADAU1452_v6'))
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
}
for k, v in regs.items(): setp(IC, k, v)
# v6: TOSLINK spenta di difetto (decisione di Michele 24/12): il trasmettitore manda zeri finche' il firmware non mette TXEN = 1
try:
    setp(IC, 'SPDIF_TX_EN_reg_TXEN', 'Disabled')
except RuntimeError as e:
    print('ATTENZIONE: TXEN non impostato a Disabled, controllare il nome dell opzione:', e)

# Catena v6 (piano firmware-certified/elementi/programma-dsp-v6.md, sezioni 4 e 4.j).
# I blocchi con la stessa funzione del v5.1 tengono il nome: il firmware li ritrova nel PARAM.h.
import math
A = 'AnalogDevices.Plugins.Algorithms.'
VOL = A + 'Gain.Sigma300.Sample.SingleVolumeControl_v1.0.0.0'
MUTE = A + 'Gain.Sigma300.Sample.Mute_v1.0.0.0'
NXM = A + 'MuxesAndDemuxes.Sigma300.Sample.NxMMixerLinear_v1.0.0.0'
GSO = A + 'Filters.Sigma300.Sample.GenSecondOrder_v1.0.0.0'
SWITCH = 'MuxesAndDemuxes.Sigma300.Sample.StereoSwitchNx2'
GAIN = 'Gain.Sigma300.Sample.Gain'
LIMITER = 'DynamicsProcessors.Sigma300.Sample.Limiter'
SLEW_RC_8MS = 0x208A
# v6.1: blocchi mai usati nei programmi precedenti. Nome di classe e pin NON sono pubblici (ricerca E1): sono dedotti dallo
# schema dei nomi della libreria e vanno confermati con --scopri sul portatile. Se uno e' sbagliato lo script si ferma
# prima di salvare il progetto: correggere qui e rilanciare.
  # parola slew_mode di difetto ADI: curva RC su e giu', tc 8 (circa 8 ms)
# Nomi e pin confermati il 24/12 sul portatile con GetAllPlugins('Algorithms') e GetPinCollections su una tela vuota.
# ChimeFrequencyLinear non esiste: la libreria ha ChimeFreq (solo curva di frequenza, 5 punti), ChimeFreqGain e
# ChimeFreqGainContinuousPlay (curva di frequenza e di guadagno, 6 punti). Si usa ChimeFreq, come nel piano.
NUOVI = {
    'EnvelopePeak': (A + 'DynamicsProcessors.Sigma300.Sample.EnvelopePeak_v1.0.0.0', 'Input', 'Output'),  # Hold 0, Decay 10
    'Chime': (A + 'Sources.Sigma300.Sample.ChimeFreq_v1.0.0.0', 'EnableDisableChime', 'ChimeOutput'),  # controllo: 1 suona
    'Sweep': (A + 'Sources.Sigma300.Sample.SweepLookUpSine_v1.0.0.0', None, 'Output'),  # 150 -> 10000 Hz di difetto
}

def stereo(shape, label, x, y, **props):
    return [add(shape, f'{label}_{s}', x, y + n * 90, **props) for n, s in enumerate('LR')]

def slewed(shape, label, x, y, **props):
    # Volume o muto con rampa HW e tempo noto; se la proprieta' non esiste resta il valore della libreria
    uids = stereo(shape, label, x, y, SlewType='HW Slew', **props)
    for u in uids:
        try: setp(u, 'CustomVal', SLEW_RC_8MS)
        except RuntimeError as e: print('ATTENZIONE: CustomVal non impostato su', label, e)
    return uids

def meter(name, src, pin, x, y):
    # Lettura dal firmware: MOD_METER_<nome>_VALUE_ADDR
    lv = add(A + 'BasicAlgorithms.Sigma300.Sample.SingleLevelDetector_v1.0.0.0', f'Level_{name}', x, y)
    rb = add('BasicAlgorithms.Sigma300.Sample.DSPReadBack', f'Meter_{name}', x + 130, y)
    wire(src, pin, lv, 'Input0'); wire(lv, 'Output0', rb, 'Input')

def biquads(label, x, y, stages, channels=2):
    # Coefficienti diretti (tipo 13), doppia precisione, convenzione v1: y = b0 x + b1 x1 + b2 x2 + a1 y1 + a2 y2.
    # Il tipo 13 inverte il segno di A1/A2. 5 celle consecutive per stadio: lo scrittore del firmware resta valido.
    u = add(GSO, label, x, y, NumChannels=channels, NumStages=len(stages))
    setp(u, 'PrecisionType', 'DoublePrecision')
    for s, (b0, b1, b2, a1, a2) in enumerate(stages):
        setp(u, f'Stage{s}_FilterType', 13)
        for k, v in zip(('B0', 'B1', 'B2', 'A1', 'A2'), (b0, b1, b2, -a1, -a2)): setp(u, f'Stage{s}_{k}', v)
    return u

FLAT = (1.0, 0.0, 0.0, 0.0, 0.0)

def highpass(f, q, fs=48000):
    # RBJ passa-alto, restituito nella convenzione v1 (a1, a2 col segno della somma)
    w = 2 * math.pi * f / fs; al = math.sin(w) / (2 * q); a0 = 1 + al; cw = math.cos(w)
    return ((1 + cw) / 2 / a0, -(1 + cw) / a0, (1 + cw) / 2 / a0, 2 * cw / a0, -(1 - al) / a0)

def lowpass(f, q, fs=48000):
    w = 2 * math.pi * f / fs; al = math.sin(w) / (2 * q); a0 = 1 + al; cw = math.cos(w)
    return ((1 - cw) / 2 / a0, (1 - cw) / a0, (1 - cw) / 2 / a0, 2 * cw / a0, -(1 - al) / a0)

# Pesatura K di ITU-R BS.1770 a 48 kHz (shelving + passa-alto RLB), nella convenzione v1 (segno di a1, a2 invertito)
K_WEIGHT = [(1.53512485958697, -2.69169618940638, 1.19839281085285, 1.69065929318241, -0.73248077421585),
            (1.0, -2.0, 1.0, 1.99004745483398, -0.99007225036621)]
ISO_BANDS = (31, 63, 125, 250, 500, 1000, 2000, 4000, 8000, 16000)

def bandpass(f, q=1.4, fs=48000):
    w = 2 * math.pi * f / fs; al = math.sin(w) / (2 * q); a0 = 1 + al
    return (al / a0, 0.0, -al / a0, 2 * math.cos(w) / a0, -(1 - al) / a0)

def mixer(label, x, y, inputs, outputs, gains):
    # NxM lineare; il nome 'GainDB_' della libreria e' fuorviante: il valore e' lineare (come nel v5.1)
    u = add(NXM, label, x, y, NumInputs=inputs, NumOutputs=outputs)
    for (o, i), g in gains.items(): setp(u, f'GainDB_Output{o}_Input{i}', g)
    return u

# 1. Mixer di ingresso: DC, Trim (pareggio fisso, come v5.1), InVol e InMute per canale, poi InputMix_L/R (6 -> 1).
inR = add('IO.Sigma300.Sample.Input0to15', 'Radio_In', 0, 0)
inB = add('IO.Sigma300.Sample.Input16to31', 'BT_In', 0, 300)
inE = add('IO.Sigma300.Sample.Input32to39', 'ESP32_In', 0, 600)
chans = []  # (uscita del muto, lato) nell'ordine Radio L, Radio R, BT L, BT R, ESP32 L, ESP32 R
for i, (name, uid, ch, start_db) in enumerate([('Radio', inR, (0, 1), 0), ('BT', inB, (16, 17), -80),
                                                 ('ESP32', inE, (32, 33), -80)]):
    y0 = i * 300
    vol = slewed(VOL, f'InVol_{name}', 480, y0, Gain=start_db)
    mut = slewed(MUTE, f'InMute_{name}', 630, y0)
    for j, side in enumerate('LR'):
        y = y0 + j * 90
        d = add('Filters.Sigma300.Sample.DCBlocking', f'DC_{name}_{side}', 180, y)
        t = add(GAIN, f'Trim_{name}_{side}', 330, y, Gain=1.0)
        wire(uid, f'Ch{ch[j]}_out', d, 'Input0'); wire(d, 'Output0', t, 'Input')
        wire(t, 'Output', vol[j], 'Input0'); wire(vol[j], 'Output0', mut[j], 'Input0')
        meter(f'{name}_{side}', t, 'Output', 330, y + 45)  # come v5.1: dopo il trim, si leggono anche gli ingressi chiusi
        chans.append(mut[j])
imix = []
for n, side in enumerate('LR'):
    # InputMix_L prende i lati sinistri, InputMix_R i destri (diagonale): mono e scambio si fanno con gli incroci
    gains = {(0, k): (1.0 if k % 2 == n else 0.0) for k in range(6)}
    m = mixer(f'InputMix_{side}', 800, 250 + n * 150, 6, 1, gains)
    for k, src in enumerate(chans): wire(src, 'Output0', m, f'Input{k}')
    imix.append(m)
head = stereo(GAIN, 'MixHeadroom', 950, 250, Gain=1.0)
smute = slewed(MUTE, 'SourceMute', 1100, 250)  # stesso nome del v5.1: ora muto del bus programma
for n in range(2):
    wire(imix[n], 'Output0', head[n], 'Input'); wire(head[n], 'Output', smute[n], 'Input0')

# Beep come v5.1, fuori dal mixer: entra solo in DuckMix
beep = add('Sources.Sigma300.Sample.BeepSource', 'Beep', 180, 950, Frequency=440)
split = add('MixersAndSplitters.Sigma300.Sample.SingleControlSplitter', 'Beep_Split', 330, 950, Gain=8)
wire(beep, 'Output', split, 'Input')

# 2. Elaborazione comune. Subsonico Butterworth 4 ordine a 25 Hz (Q 0,5412 e 1,3066).
sub = biquads('Subsonic', 1250, 250, [highpass(25, 0.5411961), highpass(25, 1.3065630)])
for n in range(2): wire(smute[n], 'Output0', sub, f'Input{n}')
avc = add(A + 'ADIAlgorithms.Sigma300.Sample.AutomaticVolumeControl_v1.0.0.0', 'AutoLevel', 1400, 250)
for n in range(2): wire(sub, f'Output{n}', avc, f'Input{n}')
V1_TABLE = [x / 2**23 for x in (
    0x80661B, 0x80661B, 0x835100, 0x864CDD, 0x895A16, 0x8C790E, 0x8FAA2F, 0x92EDE1, 0x964490, 0x99AEAA, 0x9D2CA2,
    0x9F8E54, 0x9DBECA, 0x9BF483, 0x9A2F6F, 0x986F7F, 0x96B4A5, 0x94FED2, 0x93F70D, 0x93DED2, 0x93C69B, 0x93AE68,
    0x939639, 0x937E0E, 0x9365E7, 0x7A851A, 0x61E8C1, 0x4E3DF6, 0x3E8685, 0x31F744, 0x27EDDE, 0x1FE897)]
COMP_TABLE = [V1_TABLE[0]] * 21 + V1_TABLE
mbc = []
for n, s in enumerate('LR'):
    m = add(A + 'DynamicProcessors.Sigma300.Sample.RMS4BandCompressor_v1.0.0.0', f'Compressor4B_{s}', 1550, 200 + n * 120,
            LowFrequency=150, Mid1LowFrequency=150, Mid1HighFrequency=1500, Mid2LowFrequency=1500,
            Mid2HighFrequency=6000, HighFrequency=6000)
    for b in range(4): must(c.UpdateListProperty(m, f'TableValues_{b}', COMP_TABLE))
    wire(avc, f'Output{n}', m, 'Input0')
    mbc.append(m)
makeup = stereo(GAIN, 'Makeup', 1700, 200, Gain=1.25892541)
for n in range(2): wire(mbc[n], 'Output0', makeup[n], 'Input')

# EQ utente su due banchi uguali (10 bande ciascuno, piatti). Il firmware scrive il preset nel banco che non suona
# e poi sfuma con EqFade (rampa HW): niente vuoto e niente scatto al cambio di preset. Difetto: suona EQ_A.
eqa = biquads('EQ_A', 1850, 150, [FLAT] * 10)
eqb = biquads('EQ_B', 1850, 400, [FLAT] * 10)
fa = slewed(VOL, 'EqFade_A', 2000, 150, Gain=0)
fb = slewed(VOL, 'EqFade_B', 2000, 400, Gain=-80)
esum = []
for n, s in enumerate('LR'):
    wire(makeup[n], 'Output', eqa, f'Input{n}'); wire(makeup[n], 'Output', eqb, f'Input{n}')
    wire(eqa, f'Output{n}', fa[n], 'Input0'); wire(eqb, f'Output{n}', fb[n], 'Input0')
    m = mixer(f'EqSum_{s}', 2150, 250 + n * 120, 2, 1, {(0, 0): 1.0, (0, 1): 1.0})
    wire(fa[n], 'Output0', m, 'Input0'); wire(fb[n], 'Output0', m, 'Input1')
    esum.append(m)

# Analizzatore a 5 bande dopo il bus programma, come v5.1
asum = mixer('AnalyzerSum', 1250, 900, 2, 1, {(0, 0): 0.5, (0, 1): 0.5})
wire(smute[0], 'Output0', asum, 'Input0'); wire(smute[1], 'Output0', asum, 'Input1')
for k, f in enumerate((60, 200, 800, 3000, 10000)):
    bp = biquads(f'Band_{f}', 1400, 900 + k * 120, [bandpass(f)], channels=1)
    wire(asum, 'Output0', bp, 'Input0')
    meter(f'Band_{f}', bp, 'Output0', 1550, 900 + k * 120)

# v6.1 funzione 4: loudness ITU-R BS.1770 del programma. Pesatura K per canale + misuratore; la media su 400 ms,
# le porte -70 LKFS / -10 LU e la somma dei canali le fa l'ESP32 leggendo Meter_Lufs_L/R.
kw = biquads('KWeight', 1250, 1550, K_WEIGHT)
for n, s in enumerate('LR'):
    wire(smute[n], 'Output0', kw, f'Input{n}')
    meter(f'Lufs_{s}', kw, f'Output{n}', 1400, 1550 + n * 60)
# v6.1 funzione 5: spettro a 10 bande ISO per l'app, alle frequenze dell'EQ (Q 1,41); le 5 bande adattive restano
for k, f in enumerate(ISO_BANDS):
    sp = biquads(f'Spec_{f}', 1700, 900 + k * 70, [bandpass(f, 1.41)], channels=1)
    wire(asum, 'Output0', sp, 'Input0')
    meter(f'Spec_{f}', sp, 'Output0', 1850, 900 + k * 70)

# EQ adattivo come v5.1 (4 stadi piatti)
aeq = biquads('AdaptiveEQ', 2300, 250, [FLAT] * 4)
for n in range(2): wire(esum[n], 'Output0', aeq, f'Input{n}')

# 3. Bassi e immagine. Super Bass tolto (difettoso su ADAU1452, EngineerZone; sospetto del guasto della scheda 3).
# Dynamic Bass Boost fra -6 e +6 dB di riserva; ogni sezione ha la sua esclusione, 0 = esclusa (difetto).
pad = stereo(GAIN, 'BassPad', 2450, 150, Gain=0.50118723)
bb = stereo('ADIAlgorithms.Sigma300.Sample.DynamicBassBoostMono', 'BassBoost', 2600, 150, BassFrequency=60,
            LowPassFrequency=100, LowThreshold=-25, HighThreshold=-18, CompressorRatio=1.11, Boost=5.92)
mk = stereo(GAIN, 'BassMakeup', 2750, 150, Gain=1.99526231)
byb = add(SWITCH, 'Bypass_Bass', 2900, 300, NumStereoChannels=2, SelectedVal=0)
for n in range(2):
    wire(aeq, f'Output{n}', pad[n], 'Input'); wire(pad[n], 'Output', bb[n], 'Input0')
    wire(bb[n], 'Output0', mk[n], 'Input')
    wire(aeq, f'Output{n}', byb, f'Input{n}'); wire(mk[n], 'Output', byb, f'Input{2 + n}')
phat = add('ADIAlgorithms.Sigma300.Sample.PhatStereo', 'StereoSpread', 3050, 150, SpreadLevel=-24.03)
bys = add(SWITCH, 'Bypass_Spread', 3200, 300, NumStereoChannels=2, SelectedVal=0)
for n in range(2):
    wire(byb, f'Output{n}', phat, f'Input{n}')
    wire(byb, f'Output{n}', bys, f'Input{n}'); wire(phat, f'Output{n}', bys, f'Input{2 + n}')

# Bilanciamento, mono e larghezza M/S con la matrice 2x2 (come v5.1)
mtx = mixer('StereoMatrix', 3350, 300, 2, 2, {(0, 0): 1, (0, 1): 0, (1, 0): 0, (1, 1): 1})
for n in range(2): wire(bys, f'Output{n}', mtx, f'Input{n}')
duck = stereo(VOL, 'Duck', 3500, 300, Gain=0, SlewType='HW Slew')
# v6.1 funzione 6: suoneria della sveglia dal DSP (Chime Frequency), terzo ingresso di DuckMix. ChimeTrigger 0 = muta,
# il firmware scrive 1 per farla suonare; la curva di frequenza la programma il firmware.
cls, cin, cout = NUOVI['Chime']
chime = add(cls, 'Chime', 3500, 800)
ctrig = add(A + 'Sources.Sigma300.Sample.DCInput_v1.0.0.0', 'ChimeTrigger', 3350, 800, DCValue=0.0)
wire(ctrig, 'Output', chime, cin)
dmix = []
for n, s in enumerate('LR'):
    m = mixer(f'DuckMix_{s}', 3650, 300 + n * 90, 3, 1, {(0, 0): 1.0, (0, 1): 1.0, (0, 2): 1.0})
    wire(mtx, f'Output{n}', duck[n], 'Input0'); wire(duck[n], 'Output0', m, 'Input0')
    wire(split, f'Output{n}', m, 'Input1'); wire(chime, cout, m, 'Input2')
    dmix.append(m)

# Segnali di prova come v5.1
tone = add(A + 'Sources.Sigma300.Sample.SineTone_v1.0.0.0', 'TestTone', 3500, 600, Frequency=1000, Gain_Channel0=-20)
wn = add(A + 'Sources.Sigma300.Sample.WhiteNoise_v1.0.0.0', 'TestNoise', 3500, 730)
PINK = [(1.0, -0.10798089377134783, 0.0, 0.5559452593713643, 0.0),
        (0.049922035, -0.0906029110418155, 0.04082931568741885, 1.939010742628635, -0.939282044765461)]
pink = add(GSO, 'PinkFilter', 3650, 730, NumChannels=1, NumStages=2)
for s, (b0, b1, b2, a1, a2) in enumerate(PINK):
    setp(pink, f'Stage{s}_FilterType', 13)
    for k, v in zip(('B0', 'B1', 'B2', 'A1', 'A2'), (b0, b1, b2, -a1, -a2)): setp(pink, f'Stage{s}_{k}', v)
plev = add(GAIN, 'PinkLevel', 3800, 730, Gain=0.5)
wire(wn, 'WhiteNoise', pink, 'Input0'); wire(pink, 'Output0', plev, 'Input')
# v6.1 funzione 7: sweep sinusoidale per la misura della stanza col telefono (Test_Select 3), spento di difetto
cls, _, sout = NUOVI['Sweep']
sweep = add(cls, 'TestSweep', 3500, 860)
tsel = add(SWITCH, 'Test_Select', 3950, 400, NumStereoChannels=4, SelectedVal=0)
wire(dmix[0], 'Output0', tsel, 'Input0'); wire(dmix[1], 'Output0', tsel, 'Input1')
wire(tone, 'Output0', tsel, 'Input2'); wire(tone, 'Output0', tsel, 'Input3')
wire(plev, 'Output', tsel, 'Input4'); wire(plev, 'Output', tsel, 'Input5')
wire(sweep, sout, tsel, 'Input6'); wire(sweep, sout, tsel, 'Input7')

# 4. Mixer di uscita: per ogni uscita matrice 2x2, volume e muto per canale con rampa, EQ di correzione (4 stadi),
# limitatore, misuratori. La cassa BT tiene i nomi del v5.1 (MasterVol, Mute, Limiter_BT); l'ESP32 tiene Limiter_Line.
STEREO_ID = {(0, 0): 1, (0, 1): 0, (1, 0): 0, (1, 1): 1}

def watch(tag, lim, y):
    # v6.1 funzioni 1 e 3: sorveglianza di ogni canale d'uscita. DC = passa-basso a 1 Hz + misuratore (segnale bloccato,
    # come il +42 dBFS della scheda 3); picco tenuto = Envelope Peak + misuratore (indicatore di clip per l'app).
    # La funzione 2 (silenzio prolungato) la decide il firmware coi misuratori d'uscita: nessun blocco in piu'.
    pcls, pin, pout = NUOVI['EnvelopePeak']
    for n, s in enumerate('LR'):
        dc = biquads(f'DcWatch_{tag}_{s}', 5150, y + 200 + n * 60, [lowpass(1, 0.7071068)], channels=1)
        wire(lim[n], 'Output', dc, 'Input0')
        meter(f'Dc_{tag}_{s}', dc, 'Output0', 5300, y + 200 + n * 60)
        pk = add(pcls, f'Peak_{tag}_{s}', 5150, y + 320 + n * 60)
        wire(lim[n], 'Output', pk, pin)
        rb = add('BasicAlgorithms.Sigma300.Sample.DSPReadBack', f'Meter_Peak_{tag}_{s}', 5300, y + 320 + n * 60)
        wire(pk, pout, rb, 'Input')

def strip(tag, src_pins, y, vol_label, mute_label, lim_label, meter_label, vol_db, eq_stages=4):
    mtx_o = mixer(f'OutMatrix_{tag}', 4250, y, 2, 2, STEREO_ID)
    for n in range(2): wire(*src_pins[n], mtx_o, f'Input{n}')
    v = slewed(VOL, vol_label, 4400, y, Gain=vol_db)
    mu = slewed(MUTE, mute_label, 4550, y)
    eq = biquads(f'OutEQ_{tag}', 4700, y, [FLAT] * eq_stages)
    lim = stereo(LIMITER, lim_label, 4850, y, Threshold=-1.0, RMSTC=50, Decay=12)
    for n, s in enumerate('LR'):
        wire(mtx_o, f'Output{n}', v[n], 'Input0'); wire(v[n], 'Output0', mu[n], 'Input0')
        wire(mu[n], 'Output0', eq, f'Input{n}'); wire(eq, f'Output{n}', lim[n], 'Input')
        meter(f'{meter_label}_{s}', lim[n], 'Output', 5000, y + n * 90)
    watch(tag, lim, y)
    return lim

# Cassa BT: loudness legata al volume prima della striscia, come v5.1. Volume dell'app = MasterVol_L/R.
lvl = add(A + 'Sources.Sigma300.Sample.DCInput_v1.0.0.0', 'LoudnessLevel', 3950, 50, DCValue=0.501187)
loud = stereo(A + 'ADIAlgorithms.Sigma300.Sample.LoudnessLowHighExtCtrl_v1.0.0.0', 'Loudness', 4100, 50)
for n in range(2):
    wire(lvl, 'Output', loud[n], 'Volume'); wire(tsel, f'Output{n}', loud[n], 'Input0')
limBT = strip('BT', [(loud[0], 'Output0'), (loud[1], 'Output0')], 50, 'MasterVol', 'Mute', 'Limiter_BT', 'OutBT', -30,
              eq_stages=8)  # v6.1 funzione 8: 8 stadi per la correzione della stanza
limE = strip('ESP', [(tsel, 'Output0'), (tsel, 'Output1')], 450, 'OutVol_ESP', 'OutMute_ESP', 'Limiter_Line', 'OutLine', 0)
limT = strip('TOS', [(tsel, 'Output0'), (tsel, 'Output1')], 850, 'OutVol_TOS', 'OutMute_TOS', 'Limiter_TOS', 'OutTOS', 0)

for s, ch, n in (('L', 'Ch0', 0), ('R', 'Ch1', 1)):
    o = add('Sigma300.Output', f'BT_Out_{s}', 5300, 50 + n * 90, SelectedOPChannel=ch); wire(limBT[n], 'Output', o, 'Input')
for s, ch, n in (('L', 'Ch16', 0), ('R', 'Ch17', 1)):
    o = add('Sigma300.Output', f'ESP32_Out_{s}', 5300, 450 + n * 90, SelectedOPChannel=ch); wire(limE[n], 'Output', o, 'Input')
tdel = stereo(A + 'BasicAlgorithms.Sigma300.Sample.Delay_v1.0.0.0', 'ToslinkDelay', 5150, 1050, MaxDelay=7200, Delay=0)
for n, s in enumerate('LR'):
    o = add('Sigma300.SPDIFOutput', f'TOSLINK_{s}', 5300, 850 + n * 90, SelectedSPDIFOPChannel=f' {n}')
    wire(limT[n], 'Output', tdel[n], 'Input0'); wire(tdel[n], 'Output0', o, 'Output')

# Indicatore di limitazione (uscita ActiveInactive del limitatore). Il nome del pin non e' pubblico: si aggiunge solo con
# --limitatori, dopo averlo letto con --scopri, per non lasciare blocchi scollegati se il nome e' sbagliato.
if '--limitatori' in sys.argv:
    for k, (tag, lim) in enumerate((('BT', limBT), ('ESP', limE), ('TOS', limT))):
        meter(f'Lim_{tag}', lim[0], 'ActiveInactive', 5000, 1300 + k * 60)

# Il muto della TOSLINK lo chiude il firmware all'avvio insieme a TXEN; nel programma resta aperto perche' con TXEN = 0
# il trasmettitore manda comunque zeri (datasheet p.167).

must(c.SaveProject(PROJECT))
print('Salvato', PROJECT)
print('canvas', c.GetCanvasElements(CANVAS))
if '--compile' in sys.argv:
    print(c.LinkCompileConnect())
    print('\n'.join(c.GetOutputViewEntries()[-40:]))
    os.makedirs(OUT + '/export', exist_ok=True)
    print(c.Export('DigiRadio_ADAU1452_v6', OUT + '/export'))
    must(c.SaveProject(PROJECT))
    # Con Windows in it-IT l'header contiene CONVERT(0,5): lo riporta a C valido
    import glob
    for f in glob.glob(OUT + '/export/*PARAM.h'):
        s = open(f, encoding='utf8', errors='replace').read()
        s = re.sub(r'_CONVERT\((-?\d+),(\d+(?:E[-+]?\d+)?)\)', r'_CONVERT(\1.\2)', s)
        open(f, 'w', encoding='utf8').write(s)
sock.close()
