#!/usr/bin/env python3
"""Genera il sito statico di DigiRadio (italiano in /, inglese in /en/).

Uso: python3 build.py [cartella_output]   (default: ../sito)
Le immagini stanno già in <output>/img/; questo script scrive HTML, style.css.
"""
import shutil
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
OUT = Path(sys.argv[1]) if len(sys.argv) > 1 else HERE.parent / "sito"

GITHUB = "https://github.com/manvalan/DigiRadio"
RELEASES = GITHUB + "/releases"
ISSUES = GITHUB + "/issues"
HACKADAY = "https://hackaday.io/project/207209-digiradio"
HACKSTER = "https://www.hackster.io/mikbigi/digiradio-open-source-dab-fm-receiver-with-aptx-bluetooth-42d2b6"
HW_V1 = GITHUB + "/tree/main/Hardware/final/v1"
HW_V2 = GITHUB + "/tree/main/Hardware/final/v2"
PCBWAY = ("https://www.pcbway.com/project/shareproject/"
          "DigiRadio_Open_Source_Hi_Fi_DAB_FM_Receiver_with_DSP_and_aptX_Adaptive_Blueto_a1952812.html")
PCBWAY_V2 = "https://www.pcbway.com/project/shareproject/DigiRadio_v2_44bdc08b.html"
PCBWAY_BADGE = (f'<a class="pcbway-badge" href="{PCBWAY_V2}"><img src="https://www.pcbway.com/project/img/images/frompcbway-1220.png" '
                'alt="PCB from PCBWay" /></a>')
FW_VERSION = "0.13.0"

PAGES = ["index", "hardware", "app", "firmware", "sviluppo", "v1", "privacy"]
# Pagine fuori dal menu, con la voce del menu da evidenziare
SUBPAGES = {"v1-firmware": "v1", "v2-boardlab": "hardware", "v2-dsp": "firmware"}
# Vecchi indirizzi, per i link già pubblicati altrove
REDIRECTS = {"v2": "hardware", "v2-firmware": "firmware"}
# Sul branch finché non è unito a main, dove c'è ancora il vecchio README
FW_V2 = "https://github.com/manvalan/DigiRadio/tree/claude/project-thread-cfbv5f/Hardware-v2/firmware"
DSP_V2 = "https://github.com/manvalan/DigiRadio/tree/claude/adau1452-dsp-chain/Hardware-v2/dsp"  # finché la PR 12 non è unita

UI = {
    "it": {
        "nav": {"index": "Home", "hardware": "Hardware", "app": "App iOS", "firmware": "Firmware", "sviluppo": "Sviluppo", "v1": "La v1", "privacy": "Privacy"},
        "other": "English", "other_code": "en",
        "footer": "DigiRadio è un progetto open source di Michele Bigi. Hardware CERN-OHL-S v2, firmware Apache 2.0.",
        "desc": "DigiRadio: ricevitore DAB+/FM open source con DSP e uscita Bluetooth aptX Adaptive, e la sua app per iPhone e iPad.",
    },
    "en": {
        "nav": {"index": "Home", "hardware": "Hardware", "app": "iOS app", "firmware": "Firmware", "sviluppo": "Development", "v1": "v1", "privacy": "Privacy"},
        "other": "Italiano", "other_code": "it",
        "footer": "DigiRadio is an open-source project by Michele Bigi. Hardware CERN-OHL-S v2, firmware Apache 2.0.",
        "desc": "DigiRadio: an open-source DAB+/FM receiver with a DSP and aptX Adaptive Bluetooth output, and its iPhone and iPad app.",
    },
}

TITLES = {
    "it": {"index": "DigiRadio", "hardware": "Hardware", "app": "App igiRadio", "firmware": "Il firmware della v2", "sviluppo": "Lo sviluppo", "v1": "DigiRadio v1", "privacy": "Privacy", "v1-firmware": "Il firmware della v1", "v2-boardlab": "Il report BoardLab della v2", "v2-dsp": "La catena DSP della v2"},
    "en": {"index": "DigiRadio", "hardware": "Hardware", "app": "igiRadio app", "firmware": "The v2 firmware", "sviluppo": "Development story", "v1": "DigiRadio v1", "privacy": "Privacy", "v1-firmware": "The v1 firmware", "v2-boardlab": "The v2 BoardLab report", "v2-dsp": "The v2 DSP chain"},
}

# ---------------------------------------------------------------- contenuti

# Citazioni letterali dai report BoardLab: (report, id, testo it, testo en)
BL_QUOTES = {
    "verdict": ("12", "verdict", "No open blockers. 10 items remain to review. You can order if you knowingly accept them.", None),
    "vbusdist": ("12", "PCB-U10-020", "The extraction gives no max_distance_mm, so this is judged on distance, not on a violated limit.", None),
    "pullup": ("2", "PCB-U2-005", "At every power-up and whenever firmware clears ENABLE_ANALOG, U13's CS and SPI/I2S inputs sit at 3.3 V while its IOVDD is 0 V, forward-biasing the input ESD diodes and phantom-powering the 3V3_AUDIO rail through the 10 kΩ pull-ups", None),
    "reset": ("1", "PCB-U13-003", "U2 radio tx radiates into U13 logic in near (60.9, 111.0) mm: about 150 mV induced against 120 mV (-2 dB margin).", None),
    "enable": ("3", "U4-070", "Increase the EN divider margin: change R28 from 68 kΩ to 100 kΩ (EN = 3.3 V × 100/200 = 1.65 V, margin 0.45 V over VIH max)", None),
    "dvdd": ("7", "PCB-U13-007", "1V2 (U13 DVDD pins 20/35/53/71) carries four 100 nF (C44, C49, C50, C64), four 10 nF (C67–C70), two 10 µF (C61, C80) and ferrite FB4; there is no 1 µF capacitor on the rail.", None),
    "flash": ("8", "PCB-U7-001", "U7 W25Q16JW: il footprint è un SOIJ / SOP 5,28 mm (208 mil) (scarto 0.07 mm), il contenitore reale è SOIC 3,9 mm (150 mil): scarto 1.40 mm.", "U7 W25Q16JW: the footprint is a SOIJ / SOP 5.28 mm (208 mil) (deviation 0.07 mm), the real package is SOIC 3.9 mm (150 mil): deviation 1.40 mm."),
    "crystal": ("8", "PCB-Y3-001", "condensatori che centrano CL 10 pF: 11.6 pF per lato (E12 12 pF, E24 12 pF)", "capacitors that centre CL 10 pF: 11.6 pF per side (E12 12 pF, E24 12 pF)"),
    "vbus": ("11", "PCB-U10-010", "V_USB (U10 pin 1, VBUS) carries only C10 = 100 nF (0603, 7.4 mm from U10) and C12 = 10 µF (1206, 7.0 mm from U10); there is no 1 µF ceramic on VBUS.", None),
    "led": ("1", "U6-056", "a positive rail that is above the LED's 3.3 V forward voltage (the board's 5 V rail; a 3.3 V rail leaves no headroom for this part)", None),
    "charge": ("8", "U10-096", "The design is only safe if firmware keeps ICHG at or below 2 A, or if the connector is upgraded.", None),
}


def bl_quote(key, lang):
    report, ref, it, en = BL_QUOTES[key]
    text = (en or it) if lang == "en" else it
    note = " (translated)" if lang == "en" and en else ""
    return f'<blockquote>{text}<cite>BoardLab, report {report} · {ref}{note}</cite></blockquote>'



def flow():
    return ('<div class="flow"><span class="chip">FM / DAB+</span><span class="arrow">→</span>'
            '<span class="chip">Si4684</span><span class="arrow">→ I²S →</span>'
            '<span class="chip">ADAU1701 DSP</span><span class="arrow">→ I²S →</span>'
            '<span class="chip">BT1035</span><span class="arrow">→</span><span class="chip">aptX</span></div>')


def links_cards(lang):
    it = lang == "it"
    return f"""
<div class="cards">
  <a class="card" href="{GITHUB}"><h3>GitHub</h3><p class="muted">{"Schema, Gerber, BOM e firmware." if it else "Schematic, Gerbers, BOM and firmware."}</p></a>
  <a class="card" href="{HACKADAY}"><h3>Hackaday.io</h3><p class="muted">{"La storia del progetto e i log." if it else "Project story and logs."}</p></a>
  <a class="card" href="{HACKSTER}"><h3>Hackster.io</h3><p class="muted">{"Il progetto con schema e componenti." if it else "The project with schematic and parts."}</p></a>
  <a class="card" href="{PCBWAY_V2}"><h3>PCBWay</h3><p class="muted">{"La v2 con Gerber e distinta componenti." if it else "v2 with Gerbers and bill of materials."}</p></a>
</div>"""


def board_3d(lang, prefix):
    it = lang == "it"
    alt = "Modello 3D della scheda DigiRadio v2" if it else "3D model of the DigiRadio v2 board"
    buttons = (("0deg 0deg 90%", "Sopra", "Top"), ("0deg 180deg 90%", "Sotto", "Bottom"), ("45deg 60deg 90%", "Di lato", "Angle"))
    views = "".join(f'<button type="button" data-orbit="{o}">{i if it else e}</button>' for o, i, e in buttons)
    spin = "Rotazione" if it else "Spin"
    hint = "Trascina per ruotare, pizzica o usa la rotella per lo zoom." if it else "Drag to rotate, pinch or scroll to zoom."
    return f"""<figure class="board3d">
  <model-viewer id="board3d" src="{prefix}3d/digiradio-v2.glb" poster="{prefix}img/v2-render.jpg" alt="{alt}" camera-controls touch-action="pan-y" auto-rotate rotation-per-second="12deg" auto-rotate-delay="0" camera-orbit="45deg 60deg 90%" tone-mapping="neutral" shadow-intensity="0.6" exposure="1" interaction-prompt="none" loading="eager"></model-viewer>
  <figcaption><span class="b3d-views">{views}<button type="button" data-spin aria-pressed="true">{spin}</button></span><span class="muted">{hint}</span></figcaption>
</figure>
<script>self.ModelViewerElement = {{ meshoptDecoderLocation: "{prefix}js/meshopt_decoder.js" }};</script>
<script type="module" src="{prefix}js/model-viewer-4.4.0.min.js"></script>
<script>
(function () {{
  var v = document.getElementById("board3d");
  document.querySelectorAll(".board3d [data-orbit]").forEach(function (b) {{
    b.addEventListener("click", function () {{ v.cameraOrbit = b.dataset.orbit; }});
  }});
  var s = document.querySelector(".board3d [data-spin]");
  s.addEventListener("click", function () {{
    var on = !v.hasAttribute("auto-rotate");
    v.toggleAttribute("auto-rotate", on);
    s.setAttribute("aria-pressed", on);
  }});
}})();
</script>"""


BODY = {}

BODY["it", "index"] = lambda: f"""
<section class="hero">
  <div>
    <h1>DigiRadio</h1>
    <p class="lead">Una radio DAB+ e FM open source che manda l'audio alle tue cuffie o alla tua cassa Bluetooth in aptX Adaptive, con un DSP nel mezzo e un'app per iPhone e iPad.</p>
    <div class="buttons">
      <a class="btn primary" href="hardware.html">Com'è fatta</a>
      <a class="btn" href="app.html">L'app igiRadio</a>
      <a class="btn" href="{GITHUB}">GitHub</a>
    </div>
  </div>
  {board_3d("it", "")}
</section>

<div class="note"><strong>A che punto è.</strong> Il progetto della v2 è completo e verificato, e il prossimo passo è montare il primo prototipo: per ora qui vedi il modello 3D, le foto arriveranno con la scheda. Le funzioni descritte sono quelle del firmware in uso sulla v1, e sulla v2 vanno ancora provate.</div>

<a class="banner" href="v1.html">
  <img src="img/scheda.jpg" width="1600" height="1200" alt="La scheda DigiRadio v1 montata">
  <div>
    <span class="tag">Prima versione</span>
    <h2>DigiRadio v1</h2>
    <p>La scheda da cui è partito tutto, montata e in uso: DSP ADAU1701, Bluetooth FSC-BT1035, alimentazione USB-C, su 6 strati da 50 × 90 mm.</p>
    <span class="more">Scopri la v1 →</span>
  </div>
</a>

<h2>Perché</h2>
<p>Volevo una radio che ricevesse DAB+ e FM e suonasse sulla mia cassa o sulle mie cuffie Bluetooth con una buona qualità, senza passare dal telefono. Quasi tutte le radio DAB+ hanno un loro altoparlante, e quelle con il Bluetooth di solito lo ricevono invece di trasmetterlo. Così l'ho progettata io.</p>

<h2>Come funziona</h2>
<p>Il percorso audio è tutto digitale, I²S a 48 kHz e 24 bit: nessuna conversione tra il sintonizzatore e il Bluetooth. L'unico DAC è quello delle cuffie o della cassa.</p>
{flow_v2("it")}

<div class="cards">
  <div class="card"><h3>Radio</h3><p>DAB+, DAB e FM con RDS, testi scorrevoli, slideshow, frequenze alternative e scansione della banda.</p></div>
  <div class="card"><h3>Webradio e telefono</h3><p>Le webradio e l'audio del telefono via Wi-Fi passano dallo stesso DSP e arrivano in Bluetooth.</p></div>
  <div class="card"><h3>Suono</h3><p>Equalizzatore, preset audio, bassi e stereo allargato, calcolati dal SigmaDSP ADAU1452.</p></div>
  <div class="card"><h3>Sveglia</h3><p>Sveglie, timer di spegnimento e orologio sincronizzato via Internet.</p></div>
  <div class="card"><h3>Batteria e uscita ottica</h3><p>Funziona a batteria con misura della carica, e con l'uscita S/PDIF si collega anche a un amplificatore o a una soundbar.</p></div>
</div>

<h2>Tutto aperto</h2>
<p>Schema, PCB, distinta componenti e firmware sono pubblici: l'hardware con licenza CERN-OHL-S v2, il firmware con Apache 2.0. Su GitHub trovi la <a href="{HW_V2}">scheda v2</a>, che è anche <a href="{PCBWAY_V2}">su PCBWay</a>, e la <a href="{HW_V1}">scheda v1</a>.</p>
{PCBWAY_BADGE}
{links_cards("it")}
"""

BODY["en", "index"] = lambda: f"""
<section class="hero">
  <div>
    <h1>DigiRadio</h1>
    <p class="lead">An open-source DAB+ and FM radio that sends its audio to your Bluetooth headphones or speaker in aptX Adaptive, with a DSP in the middle and an iPhone and iPad app.</p>
    <div class="buttons">
      <a class="btn primary" href="hardware.html">How it's built</a>
      <a class="btn" href="app.html">The igiRadio app</a>
      <a class="btn" href="{GITHUB}">GitHub</a>
    </div>
  </div>
  {board_3d("en", "../")}
</section>

<div class="note"><strong>Status.</strong> The v2 design is complete and checked, and the next step is to assemble the first prototype: for now you see the 3D model here, and photos will come with the board. The features described are those of the firmware running on v1, and they still have to be tested on v2.</div>

<a class="banner" href="v1.html">
  <img src="../img/scheda.jpg" width="1600" height="1200" alt="The assembled DigiRadio v1 board">
  <div>
    <span class="tag">First version</span>
    <h2>DigiRadio v1</h2>
    <p>The board where it all started, assembled and in use: ADAU1701 DSP, FSC-BT1035 Bluetooth, USB-C power, on 6 layers and 50 × 90 mm.</p>
    <span class="more">Meet v1 →</span>
  </div>
</a>

<h2>Why</h2>
<p>I wanted a radio that receives DAB+ and FM and plays it on my own Bluetooth speaker or headphones with good quality, without going through a phone. Most DAB+ radios have their own small speaker, and the ones with Bluetooth usually receive it instead of transmitting it. So I designed my own.</p>

<h2>How it works</h2>
<p>The audio path is fully digital, I²S at 48 kHz and 24 bits: no conversions between the tuner and the Bluetooth link. The only DAC is the one in your headphones or speaker.</p>
{flow_v2("en")}

<div class="cards">
  <div class="card"><h3>Radio</h3><p>DAB+, DAB and FM with RDS, scrolling text, slideshow, alternate frequencies and band scan.</p></div>
  <div class="card"><h3>Web radio and phone</h3><p>Web radio and your phone's audio over Wi-Fi go through the same DSP and out over Bluetooth.</p></div>
  <div class="card"><h3>Sound</h3><p>Equaliser, audio presets, bass and stereo enhancement, computed by the ADAU1452 SigmaDSP.</p></div>
  <div class="card"><h3>Alarm clock</h3><p>Alarms, sleep timer and a clock synced over the Internet.</p></div>
  <div class="card"><h3>Battery and optical out</h3><p>It runs on a battery with a fuel gauge, and the S/PDIF output also connects it to an amplifier or a soundbar.</p></div>
</div>

<h2>Fully open</h2>
<p>Schematic, PCB, bill of materials and firmware are public: hardware under CERN-OHL-S v2, firmware under Apache 2.0. On GitHub you'll find <a href="{HW_V2}">board v2</a>, which is also <a href="{PCBWAY_V2}">on PCBWay</a>, and <a href="{HW_V1}">board v1</a>.</p>
{PCBWAY_BADGE}
{links_cards("en")}
"""



def flow_v2(lang):
    out = "uscita ottica" if lang == "it" else "optical out"
    return ('<div class="flow"><span class="chip">FM / DAB+</span><span class="arrow">→</span>'
            '<span class="chip">Si4684</span><span class="arrow">→ I²S →</span>'
            '<span class="chip">ADAU1452 DSP</span><span class="arrow">→ I²S →</span>'
            '<span class="chip">BT1058</span><span class="arrow">·</span>'
            f'<span class="chip">S/PDIF {out}</span></div>')


BODY["it", "hardware"] = lambda: f"""
<section class="hero">
  <div>
    <p class="tag">Versione attuale</p>
    <h1>DigiRadio v2</h1>
    <p class="lead">DigiRadio va a batteria, ha un DSP molto più potente e un'uscita ottica S/PDIF. Tutto su una scheda a 6 strati da 60 × 80 mm.</p>
    <div class="buttons">
      <a class="btn primary" href="{PCBWAY_V2}">Il progetto su PCBWay</a>
      <a class="btn" href="{HW_V2}">File KiCad su GitHub</a>
    </div>
    {PCBWAY_BADGE}
  </div>
  <img src="img/v2-render.jpg" width="974" height="1080" alt="Render 3D della scheda DigiRadio v2">
</section>

<div class="note"><strong>A che punto è.</strong> Il progetto è completo e verificato: DRC con 0 errori, schema e PCB allineati, 0 bloccanti nella revisione di <a href="https://boardlab.it">BoardLab</a>. Il prossimo passo è produrre e montare il primo prototipo.</div>

<h2>Cosa cambia rispetto alla <a href="v1.html">v1</a></h2>
<div class="table-wrap"><table>
  <tr><th></th><th>v1</th><th>v2</th></tr>
  <tr><td>DSP</td><td>ADAU1701</td><td><strong>ADAU1452</strong>: molta più potenza di calcolo, più porte I²S, ASRC, avvio da EEPROM</td></tr>
  <tr><td>Controller</td><td>ESP32-S3</td><td><strong>ESP32-S31-WROOM-3</strong> con 128 Mbit di flash esterna</td></tr>
  <tr><td>Bluetooth</td><td>FSC-BT1035</td><td><strong>FSC-BT1058</strong>, su una sua 3,3 V filtrata</td></tr>
  <tr><td>Uscite</td><td>Bluetooth</td><td>Bluetooth e <strong>ottica S/PDIF</strong> (TOSLINK)</td></tr>
  <tr><td>Alimentazione</td><td>USB-C</td><td>USB-C e <strong>batteria Li-ion</strong> con caricabatterie e misura della carica</td></tr>
  <tr><td>Scheda</td><td>6 strati, 50 × 90 mm</td><td>6 strati, <strong>60 × 80 mm</strong></td></tr>
</table></div>

<h2>Come funziona</h2>
<p>Il percorso audio resta tutto digitale. L'ADAU1452 è il centro: riceve tre ingressi I²S (radio, Bluetooth ed ESP32), rimanda l'audio al modulo Bluetooth e all'ESP32 e pilota l'uscita ottica S/PDIF, così la radio si collega anche a un amplificatore o a una soundbar.</p>
{flow_v2("it")}

<div class="cards">
  <div class="card"><h3>Si4684</h3><p class="muted">Silicon Labs</p><p>Sintonizzatore DAB/DAB+/FM con antenna su SMA, quarzo da 19,2 MHz e flash SPI per il suo firmware.</p></div>
  <div class="card"><h3>ADAU1452</h3><p class="muted">Analog Devices SigmaDSP</p><p>Il cuore audio: EQ, preset, mixer delle sorgenti e uscita S/PDIF. Si avvia da una EEPROM SPI da 1 Mbit.</p></div>
  <div class="card"><h3>FSC-BT1058</h3><p class="muted">Feasycom</p><p>Modulo Bluetooth audio comandato dall'ESP32 via UART.</p></div>
  <div class="card"><h3>ESP32-S31</h3><p class="muted">Espressif, modulo WROOM-3</p><p>Esegue il firmware, comanda radio e DSP, porta webradio e audio dal telefono nel DSP. Flash esterna da 128 Mbit e USB-C.</p></div>
</div>

<h2>A batteria</h2>
<p>La radio è pensata per essere portatile. Un BQ25896 di Texas Instruments carica la batteria dalla USB-C e un MAX17048 misura quanta carica resta, così l'app potrà mostrarla.</p>
<ul>
  <li>Due buck-boost TPS63031 per le 3,3 V digitale e audio, separate.</li>
  <li>Un LDO TPS7A20 a basso rumore per la 1,8 V del sintonizzatore.</li>
  <li>Un buck TLV62568 per la 1,2 V del core del DSP.</li>
</ul>
<p class="muted">La batteria è una Li-ion piatta da 3000 mAh, 60 × 50 × 7,5 mm, che sta nel guscio inferiore del contenitore.</p>

<h2>La scheda</h2>
<p>Sei strati a impedenza controllata, 50 Ω per la RF e 90 Ω differenziali per l'USB, in 60 × 80 mm. Tocca un'immagine per vederla a piena risoluzione.</p>
<div class="gallery two">
  <figure><a href="img/v2-render.jpg"><img src="img/v2-render.jpg" loading="lazy" alt="Render 3D della scheda v2"></a><figcaption>Render 3D: in alto l'ESP32-S31 e il sintonizzatore, al centro l'ADAU1452, in basso alimentazione e caricabatterie.</figcaption></figure>
  <figure><a href="img/v2-layout.jpg"><img src="img/v2-layout.jpg" loading="lazy" alt="Layout dello strato superiore della scheda v2"></a><figcaption>Il layout in KiCad, strato superiore.</figcaption></figure>
</div>

<h2>Il contenitore</h2>
<p>Il contenitore è fatto di due gusci che si chiudono a scatto, stampati in 3D su una Bambu Lab X1C, e misura 65,6 × 84,6 × 25 mm. Nelle foto si vede il guscio superiore in PETG bianco traslucido con le scritte nere. Dentro, al posto della scheda vera, c'è una scheda finta stampata color oro, che serve a provare gli ingombri.</p>
<div class="gallery">
  <figure><a href="img/v2-case-fronte.jpg"><img src="img/v2-case-fronte.jpg" width="1200" height="1600" loading="lazy" alt="Il contenitore stampato della v2 visto di fronte"></a><figcaption>Il frontale, con il nome, le scritte dei connettori e il tasto RESET.</figcaption></figure>
  <figure><a href="img/v2-case-alto.jpg"><img src="img/v2-case-alto.jpg" width="1200" height="1600" loading="lazy" alt="Il contenitore stampato della v2 visto dall'alto su un panno nero"></a><figcaption>Dall'alto: dalle feritoie a forma di onda sonora si vede la scheda finta.</figcaption></figure>
  <figure><a href="img/v2-case-tre-quarti.jpg"><img src="img/v2-case-tre-quarti.jpg" width="1200" height="1600" loading="lazy" alt="Il contenitore stampato della v2 con la luce che attraversa il guscio"></a><figcaption>Con un'altra luce, che attraversa il guscio traslucido.</figcaption></figure>
</div>

<h2>Verificata con BoardLab</h2>
<p>Prima di ordinarla ho fatto revisionare la scheda da <a href="https://boardlab.it">BoardLab</a>, un software di analisi dei PCB che sviluppo io. Legge schema, layout e il datasheet di ogni integrato e dice se la scheda si può ordinare, citando la pagina del datasheet da cui viene ogni osservazione. Sulle revisioni precedenti ha trovato problemi veri, come pull-up I²C mancanti, il carico e il drive level dei quarzi e il filtro del PLL del DSP. La storia completa è nella pagina <a href="sviluppo.html#boardlab">Sviluppo</a>, e il risultato commentato punto per punto è nel <a href="v2-boardlab.html">report BoardLab della v2</a>.</p>

<h2>Produzione</h2>
<p>Il progetto è pubblicato su <a href="{PCBWAY_V2}">PCBWay</a>, con Gerber e distinta componenti, e partecipa al loro 9° Project Design Contest. Questa volta la scheda la monto io: da PCBWay ordino solo le PCB e i componenti li saldo a mano.</p>
{PCBWAY_BADGE}

<h2>Firmware e app</h2>
<p>L'obiettivo è usare lo stesso firmware della v1, adattato ai nuovi pin e al nuovo DSP, e la stessa app <a href="app.html">igiRadio</a> per entrambe le schede. Il lavoro fatto finora è nella pagina <a href="firmware.html">Il firmware della v2</a>.</p>

<h2>Tutto aperto</h2>
<p>Progetto KiCad, schema e distinta componenti sono nella cartella <a href="{HW_V2}">Hardware/final/v2</a> su GitHub, con licenza CERN-OHL-S v2. Il <a href="download/digiradio-v2-step.zip">modello 3D STEP della scheda</a> (2,6 MB, zip) si può scaricare per progettare il contenitore.</p>
"""

BODY["en", "hardware"] = lambda: f"""
<section class="hero">
  <div>
    <p class="tag">Current version</p>
    <h1>DigiRadio v2</h1>
    <p class="lead">DigiRadio runs on a battery and has a much more powerful DSP and an optical S/PDIF output. All on a 6-layer, 60 × 80 mm board.</p>
    <div class="buttons">
      <a class="btn primary" href="{PCBWAY_V2}">The project on PCBWay</a>
      <a class="btn" href="{HW_V2}">KiCad files on GitHub</a>
    </div>
    {PCBWAY_BADGE}
  </div>
  <img src="../img/v2-render.jpg" width="974" height="1080" alt="3D render of the DigiRadio v2 board">
</section>

<div class="note"><strong>Status.</strong> The design is complete and checked: 0 DRC errors, schematic and PCB in sync, 0 blockers in the <a href="https://boardlab.it">BoardLab</a> review. The next step is to fabricate and assemble the first prototype.</div>

<h2>What changes from <a href="v1.html">v1</a></h2>
<div class="table-wrap"><table>
  <tr><th></th><th>v1</th><th>v2</th></tr>
  <tr><td>DSP</td><td>ADAU1701</td><td><strong>ADAU1452</strong>: far more processing power, more I²S ports, ASRCs, self-boot from EEPROM</td></tr>
  <tr><td>Controller</td><td>ESP32-S3</td><td><strong>ESP32-S31-WROOM-3</strong> with 128 Mbit of external flash</td></tr>
  <tr><td>Bluetooth</td><td>FSC-BT1035</td><td><strong>FSC-BT1058</strong>, on its own filtered 3.3 V rail</td></tr>
  <tr><td>Outputs</td><td>Bluetooth</td><td>Bluetooth and <strong>optical S/PDIF</strong> (TOSLINK)</td></tr>
  <tr><td>Power</td><td>USB-C</td><td>USB-C and a <strong>Li-ion battery</strong> with charger and fuel gauge</td></tr>
  <tr><td>Board</td><td>6 layers, 50 × 90 mm</td><td>6 layers, <strong>60 × 80 mm</strong></td></tr>
</table></div>

<h2>How it works</h2>
<p>The audio path stays fully digital. The ADAU1452 is the hub: it takes three I²S inputs (radio, Bluetooth and ESP32), sends audio back to the Bluetooth module and the ESP32, and drives the optical S/PDIF output, so the radio can also feed an amplifier or a soundbar.</p>
{flow_v2("en")}

<div class="cards">
  <div class="card"><h3>Si4684</h3><p class="muted">Silicon Labs</p><p>DAB/DAB+/FM tuner with an SMA antenna jack, its own 19.2 MHz crystal and SPI flash for its firmware.</p></div>
  <div class="card"><h3>ADAU1452</h3><p class="muted">Analog Devices SigmaDSP</p><p>The audio core: EQ, presets, source mixing and the S/PDIF output. It boots from a 1 Mbit SPI EEPROM.</p></div>
  <div class="card"><h3>FSC-BT1058</h3><p class="muted">Feasycom</p><p>Bluetooth audio module, controlled by the ESP32 over UART.</p></div>
  <div class="card"><h3>ESP32-S31</h3><p class="muted">Espressif, WROOM-3 module</p><p>Runs the firmware, controls the tuner and the DSP, and streams web radio and phone audio into the DSP. 128 Mbit external flash and USB-C.</p></div>
</div>

<h2>On battery</h2>
<p>The radio is designed to be portable. A Texas Instruments BQ25896 charges the battery from USB-C and a MAX17048 fuel gauge reports how much charge is left, so the app can show it.</p>
<ul>
  <li>Two TPS63031 buck-boost converters for separate digital and audio 3.3 V rails.</li>
  <li>A low-noise TPS7A20 LDO for the tuner's 1.8 V rail.</li>
  <li>A TLV62568 buck for the DSP's 1.2 V core.</li>
</ul>
<p class="muted">The battery is a flat 3000 mAh Li-ion pack, 60 × 50 × 7.5 mm, which fits in the lower shell of the case.</p>

<h2>The board</h2>
<p>Six impedance-controlled layers, 50 Ω for RF and 90 Ω differential for USB, in 60 × 80 mm. Tap an image for full resolution.</p>
<div class="gallery two">
  <figure><a href="../img/v2-render.jpg"><img src="../img/v2-render.jpg" loading="lazy" alt="3D render of the v2 board"></a><figcaption>3D render: the ESP32-S31 and the tuner at the top, the ADAU1452 in the middle, power and charger at the bottom.</figcaption></figure>
  <figure><a href="../img/v2-layout.jpg"><img src="../img/v2-layout.jpg" loading="lazy" alt="Top layer layout of the v2 board"></a><figcaption>The KiCad layout, top layer.</figcaption></figure>
</div>

<h2>The case</h2>
<p>The case is made of two shells that snap together, 3D printed on a Bambu Lab X1C, and measures 65.6 × 84.6 × 25 mm. The photos show the upper shell in translucent white PETG with black lettering. Inside, in place of the real board, there is a dummy board printed in gold, used to check the fit.</p>
<div class="gallery">
  <figure><a href="../img/v2-case-fronte.jpg"><img src="../img/v2-case-fronte.jpg" width="1200" height="1600" loading="lazy" alt="The printed v2 case seen from the front"></a><figcaption>The front, with the name, the connector labels and the RESET button.</figcaption></figure>
  <figure><a href="../img/v2-case-alto.jpg"><img src="../img/v2-case-alto.jpg" width="1200" height="1600" loading="lazy" alt="The printed v2 case seen from above on a black cloth"></a><figcaption>From above: the dummy board shows through the sound-wave slots.</figcaption></figure>
  <figure><a href="../img/v2-case-tre-quarti.jpg"><img src="../img/v2-case-tre-quarti.jpg" width="1200" height="1600" loading="lazy" alt="The printed v2 case with light passing through the shell"></a><figcaption>In different light, passing through the translucent shell.</figcaption></figure>
</div>

<h2>Checked with BoardLab</h2>
<p>Before ordering, I had the board reviewed by <a href="https://boardlab.it">BoardLab</a>, a PCB analysis tool I develop. It reads the schematic, the layout and the datasheet of every IC and tells you whether the board can be ordered, citing the datasheet page behind each finding. On earlier revisions it caught real issues, such as missing I²C pull-ups, crystal load and drive level, and the DSP PLL filter. The full story is on the <a href="sviluppo.html#boardlab">Development</a> page, and the result, with comments point by point, is in the <a href="v2-boardlab.html">v2 BoardLab report</a>.</p>

<h2>Fabrication</h2>
<p>The project is published on <a href="{PCBWAY_V2}">PCBWay</a>, with Gerbers and bill of materials, and is entered in their 9th Project Design Contest. This time I'm assembling the board myself: I order only the bare PCBs from PCBWay and solder the parts by hand.</p>
{PCBWAY_BADGE}

<h2>Firmware and app</h2>
<p>The goal is to run the same firmware as v1, adapted to the new pins and the new DSP, and the same <a href="app.html">igiRadio</a> app on both boards. What has been done so far is on the <a href="firmware.html">v2 firmware</a> page.</p>

<h2>Fully open</h2>
<p>The KiCad project, schematic and bill of materials are in the <a href="{HW_V2}">Hardware/final/v2</a> folder on GitHub, under CERN-OHL-S v2. You can download the <a href="../download/digiradio-v2-step.zip">3D STEP model of the board</a> (2.6 MB, zip), for example to design an enclosure.</p>
"""


BODY["it", "firmware"] = lambda: f"""
<section>
  <p class="tag">DigiRadio v2</p>
  <h1>Il firmware della v2</h1>
  <p class="lead">La v2 ha due firmware: il programma audio che gira nel DSP ADAU1452 e il firmware dell'ESP32-S31, che comanda radio, Bluetooth e DSP.</p>
</section>

<div class="note"><strong>A che punto è.</strong> Entrambi si compilano, ma nessuno dei due ha mai girato: la scheda v2 non è ancora stata montata. Tutto quello che c'è in questa pagina va ancora provato sul prototipo. Il firmware pubblicato e aggiornabile dall'app è quello della <a href="v1-firmware.html">v1</a>.</div>

<h2>Il programma del DSP</h2>
<p>La v1 usa un ADAU1701, che si programma con SigmaStudio. L'ADAU1452 si programma con SigmaStudio+, che non può aprire i vecchi progetti, quindi ho rifatto il programma da zero con lo stesso percorso audio e gli stessi valori di taratura.</p>
<div class="flow"><span class="chip">Radio · Bluetooth · ESP32 · beep</span><span class="arrow">→</span><span class="chip">Compressore</span><span class="arrow">→</span><span class="chip">EQ a 6 bande</span><span class="arrow">→</span><span class="chip">Volume</span><span class="arrow">→</span><span class="chip">Super Bass e spread stereo</span><span class="arrow">→</span><span class="chip">Bass boost</span><span class="arrow">→</span><span class="chip">Limiter</span></div>
<p>Il programma occupa 706 parole su 8192 di memoria di programma: l'ADAU1452 ha molto spazio libero per crescere. I filtri dell'EQ e del bass boost e la curva del compressore hanno gli stessi coefficienti della v1. Il Super Bass usa invece un altro algoritmo, quindi il suono andrà giudicato a orecchio.</p>
<p>Rispetto alla v1 c'è una sorgente in più, l'ESP32, e i livelli si leggono da celle del programma.</p>
<p>La catena è poi cresciuta: compressore a quattro bande, EQ a dieci bande, loudness, uscite separate e suono adattivo. È tutta descritta nella pagina <a href="v2-dsp.html">La catena DSP della v2</a>.</p>

<h2>Le porte audio</h2>
<p>Tutti i clock I²S li genera il DSP, a 48 kHz, con slot da 32 bit e dati a 24 bit. Sintonizzatore, modulo Bluetooth ed ESP32 ricevono i clock.</p>
<div class="table-wrap"><table>
  <tr><th>Porta del DSP</th><th>Collegata a</th><th>Direzione</th></tr>
  <tr><td>SDATA_IN0</td><td>Si4684</td><td>ingresso radio</td></tr>
  <tr><td>SDATA_IN1</td><td>FSC-BT1058</td><td>ingresso Bluetooth</td></tr>
  <tr><td>SDATA_IN2</td><td>ESP32-S31</td><td>ingresso webradio</td></tr>
  <tr><td>SDATA_OUT0</td><td>FSC-BT1058</td><td>uscita Bluetooth</td></tr>
  <tr><td>SDATA_OUT1</td><td>ESP32-S31</td><td>uscita verso l'ESP32</td></tr>
  <tr><td>S/PDIF</td><td>TOSLINK</td><td>uscita ottica</td></tr>
</table></div>

<h2>Il firmware dell'ESP32</h2>
<p>Tutto ciò che non dipende dalla scheda è in comune con la v1: sintonizzatore, servizi audio, web server, webradio, sveglie e aggiornamenti. La cartella della v2 contiene solo quello che cambia.</p>
<div class="table-wrap"><table>
  <tr><th></th><th>v1</th><th>v2</th></tr>
  <tr><td>Modulo</td><td>ESP32-S3-WROOM-1</td><td>ESP32-S31-WROOM-3-N16R16V: RISC-V, 16 MB di flash e 16 MB di PSRAM</td></tr>
  <tr><td>Framework</td><td>ESP-IDF 5</td><td>ESP-IDF 6.1, dove l'S31 è ancora in anteprima</td></tr>
  <tr><td>DSP</td><td>ADAU1701 via I²C</td><td>ADAU1452 via SPI, sullo stesso bus del Si4684</td></tr>
  <tr><td>Bluetooth</td><td>FSC-BT1035</td><td>FSC-BT1058, UART senza CTS e RTS</td></tr>
  <tr><td>Firmware del Si4684</td><td>Inviato dall'ESP32 a ogni avvio</td><td>Salvato una volta nella W25Q16 del Si4684</td></tr>
  <tr><td>EEPROM di identità</td><td>24AA025E48 a 0x52</td><td>24AA025E64 a 0x50</td></tr>
  <tr><td>Alimentazione</td><td>Sempre accesa</td><td>3V3_AUDIO comandata da ENABLE_ANALOG, batteria letta via I²C</td></tr>
  <tr><td>Uscite audio</td><td>Bluetooth</td><td>Bluetooth e TOSLINK, generato direttamente dal DSP</td></tr>
</table></div>

<h2>I collegamenti dell'ESP32</h2>
<p>I pin vengono dalla netlist dello schema. Quando 3V3_AUDIO è spenta, tutti i pin verso quel dominio restano in alta impedenza, per non alimentare i chip spenti attraverso i loro diodi di protezione.</p>
<div class="table-wrap"><table>
  <tr><th>Funzione</th><th>GPIO</th></tr>
  <tr><td>SPI di controllo: SCLK, MOSI, MISO</td><td>1, 2, 3</td></tr>
  <tr><td>Si4684: CS, RESET#, INT, SMODE</td><td>21, 15, 16, 17</td></tr>
  <tr><td>ADAU1452: CS, RESET#</td><td>20, 14</td></tr>
  <tr><td>I²S verso il DSP: BCLK, WS, uscita, ingresso</td><td>46, 47, 48, 42</td></tr>
  <tr><td>BT1058: RX, TX, SYS_CTRL, RESET</td><td>10, 11, 12, 13</td></tr>
  <tr><td>I²C: SCL, SDA</td><td>50, 51</td></tr>
  <tr><td>ENABLE_ANALOG</td><td>19</td></tr>
  <tr><td>POWER_ALERT#</td><td>7</td></tr>
</table></div>
<p>POWER_ALERT# unisce le uscite open-drain del caricabatterie BQ25896 e del misuratore MAX17048 su una sola linea con un pull-up. A ogni allarme il firmware legge entrambi i chip via I²C e azzera l'allarme del MAX17048, che altrimenti terrebbe bassa la linea nascondendo gli impulsi del BQ. La lettura periodica resta come riserva, e i valori si vedono in <code>GET /api/health</code>.</p>

<h2>La sequenza di avvio</h2>
<ol>
  <li>ENABLE_ANALOG accende 3V3_AUDIO con i pin audio ancora flottanti.</li>
  <li>Parte per primo l'ADAU1452: reset, passaggio in modalità SPI e controllo dello stato. Finché non è in SPI scambierebbe il traffico del Si4684 per I²C.</li>
  <li>Se il DSP non è partito dalla EEPROM, l'ESP32 gli carica il programma via SPI.</li>
  <li>Il Si4684 carica la patch e controlla le immagini nella sua flash con un CRC. Se sono diverse, le riscrive.</li>
  <li>Il Si4684 parte dalla flash. Se la scrittura è fallita, l'ESP32 invia le immagini come sulla v1.</li>
  <li>Il BT1058 si avvia in background.</li>
</ol>
<p>Un guasto del DSP non ferma l'avvio: web server e aggiornamenti restano raggiungibili.</p>

<h2>Le due memorie al primo avvio</h2>
<p><strong>W25Q16, la flash del Si4684.</strong> L'ESP32 non la vede direttamente, ma il Si4684 ha dei comandi per scriverla (AN649, §6.5). Al primo avvio il firmware scrive le immagini FM e DAB verificando ogni blocco, e da lì in poi controlla il CRC a ogni avvio.</p>
<p><strong>25AA1024, la EEPROM dell'ADAU1452.</strong> Anche questa è raggiungibile solo attraverso il suo chip, e i registri non bastano: i pin del master SPI, usati come uscite, li comanda il programma del DSP. Per questo c'è un piccolo programma "writer" che l'ESP32 carica nel DSP per muovere quei pin.</p>
<p>Manca però l'immagine da scrivere, perché SigmaStudio+ la crea solo con una scheda collegata. Quindi all'inizio la EEPROM resta vuota e l'ESP32 carica il programma via SPI a ogni accensione. Con il primo prototipo scriverò la EEPROM da SigmaStudio+, la rileggerò con il firmware e metterò l'immagine nel firmware, che da quel momento la scriverà da solo sulle altre schede.</p>

<h2>Compilarlo</h2>
<p>Serve ESP-IDF 6.1. Le immagini del Si4684 non sono nel repository: si recuperano con lo script descritto nella <a href="{FW_V2}">documentazione</a>.</p>
<pre><code>idf.py --preview set-target esp32s31
idf.py build</code></pre>

<h2>Cosa resta da provare</h2>
<ul>
  <li>Il suono, soprattutto di Super Bass e bass boost.</li>
  <li>L'avvio da EEPROM e la scrittura della EEPROM da parte dell'ESP32, con il programma writer.</li>
  <li>I comandi AT del BT1058, scritti partendo da quelli del BT1035: non ho ancora la sua guida di programmazione.</li>
  <li>La scrittura della W25Q16 attraverso il Si4684.</li>
  <li>La taratura del quarzo del Si4684, da rifare su questa scheda.</li>
</ul>

<h2>Tutto aperto</h2>
<p>Il firmware dell'ESP32 è nella cartella <a href="{FW_V2}">Hardware-v2/firmware</a> su GitHub, con licenza Apache 2.0, insieme all'elenco completo dei controlli da fare sul primo prototipo. Della scheda parlo nella pagina <a href="v2.html">DigiRadio v2</a>.</p>
"""


BODY["en", "firmware"] = lambda: f"""
<section>
  <p class="tag">DigiRadio v2</p>
  <h1>The v2 firmware</h1>
  <p class="lead">v2 has two firmwares: the audio program that runs in the ADAU1452 DSP, and the ESP32-S31 firmware, which controls the radio, Bluetooth and the DSP.</p>
</section>

<div class="note"><strong>Where it stands.</strong> Both compile, but neither has ever run: the v2 board hasn't been assembled yet. Everything on this page still has to be tried on the prototype. The published firmware, updatable from the app, is the <a href="v1-firmware.html">v1</a> one.</div>

<h2>The DSP program</h2>
<p>v1 uses an ADAU1701, programmed with SigmaStudio. The ADAU1452 is programmed with SigmaStudio+, which can't open the old projects, so I rebuilt the program from scratch with the same audio path and the same tuning values.</p>
<div class="flow"><span class="chip">Radio · Bluetooth · ESP32 · beep</span><span class="arrow">→</span><span class="chip">Compressor</span><span class="arrow">→</span><span class="chip">6-band EQ</span><span class="arrow">→</span><span class="chip">Volume</span><span class="arrow">→</span><span class="chip">Super Bass and stereo spread</span><span class="arrow">→</span><span class="chip">Bass boost</span><span class="arrow">→</span><span class="chip">Limiter</span></div>
<p>The program takes 706 of the 8192 words of program memory, so the ADAU1452 has plenty of room left. The EQ and bass boost filters and the compressor curve use the same coefficients as v1. Super Bass uses a different algorithm, so its sound will have to be judged by ear.</p>
<p>Compared with v1 there is one more source, the ESP32, and levels are read from cells in the program.</p>
<p>The chain has grown since: a four-band compressor, a ten-band EQ, loudness, separate outputs and adaptive sound. It is all described on the <a href="v2-dsp.html">v2 DSP chain</a> page.</p>

<h2>The audio ports</h2>
<p>The DSP generates every I²S clock, at 48 kHz, with 32-bit slots and 24-bit data. The tuner, the Bluetooth module and the ESP32 receive those clocks.</p>
<div class="table-wrap"><table>
  <tr><th>DSP port</th><th>Connected to</th><th>Direction</th></tr>
  <tr><td>SDATA_IN0</td><td>Si4684</td><td>radio input</td></tr>
  <tr><td>SDATA_IN1</td><td>FSC-BT1058</td><td>Bluetooth input</td></tr>
  <tr><td>SDATA_IN2</td><td>ESP32-S31</td><td>web radio input</td></tr>
  <tr><td>SDATA_OUT0</td><td>FSC-BT1058</td><td>Bluetooth output</td></tr>
  <tr><td>SDATA_OUT1</td><td>ESP32-S31</td><td>output to the ESP32</td></tr>
  <tr><td>S/PDIF</td><td>TOSLINK</td><td>optical output</td></tr>
</table></div>

<h2>The ESP32 firmware</h2>
<p>Everything that doesn't depend on the board is shared with v1: tuner, audio services, web server, web radio, alarms and updates. The v2 folder holds only what changes.</p>
<div class="table-wrap"><table>
  <tr><th></th><th>v1</th><th>v2</th></tr>
  <tr><td>Module</td><td>ESP32-S3-WROOM-1</td><td>ESP32-S31-WROOM-3-N16R16V: RISC-V, 16 MB flash and 16 MB PSRAM</td></tr>
  <tr><td>Framework</td><td>ESP-IDF 5</td><td>ESP-IDF 6.1, where the S31 is still a preview target</td></tr>
  <tr><td>DSP</td><td>ADAU1701 over I²C</td><td>ADAU1452 over SPI, on the same bus as the Si4684</td></tr>
  <tr><td>Bluetooth</td><td>FSC-BT1035</td><td>FSC-BT1058, UART without CTS and RTS</td></tr>
  <tr><td>Si4684 firmware</td><td>Sent by the ESP32 at every boot</td><td>Stored once in the Si4684's W25Q16</td></tr>
  <tr><td>Identity EEPROM</td><td>24AA025E48 at 0x52</td><td>24AA025E64 at 0x50</td></tr>
  <tr><td>Power</td><td>Always on</td><td>3V3_AUDIO switched by ENABLE_ANALOG, battery read over I²C</td></tr>
  <tr><td>Audio outputs</td><td>Bluetooth</td><td>Bluetooth and TOSLINK, generated directly by the DSP</td></tr>
</table></div>

<h2>The ESP32 connections</h2>
<p>The pins come from the schematic netlist. While 3V3_AUDIO is off, every pin to that domain stays high impedance, so the unpowered chips aren't fed through their protection diodes.</p>
<div class="table-wrap"><table>
  <tr><th>Function</th><th>GPIO</th></tr>
  <tr><td>Control SPI: SCLK, MOSI, MISO</td><td>1, 2, 3</td></tr>
  <tr><td>Si4684: CS, RESET#, INT, SMODE</td><td>21, 15, 16, 17</td></tr>
  <tr><td>ADAU1452: CS, RESET#</td><td>20, 14</td></tr>
  <tr><td>I²S to the DSP: BCLK, WS, output, input</td><td>46, 47, 48, 42</td></tr>
  <tr><td>BT1058: RX, TX, SYS_CTRL, RESET</td><td>10, 11, 12, 13</td></tr>
  <tr><td>I²C: SCL, SDA</td><td>50, 51</td></tr>
  <tr><td>ENABLE_ANALOG</td><td>19</td></tr>
  <tr><td>POWER_ALERT#</td><td>7</td></tr>
</table></div>
<p>POWER_ALERT# joins the open-drain outputs of the BQ25896 charger and the MAX17048 fuel gauge on one line with one pull-up. On each alert the firmware reads both chips over I²C and clears the MAX17048 alert, which would otherwise hold the line low and hide the BQ's pulses. Periodic polling stays as a fallback, and the values show up in <code>GET /api/health</code>.</p>

<h2>The boot sequence</h2>
<ol>
  <li>ENABLE_ANALOG turns on 3V3_AUDIO with the audio pins still floating.</li>
  <li>The ADAU1452 goes first: reset, switch to SPI mode, status check. Until it is in SPI mode it would take Si4684 traffic for I²C.</li>
  <li>If the DSP didn't start from the EEPROM, the ESP32 loads the program over SPI.</li>
  <li>The Si4684 loads its patch and checks the images in its flash with a CRC. If they differ, it rewrites them.</li>
  <li>The Si4684 boots from the flash. If writing failed, the ESP32 sends the images as on v1.</li>
  <li>The BT1058 starts in the background.</li>
</ol>
<p>A DSP failure doesn't stop the boot: the web server and updates stay reachable.</p>

<h2>The two memories at first boot</h2>
<p><strong>W25Q16, the Si4684 flash.</strong> The ESP32 can't see it directly, but the Si4684 has commands to write it (AN649, §6.5). At first boot the firmware writes the FM and DAB images, verifying each block, and from then on checks the CRC at every boot.</p>
<p><strong>25AA1024, the ADAU1452 EEPROM.</strong> This one too can only be reached through its chip, and registers aren't enough: the master SPI pins, used as outputs, are driven by the DSP program. So a small "writer" program, loaded into the DSP by the ESP32, moves those pins.</p>
<p>The image to write is still missing, though, because SigmaStudio+ only creates it with a board connected. So at first the EEPROM stays blank and the ESP32 loads the program over SPI at every power-up. With the first prototype I'll write the EEPROM from SigmaStudio+, read it back with the firmware and put the image in the firmware, which from then on writes it to other boards by itself.</p>

<h2>Building it</h2>
<p>ESP-IDF 6.1 is needed. The Si4684 images aren't in the repository: the script that fetches them is described in the <a href="{FW_V2}">documentation</a>.</p>
<pre><code>idf.py --preview set-target esp32s31
idf.py build</code></pre>

<h2>What's left to try</h2>
<ul>
  <li>The sound, above all Super Bass and bass boost.</li>
  <li>Booting from the EEPROM, and the ESP32 writing the EEPROM with the writer program.</li>
  <li>The BT1058 AT commands, written starting from the BT1035 ones: I don't have its programming guide yet.</li>
  <li>Writing the W25Q16 through the Si4684.</li>
  <li>Calibrating the Si4684 crystal, to be redone on this board.</li>
</ul>

<h2>All open</h2>
<p>The ESP32 firmware is in the <a href="{FW_V2}">Hardware-v2/firmware</a> folder on GitHub, under Apache 2.0, with the full list of checks to run on the first prototype. The board itself is covered on the <a href="v2.html">DigiRadio v2</a> page.</p>
"""


BODY["it", "v2-dsp"] = lambda: f"""
<section>
  <p class="tag">DigiRadio v2</p>
  <h1>La catena DSP della v2</h1>
  <p class="lead">Il programma audio dell'ADAU1452 riprende quello dell'ADAU1701 della v1 e aggiunge quello che il DSP più grande permette: compressione a quattro bande, EQ a dieci bande in doppia precisione, loudness, tre uscite separate e un suono che si adatta a ciò che sta suonando.</p>
</section>

<div class="note"><strong>A che punto è.</strong> Il progetto SigmaStudio+ si compila senza errori e usa il 27% della memoria di programma, ma non ha ancora girato su una scheda. Tutto quello che c'è in questa pagina va provato e ascoltato sul prototipo.</div>

<figure style="margin:16px 0"><a href="img/v2-dsp-catena.png"><img src="img/v2-dsp-catena.png" width="2600" height="1600" alt="Schema a blocchi della catena DSP della v2: ingressi con trim e misuratori, selettore con mute a rampa, auto volume, compressore a 4 bande, EQ a 10 bande, EQ adattivo, Super Bass, spread, bass boost, funzioni extra, uscita Bluetooth con loudness e volume, uscite di linea verso ESP32 e TOSLINK"></a></figure>
<p class="muted">Tocca lo schema per vederlo a piena risoluzione. In verde i nomi delle celle che il firmware scrive.</p>

<h2>Il percorso del suono</h2>
<div class="flow"><span class="chip">Radio · Bluetooth · ESP32 · beep</span><span class="arrow">→</span><span class="chip">Selettore senza click</span><span class="arrow">→</span><span class="chip">Auto volume</span><span class="arrow">→</span><span class="chip">Compressore a 4 bande</span><span class="arrow">→</span><span class="chip">EQ a 10 bande</span><span class="arrow">→</span><span class="chip">EQ adattivo</span><span class="arrow">→</span><span class="chip">Super Bass, spread, bass boost</span><span class="arrow">→</span><span class="chip">Bilanciamento, ducking, prova</span><span class="arrow">→</span><span class="chip">Uscite</span></div>

<h3>Ingressi</h3>
<p>Ogni sorgente passa per un blocco DC e per un guadagno di livello proprio, così DAB, Bluetooth e webradio arrivano alla stessa altezza. Un misuratore per canale dice al firmware quanto suona ogni ingresso.</p>
<h3>Selezione</h3>
<p>Il selettore ha le stesse posizioni della v1 (0 radio, 1 Bluetooth, 2 beep) più la 3, l'ESP32. Il cambio di sorgente passa da un mute con rampa: il firmware abbassa, cambia, rialza, e non si sente nessun click.</p>
<h3>Dinamica</h3>
<p>Un controllo automatico del volume, pesato come l'orecchio, livella stazioni e sorgenti diverse. Segue un compressore a quattro bande (tagli a 150 Hz, 1,5 kHz e 6 kHz) che usa in ogni banda la stessa curva del compressore della v1, poi un guadagno di +2 dB come nella v1.</p>
<h3>Equalizzazione</h3>
<p>L'EQ ha dieci bande in doppia precisione. Le prime sei sono quelle della v1, quindi i preset (Neutro, Voce, Bassi, Brillante, Loudness, Notte) funzionano come prima; le altre quattro sono libere. Dopo c'è un secondo EQ a quattro bande, quello del suono adattivo, che resta piatto finché la funzione è spenta.</p>
<h3>Bassi e immagine stereo</h3>
<p>Il Super Bass, cioè il bass enhancer, si accende e si spegne dall'app. Seguono lo spread stereo e il Dynamic Bass Boost, ora separato per i due canali.</p>
<h3>Uscite</h3>
<p>Il Bluetooth verso cuffie e casse ha loudness, volume con rampa, mute e limiter. L'uscita verso l'ESP32 e quella ottica TOSLINK sono a livello fisso, per un amplificatore esterno o per lo streaming, con il loro limiter. Ogni uscita ha un misuratore.</p>

<h2>Funzioni in più</h2>
<div class="table-wrap"><table>
  <tr><th>Funzione</th><th>Cosa fa</th><th>Dove</th></tr>
  <tr><td>Ducking</td><td>Il beep o un avviso abbassano la musica invece di sostituirla.</td><td>DSP</td></tr>
  <tr><td>Sveglia e sleep in dissolvenza</td><td>Il volume sale o scende piano.</td><td>firmware</td></tr>
  <tr><td>Modalità notte</td><td>Auto volume più stretto, bassi più contenuti, con un tasto.</td><td>firmware</td></tr>
  <tr><td>Bilanciamento e mono</td><td>Matrice 2x2 regolabile.</td><td>DSP</td></tr>
  <tr><td>Larghezza stereo</td><td>Regolabile dall'app.</td><td>DSP</td></tr>
  <tr><td>VU meter</td><td>Livelli di ingressi e uscite nell'app.</td><td>DSP e app</td></tr>
  <tr><td>Prova casse</td><td>Tono a 1 kHz e rumore rosa.</td><td>DSP</td></tr>
  <tr><td>Ritardo TOSLINK</td><td>Fino a 150 ms, per allinearsi a TV o soundbar.</td><td>DSP</td></tr>
</table></div>

<h2>Il suono adattivo</h2>
<p>È una funzione da attivare nell'app. Il DSP misura cinque bande (60, 200, 800, 3000 e 10000 Hz) sulla sorgente scelta; l'ESP32 le legge dieci volte al secondo e capisce se sta suonando parlato o musica, dall'andamento dei medi e da quanta energia c'è agli estremi.</p>
<ul>
  <li>Sul parlato toglie un po' di bassi e di rimbombo e aggiunge presenza, per capire meglio le parole.</li>
  <li>Sulla musica avvicina lo spettro a un equilibrio morbido, compensando bassi deboli o alti spenti.</li>
  <li>Ogni correzione resta entro 6 dB e si muove al massimo di 1,5 dB al secondo, così non si sentono salti.</li>
  <li>Spento, l'EQ adattivo torna piatto con la stessa lentezza. I preset scelti non vengono toccati.</li>
</ul>

<h2>Tutto aperto</h2>
<p>Progetto SigmaStudio+, script che lo ricostruisce, file esportati e codice di esempio del suono adattivo sono nella cartella <a href="{DSP_V2}">Hardware-v2/dsp</a> su GitHub. Del firmware parlo nella pagina <a href="firmware.html">Il firmware della v2</a>.</p>
"""


BODY["en", "v2-dsp"] = lambda: f"""
<section>
  <p class="tag">DigiRadio v2</p>
  <h1>The v2 DSP chain</h1>
  <p class="lead">The ADAU1452 audio program follows the ADAU1701 one from v1 and adds what the larger DSP allows: four-band compression, a ten-band double-precision EQ, loudness, three separate outputs and a sound that adapts to what is playing.</p>
</section>

<div class="note"><strong>Where it stands.</strong> The SigmaStudio+ project compiles with no errors and uses 27% of program memory, but it hasn't run on a board yet. Everything on this page still has to be tried and listened to on the prototype.</div>

<figure style="margin:16px 0"><a href="../img/v2-dsp-catena.png"><img src="../img/v2-dsp-catena.png" width="2600" height="1600" alt="Block diagram of the v2 DSP chain: inputs with trims and meters, click-free selector, auto volume, 4-band compressor, 10-band EQ, adaptive EQ, Super Bass, spread, bass boost, extra features, Bluetooth output with loudness and volume, line outputs to the ESP32 and TOSLINK"></a></figure>
<p class="muted">Tap the diagram to see it at full size. The diagram labels are in Italian; green names are the cells the firmware writes.</p>

<h2>The signal path</h2>
<div class="flow"><span class="chip">Radio · Bluetooth · ESP32 · beep</span><span class="arrow">→</span><span class="chip">Click-free selector</span><span class="arrow">→</span><span class="chip">Auto volume</span><span class="arrow">→</span><span class="chip">4-band compressor</span><span class="arrow">→</span><span class="chip">10-band EQ</span><span class="arrow">→</span><span class="chip">Adaptive EQ</span><span class="arrow">→</span><span class="chip">Super Bass, spread, bass boost</span><span class="arrow">→</span><span class="chip">Balance, ducking, test</span><span class="arrow">→</span><span class="chip">Outputs</span></div>

<h3>Inputs</h3>
<p>Each source goes through a DC block and its own level trim, so DAB, Bluetooth and web radio arrive at the same loudness. One meter per channel tells the firmware how loud each input is.</p>
<h3>Selection</h3>
<p>The selector keeps the v1 positions (0 radio, 1 Bluetooth, 2 beep) and adds 3, the ESP32. Switching source goes through a ramped mute: the firmware fades down, switches and fades up, so there is no click.</p>
<h3>Dynamics</h3>
<p>An automatic volume control, weighted like the ear, evens out different stations and sources. Then comes a four-band compressor (crossovers at 150 Hz, 1.5 kHz and 6 kHz) that uses the v1 compressor curve in every band, followed by the same +2 dB gain as v1.</p>
<h3>Equalisation</h3>
<p>The EQ has ten double-precision bands. The first six are the v1 ones, so the presets (Neutral, Voice, Bass, Bright, Loudness, Night) work as before; the other four are free. After it sits a second four-band EQ for the adaptive sound, which stays flat while the feature is off.</p>
<h3>Bass and stereo image</h3>
<p>Super Bass, the bass enhancer, can be switched on and off from the app. Then come the stereo spread and the Dynamic Bass Boost, now separate for the two channels.</p>
<h3>Outputs</h3>
<p>Bluetooth to headphones and speakers has loudness, ramped volume, mute and a limiter. The output to the ESP32 and the TOSLINK optical output are at a fixed level, for an external amplifier or for streaming, with their own limiter. Every output has a meter.</p>

<h2>Extra features</h2>
<div class="table-wrap"><table>
  <tr><th>Feature</th><th>What it does</th><th>Where</th></tr>
  <tr><td>Ducking</td><td>A beep or a notice lowers the music instead of replacing it.</td><td>DSP</td></tr>
  <tr><td>Fading alarm and sleep</td><td>The volume rises or falls slowly.</td><td>firmware</td></tr>
  <tr><td>Night mode</td><td>Tighter auto volume and gentler bass, with one button.</td><td>firmware</td></tr>
  <tr><td>Balance and mono</td><td>An adjustable 2x2 matrix.</td><td>DSP</td></tr>
  <tr><td>Stereo width</td><td>Adjustable from the app.</td><td>DSP</td></tr>
  <tr><td>VU meters</td><td>Input and output levels in the app.</td><td>DSP and app</td></tr>
  <tr><td>Speaker test</td><td>A 1 kHz tone and pink noise.</td><td>DSP</td></tr>
  <tr><td>TOSLINK delay</td><td>Up to 150 ms, to line up with a TV or soundbar.</td><td>DSP</td></tr>
</table></div>

<h2>Adaptive sound</h2>
<p>A feature you switch on in the app. The DSP measures five bands (60, 200, 800, 3000 and 10000 Hz) of the selected source; the ESP32 reads them ten times a second and works out whether it is speech or music, from how the mids move and how much energy sits at the extremes.</p>
<ul>
  <li>On speech it takes away some bass and boom and adds presence, so words are clearer.</li>
  <li>On music it nudges the spectrum towards a gentle balance, making up for weak bass or dull highs.</li>
  <li>Each correction stays within 6 dB and moves at most 1.5 dB per second, so there are no audible jumps.</li>
  <li>When it is off, the adaptive EQ returns to flat just as slowly. The chosen preset is never touched.</li>
</ul>

<h2>All open</h2>
<p>The SigmaStudio+ project, the script that rebuilds it, the exported files and the adaptive sound example code are in the <a href="{DSP_V2}">Hardware-v2/dsp</a> folder on GitHub. The firmware is covered on the <a href="firmware.html">v2 firmware</a> page.</p>
"""


def gallery(prefix, caps):
    files = ["esp32-usb-power", "si4684-tuner", "bt1035-bluetooth", "adau1701-dsp"]
    items = "".join(
        f'<figure><a href="{prefix}img/{f}.jpg"><img src="{prefix}img/{f}.jpg" loading="lazy" alt="{c}"></a><figcaption>{c}</figcaption></figure>'
        for f, c in zip(files, caps))
    return f'<div class="gallery">{items}</div>'


BODY["it", "v1"] = lambda: f"""
<section class="hero">
  <div>
    <p class="tag">Prima versione</p>
    <h1>DigiRadio v1</h1>
    <p class="lead">Una scheda a 6 strati da 50 × 90 mm con quattro chip principali, alimentata da USB-C. Funziona e la uso tutti i giorni.</p>
    <div class="buttons">
      <a class="btn primary" href="{PCBWAY}">Ordinala su PCBWay</a>
      <a class="btn" href="{HW_V1}">File su GitHub</a>
      <a class="btn" href="v1-firmware.html">Il firmware della v1</a>
    </div>
  </div>
  <img src="img/scheda.jpg" width="1600" height="1200" alt="La scheda DigiRadio v1 montata: ESP32-S3, sintonizzatore Si4684, DSP ADAU1701 e modulo Bluetooth Feasycom">
</section>

{flow()}

<div class="cards">
  <div class="card"><h3>Si4684</h3><p class="muted">Silicon Labs</p><p>Sintonizzatore DAB+/DAB/FM, antenna esterna su connettore SMA, alimentazione dedicata a 1,8 V a basso rumore.</p></div>
  <div class="card"><h3>ADAU1701</h3><p class="muted">Analog Devices SigmaDSP</p><p>EQ, mixer delle sorgenti, bassi e stereo. È il master del clock I²S (quarzo 12,288 MHz) e tutto l'audio passa da lui.</p></div>
  <div class="card"><h3>FSC-BT1035</h3><p class="muted">Feasycom, Qualcomm QCC3056</p><p>Bluetooth 5.2 in uscita con aptX, aptX HD e aptX Adaptive.</p></div>
  <div class="card"><h3>ESP32-S3</h3><p class="muted">Espressif</p><p>Controller con Wi-Fi e BLE: avvia gli altri chip, porta le webradio nel DSP, espone l'API REST e gestisce gli aggiornamenti.</p></div>
</div>

<h2>Schema a blocchi</h2>
<pre>FM/DAB antenna → [ Si4684 ] --I²S--> [ ADAU1701 DSP ] --I²S--> [ FSC-BT1035 ] → aptX
                      ↑                     ↑                        ↑
                      └──── SPI ──── [ ESP32-S3 host ] ──── UART ────┘
                                            │  I²C
                                     Wi-Fi · NVS · HTTP API</pre>

<h2>La scheda</h2>
<ul>
  <li>6 strati a impedenza controllata, due piani di massa continui sotto RF, quarzi e USB.</li>
  <li>Tre zone d'antenna: le due a 2,4 GHz (ESP32 e BT1035) su angoli opposti, FM/DAB su SMA, con keep-out su tutti gli strati.</li>
  <li>USB-C, 3,3 V da un buck più un LDO a basso rumore a 1,8 V per il sintonizzatore.</li>
  <li>Il programma del DSP è fatto in SigmaStudio e si aggiorna via Wi-Fi senza riprogrammare l'ESP32.</li>
</ul>

<h2>Lo schema elettrico</h2>
<p class="muted">Tocca un'immagine per vederla a piena risoluzione. Il PDF e i file KiCad sono su <a href="{GITHUB}">GitHub</a>.</p>
{gallery("", ["ESP32-S3, USB-C e alimentazione", "Sintonizzatore Si4684", "Bluetooth FSC-BT1035", "DSP ADAU1701"])}

<h2>Produzione</h2>
<p>La scheda è stata prodotta e montata da <a href="https://www.pcbway.com/">PCBWay</a>, che ha sponsorizzato parte del costo. Con un sintonizzatore QFN, un DSP LQFP, due moduli a 2,4 GHz e un connettore USB-C su 6 strati, il montaggio a mano non era realistico. L'unico componente che non avevano è il modulo FSC-BT1035, che ho saldato io.</p>
<p>Puoi ordinarla dalla <a href="{PCBWAY}">pagina del progetto su PCBWay</a>. Trasparenza: PCBWay mi riconosce una piccola percentuale di quegli ordini come credito.</p>

<h2>La versione attuale</h2>
<p>La scheda è stata superata dalla <a href="hardware.html">v2</a>: DSP ADAU1452 al posto dell'ADAU1701, caricabatterie BQ25896 per funzionare a batteria, modulo Bluetooth FSC-BT1058 e uscita ottica S/PDIF.</p>
"""

BODY["en", "v1"] = lambda: f"""
<section class="hero">
  <div>
    <p class="tag">First version</p>
    <h1>DigiRadio v1</h1>
    <p class="lead">A 6-layer, 50 × 90 mm board with four main chips, powered over USB-C. It works and I use it every day.</p>
    <div class="buttons">
      <a class="btn primary" href="{PCBWAY}">Order it on PCBWay</a>
      <a class="btn" href="{HW_V1}">Files on GitHub</a>
      <a class="btn" href="v1-firmware.html">The v1 firmware</a>
    </div>
  </div>
  <img src="../img/scheda.jpg" width="1600" height="1200" alt="The assembled DigiRadio v1 board: ESP32-S3, Si4684 tuner, ADAU1701 DSP and Feasycom Bluetooth module">
</section>

{flow()}

<div class="cards">
  <div class="card"><h3>Si4684</h3><p class="muted">Silicon Labs</p><p>DAB+/DAB/FM tuner, external antenna on an SMA connector, its own low-noise 1.8 V rail.</p></div>
  <div class="card"><h3>ADAU1701</h3><p class="muted">Analog Devices SigmaDSP</p><p>EQ, source mixing, bass and stereo enhancement. It is the I²S clock master (12.288 MHz crystal) and every audio source goes through it.</p></div>
  <div class="card"><h3>FSC-BT1035</h3><p class="muted">Feasycom, Qualcomm QCC3056</p><p>Bluetooth 5.2 output with aptX, aptX HD and aptX Adaptive.</p></div>
  <div class="card"><h3>ESP32-S3</h3><p class="muted">Espressif</p><p>Host controller with Wi-Fi and BLE: boots the other chips, streams web radio into the DSP, serves the REST API and handles updates.</p></div>
</div>

<h2>Block diagram</h2>
<pre>FM/DAB antenna → [ Si4684 ] --I²S--> [ ADAU1701 DSP ] --I²S--> [ FSC-BT1035 ] → aptX
                      ↑                     ↑                        ↑
                      └──── SPI ──── [ ESP32-S3 host ] ──── UART ────┘
                                            │  I²C
                                     Wi-Fi · NVS · HTTP API</pre>

<h2>The board</h2>
<ul>
  <li>6 layers, impedance-controlled, two solid ground planes under the RF, crystals and USB.</li>
  <li>Three antenna zones: the two 2.4 GHz antennas (ESP32 and BT1035) on opposite corners, FM/DAB on SMA, with keep-outs on every layer.</li>
  <li>USB-C, 3.3 V from a buck plus a low-noise 1.8 V LDO for the tuner.</li>
  <li>The DSP program is designed in SigmaStudio and can be updated over Wi-Fi without reflashing the ESP32.</li>
</ul>

<h2>Schematic</h2>
<p class="muted">Tap an image for full resolution. The PDF and KiCad files are on <a href="{GITHUB}">GitHub</a>.</p>
{gallery("../", ["ESP32-S3, USB-C and power", "Si4684 tuner", "FSC-BT1035 Bluetooth", "ADAU1701 DSP"])}

<h2>Fabrication</h2>
<p>The board was fabricated and assembled by <a href="https://www.pcbway.com/">PCBWay</a>, who sponsored part of the cost. With a QFN tuner, an LQFP DSP, two 2.4 GHz modules and a USB-C connector on 6 layers, hand assembly wasn't realistic. The only part they don't stock is the FSC-BT1035, which I soldered by hand.</p>
<p>You can order it from the <a href="{PCBWAY}">project page on PCBWay</a>. Disclosure: PCBWay gives me a small percentage of those orders as store credit.</p>

<h2>The current version</h2>
<p>This board has been superseded by <a href="hardware.html">v2</a>: an ADAU1452 DSP instead of the ADAU1701, a BQ25896 charger for battery operation, an FSC-BT1058 Bluetooth module and an optical S/PDIF output.</p>
"""

BODY["it", "app"] = lambda: f"""
<div class="split">
  <img class="phone" src="img/app-listen.jpg" width="600" height="1304" alt="La schermata Ascolta dell'app igiRadio">
  <div>
    <h1>igiRadio</h1>
    <p class="lead">L'app per iPhone e iPad che trova DigiRadio sulla rete di casa e la controlla tutta.</p>
    <div class="card" style="display:flex;gap:16px;align-items:center;margin:20px 0">
      <img src="img/app-icon.png" width="64" height="64" alt="" style="border-radius:14px">
      <div><strong>Beta su TestFlight</strong><br><span class="muted">Per provarla chiedi un invito aprendo una <a href="{ISSUES}">issue su GitHub</a>.</span></div>
    </div>

    <h2>Cosa fa</h2>
    <ul>
      <li><strong>Ascolta</strong>: accensione e standby, volume, sorgente FM, DAB o webradio, vu-meter e uscita Bluetooth.</li>
      <li><strong>Radio</strong>: sintonia, scansione FM e DAB, preset salvati sulla radio, RDS e testi DAB con copertine.</li>
      <li><strong>Suono</strong>: equalizzatore, preset audio, bassi e stereo, parametri del DSP.</li>
      <li><strong>Sveglie</strong> e timer di spegnimento.</li>
      <li><strong>Condividi</strong>: da Safari o da un'altra app mandi un link di webradio direttamente alla radio.</li>
      <li><strong>Siri e Comandi rapidi</strong>: accendi, metti in standby, sintonizza un preset, cambia volume, avvia la webradio, chiedi cosa sta suonando.</li>
      <li><strong>Configurazione</strong>: la prima volta l'app trova la radio via Bluetooth e le passa la rete Wi-Fi.</li>
      <li><strong>Aggiornamenti</strong>: controlla le nuove versioni del firmware e le installa via Wi-Fi.</li>
    </ul>

    <h2>Requisiti</h2>
    <p>iPhone o iPad e una DigiRadio sulla stessa rete Wi-Fi. L'app è in italiano e in inglese.</p>
    <p class="muted">Una versione per Android è prevista più avanti.</p>
  </div>
</div>
"""

BODY["en", "app"] = lambda: f"""
<div class="split">
  <img class="phone" src="../img/app-listen.jpg" width="600" height="1304" alt="The Listen screen of the igiRadio app">
  <div>
    <h1>igiRadio</h1>
    <p class="lead">The iPhone and iPad app that finds DigiRadio on your home network and controls all of it.</p>
    <div class="card" style="display:flex;gap:16px;align-items:center;margin:20px 0">
      <img src="../img/app-icon.png" width="64" height="64" alt="" style="border-radius:14px">
      <div><strong>Beta on TestFlight</strong><br><span class="muted">To try it, ask for an invite by opening a <a href="{ISSUES}">GitHub issue</a>.</span></div>
    </div>

    <h2>What it does</h2>
    <ul>
      <li><strong>Listen</strong>: power and standby, volume, FM, DAB or web radio source, VU meter and Bluetooth output.</li>
      <li><strong>Radio</strong>: tuning, FM and DAB scan, presets stored on the radio, RDS and DAB text with artwork.</li>
      <li><strong>Sound</strong>: equaliser, audio presets, bass and stereo, DSP parameters.</li>
      <li><strong>Alarms</strong> and sleep timer.</li>
      <li><strong>Share</strong>: send a web radio link from Safari or another app straight to the radio.</li>
      <li><strong>Siri and Shortcuts</strong>: turn on, standby, tune a preset, change volume, start web radio, ask what's playing.</li>
      <li><strong>Setup</strong>: the first time, the app finds the radio over Bluetooth and gives it your Wi-Fi network.</li>
      <li><strong>Updates</strong>: checks for new firmware and installs it over Wi-Fi.</li>
    </ul>

    <h2>Requirements</h2>
    <p>An iPhone or iPad and a DigiRadio on the same Wi-Fi network. The app is in English and Italian.</p>
    <p class="muted">An Android version is planned.</p>
  </div>
</div>
"""

BODY["it", "v1-firmware"] = lambda: f"""
<p class="tag">DigiRadio v1</p>
<h1>Il firmware della v1</h1>
<p class="lead">Il firmware gira sull'ESP32-S3 ed è scritto con ESP-IDF in C++23. Versione attuale: <strong>{FW_VERSION}</strong>.</p>

<h2>Come si aggiorna</h2>
<ol>
  <li>Apri igiRadio e vai in <em>Impostazioni</em> → <em>Firmware</em> → <em>Cerca aggiornamenti</em>.</li>
  <li>L'app scarica la nuova versione dalle <a href="{RELEASES}">release su GitHub</a> e la manda alla radio via Wi-Fi.</li>
  <li>La radio si riavvia con il nuovo firmware. Se entro 60 secondi qualcosa non va, torna da sola alla versione precedente.</li>
</ol>
<div class="note">Non serve un cavo né un computer, e le impostazioni e i preset restano sulla radio.</div>

<h2>Cosa c'è dentro</h2>
<div class="cards">
  <div class="card"><h3>Radio</h3><ul><li>FM con RDS e frequenze alternative</li><li>DAB+ con testi, DL+, slideshow</li><li>Scansione della banda</li></ul></div>
  <div class="card"><h3>Rete</h3><ul><li>Webradio, anche https</li><li>Audio dal telefono via Wi-Fi</li><li>API REST e scoperta mDNS</li></ul></div>
  <div class="card"><h3>Audio</h3><ul><li>EQ e preset audio salvati sulla radio</li><li>Cambio sorgente senza click</li><li>Bluetooth aptX Adaptive</li></ul></div>
  <div class="card"><h3>Sistema</h3><ul><li>Sveglie, sleep timer, orologio NTP</li><li>OTA a doppia partizione con rollback</li><li>Dati salvati cifrati</li></ul></div>
</div>

<h2>Storia delle versioni</h2>
<div class="table-wrap"><table>
  <tr><th>Versione</th><th>Novità</th></tr>
  <tr><td>0.13</td><td>DSP v2, preset audio salvati sulla radio, cambio sorgente senza click</td></tr>
  <tr><td>0.12</td><td>DAB DL+, scansione della banda, slideshow MOT, correzioni a memoria e stream</td></tr>
  <tr><td>0.11</td><td>Sveglie, sleep timer, orologio NTP, release automatiche</td></tr>
  <tr><td>0.10</td><td>Webradio, audio dal telefono, OTA con conferma e rollback</td></tr>
  <tr><td>0.9</td><td>FM con frequenze alternative, DAB, accensione e standby dall'app</td></tr>
</table></div>
<p>Il codice e tutte le release sono su <a href="{GITHUB}">GitHub</a>.</p>
"""

BODY["en", "v1-firmware"] = lambda: f"""
<p class="tag">DigiRadio v1</p>
<h1>The v1 firmware</h1>
<p class="lead">The firmware runs on the ESP32-S3 and is written with ESP-IDF in C++23. Current version: <strong>{FW_VERSION}</strong>.</p>

<h2>How to update</h2>
<ol>
  <li>Open igiRadio and go to <em>Settings</em> → <em>Firmware</em> → <em>Check for updates</em>.</li>
  <li>The app downloads the new version from the <a href="{RELEASES}">GitHub releases</a> and sends it to the radio over Wi-Fi.</li>
  <li>The radio restarts with the new firmware. If something goes wrong within 60 seconds, it rolls back to the previous version on its own.</li>
</ol>
<div class="note">No cable or computer needed, and your settings and presets stay on the radio.</div>

<h2>What's inside</h2>
<div class="cards">
  <div class="card"><h3>Radio</h3><ul><li>FM with RDS and alternate frequencies</li><li>DAB+ with text, DL+, slideshow</li><li>Band scan</li></ul></div>
  <div class="card"><h3>Network</h3><ul><li>Web radio, https too</li><li>Phone audio over Wi-Fi</li><li>REST API and mDNS discovery</li></ul></div>
  <div class="card"><h3>Audio</h3><ul><li>EQ and audio presets stored on the radio</li><li>Click-free source switching</li><li>aptX Adaptive Bluetooth</li></ul></div>
  <div class="card"><h3>System</h3><ul><li>Alarms, sleep timer, NTP clock</li><li>Dual-partition OTA with rollback</li><li>Encrypted storage</li></ul></div>
</div>

<h2>Version history</h2>
<div class="table-wrap"><table>
  <tr><th>Version</th><th>Highlights</th></tr>
  <tr><td>0.13</td><td>DSP v2, audio presets stored on the radio, click-free source switching</td></tr>
  <tr><td>0.12</td><td>DAB DL+, band scan, MOT slideshow, memory and stream fixes</td></tr>
  <tr><td>0.11</td><td>Alarms, sleep timer, NTP clock, automatic releases</td></tr>
  <tr><td>0.10</td><td>Web radio, phone audio, OTA with confirm and rollback</td></tr>
  <tr><td>0.9</td><td>FM alternate frequencies, DAB, power and standby from the app</td></tr>
</table></div>
<p>The code and all releases are on <a href="{GITHUB}">GitHub</a>.</p>
"""

BODY["it", "privacy"] = lambda: f"""
<h1>Privacy</h1>
<p class="lead">Informativa sulla privacy dell'app igiRadio. Ultimo aggiornamento: 29 ottobre 2026.</p>

<h2>In breve</h2>
<p>igiRadio non raccoglie dati personali, non ha account, pubblicità né strumenti di analisi. L'app parla soprattutto con la tua radio, sulla tua rete di casa.</p>

<h2>Cosa usa l'app e perché</h2>
<ul>
  <li><strong>Rete locale</strong>: per trovare la radio (mDNS) e controllarla.</li>
  <li><strong>Bluetooth</strong>: solo durante la prima configurazione, per trovare la radio e passarle la rete Wi-Fi. La password del Wi-Fi va solo alla radio.</li>
  <li><strong>Fotocamera</strong>: solo se scegli di leggere un codice QR di configurazione. Le immagini non vengono salvate né inviate.</li>
  <li><strong>Impostazioni</strong>: l'indirizzo della radio e le preferenze restano sul tuo dispositivo.</li>
</ul>

<h2>Servizi esterni</h2>
<ul>
  <li><strong>GitHub</strong>: quando cerchi aggiornamenti, l'app legge l'ultima release pubblica del firmware da github.com.</li>
  <li><strong>Apple iTunes Search</strong>: per mostrare la copertina, l'app può inviare ad Apple il titolo del brano o il nome della stazione che sta suonando.</li>
  <li><strong>Webradio</strong>: le stazioni che ascolti sono servite dai rispettivi server, che possono registrare le connessioni secondo le loro regole.</li>
</ul>
<p>Nessuno di questi servizi riceve dati che ti identificano dall'app.</p>

<h2>Contatti</h2>
<p>Per domande sulla privacy apri una <a href="{ISSUES}">issue su GitHub</a>.</p>
"""

BODY["en", "privacy"] = lambda: f"""
<h1>Privacy</h1>
<p class="lead">Privacy policy for the igiRadio app. Last updated: October 29, 2026.</p>

<h2>In short</h2>
<p>igiRadio does not collect personal data and has no accounts, ads or analytics. The app mostly talks to your radio, on your home network.</p>

<h2>What the app uses and why</h2>
<ul>
  <li><strong>Local network</strong>: to find the radio (mDNS) and control it.</li>
  <li><strong>Bluetooth</strong>: only during first setup, to find the radio and give it your Wi-Fi network. The Wi-Fi password goes only to the radio.</li>
  <li><strong>Camera</strong>: only if you choose to scan a setup QR code. Images are not saved or sent anywhere.</li>
  <li><strong>Settings</strong>: the radio's address and your preferences stay on your device.</li>
</ul>

<h2>External services</h2>
<ul>
  <li><strong>GitHub</strong>: when you check for updates, the app reads the latest public firmware release from github.com.</li>
  <li><strong>Apple iTunes Search</strong>: to show artwork, the app may send Apple the title of the song or the name of the station that is playing.</li>
  <li><strong>Web radio</strong>: the stations you listen to are served by their own servers, which may log connections under their own policies.</li>
</ul>
<p>None of these services receive data from the app that identifies you.</p>

<h2>Contact</h2>
<p>For privacy questions, open a <a href="{ISSUES}">GitHub issue</a>.</p>
"""

def report_table(lang):
    it = lang == "it"
    h = ("", "Report 4", "Report 6", "Report 7", "Report 12")
    rows = [
        ("Bloccanti" if it else "Blockers", "0", "0", "0", "0"),
        ("Da rivedere" if it else "To review", "17", "22", "21", "10"),
        ("Informativi" if it else "Info", "125", "106", "—", "88"),
        ("Copertura" if it else "Coverage", "49 %", "62 %", "—", "55 %"),
    ]
    head = "".join(f"<th>{c}</th>" for c in h)
    body = "".join("<tr>" + "".join(f"<td>{c}</td>" for c in r) + "</tr>" for r in rows)
    return f'<div class="table-wrap"><table><tr>{head}</tr>{body}</table></div>'


BODY["it", "sviluppo"] = lambda: f"""
<h1>Lo sviluppo di DigiRadio</h1>
<p class="lead">Come è nata la radio, dalla prima scheda al firmware 0.13, e come la seconda versione è stata revisionata con BoardLab prima di andare in produzione.</p>

<h2>Da dove sono partito</h2>
<p>Volevo una radio DAB+ e FM che mandasse l'audio alla mia cassa Bluetooth senza passare dal telefono e senza perdere qualità. Non l'ho trovata, quindi l'ho progettata.</p>
<p>L'idea di base non è mai cambiata: un percorso audio tutto digitale, I²S a 48 kHz e 24 bit, dal sintonizzatore al Bluetooth. In mezzo c'è un DSP che fa equalizzazione, mixer delle sorgenti e preset. A comandare tutto c'è un ESP32-S3, che si parla con un'app per iPhone.</p>
{flow()}

<h2>La scheda v1</h2>
<div class="split">
  <img src="img/scheda.jpg" width="1600" height="1200" loading="lazy" alt="La scheda DigiRadio v1 montata">
  <div>
    <p>La prima scheda è un 6 strati da 50 × 90 mm con quattro chip principali: il sintonizzatore Si4684 di Silicon Labs, il DSP ADAU1701 di Analog Devices, il modulo Bluetooth FSC-BT1035 con aptX Adaptive e l'ESP32-S3.</p>
    <p>Un sintonizzatore QFN, un DSP LQFP, due moduli a 2,4 GHz e un USB-C su 6 strati a impedenza controllata non si montano a mano. La scheda l'ha prodotta e montata PCBWay, che ha sponsorizzato parte del costo. L'unico componente che non avevano era il BT1035, e l'ho saldato io.</p>
  </div>
</div>
<p>Le prime settimane sono state di "messa in voce". Due esempi:</p>
<ul>
  <li><strong>Il formato I²S del Bluetooth.</strong> Il DSP manda frame da 32 bit per canale, e il BT1035 andava configurato per riceverli così. Un'impostazione sbagliata si sente subito come rumore o silenzio.</li>
  <li><strong>Il quarzo del Si4684.</strong> Il quarzo da 19,2 MHz girava qualche ppm sotto. Invece di cambiare componenti, il firmware lo calibra: misura lo scostamento sulle stazioni FM, corregge e salva il valore in EEPROM. Oggi l'errore residuo è di circa 3 ppm.</li>
</ul>

<h2>Il firmware, una versione alla volta</h2>
<p>Il firmware gira sull'ESP32-S3, è scritto con ESP-IDF in C++23 ed è cresciuto per versioni:</p>
<ul>
  <li><strong>0.9:</strong> FM con RDS e frequenze alternative, DAB, accensione e standby dall'app.</li>
  <li><strong>0.10:</strong> webradio, audio del telefono via Wi-Fi, aggiornamenti OTA. Se la nuova versione non conferma entro 60 secondi, la radio torna da sola a quella precedente.</li>
  <li><strong>0.11:</strong> sveglie, timer di spegnimento, orologio NTP. Da qui le release si pubblicano in automatico su GitHub e l'app le installa con "Cerca aggiornamenti".</li>
  <li><strong>0.12:</strong> DAB DL+, scansione della banda, slideshow MOT, correzioni a memoria e stream.</li>
  <li><strong>0.13:</strong> il nuovo programma del DSP, i preset audio salvati sulla radio e il cambio di sorgente senza click.</li>
</ul>
<div class="note">Una storia che racconta bene il lavoro: una mattina la radio si è riavviata esattamente all'ora della sveglia. La causa era un buffer da 4 KB creato sullo stack a ogni comando inviato al sintonizzatore. Dall'app funzionava, perché quel task ha uno stack grande, mentre il task della sveglia ne aveva solo 6 KB. Con un buffer da 64 byte e più stack per la sveglia il problema è sparito, e il giorno dopo la sveglia ha suonato senza riavvii.</div>

<h2>L'app igiRadio</h2>
<p>L'app per iPhone e iPad è il telecomando della radio: stazioni, preset, equalizzatore, sveglie, aggiornamenti. Parla con la radio via Wi-Fi attraverso un'API REST, e la trova da sola con mDNS. I preset audio stanno sulla radio, non sul telefono, quindi restano anche cambiando dispositivo.</p>
<p>Presto l'app sarà sull'App Store per iOS, e la versione per Android si potrà scaricare dal sito. Nel frattempo, chi vuole provarla può aprire una <a href="{ISSUES}">issue su GitHub</a> e riceverà la versione di test.</p>

<h2>Il suono: il DSP</h2>
<p>Il programma dell'ADAU1701 è fatto in SigmaStudio. L'ESP32 lo ricarica a ogni accensione, quindi si aggiorna via Wi-Fi senza riprogrammare niente.</p>
<p>Con la versione 2 del programma ho rivisto la catena: un compressore più leggero che non taglia più le parti piano, più margine prima dei bassi, sei preset di fabbrica (Neutro, Voce, Musica, Bassi, Classica, Notte) e fino a dieci preset personali. Le modifiche a SigmaStudio le abbiamo fatte anche via script, per avere un progetto ripetibile.</p>

<h2>La scheda v2</h2>
<p>La v1 funziona e la uso tutti i giorni, ma ha dei limiti chiari. Lo stream https delle webradio è al limite della memoria, il DSP è pieno e la radio va solo a corrente. La v2 nasce per risolverli:</p>
<ul>
  <li><strong>ADAU1452 al posto dell'ADAU1701.</strong> Molta più potenza di calcolo, più porte I²S, convertitori di frequenza (ASRC) e avvio autonomo da EEPROM.</li>
  <li><strong>ESP32-S31 con PSRAM</strong>, per webradio https stabili.</li>
  <li><strong>Caricabatterie BQ25896</strong>, per farla funzionare a batteria e renderla portatile. La batteria è una Li-ion piatta da 3000 mAh.</li>
  <li><strong>Modulo Bluetooth FSC-BT1058</strong>, sempre con aptX Adaptive.</li>
  <li>Lo stesso stack-up a 6 strati: 50 Ω per la RF, 90 Ω differenziali per l'USB.</li>
</ul>
<p>L'ADAU1452 non è un cambio da un componente all'altro. Ha bisogno di un'alimentazione a 1,2 V che arrivi a quasi 700 mA, quindi ho aggiunto un buck dedicato. Ha un footprint LFCSP-72 con pad termico, un'altra gestione dei clock e un'altra mappa di pin. Ogni pin è stato verificato contro il datasheet.</p>
<p>Per non affidarmi solo alla memoria, ho confrontato la v2 con la scheda di valutazione di Analog Devices per l'ADAU1452. Da lì sono arrivate alcune correzioni: i condensatori del quarzo in NP0, un 1 µF in più sulla 1,2 V, una protezione ESD sull'antenna e il footprint giusto per la EEPROM.</p>

<h2 id="boardlab">BoardLab: la revisione prima dei Gerber</h2>
<p class="lead">Il layout della v2 l'ho fatto revisionare a <a href="https://boardlab.it">BoardLab</a>, un software di analisi dei PCB che sviluppo io.</p>

<h3>Cos'è</h3>
<p>Il DRC di KiCad controlla le regole geometriche: distanze, larghezze, collegamenti. Non sa niente di cosa fanno i chip. Una scheda può passare il DRC con zero errori e non accendersi.</p>
<p>BoardLab parte da lì. Legge lo schema e il PCB, legge i datasheet dei componenti e li confronta con il progetto, come farebbe un collega esperto in una revisione:</p>
<div class="cards">
  <div class="card"><h3>Collegamenti e alimentazioni</h3><p>Controlla che ogni chip sia alimentato, che i pin obbligatori siano collegati e che i domini di alimentazione non si alimentino l'uno con l'altro.</p></div>
  <div class="card"><h3>Regole dei datasheet</h3><p>Condensatori di disaccoppiamento vicino ai pin giusti, anelli di potenza corti, via di massa dove servono. Ogni segnalazione cita la pagina del datasheet.</p></div>
  <div class="card"><h3>Piste e correnti</h3><p>Verifica che le piste di potenza siano abbastanza larghe per la corrente che portano.</p></div>
  <div class="card"><h3>Antenne e disturbi</h3><p>Stima quanto i moduli a 2,4 GHz disturbano le piste vicine, scenario per scenario.</p></div>
  <div class="card"><h3>Piani di massa</h3><p>Segnala interruzioni dei piani sotto le coppie differenziali e sotto i nodi di commutazione.</p></div>
</div>
<p>Ogni punto è classificato come <strong>bloccante</strong>, <strong>da rivedere</strong> o <strong>informativo</strong>, con l'indicazione di quanta parte della scheda è stata coperta dall'analisi.</p>

<h3>Gli errori subdoli che ha evitato</h3>
<p>Gli errori pericolosi non sono quelli che il DRC vede. Sono quelli che passano tutti i controlli di KiCad, lasciano accendere la scheda e si fanno vedere solo dopo: con l'audio spento, o quando il Wi-Fi trasmette. BoardLab ne ha trovati diversi sulla v2, prima di ordinare.</p>
<div class="cards">
  <div class="card"><h3>Chip alimentati dai pin</h3><p>Due pull-up del bus SPI erano sulla 3,3 V digitale, sempre accesa, mentre i chip che servivano stanno sulla 3,3 V audio, che il firmware spegne. Con l'audio spento quei chip sarebbero rimasti mezzi accesi attraverso i diodi di protezione dei loro pin: un problema difficile da capire al banco.</p>{bl_quote("pullup", "it")}</div>
  <div class="card"><h3>Il reset vicino all'antenna</h3><p>La pista di reset del DSP passava vicino all'antenna dell'ESP32. Con il Wi-Fi in trasmissione il DSP avrebbe potuto riavviarsi ogni tanto, senza un motivo apparente. Il tipo di guasto più difficile da capire al banco.</p>{bl_quote("reset", "it")}</div>
  <div class="card"><h3>Un buck al limite</h3><p>L'abilitazione del regolatore a 1,2 V del DSP stava a 1,34 V contro una soglia di 1,2 V. Funziona, ma con soli 0,14 V di margine. Cambiando una resistenza è salita a 1,65 V.</p>{bl_quote("enable", "it")}</div>
  <div class="card"><h3>Il condensatore che manca</h3><p>Sulla 1,2 V del DSP mancava il condensatore da 1 µF che il datasheet chiede a pagina 193. Lo stesso punto è emerso dal confronto con la scheda di valutazione.</p>{bl_quote("dvdd", "it")}</div>
</div>
<p>Nelle prime revisioni ha trovato anche errori grossi nascosti nello schema gerarchico: il modulo Bluetooth BT1058 senza alimentazione, il caricabatterie BQ25896 scollegato dall'USB e dal resto della scheda, l'interrupt del caricabatterie che non arrivava all'ESP32. Sono errori che KiCad non segnala, perché ogni foglio, preso da solo, è corretto.</p>
<p>Il resto sono rifiniture di layout: piste di potenza da 0,127 mm negli anelli degli induttori, condensatori e via di massa da avvicinare ai pin, una zona di rame dimenticata su un segnale I²S.</p>

<h3>Da un report all'altro</h3>
{report_table("it")}
<p>Tra il report 4 e il report 6 i punti "da rivedere" sono saliti, ma non perché la scheda fosse peggiorata. Il report 6 controllava una parte in più e applicava le regole di layout dei datasheet del modulo Bluetooth, del caricabatterie e del regolatore. La copertura è passata dal 49 al 62 %.</p>
<p>Il report 7 ha chiuso tutti i consigli del report 6 e ne ha aggiunto uno nuovo: un condensatore da 1 µF sulla 1,2 V del DSP, come chiede il datasheet a pagina 193. È lo stesso punto che è emerso dal confronto con la scheda di valutazione.</p>
<div class="note">Alla fine la v2 è arrivata a <strong>0 bloccanti, DRC con 0 errori e schema e PCB allineati</strong>: pronta per i Gerber.</div>

<h3>Come lo uso</h3>
<p>BoardLab non decide al posto mio. Ogni segnalazione la verifico sul netlist e sul datasheet, e poi scelgo. Alcune le ho accettate così come sono: 18 via sotto il pad termico del DSP invece di 49 bastano per mezzo watt. Altre erano falsi positivi, per esempio una tabella pin del Si4684 estratta male.</p>
<p>La cosa che conta è che la revisione avviene prima di ordinare, quando correggere costa un clic e non una scheda nuova. Il risultato sulla scheda definitiva è nel <a href="v2-boardlab.html">report commentato</a>.</p>

<h2>Produzione e community</h2>
<p>La PCB v1 è stata prodotta e assemblata da <a href="https://www.pcbway.com/">PCBWay</a> (tranne il modulo BT), che ha sponsorizzato parte del costo, e si può ordinare dalla <a href="{PCBWAY}">pagina del progetto</a>: sempre gentili, cortesi e molto professionali. La v2 la monto io: da PCBWay ordino solo le PCB, i componenti li saldo da solo.</p>
<p>Il progetto è raccontato anche su <a href="{HACKADAY}">Hackaday.io</a>, su <a href="{HACKSTER}">Hackster.io</a> e su r/esp32.</p>

<h2>Tutto aperto</h2>
<p>Schema, PCB, distinta componenti e firmware sono su <a href="{GITHUB}">GitHub</a>: l'hardware con licenza CERN-OHL-S v2, il firmware con Apache 2.0.</p>

<h2>Cosa viene dopo</h2>
<ul>
  <li>Montare e collaudare la v2.</li>
  <li>Ricalibrare il quarzo del Si4684 sulla nuova scheda.</li>
  <li>Portare il firmware sull'ADAU1452 e sulla PSRAM.</li>
  <li>L'app sull'App Store e la versione Android.</li>
</ul>
"""

BODY["en", "sviluppo"] = lambda: f"""
<h1>How DigiRadio was built</h1>
<p class="lead">How the radio came to be, from the first board to firmware 0.13, and how the second version was reviewed with BoardLab before going to fabrication.</p>

<h2>Where it started</h2>
<p>I wanted a DAB+ and FM radio that sent its audio to my Bluetooth speaker without going through a phone and without losing quality. I couldn't find one, so I designed it.</p>
<p>The core idea never changed: a fully digital audio path, I²S at 48 kHz and 24 bits, from the tuner to the Bluetooth link. In the middle there's a DSP for equalisation, source mixing and presets. An ESP32-S3 runs everything and talks to an iPhone app.</p>
{flow()}

<h2>Board v1</h2>
<div class="split">
  <img src="../img/scheda.jpg" width="1600" height="1200" loading="lazy" alt="The assembled DigiRadio v1 board">
  <div>
    <p>The first board is a 6-layer, 50 × 90 mm design with four main chips: the Silicon Labs Si4684 tuner, the Analog Devices ADAU1701 DSP, the FSC-BT1035 Bluetooth module with aptX Adaptive, and the ESP32-S3.</p>
    <p>A QFN tuner, an LQFP DSP, two 2.4 GHz modules and a USB-C connector on 6 impedance-controlled layers can't be assembled by hand. The board was fabricated and assembled by PCBWay, who sponsored part of the cost. The only part they didn't stock was the BT1035, which I soldered myself.</p>
  </div>
</div>
<p>The first weeks were spent bringing it up. Two examples:</p>
<ul>
  <li><strong>The Bluetooth I²S format.</strong> The DSP sends 32-bit frames per channel, and the BT1035 had to be configured to receive them that way. A wrong setting shows up straight away as noise or silence.</li>
  <li><strong>The Si4684 crystal.</strong> The 19.2 MHz crystal ran a few ppm low. Instead of changing parts, the firmware calibrates it: it measures the offset on FM stations, corrects it and stores the value in EEPROM. The residual error is now about 3 ppm.</li>
</ul>

<h2>The firmware, one version at a time</h2>
<p>The firmware runs on the ESP32-S3, is written with ESP-IDF in C++23, and grew version by version:</p>
<ul>
  <li><strong>0.9:</strong> FM with RDS and alternate frequencies, DAB, power and standby from the app.</li>
  <li><strong>0.10:</strong> web radio, phone audio over Wi-Fi, OTA updates. If a new version doesn't confirm itself within 60 seconds, the radio rolls back to the previous one on its own.</li>
  <li><strong>0.11:</strong> alarms, sleep timer, NTP clock. From here on, releases are published automatically on GitHub and the app installs them with "Check for updates".</li>
  <li><strong>0.12:</strong> DAB DL+, band scan, MOT slideshow, memory and stream fixes.</li>
  <li><strong>0.13:</strong> the new DSP program, audio presets stored on the radio and click-free source switching.</li>
</ul>
<div class="note">One story sums up the work well: one morning the radio rebooted exactly when the alarm went off. The cause was a 4 KB buffer created on the stack for every command sent to the tuner. It worked from the app, because that task has a large stack, but the alarm task only had 6 KB. With a 64-byte buffer and more stack for the alarm the problem went away, and the next day the alarm played without a reboot.</div>

<h2>The igiRadio app</h2>
<p>The iPhone and iPad app is the radio's remote: stations, presets, equaliser, alarms, updates. It talks to the radio over Wi-Fi through a REST API and finds it on its own with mDNS. Audio presets live on the radio, not on the phone, so they stay even if you switch devices.</p>
<p>The app will soon be on the App Store for iOS, and the Android version will be available to download from this site. In the meantime, if you'd like to try it, open an <a href="{ISSUES}">issue on GitHub</a> and you'll get the test version.</p>

<h2>The sound: the DSP</h2>
<p>The ADAU1701 program is designed in SigmaStudio. The ESP32 reloads it at every power-up, so it can be updated over Wi-Fi without reflashing anything.</p>
<p>With version 2 of the program I reworked the chain: a lighter compressor that no longer cuts the quiet passages, more headroom before the bass stage, six factory presets (Neutral, Voice, Music, Bass, Classical, Night) and up to ten user presets. Some of the SigmaStudio changes were made by script, so the project is reproducible.</p>

<h2>Board v2</h2>
<p>v1 works and I use it every day, but it has clear limits. https web radio streams are tight on memory, the DSP is full, and the radio only runs on mains power. v2 is designed to fix that:</p>
<ul>
  <li><strong>ADAU1452 instead of the ADAU1701.</strong> Much more processing power, more I²S ports, sample rate converters (ASRC) and self-boot from EEPROM.</li>
  <li><strong>ESP32-S31 with PSRAM</strong>, for stable https web radio.</li>
  <li><strong>BQ25896 charger</strong>, to run on battery and make it portable. The battery is a flat 3000 mAh Li-ion pack.</li>
  <li><strong>FSC-BT1058 Bluetooth module</strong>, still with aptX Adaptive.</li>
  <li>The same 6-layer stack-up: 50 Ω for RF, 90 Ω differential for USB.</li>
</ul>
<p>The ADAU1452 is not a drop-in swap. It needs a 1.2 V rail that can reach almost 700 mA, so I added a dedicated buck converter. It comes in an LFCSP-72 package with a thermal pad, with different clocking and a different pin map. Every pin was checked against the datasheet.</p>
<p>So as not to rely on memory alone, I compared v2 with Analog Devices' evaluation board for the ADAU1452. That brought a few fixes: NP0 crystal capacitors, an extra 1 µF on the 1.2 V rail, ESD protection on the antenna and the right footprint for the EEPROM.</p>

<h2 id="boardlab">BoardLab: the review before the Gerbers</h2>
<p class="lead">I had the v2 layout reviewed by <a href="https://boardlab.it">BoardLab</a>, a PCB analysis tool I develop myself.</p>

<h3>What it is</h3>
<p>KiCad's DRC checks geometric rules: clearances, widths, connections. It knows nothing about what the chips do. A board can pass DRC with zero errors and still not power up.</p>
<p>BoardLab starts where DRC stops. It reads the schematic and the PCB, reads the component datasheets and checks the design against them, the way an experienced colleague would in a design review:</p>
<div class="cards">
  <div class="card"><h3>Connections and power</h3><p>Checks that every chip is powered, that mandatory pins are connected and that power domains don't back-feed each other.</p></div>
  <div class="card"><h3>Datasheet rules</h3><p>Decoupling capacitors next to the right pins, short power loops, ground vias where they're needed. Every finding cites the datasheet page.</p></div>
  <div class="card"><h3>Traces and currents</h3><p>Checks that power traces are wide enough for the current they carry.</p></div>
  <div class="card"><h3>Antennas and noise</h3><p>Estimates how much the 2.4 GHz modules couple into nearby traces, scenario by scenario.</p></div>
  <div class="card"><h3>Ground planes</h3><p>Flags plane splits under differential pairs and under switching nodes.</p></div>
</div>
<p>Each finding is classified as <strong>blocker</strong>, <strong>to review</strong> or <strong>info</strong>, together with how much of the board the analysis covered.</p>

<h3>The subtle errors it caught</h3>
<p>The dangerous errors are not the ones DRC sees. They are the ones that pass every KiCad check, let the board power up, and only show themselves later: with the audio off, or when the Wi-Fi transmits. BoardLab found several of them on v2, before ordering.</p>
<div class="cards">
  <div class="card"><h3>Chips powered through their pins</h3><p>Two SPI pull-ups were on the always-on digital 3.3 V, while the chips they served are on the audio 3.3 V, which the firmware switches off. With audio off, those chips would have stayed half-powered through their pins' protection diodes: a problem that is hard to track down on the bench.</p>{bl_quote("pullup", "en")}</div>
  <div class="card"><h3>The reset next to the antenna</h3><p>The DSP reset trace ran close to the ESP32 antenna. With the Wi-Fi transmitting, the DSP could have reset now and then for no visible reason. The kind of fault that is hardest to track down on the bench.</p>{bl_quote("reset", "en")}</div>
  <div class="card"><h3>A buck on the edge</h3><p>The enable pin of the DSP's 1.2 V regulator sat at 1.34 V against a 1.2 V threshold. It works, but with only 0.14 V of margin. One resistor change raised it to 1.65 V.</p>{bl_quote("enable", "en")}</div>
  <div class="card"><h3>The missing capacitor</h3><p>The DSP's 1.2 V rail was missing the 1 µF capacitor the datasheet asks for on page 193. The same point came out of the evaluation board comparison.</p>{bl_quote("dvdd", "en")}</div>
</div>
<p>In the first reviews it also caught big errors hidden in the hierarchical schematic: the BT1058 Bluetooth module with no power, the BQ25896 charger disconnected from USB and from the rest of the board, and the charger interrupt not reaching the ESP32. KiCad doesn't flag these, because each sheet on its own is correct.</p>
<p>The rest were layout refinements: 0.127 mm power traces in the inductor loops, capacitors and ground vias to move closer to the pins, a forgotten copper zone on an I²S signal.</p>

<h3>From one report to the next</h3>
{report_table("en")}
<p>Between report 4 and report 6 the "to review" count went up, but not because the board got worse. Report 6 checked one more part and applied the layout rules from the Bluetooth module, charger and regulator datasheets. Coverage went from 49 to 62 %.</p>
<p>Report 7 closed every recommendation from report 6 and added a new one: a 1 µF capacitor on the DSP's 1.2 V rail, as the datasheet asks on page 193. It's the same point that came out of the evaluation board comparison.</p>
<div class="note">In the end v2 reached <strong>0 blockers, 0 DRC errors and a schematic and PCB in sync</strong>: ready for Gerbers.</div>

<h3>How I use it</h3>
<p>BoardLab doesn't decide for me. I check every finding against the netlist and the datasheet, then I choose. Some I accepted as they are: 18 vias under the DSP's thermal pad instead of 49 are enough for half a watt. Others were false positives, for example a badly extracted Si4684 pin table.</p>
<p>What matters is that the review happens before ordering, when a fix costs a click and not a new board. The result on the final board is in the <a href="v2-boardlab.html">commented report</a>.</p>

<h2>Fabrication and community</h2>
<p>The v1 PCB was fabricated and assembled by <a href="https://www.pcbway.com/">PCBWay</a> (except the Bluetooth module), who sponsored part of the cost, and you can order it from the <a href="{PCBWAY}">project page</a>: always kind, courteous and very professional. I'm assembling v2 myself: I order only the bare PCBs from PCBWay and solder the components on my own.</p>
<p>The project is also documented on <a href="{HACKADAY}">Hackaday.io</a>, on <a href="{HACKSTER}">Hackster.io</a> and on r/esp32.</p>

<h2>Fully open</h2>
<p>Schematic, PCB, bill of materials and firmware are on <a href="{GITHUB}">GitHub</a>: hardware under CERN-OHL-S v2, firmware under Apache 2.0.</p>

<h2>What's next</h2>
<ul>
  <li>Assemble and test v2.</li>
  <li>Recalibrate the Si4684 crystal on the new board.</li>
  <li>Port the firmware to the ADAU1452 and PSRAM.</li>
  <li>The app on the App Store, and the Android version.</li>
</ul>
"""

BODY["it", "v2-boardlab"] = lambda: f"""
<p class="tag">v2 · Revisione del PCB</p>
<h1>Il report BoardLab della v2</h1>
<p class="lead">Prima di ordinare i PCB della v2 ho fatto analizzare la scheda definitiva da <a href="https://boardlab.it">BoardLab</a>, il software di analisi che sviluppo io. Qui c'è il risultato, punto per punto, con il mio commento.</p>

<h2>Cos'è BoardLab</h2>
<p>BoardLab risponde a una domanda sola: <strong>questa scheda si può ordinare?</strong> Il DRC controlla la geometria, ma non sa cosa fanno i chip. BoardLab incrocia il netlist, il layout e i datasheet di ogni integrato, e per ogni problema mostra le prove: il dato misurato sulla scheda, la regola del datasheet con la sua pagina e l'azione da fare.</p>
<div class="cards">
  <div class="card"><h3>Datasheet letti davvero</h3><p>Limiti, pin e condizioni tipiche vengono estratti dai PDF, e ogni regola cita la pagina da cui viene.</p></div>
  <div class="card"><h3>Schema e layout insieme</h3><p>Correnti sulle alimentazioni, ESD, impedenze, ritorni di massa e geometria del rame finiscono in un unico report.</p></div>
  <div class="card"><h3>Mappe della scheda</h3><p>Mappa funzionale, radiografia con ogni parte colorata secondo il suo risultato peggiore, temperatura e rischio EMI.</p></div>
  <div class="card"><h3>Copertura dichiarata</h3><p>Dice cosa ha controllato e cosa no. Un controllo senza dati non conta mai come superato.</p></div>
</div>
<p>Funziona con i file di KiCad e c'è anche un plugin per lavorare direttamente dall'editor. La prima scheda fino a 30 integrati si analizza gratis: <a href="https://boardlab.it">boardlab.it</a>. La storia delle revisioni della v2, con gli errori che ha trovato sugli schemi iniziali, è nella pagina <a href="sviluppo.html#boardlab">Sviluppo</a>.</p>

<h2>Gli errori subdoli che ha evitato</h2>
<p>Gli errori più pericolosi non sono quelli che il DRC vede. Sono quelli che passano tutti i controlli di KiCad, lasciano accendere la scheda e si fanno vedere solo dopo. Eccone tre che BoardLab ha trovato sulla v2 prima dell'ordine: su ognuno ho controllato che la correzione sia nel PCB definitivo. Le citazioni sono il testo dei report, nella lingua in cui BoardLab li ha scritti, con il numero del report e il codice della segnalazione.</p>
<div class="cards">
  <div class="card"><h3>Chip alimentati dai pin</h3><p>I pull-up R17 e R19 dei chip select SPI erano sulla 3,3 V digitale, sempre accesa, mentre DSP e sintonizzatore stanno sulla 3,3 V audio, che il firmware spegne. Con l'audio spento il DSP avrebbe visto 3,3 V su un ingresso che ne ammette 0,3 (datasheet ADAU1452, p. 21), con i diodi di protezione in conduzione. <strong>Ora i pull-up sono sulla 3,3 V audio.</strong></p>{bl_quote("pullup", "it")}</div>
  <div class="card"><h3>Il reset vicino all'antenna</h3><p>La pista di reset del DSP passava vicino all'antenna dell'ESP32, che trasmette a 2,4 GHz. Un disturbo lì può riavviare il DSP di rado e senza motivo apparente, proprio il tipo di guasto più difficile da capire al banco. È una stima prudente, ma correggere costava un componente. <strong>Ora il reset ha un filtro con C39 da 1 nF.</strong></p>{bl_quote("reset", "it")}</div>
  <div class="card"><h3>Un regolatore al limite</h3><p>L'abilitazione del regolatore a 1,2 V del DSP stava a 1,34 V contro una soglia massima di 1,2 V. Funziona, ma con soli 0,14 V di margine su un segnale da cui dipende l'accensione del DSP. <strong>Con R28 da 68 a 100 kΩ è salita a 1,65 V, e il margine a 0,45 V.</strong></p>{bl_quote("enable", "it")}</div>
</div>
<p>Altri casi dello stesso genere:</p>
<ul>
  <li><strong>La memoria che non calzava.</strong> Il codice generico della flash U7 corrisponde a un contenitore da 150 mil, mentre l'impronta è da 208 mil: 1,40 mm di differenza. Ora la distinta indica W25Q16JWSSIQ, cioè il contenitore giusto.{bl_quote("flash", "it")}</li>
  <li><strong>Il carico del quarzo.</strong> BoardLab ha calcolato le capacità parassite dal rame della scheda: con 15 pF il carico era 11,7 pF, con 12 pF è 10,2 pF sui 10 pF del quarzo. Il livello di pilotaggio calcolato resta da misurare sul prototipo.{bl_quote("crystal", "it")}</li>
  <li><strong>Due condensatori da datasheet.</strong> Il caricabatterie chiede 1 µF su VBUS (p. 5) e c'erano 100 nF: ora C10 è da 1 µF. Sulla 1,2 V del DSP mancava il condensatore da 1 µF che il datasheet chiede a pagina 193.{bl_quote("vbus", "it")}{bl_quote("dvdd", "it")}</li>
  <li><strong>Un LED che non si sarebbe acceso.</strong> Un LED blu da circa 3,3 V su una linea a 3,3 V. Ora è un LED verde con 220 Ω.{bl_quote("led", "it")}</li>
  <li><strong>La corrente di carica.</strong> Di fabbrica il BQ25896 carica a 2,048 A, appena sopra i 2 A del connettore della batteria. L'hardware non cambia: è un limite che il firmware deve impostare prima del collaudo con la batteria, e l'ho segnato tra le cose da fare.{bl_quote("charge", "it")}</li>
</ul>
<p>Sono errori che DRC e ERC non possono vedere, perché il rame è in regola. Li vede solo chi confronta il progetto con quello che dicono i datasheet.</p>

<h2>Il verdetto</h2>
<p>Il report finale è il numero 12, generato il 1° novembre 2026 sullo schema e sul PCB con le ultime modifiche.</p>
{bl_quote("verdict", "it")}
<div class="cards">
  <div class="card"><h3>0 bloccanti</h3><p>Nessun problema che impedisca di ordinare la scheda.</p></div>
  <div class="card"><h3>10 da rivedere</h3><p>Punti che una persona deve guardare e decidere. Sono commentati uno per uno qui sotto.</p></div>
  <div class="card"><h3>8 interfacce su 8 certificate</h3><p>USB 2.0, I²C, tre I²S e tre SPI rispettano i requisiti del protocollo, misurati sulle piste reali.</p></div>
</div>
<p>La copertura è dichiarata: 46 controlli chiusi su 84 applicabili, cioè il 55%. Altri 30 restano aperti perché mancano dei dati, e BoardLab non li conta come superati. Gli 8 che restano sono quelli con una segnalazione.</p>

<h2>Da 18 a 10: le ultime correzioni</h2>
<p>L'analisi precedente aveva 0 bloccanti e 18 punti da rivedere. Tre erano miglioramenti facoltativi, e li ho applicati lo stesso:</p>
<div class="table-wrap"><table>
<tr><th>Punto</th><th>Prima</th><th>Dopo</th></tr>
<tr><td><strong>R44-001</strong>: LRCLK cambia piano di riferimento, la via GND più vicina è lontana</td><td>7,8 mm</td><td>1,44 mm</td></tr>
<tr><td><strong>U11-014</strong>: la pista del condensatore C54 è lunga e sottile</td><td>8,35 mm da 0,13 mm</td><td>1,8 mm da 0,35 mm</td></tr>
<tr><td><strong>U4-012</strong>: C85 è lontano dall'induttore L7</td><td>13,5 mm</td><td>6,24 mm</td></tr>
</table></div>
<p>Per LRCLK ho aggiunto due via GND. Dopo le modifiche il DRC di KiCad dà 0 errori, 0 piste non collegate e 0 differenze con lo schema. Gli avvisi rimasti riguardano la serigrafia e le impronte modificate rispetto alla libreria. Nel report 12 queste tre segnalazioni non ci sono più.</p>

<h2>I 10 punti, commentati</h2>
<p>"Da rivedere" non vuol dire "sbagliato". Vuol dire che BoardLab ha visto qualcosa che merita un parere, e preferisce mostrarlo con i suoi dati piuttosto che restare in silenzio.</p>

<h3>3 voluti</h3>
<ul>
  <li><strong>J1, J2, J5.</strong> BoardLab nota che sporgono dal bordo e chiede di controllare il disegno del costruttore. Sono connettori da bordo: USB-C, antenna e TOSLINK devono uscire dalla scheda.</li>
</ul>

<h3>4 accettati per questa serie</h3>
<ul>
  <li><strong>PCB-U5-017, PCB-U11-017.</strong> Il datasheet di TI consiglia masse separate per potenza e controllo sui due regolatori. Un piano continuo è accettabile su una prima serie.</li>
  <li><strong>PCB-U13-019.</strong> Sotto il DSP ci sono 18 via di massa contro le 49 del riferimento del datasheet, e il rame grande come il pad non è su tutti gli strati. BoardLab stima 39 °C tipici e 58 °C di picco a 25 °C di ambiente, e lo tratta come un rischio sul margine, non come una violazione.</li>
  <li><strong>PCB-layout-001.</strong> USB_D+ attraversa un tratto da 0,5 mm senza piano di riferimento, nel campo dei pin accanto al connettore USB-C J1. L'interfaccia USB risulta comunque certificata.</li>
</ul>

<h3>2 da migliorare alla prossima revisione</h3>
<ul>
  <li><strong>PCB-U10-019.</strong> Il condensatore di bootstrap C51 del caricabatterie è a 7,7 mm dal chip, su una pista da 0,127 mm. Accorciarlo riduce l'anello di commutazione.</li>
  <li><strong>PCB-U10-020.</strong> C10 e C12 sono a circa 7 mm dal chip, verso il connettore USB invece che sul pin. Il datasheet li vuole il più vicino possibile, senza dare una distanza massima.{bl_quote("vbusdist", "it")}</li>
</ul>

<h3>1 falso allarme</h3>
<ul>
  <li><strong>PCB-U6-001.</strong> LED0 del modulo Bluetooth è stato preso per un ingresso ADC disturbato dall'antenna, ma è un'uscita. Ogni segnalazione porta con sé i dati proprio per questo: si controlla subito se regge.</li>
</ul>

<h2>Cosa significa, e cosa no</h2>
<p>Il report mi dà la fiducia per ordinare: in un'analisi fatta da uno strumento che legge i datasheet non è rimasto nessun bloccante, e tutti i dubbi hanno una risposta motivata. Non sostituisce il collaudo: la v2 non è ancora stata prodotta, e quello che conta davvero lo dirà il primo prototipo montato. Il suo valore è che i problemi trovati qui si correggono con un clic e non con una scheda nuova.</p>
<div class="buttons">
  <a class="btn primary" href="https://boardlab.it">Prova BoardLab</a>
  <a class="btn" href="hardware.html">Torna alla v2</a>
</div>
"""

BODY["en", "v2-boardlab"] = lambda: f"""
<p class="tag">v2 · PCB review</p>
<h1>The v2 BoardLab report</h1>
<p class="lead">Before ordering the v2 PCBs, I had the final board analysed by <a href="https://boardlab.it">BoardLab</a>, the analysis software I develop. Here is the result, point by point, with my comments.</p>

<h2>What BoardLab is</h2>
<p>BoardLab answers one question: <strong>can this board be ordered?</strong> DRC checks geometry, but it knows nothing about what the chips do. BoardLab cross-checks the netlist, the layout and the datasheet of every IC, and for each issue it shows the evidence: the fact measured on the board, the datasheet rule with its page, and the action to take.</p>
<div class="cards">
  <div class="card"><h3>Datasheets actually read</h3><p>Limits, pins and typical conditions are extracted from the PDFs, and every rule cites the page it came from.</p></div>
  <div class="card"><h3>Schematic and layout together</h3><p>Rail current, ESD, impedance, ground returns and copper geometry end up in one report.</p></div>
  <div class="card"><h3>Maps of the board</h3><p>A functional map, an X-ray with each part coloured by its worst result, temperature and EMI risk.</p></div>
  <div class="card"><h3>Stated coverage</h3><p>It says what was checked and what was not. A check without data never counts as a pass.</p></div>
</div>
<p>It works with KiCad files, and a plugin lets you work directly from the editor. Your first board up to 30 ICs is analysed free: <a href="https://boardlab.it">boardlab.it</a>. The story of the v2 reviews, with the errors it found in the early schematics, is on the <a href="sviluppo.html#boardlab">Development</a> page.</p>

<h2>The subtle errors it caught</h2>
<p>The most dangerous errors are not the ones DRC sees. They are the ones that pass every KiCad check, let the board power up and only show themselves later. Here are three that BoardLab found on v2 before ordering: for each one, I checked that the fix is in the final PCB. The quotes are the text of the reports, with the report number and the finding's code.</p>
<div class="cards">
  <div class="card"><h3>Chips powered through their pins</h3><p>SPI chip-select pull-ups R17 and R19 were on the always-on digital 3.3 V, while the DSP and the tuner are on the audio 3.3 V, which the firmware switches off. With audio off, the DSP would have seen 3.3 V on an input rated for 0.3 V (ADAU1452 datasheet, p. 21), with its protection diodes conducting. <strong>The pull-ups are now on the audio 3.3 V.</strong></p>{bl_quote("pullup", "en")}</div>
  <div class="card"><h3>The reset next to the antenna</h3><p>The DSP reset trace ran close to the ESP32 antenna, which transmits at 2.4 GHz. Noise there can reset the DSP rarely and for no visible reason, exactly the kind of fault that is hardest to track down on the bench. The estimate is conservative, but the fix only cost one part. <strong>The reset now has a filter with a 1 nF C39.</strong></p>{bl_quote("reset", "en")}</div>
  <div class="card"><h3>A regulator on the edge</h3><p>The enable pin of the DSP's 1.2 V regulator sat at 1.34 V against a maximum threshold of 1.2 V. It works, but with only 0.14 V of margin on a signal the DSP's power-up depends on. <strong>Changing R28 from 68 to 100 kΩ raised it to 1.65 V, and the margin to 0.45 V.</strong></p>{bl_quote("enable", "en")}</div>
</div>
<p>Other cases of the same kind:</p>
<ul>
  <li><strong>The memory that didn't fit.</strong> The generic part number of flash U7 maps to a 150 mil package, while the footprint is 208 mil: a 1.40 mm difference. The BOM now says W25Q16JWSSIQ, which is the right package.{bl_quote("flash", "en")}</li>
  <li><strong>The crystal load.</strong> BoardLab calculated the stray capacitance from the board's copper: with 15 pF the load was 11.7 pF, with 12 pF it is 10.2 pF against the crystal's 10 pF. The calculated drive level still has to be measured on the prototype.{bl_quote("crystal", "en")}</li>
  <li><strong>Two capacitors from the datasheets.</strong> The charger asks for 1 µF on VBUS (p. 5) and there were 100 nF: C10 is now 1 µF. The DSP's 1.2 V rail was missing the 1 µF capacitor the datasheet asks for on page 193.{bl_quote("vbus", "en")}{bl_quote("dvdd", "en")}</li>
  <li><strong>An LED that wouldn't have lit.</strong> A blue LED needing about 3.3 V, on a 3.3 V rail. It is now a green LED with 220 Ω.{bl_quote("led", "en")}</li>
  <li><strong>The charge current.</strong> By default the BQ25896 charges at 2.048 A, just above the battery connector's 2 A. The hardware doesn't change: it's a limit the firmware has to set before testing with the battery, and it's on my to-do list.{bl_quote("charge", "en")}</li>
</ul>
<p>DRC and ERC can't see these errors, because the copper follows the rules. Only a comparison between the design and the datasheets can.</p>

<h2>The verdict</h2>
<p>The final report is number 12, generated on 1 November 2026 from the schematic and the PCB with the latest edits.</p>
{bl_quote("verdict", "en")}
<div class="cards">
  <div class="card"><h3>0 blockers</h3><p>Nothing that prevents the board from being ordered.</p></div>
  <div class="card"><h3>10 to review</h3><p>Points a person has to look at and decide on. Each one has a comment below.</p></div>
  <div class="card"><h3>8 of 8 interfaces certified</h3><p>USB 2.0, I²C, three I²S and three SPI meet the protocol requirements, measured on the actual traces.</p></div>
</div>
<p>Coverage is stated openly: 46 of 84 applicable checks closed, which is 55%. Another 30 remain open for lack of data, and BoardLab doesn't count them as passed. The remaining 8 are the ones with a finding.</p>

<h2>From 18 to 10: the last fixes</h2>
<p>The previous analysis had 0 blockers and 18 points to review. Three were optional improvements, and I applied them anyway:</p>
<div class="table-wrap"><table>
<tr><th>Point</th><th>Before</th><th>After</th></tr>
<tr><td><strong>R44-001</strong>: LRCLK changes reference plane, and the nearest GND via is far away</td><td>7.8 mm</td><td>1.44 mm</td></tr>
<tr><td><strong>U11-014</strong>: the trace to capacitor C54 is long and thin</td><td>8.35 mm of 0.13 mm</td><td>1.8 mm of 0.35 mm</td></tr>
<tr><td><strong>U4-012</strong>: C85 is far from inductor L7</td><td>13.5 mm</td><td>6.24 mm</td></tr>
</table></div>
<p>For LRCLK I added two GND vias. After these changes KiCad's DRC reports 0 errors, 0 unconnected traces and 0 differences from the schematic. The remaining warnings concern silkscreen and footprints modified from the library. These three findings are gone from report 12.</p>

<h2>The 10 points, with comments</h2>
<p>"To review" doesn't mean "wrong". It means BoardLab saw something worth an opinion, and it would rather show it with its data than stay silent.</p>

<h3>3 intended</h3>
<ul>
  <li><strong>J1, J2, J5.</strong> BoardLab notes that they overhang the edge and asks to check the maker's drawing. They are edge connectors: USB-C, antenna and TOSLINK have to stick out of the board.</li>
</ul>

<h3>4 accepted for this batch</h3>
<ul>
  <li><strong>PCB-U5-017, PCB-U11-017.</strong> TI's datasheet recommends separate power and control grounds on the two regulators. A continuous plane is acceptable on a first batch.</li>
  <li><strong>PCB-U13-019.</strong> There are 18 ground vias under the DSP against the 49 of the datasheet's reference, and pad-sized copper isn't on every layer. BoardLab estimates 39 °C typical and 58 °C peak at 25 °C ambient, and treats this as a margin risk, not a violation.</li>
  <li><strong>PCB-layout-001.</strong> USB_D+ crosses a 0.5 mm stretch with no reference plane, in the pin field next to the USB-C connector J1. The USB interface is still certified.</li>
</ul>

<h3>2 to improve in the next revision</h3>
<ul>
  <li><strong>PCB-U10-019.</strong> The charger's bootstrap capacitor C51 is 7.7 mm from the chip, on a 0.127 mm trace. Moving it closer shrinks the switching loop.</li>
  <li><strong>PCB-U10-020.</strong> C10 and C12 are about 7 mm from the chip, towards the USB connector rather than at the pin. The datasheet wants them as close as possible, without giving a maximum distance.{bl_quote("vbusdist", "en")}</li>
</ul>

<h3>1 false alarm</h3>
<ul>
  <li><strong>PCB-U6-001.</strong> LED0 on the Bluetooth module was taken for an ADC input disturbed by the antenna, but it's an output. This is exactly why every finding comes with its data: you can check right away whether it holds up.</li>
</ul>

<h2>What it means, and what it doesn't</h2>
<p>The report gives me the confidence to order: an analysis by a tool that reads the datasheets left no blockers, and every doubt has a reasoned answer. It doesn't replace testing: the v2 hasn't been built yet, and what really counts will come from the first assembled prototype. Its value is that problems found here are fixed with a click and not with a new board.</p>
<div class="buttons">
  <a class="btn primary" href="https://boardlab.it">Try BoardLab</a>
  <a class="btn" href="hardware.html">Back to v2</a>
</div>
"""

# ---------------------------------------------------------------- template

def page(lang, name):
    ui = UI[lang]
    prefix = "" if lang == "it" else "../"
    other_prefix = "en/" if lang == "it" else "../"
    nav = "".join(
        f'<a href="{p}.html"{" aria-current=\"page\"" if p == SUBPAGES.get(name, name) else ""}>{ui["nav"][p]}</a>'
        for p in PAGES)
    title = TITLES[lang][name]
    full_title = title if name == "index" else f"{title} · DigiRadio"
    return f"""<!doctype html>
<html lang="{lang}">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>{full_title}</title>
<meta name="description" content="{ui["desc"]}">
<meta property="og:title" content="{full_title}">
<meta property="og:description" content="{ui["desc"]}">
<meta property="og:image" content="https://digiradio.michelebigi.it/img/v2-render.jpg">
<link rel="alternate" hreflang="it" href="https://digiradio.michelebigi.it/{name}.html">
<link rel="alternate" hreflang="en" href="https://digiradio.michelebigi.it/en/{name}.html">
<link rel="icon" type="image/png" href="{prefix}favicon.png">
<link rel="apple-touch-icon" href="{prefix}img/app-icon.png">
<link rel="stylesheet" href="{prefix}style.css">
</head>
<body>
<header class="site-header"><div class="wrap">
  <a class="brand" href="index.html"><img src="{prefix}img/app-icon.png" alt="">DigiRadio</a>
  <nav class="nav">{nav}</nav>
  <a class="lang" href="{other_prefix}{name}.html" hreflang="{ui["other_code"]}">{ui["other"]}</a>
</div></header>
<main><div class="wrap">
{BODY[lang, name]().strip()}
</div></main>
<footer class="site-footer"><div class="wrap">
  <span>{ui["footer"]}</span>
  <span><a href="{GITHUB}">GitHub</a> · <a href="{HACKADAY}">Hackaday</a> · <a href="{HACKSTER}">Hackster</a></span>
</div></footer>
</body>
</html>
"""


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    (OUT / "en").mkdir(exist_ok=True)
    shutil.copy(HERE / "style.css", OUT / "style.css")
    for lang in ("it", "en"):
        for name in PAGES + list(SUBPAGES):
            dest = OUT / (f"{name}.html" if lang == "it" else f"en/{name}.html")
            dest.write_text(page(lang, name), encoding="utf-8")
        for old, new in REDIRECTS.items():
            dest = OUT / (f"{old}.html" if lang == "it" else f"en/{old}.html")
            dest.write_text(f'<!doctype html>\n<meta charset="utf-8">\n<meta http-equiv="refresh" content="0; url={new}.html">\n<link rel="canonical" href="{new}.html">\n<a href="{new}.html">{new}</a>\n', encoding="utf-8")
    print("ok:", OUT)


if __name__ == "__main__":
    main()
