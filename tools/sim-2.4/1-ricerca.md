# Simulazioni della scheda 2.4: ricerca (fase 2, solo fonti e dati)

2/1/2027, thread "Simulare rumore e bus della 2.4". Questo file raccoglie obiettivo, dati della scheda, strumenti già fatti e fonti. **Non contiene analisi né proposte**: quelle le fa un altro thread (regola del progetto). Le simulazioni girano solo su mikilab.

Legenda: **[E]** dato esplicito nella fonte · **[P]** letto dal file KiCad della 2.4 (sola lettura) · **[I]** dedotto o calcolato da me, dichiarato · **[N]** non trovato / non letto.

---

## 0. Obiettivo (parole di Michele, 2/1 17:44)

1. Rumore EMI in quattro casi: USB collegata, USB staccata, ottica accesa, ottica spenta.
2. Linee USB: analisi, diagramma a occhio ecc.
3. Bus I2C e i due bus SPI.
4. Linee I2S.
5. (aggiunta nostra, su suo invito) Integrità dell'alimentazione: caduta su V_USB, VSYS/3V3 ai picchi Wi-Fi, brownout.
6. (aggiunta nostra) Ingresso RF FM/DAB: disturbi che arrivano a J2 e impedenza della traccia d'antenna.

Il report completo finale va nella documentazione della 2.4 (vedi §9).

---

## 1. La scheda letta (file del Mac, sola lettura)

- File: `Hardware/experimental/v2/2.4/board/kicad/Digiradio.kicad_pcb`, salvato **2/1 16:40 UTC (17:40 ora italiana)**, 2 989 090 byte, **md5 9d24fe008161ba935288b6bb337908cf** [P]. Schemi salvati fra 11:53 e 13:07 UTC [P]. Copia di lavoro nel cloud solo per lettura; nessuna modifica al PCB.
- Contorno 60 × 80 mm (x 25-85, y 100-180) [P]. Stackup 6 strati: F.Cu / 0,1 / In1 / 0,535 / In2 / 0,1 / In3 / 0,535 / In4 / 0,1 / B.Cu, FR4 εr 4,5, rame 35 µm [P] (uguale alla 2.1).
- Classi di rete [P]: Default 0,13/0,13; USB_DIFF 0,1524 larghezza, coppia 0,13/0,13; I2S clearance 0,2; POWER 0,5/0,15; RCA_50_OHM (pattern `*RCA*`, `*VHF*`) senza valori.

### 1.1 Cosa cambia rispetto alla 2.1/2.2 (PCB 30/12 22:42, md5 c457f298, quella usata nelle simulazioni precedenti) [P]
- Stessa posizione per modulo U2, J1, J2, U8, U13, U6, L8, L9, U15, U17 e per tutto il rame USB (nessuna differenza di piste/via sulle reti USB nell'area J1-U2).
- Nuovi: **U23 PCAL6416AHF** (I2C, comanda ADAU_RESET#, ADAU_SELFBOOT, SI4684_RESET#, SI4684_SMODE, BT_RESET#, BT_SYS_CTRL, BT_ENABLE, AUDIO_ENABLE, CHG_EN, TPS63031_PS, **OPT_ENABLE**, ALERT_LED, legge BQ25896_STAT/PG; INT su PWR_ALERT, RESET su EXP_RESET da U2.19), **U11 TPS22916CYFPR** (interruttore dell'alimentazione di J5: 3V3_AUDIO → U11 → FB3 → J5 VCC, comando OPT_ENABLE con R72 10k), R63-R73, C75/C76, TP24-TP27. Tolti C73, D4, R22, R30, R58, R60; il TCA9536 (ex U11) non c'è più.
- Spostati: U5 (−1,7/+6,5 mm), U4, L4, L7, C8, C14, C15, C53, C79 e altri della zona alimentatori.
- Lunghezze: I2C_SCL 214 → 243 mm, I2C_SDA 232 → 247 mm, VSYS 160 → 144 mm, 3V3_DIGITAL 191 → 136 mm; USB, SPI e I2S uguali.
- **Piani di massa:** la 2.1 aveva una zona GND su F.Cu + B.Cu + In2 + In3 (≈ 8 970 mm² riempiti). **Nel file 2.4 delle 17:40 questa zona non c'è**: restano GND pieno su In1 (4 079 mm²) e In4 (3 833 mm²) e solo quattro piccole zone GND su F.Cu vicino agli alimentatori (1-39 mm²). La zona c'era ancora nelle copie di ripristino dell'1/1 21:42 e 21:49, non c'è più in tutte le copie del 2/1 dalle 11:10 in poi [P]. **Da chiedere a Michele prima di simulare** se è voluto o se la rimetterà: cambia il ritorno di tutte le piste su F.Cu/B.Cu/In3 e quindi tutti i risultati EMI e SI.
- **Risposta di Michele (2/1 17:01 UTC):** "La ho tolta ma se è utile rimettila". La zona viene rimessa dal thread della 2.4; le simulazioni vanno fatte sul file con la zona ripristinata (rileggere md5 e ora di salvataggio prima di partire).
- In2 è alimentazione: 3V3_DIGITAL (x 25-79, y 100-134 e y 166-180), 3V3_AUDIO (y 111-166), 3V3_BT1058 (x 25-56, y 141-166) [P]. Le piste su In3 hanno quindi In2 (alimentazione) a 0,1 mm e In4 (GND) a 0,535 mm [I].
- Keepout su tutti gli strati: x 25-30 y 129-166 (antenna J2) e x 79-85 y 100-136 (antenna del modulo) [P].
- Una zona con rete I2S_RADIO_IN_SDATA su F.Cu (44,0-44,4 × 133-134, area 0) [P]: probabilmente un residuo, lo segnalo solo come dato.

### 1.2 Reti dei bus (lunghezza per strato, via, pad) [P]

**USB HS (pad 40/41 del modulo)**
- J1 A6/B6 → DA+ (5,2 mm F.Cu) → U15 USBLC6-2P6 → DC+ (3,9 mm) → L8 (SDCW2012 90 Ω @ 100 MHz) → USB_D+ (17,7 mm F.Cu, 0 via) → U2.40. Stesso per D- (DA- 5,3 / DC- 3,8 / USB_D- 17,7 mm → U2.41). Larghezza 0,1524.
- VBUS_J1 → L9 ACP3225-102-2P → V_USB; GND_J1 → L9 → GND; schermo J1 → L10 BLM18HE152SN1D → GND, D1 TPD1E01B04 sul lato schermo; D2 SMF6V0A su VBUS_J1; U17 USBLC6-2P6 su CC1/CC2.
- Nuovo: USB1P1_D+ / D- (USB Serial/JTAG, pad 43/42) vanno solo a TP23/TP22 su B.Cu (6,9 e 3,1 mm, 1 via) [P].

**I2C (un solo bus, pull-up R7/R8 2,2 kΩ a 3V3_DIGITAL)**
- SCL 243,5 mm (In3 181,7, F 35,5, B 26,3; 9 via); SDA 247,2 mm (In3 183,4; 8 via).
- Dispositivi: U2 (ESP32-S31), U1 24AA025E64, U9 MAX17048, U10 BQ25896, U16 INA226, U18 TMP461, U19 e U20 TMP1075, U23 PCAL6416A, TP24/TP25.

**SPI audio (ESP32 → Si4684 U8 + ADAU1452 U13, condiviso)**
- SCLK: U2.9 → R49 150 Ω (+ C77 15 pF) → 144,7 mm (B 83,8, In3 54,6, F 6,3; 3 via) → U8.30, U13.31, TP5.
- MOSI: U2.6 → R53 150 Ω (+ C86 15 pF) → 139,6 mm (B 69,9, In3 62,1; 4 via) → U8.31, U13.32, TP6.
- MISO: U8.32 / U13.30 → 122,2 mm (B 61,2, In3 56,2; 4 via) → R48 33 Ω → U2.7.
- CS: SPI_SI4684_CS 36,4 mm (U2.28 → U8.29, R19 10k pull-up); SPI_ADAU_CS 90,6 mm (U2.27 → U13.33, R17 10k).

**SPI della memoria U3 (W25Q128JVS, filesystem dell'ESP32)**
- M_SPI_SCLK: U2.63 → 31,2 mm F.Cu → R55 33 Ω → 2,4 mm → U3.6. CS# 52,3 mm (R31 10k), MISO 42,3 mm, MOSI 33,4 mm (1 via), tutte su F.Cu.

**SPI secondari (per completezza, non chiesti)**
- Si4684 → U7 W25Q128JVS (NV_CLK 19,2, NV_MOSI 18,6, NV_MISO 19,8, NV_SSB 20,5 mm).
- ADAU1452 master → U14 25AA1024 (SCLK_M 10,8, MOSI_M 12,4, MISO_M 14,8, SS_M 13,5 mm).

**I2S (tutte con resistenze serie 33 Ω R36-R44, R47, R50)**
- BT1058 (U6) ↔ ADAU: BCLK 91,5 mm (In3 83,1, 2 via, larghezza 0,116/0,172) U6.4 ↔ R37 ↔ U13.40 e ramo a U13.60; LRCLK 101,7 mm (In3 91,3) U6.7 ↔ R36 ↔ U13.39 e U13.61; BT_OUT_SDATA 65,8 mm U6.5 → R38 → U13.41; BT_IN_SDATA 70,1 mm U6.6 ← R47 ← U13.62.
- ESP32 ↔ ADAU: BCLK 24,2 mm (B 15,4) U2.56 – R41 – U13.43 e U13.65; LRCLK 27,9 mm U2.57 – R39 – U13.42 e U13.66; I2S_ESP32_OUT_SDATA 41,7 mm (In3) U2.52 – R40 – U13.44 (pin SDATA_OUT1 dell'ADAU, quindi dato ADAU → ESP32); I2S_ESP32_IN_SDATA 37,7 mm U2.58 – R50 – U13.67 (SDATA_IN2, dato ESP32 → ADAU). I nomi delle due reti sono dal punto di vista dell'ADAU, non dell'ESP32 [P].
- Si4684 → ADAU: BCLK 31,5 mm F.Cu U8.27 → R42 → U13.57; LRCLK 32,7 mm U8.28 → R44 → U13.58; SDATA 27,9 mm U8.33 → R43 → U13.59. Resistenze R42-R44 a x 69-72 y 135, cioè vicino all'ADAU.
- S/PDIF: U13.5 → 56,7 mm (In3 37,9, B 16,0; 3 via) → R56 33 Ω → J5 VIN.
- Clock: Y2 19,2 MHz (Si4684), Y3 12,288 MHz (ADAU) [P].

**Alimentazioni** [P]
- V_USB 192,4 mm (In2 131,2, In3 49,6; 5 via; larghezze 0,127-1,0 mm) da L9 a U10.1 e U15.5.
- VSYS 144,1 mm (In2 115,8) verso U5, U4, U21, U22, U16, U9.
- 3V3_DIGITAL: zone In2 + 136 mm di piste; 19 via. 3V3_AUDIO da U21 TPS7A2033 (EN = AUDIO_ENABLE), 3V3_BT1058 da U22 TPS7A2033 (EN = BT_ENABLE), 1V2 da U4 TLV62568 (L7 2,2 µH) + FB4, 1V8_SI4684 da U12 TPS7A2018 + FB5. U5 TPS63031 (L4 1,5 µH, snubber R45/C78 e R61), U10 BQ25896 (L5 1 µH, snubber R62 sul nodo SW).

**Ingresso RF** [P]
- J2 SMA-KE-P (28,3; 133,8) → RCA_ANT 4,9 mm F.Cu, larghezza 0,172 mm, 0 via → C20 33 pF → L1 18 nH → SI4684_VHFI (7,8 mm) con C22 2,7 pF, L2 120 nH a GND, L3 22 nH → VHFSW (3,1 mm). D5 ESD9L5.0 su RCA_ANT. Sotto: In1 GND a 0,1 mm.

---

## 2. Strumenti già fatti e riusabili

| Strumento | Dove | Cosa fa | Cosa va cambiato per la 2.4 [I] |
|---|---|---|---|
| **emissioni-openems** (`build_model.py`, `check_bus.py`, `check_short.py`, `compare.py`, `stima_sorgenti.py`, `summary.py`) | digiradio, rami `claude/project-thread-lfce2i` e `claude/project-thread-biva53`, `tools/emissioni-openems/`; copia anche in `/mnt/project-files/emissioni/simulazione/tools/`; su mikilab `~/claude/ems-digiradio` (venv openEMS 0.37) | Modello FDTD dal `.kicad_pcb`: piani, via, piste d'alimentazione, passivi concentrati, antenna 60 cm su J2, cavo USB 1 m col caricatore (`--usb acp1k,he1k5` ecc.), porte sui nodi SW, S/PDIF, gruppi di bus `--buses 1/2`. Accoppiamento sorgente → antenna per reciprocità, 50-300 MHz. | `SOURCES` nomina `L6`/`Net-(U11-L1)` (U11 switching non c'è più: ora U11 è il TPS22916) e `Net-(U4-SW)` (ora `/Power Engine/Voltage Regulators/SW`); `BUS_SOURCES` usa `R45` per SPI_MOSI (ora R45 è lo snubber di U5: il MOSI passa da R53); `BASE_NETS` contiene `3V3_AUDIO_SRC` (assente); L5 ora è su `/Power Engine/V_SYS_IN`; porta USB_cm a coordinate fisse [46, 98] (J1 non si è mosso). Manca un'opzione "nessun cavo" (caso USB staccata) e una porta sull'alimentazione di J5 dopo U11 (caso ottica spenta/accesa). |
| **blocchi** (`blocks.py`) | stesso ramo, `tools/emissioni-openems/blocchi/` | Modello a blocchi rigidi per il placement | Calibrato: cavo 0,1 dB, regolatori 1-6 dB; **non valido per i bus** (dal README). |
| **usb-hs-si** (`si_model.py`, `post.py`, `analyze.py`, `geom.py`, `sx.py`) | ramo `claude/project-thread-biva53`, `tools/usb-hs-si/`; risultati v2, v21, B05 in `risultati/`; su mikilab `~/claude/usb-hs-si` (servizio systemd `usb-hs-si`, `run_all.sh`) | openEMS a blocchi A (J1..L8) e B (L8..pad 40/41), L8/L9 in post-elaborazione, S mixed-mode, TDR, occhio contro Template 1 (TX a TP3) e Template 4 (RX), driver 45 Ω | Riquadri `BLOCK` in coordinate fisse: il rame USB è invariato, ma nel riquadro A (x 37,5-54,5, y 98-117,5) ora ci sono U11, OPT_ENABLE e la rete U11-VOUT, e manca la zona GND F/B (§1.1). Serve una nuova corsa A e B sul file 2.4. |
| Risultati USB HS 2.1 (31/12-1/1) | memoria `usb-hs-simulazione`, pagina https://claude.ai/artifact/KBrKbp1xM1sCtdEpbyutfo | 17 casi tutti passano: RX 68-108 mV, TX 80-92 mV di margine; Sdd11 −21 dB a 480 MHz; L9 senza effetto; TDR ≈ 43 Ω dopo J1 | Riferimento di confronto. Taratura: la v2.0 passa anche lei e la scheda 2 v2 enumera a 480 Mb/s con un cavo buono (29/12). |
| Simulazioni rumore 2.1 (p4_a, p4_b, p4_c, p21, confronto cavo) | `/mnt/project-files/emissioni/simulazione/4-risultato-A2.md`, `9-indicazioni-v21-29-12.md`; archivio mikilab `~/claude/archivio-risultati-20261230`; pagina cavo https://claude.ai/artifact/2drz2HWAYvyAE2XWqaH7aN | Totale p21 FM 19,0 / DAB 20,3 dBµV, dominato da S/PDIF; cavo con filtro 8,6/5,5 | Riferimento. Precisione del modello ±3 dB (dichiarata). Il bus SCLK simulato a clock continuo è ≈ 40 dB pessimista rispetto al traffico reale (misura 29/12 sulla scheda 2). |
| Stima in dBµV (`stima_sorgenti.py`, `6-stima-rumore-dBuV.md`, `7-rumore-bus-regolatori-v21.md`) | `/mnt/project-files/emissioni/simulazione/` | Da accoppiamento a livello all'antenna | Ampiezze delle sorgenti da aggiornare con i dati §4-§6 sotto. |
| Specifica I2S BoardLab + ricerca I2S | `/mnt/project-files/boardlab-i2s/specifiche-i2s-boardlab.md`, `2-ricerca.md` | Tempi ADAU1452, ESP32-S31, Si4684, BT1058; IBIS; metodi SI aperti; formule d'impedenza | Dati della v2: le reti I2S della 2.4 hanno le stesse lunghezze (§1.2). |
| Ricerca USB HS S31 | `/mnt/project-files/usb-s31/si-hs/1-ricerca.md` (+ `fonti/`) | Maschere USB 2.0, parametri HS, cavo, L8 SDCW2012 | Riusabile tale e quale. |
| Ricerca brownout E15 + grafici | `/mnt/project-files/hw-2.1/ricerca/E15-brownout.md`, `E15-misura-corrente.md`, `grafici-bq25896-tps63031-bod-s31.md`, `E3-ingresso-vusb.md` | Correnti di picco Wi-Fi/BLE, TPS63031, BQ25896, BOD dell'S31 | Riusabile. |
| Ricerca emissioni e cavo USB | `/mnt/project-files/emissioni/1-ricerca.md`, `emissioni/usb-cavo/1-ricerca.md` (+ `fonti/`), `emissioni/regolatori/1-ricerca-regolatori.md`, `emissioni/firmware-ricerca.md` | Metodi, limiti CISPR 25, filtri USB, regolatori, leve firmware | Riusabile. |
| Ricezione DAB/FM | `/mnt/project-files/ricezione-dab-fm/` (AN851 fig. 1/18, `ricerca.md`) | Rete d'antenna e taratura | Riusabile per §6 di questo file. |

Regola di esecuzione (memoria `simulazioni-mikilab`): tutte le corse su mikilab, mai nel cloud. Velocità mikilab ≈ 119 MC/s, 1,3-2,5 h per variante del modello rumore [E: memoria emissioni-scheda].

---

## 3. EMI in quattro casi (USB sì/no, ottica sì/no)

### 3.1 Limiti e metodo (fonti già raccolte)
- CISPR 25 classe 5, emissioni irradiate, media: FM 18 dBµV/m, DAB III 20 dBµV/m [E: emissioni/1-ricerca.md §2.6, https://emccalc.com/limits/cispr25-re/].
- Obiettivo già usato nel progetto: fondo all'antenna sotto il livello che disturba la ricezione; sensibilità Si4684 FM 0,7 µV (SINAD 26 dB), DAB 2,0 µV (−101 dBm, LNA 15 dB) [E: datasheet Si4684 Rev 1.0, Tab. 7-8, https://shop.richardsonrfpd.com/docs/rfpd/si4684.pdf].
- Il cavo collegato è spesso la sorgente dominante (corrente di modo comune) [E: Deng/Hubing/Beetner 2008, in emissioni/1-ricerca.md §1.7]; nel progetto il cavo con filtro 2.1 resta ≈ 26 dB sopra l'obiettivo FM [E: memoria emissioni-scheda, 1/1].

### 3.2 Caso USB collegata / staccata
- Collegata: già modellato (cavo diviso 1 m + caricatore, filtro ACP3225-102 su VBUS/GND e BLM18HE152 sullo schermo = componenti della 2.4 L9/L10) [E: README emissioni-openems].
- Staccata: nel codice attuale il cavo è sempre presente [P: build_model.py]. Senza cavo la scheda è alimentata dalla batteria (J3, BAT) e il BQ25896 non commuta in carica; i suoi nodi SW restano attivi solo in boost/OTG [I]. Dato misurato sulla scheda 2 senza VBUS (29/12, M1): nessun pettine di regolatori in FM sopra soglia, fondo 0-4 dBµV nei tratti liberi [E: memoria emissioni-scheda].
- In "USB collegata" l'USB HS può essere attiva (480 Mb/s): ampiezza D+/D- 400 mV, tr ≥ 500 ps (TUSB1210) / > 300 ps (compliance EL_6) [E: usb-s31/si-hs/1-ricerca.md §2]. Nella 2.1 la stima D+/D- era ≤ −22/−11 dBµV (FM/DAB) [E: memoria emissioni-scheda p21].

### 3.3 Caso ottica accesa / spenta
- Nuovo in 2.4: l'alimentazione di J5 passa dal load switch U11 TPS22916C (VIN 3V3_AUDIO, EN = OPT_ENABLE da U23 pin 3, con R72 10k) e da FB3 BLM18SG121 + C65 100 nF [P].
- TPS22916: la versione **C** ha accensione lenta ("slow turn-on timing … minimizes the inrush current"), **B** veloce; QOD (scarica rapida dell'uscita) presente su B, BL, C, CL, assente su CN/CNL [E: TI SLVSDO5F, tabella di confronto, https://ti.com/document-viewer/lit/html/SLVSDO5F/GUID-B23214AE-C805-440C-A892-B383FA0397A8]. Valori tON/tR/RON (§6.6) [N: non letti; datasheet https://ti.com/lit/pdf/SLVSDO5].
- Ottica spenta = anche TX_PWR=0 dell'ADAU (pin S/PDIF tenuto basso); con TX_EN=0 soltanto il pin continua a mandare zeri bifase; download programma e self-boot riaccendono il TX [E: memoria ottica-rimossa, ricerca 30/12 `firmware-certified/ricerca/uscita-ottica-ricerca.md`].
- Segnale S/PDIF: bifase, a 48 kHz 3,072 Mb/s cioè 6,144 MHz di cella [I: 64 bit × 48 kHz × 2]. PLT237/T10WH: fino a 16 Mb/s (electrodragon) / 25 Mb/s, 2,7-5 V, 10 mA (Digi-Key) [E: https://w2.electrodragon.com/Network-dat/fiber-optic-dat/Photolink-dat/Photolink-dat.md, https://www.digikey.it/en/products/detail/everlight-electronics-co-ltd/PLT237-T10WH/14641724]. Tempi di salita e capacità d'ingresso del PLT237 [N: datasheet Everlight non letto].
- Nella 2.1 S/PDIF era la sorgente più forte: 18,6 FM / 20,1 DAB dBµV (p21) [E: memoria emissioni-scheda].

### 3.4 Cosa serve e cosa manca (EMI)
- C'è: modello openEMS, filtro USB, antenna, porte sorgente, conversione in dBµV.
- Manca: (a) risposta sulla zona GND F/B tolta (§1.1); (b) aggiornare i nomi delle sorgenti (§2); (c) variante senza cavo; (d) porta sull'alimentazione di J5 (rumore di alimentazione con ottica accesa) e S/PDIF spento = porta rimossa; (e) ampiezze: fronti S/PDIF con drive/slew attuali dell'ADAU (Tab. 64 del datasheet non letta), corrente del PLT237 [N].

---

## 4. USB HS: analisi e diagramma a occhio

- Maschere: Template 1 a TP3 per il device senza cavo captive (TX), Template 4 in ricezione; punti e discrepanze documentati [E: usb-s31/si-hs/1-ricerca.md §1]. UI 2,0833 ns.
- Parametri HS: VHSOH 360-440 mV, ZHSDRV 40,5-49,5 Ω, squelch 100-150 mV, disconnect 525-625 mV, Zdiff 90 Ω ±15 % (S31 guida: ±10 %) [E: stesso file §2].
- Cavo: USB 2.0 ≤ 5,8 dB a 400 MHz; Type-C ↔ Type-C Zdiff 75-105 Ω, IL ≥ −4,35 dB a 400 MHz [E: stesso file §3].
- L8 SDCW2012-2-900TF: dati e mancanza di un .s4p pubblico nello stesso file §4; `post.py` accetta `--l8 file.s4p` [P: codice].
- USBLC6-2P6: nel modello C_io-gnd 1,25 pF per linea; non sommare C_io-io (doppio conteggio) [E: memoria usb-hs-simulazione].
- Strumenti aperti per occhio/SI: scikit-rf (già usato), SignalIntegrity (Peterson), PyBERT, ibis-si (2AMLogic, maschere USB) [E: boardlab-i2s/2-ricerca.md R3; usb-s31/si-hs/1-ricerca.md §1.3].
- Manca [N]: modello IBIS o S-parametri del PHY HS dell'ESP32-S31 (Espressif non pubblica IBIS nemmeno per l'S3: la pagina "Related documentation" elenca solo la libreria KiCad, https://docs.espressif.com/projects/esp-hardware-design-guidelines/en/latest/esp32s3/related-documentation-and-resources.html). Il modello attuale usa un driver ideale 45 Ω per linea.

---

## 5. Bus I2C e i due SPI

### 5.1 I2C (specifica NXP UM10204 Rev. 7.0, 1/10/2021, https://www.NXP.com/docs/en/user-guide/UM10204.pdf)
- Tab. 11: tr max 1000 ns (Standard), **300 ns (Fast)**, 120 ns (Fast-mode Plus); tf max 300/300/120 ns; **Cb max 400/400/550 pF** [E].
- Tab. 10: Ci ≤ 10 pF per pin; VOL ≤ 0,4 V a 3 mA (VDD > 2 V); IOL ≥ 3 mA (Standard e Fast), ≥ 20 mA (Fm+); per 400 kHz con 400 pF serve IOL 6 mA a VOL 0,6 V [E].
- §5.1: fino a 200 pF il pull-up di ogni linea può essere un resistore [E].
- Formule del pull-up (§7.1): Rp(min) = (VDD − VOL(max)) / IOL, Rp(max) = tr / (0,8473 · Cb) [I: note della specifica, la pagina §7.1 non è stata letta in questo giro; ripreso anche in TI SLVA689 "I2C Bus Pullup Resistor Calculation", https://www.ti.com/document-viewer/lit/html/SLVA689/pullup-resistor-calculation-slva6899380.html, corpo non letto].
- Livelli e capacità ESP32-S31 (WROOM-3 v0.7 preliminare, Tab. 6-3): CIN 2 pF, VIH ≥ 0,75 VDD, VIL ≤ 0,25 VDD, VOL ≤ 0,1 VDD [E: boardlab-i2s/2-ricerca.md R1].
- Bus della 2.4: 2,2 kΩ, ≈ 245 mm per linea, 8-9 via, 9 dispositivi + 2 test point [P]. Stima precedente sulla 2.1: 50-80 pF [E: memoria kicad-v2.1-stato, 27/12]; da rifare con 243/247 mm e U23 in più [I].
- Capacità dei pin dei singoli dispositivi (PCAL6416A, INA226, TMP1075, TMP461, MAX17048, BQ25896, 24AA025E64) [N: non lette; i datasheet TI/NXP/ADI/Microchip le riportano nelle tabelle elettriche].
- IBIS: TI, NXP, ADI e Microchip pubblicano di solito IBIS per questi chip [N: non verificati uno per uno]. ESP32-S31: nessun IBIS pubblico [N].
- Velocità attuale del bus nel firmware [N: da leggere nel codice certificato].

### 5.2 SPI audio (Si4684 + ADAU1452, condiviso)
- Si4684 (Tab. 3, SPI Control Interface): **SCLK max 10 MHz**, tHI/tLO ≥ 20 ns, fronti d'ingresso ≤ 20 ns, setup SSB/MOSI ≥ 10 ns, hold ≥ 0 ns, MISO tPD 0-20 ns dal fronte di discesa, tD e tZ ≤ 20 ns, **CB max 50 pF**, modi 0 e 3; VIH ≥ 0,7 VIO [E: https://shop.richardsonrfpd.com/docs/rfpd/si4684.pdf]. Capacità d'ingresso dei pin: non indicata [E: assente nel documento].
- ADAU1452: tempi SPI slave in **Tab. 15 "SPI Interface—Slave" (p. 18)**, master in Tab. 16 (p. 19) [E: indice del datasheet Rev D, https://www.analog.com/media/en/knowledge-bundles/adau1452_1451_1450.md]; valori numerici [N: il testo estratto si ferma prima]. CI 2 pF, VIH 0,7 IOVDD, drive 2/5/10/15 mA a 3,3 V [E: boardlab-i2s/2-ricerca.md R1]. IBIS `adau1452.ibs` esiste (https://www.analog.com/media/en/simulation-models/ibis-models/adau1452.ibs), da scaricare a mano [E: stesso file R2].
- Firmware attuale: Si4684 a 10 MHz, ADAU a 2,5 MHz [E: memoria emissioni-scheda, ricerca firmware 28/12].
- ESP32-S31: drive 0-3 ≈ 5/10/20/40 mA, default 20 mA [E: datasheet chip Tab. 2-1]; con GPIO matrix fino a 40 MHz si comporta come IO_MUX; per l'S31 la tabella dei pin IO_MUX di SPI2 è vuota ("N/A"); `input_delay_ns` va impostato sopra 8 MHz [E: ESP-IDF v6.1 SPI Master, https://docs.espressif.com/projects/esp-idf/en/v6.1/esp32s31/api-reference/peripherals/spi_master.html].
- Sulla scheda: R49/R53 150 Ω con C77/C86 15 pF all'uscita dell'ESP32 (filtro RC su SCLK e MOSI), R48 33 Ω su MISO; due carichi alla fine di ≈ 140 mm [P]. Nella 2.1 l'RC dava −8/−9 dB di emissione [E: memoria emissioni-scheda 29/12].

### 5.3 SPI della memoria U3 (W25Q128JVS)
- Datasheet W25Q128JV (Winbond): fino a 133 MHz, tempi AC e capacità dei pin nel capitolo "AC Electrical Characteristics" [N: non letto in questo giro; copie https://cdn.sparkfun.com/assets/7/2/4/9/e/w25q128jv.pdf, https://pjrc.com/teensy/W25Q128JV.pdf]. IBIS Winbond [N: non trovato con la ricerca, di solito si chiede sul sito Winbond].
- Velocità usata dal firmware per U3 [N: da leggere nel codice certificato].
- Sulla scheda: SCLK con R55 33 Ω a 2,4 mm dalla memoria (cioè lontano dal driver: 31,2 mm fra ESP32 e R55), CS# 52 mm, tutte su F.Cu [P].

---

## 6. Linee I2S

- Dati già raccolti (valgono per la 2.4, stesse reti): ADAU1452 Tab. 9 (fBCLK ≤ 24,576 MHz, setup/hold, tSODS 35/16/9/8 ns secondo drive), ESP32-S31 (tempi I2S non pubblicati), Si4684 (slave, DCLK ≤ 15 MHz, DFS setup/hold 5 ns, DOUT 0-10 ns, carico ≤ 50 pF), BT1058, specifica I2S Philips [E: boardlab-i2s/2-ricerca.md R1; Si4684 Tab. 5].
- Frequenze in uso: BCLK 3,072 MHz, LRCLK 48 kHz (misura scheda 1, 21/12) [E: memoria MEMORY.md].
- Lunghezza critica, terminazione serie, formule d'impedenza microstrip/stripline, strumenti (ngspice con IBIS in KiCad, SignalIntegrity, PyBERT) [E: boardlab-i2s/2-ricerca.md R3-R4].
- Casi di guasto reali della v2 (ponte U13 42/43, pad aperto, DCLK/DFS scambiati) [E: specifiche-i2s-boardlab.md].
- Manca [N]: IBIS di ESP32-S31, Si4684 e BT1058 (nessuno pubblico trovato); Tab. 64 ADAU (slew) non letta.

---

## 7. Integrità dell'alimentazione (aggiunta)

- Picchi del modulo: Wi-Fi 802.11b 20 dBm 375 mA, g/n 17 dBm 295 mA, ax 14 dBm 270 mA; BLE 19 dBm 340 mA; RX 105-120 mA [E: WROOM-3 Tab. 6-4/6-5, in hw-2.1/ricerca/E15-brownout.md]. Misura di terzi sull'S3: picchi ≈ 350 mA per ≈ 2 ms, pendenza ≈ 25 mA/µs [E: EEVblog, stesso file §5].
- TPS63031: 800 mA a 3,3 V in buck (VIN 3,6-5,5 V), 500 mA in boost (VIN > 2,4 V); limite medio dello switch 0,9-1,3 A; PS/SYNC basso = power-save sotto ≈ 100 mA [E: stesso file]. BQ25896: VINDPM, supplement mode, ILIM [E: E4-carica-bq25896.md, E15]. BOD dell'S31 [E: grafici-bq25896-tps63031-bod-s31.md].
- Strumenti DC IR drop per KiCad (nuovi):
  - **padne** (GPL-3.0, NLnet): FEM 2,5D del potenziale DC, legge direttamente il progetto KiCad, sorgenti/carichi/regolatori come direttive `!padne` nello schema (es. `!padne CURRENT i=1.0A f=R2.1 t=R2.2`), spessori dal stackup, uscita GUI e ParaView; installabile con pipx o binario Linux [E: https://github.com/atx/padne]. Richiede di scrivere direttive nello schema [I: quindi non si usa sul file di Michele senza il suo sì; si può lavorare su una copia].
  - **KiPI** 0.5.0 alfa: plugin IPC per KiCad 10 (provato su 10.0.7 Windows), FEM 2,5D per rete e strato, albero di alimentazione definito dall'utente, opzione elettro-termica; mesher Triangle non OSI; l'autore non garantisce l'accuratezza [E: https://raw.githubusercontent.com/drewsum/KiPI/main/README.md].
  - Commerciali di riferimento: Altium PDN Analyzer (CST), HyperLynx DC Drop [E: risultati di ricerca].
- Transitori (VSYS/3V3 ai picchi): servono modello dei condensatori (C3 22 µF, C14/C5 10 µF nella v2; valori 2.4 da rileggere), induttanza della rete e risposta del TPS63031 (Fig. 20-21 del datasheet, 50 mV/div) [E: E15]. Non c'è un modello SPICE TI del TPS63031 citato nelle ricerche precedenti [N: TI di solito pubblica un PSpice/TINA "transient model", da verificare; ti.com è bloccato dal cloud, vedi memoria ricerca-fonti-accesso].
- Dato di scheda: V_USB 192 mm per lo più su In2 con larghezze fino a 1,0 mm, 5 via [P]; nella v2 era 176 mm a 0,5 mm con 4 via da 0,2 mm, stima 0,18-0,34 Ω [E: MEMORY.md 21/12].

---

## 8. Ingresso RF FM/DAB (aggiunta)

- Rete montata = AN851 Fig. 1 / Tab. 1 (C20 33 pF, L1 18 nH, C22 2,7 pF, L2 120 nH, L3 22 nH), D5 ESD9L (0,5 pF); AN851 p. 17: i valori vanno identificati per ogni PCB [E: ricezione-dab-fm/ANALISI…; figure in ricezione-dab-fm/an851-fig1-rete-tabella1.png, an851-fig18-rete-raccomandata.png].
- Si4684: VHFI = ingresso LNA VHF, max 13 dBm; FM 76-108 MHz, DAB 168-240 MHz, IIP3 103 dBµV (LNA 5 dB); impedenza d'ingresso non data nel datasheet [E: Si4684 Rev 1.0].
- Traccia: RCA_ANT 4,9 mm, 0,172 mm su F.Cu sopra In1 GND a 0,1 mm, εr 4,5 [P]. Formule/calcolatori microstrip già raccolti [E: boardlab-i2s/2-ricerca.md R4; Clemson CVEL, KiCad transline]. La rete è molto più corta di λ/10 a 240 MHz (≈ 6 cm nel FR4) [I].
- Disturbi verso J2: il modello emissioni-openems misura proprio l'accoppiamento di ogni sorgente verso la porta ANT (J2) [E: README]. Keepout antenna 5 × 37 mm su tutti gli strati [P].

---

## 9. Dove va il report finale

- La documentazione delle schede sta in `Hardware/final/v2/v2.0/doc/` (PDF, bringup/, foto-hackster/, immagini/) [P: Mac]. La 2.4 ha solo `board/` (kicad, backup) e **nessuna cartella doc**; `Hardware/experimental/` non è ancora su GitHub main [P: Mac e API GitHub].
- Posto naturale per il report: `Hardware/experimental/v2/2.4/doc/simulazioni/` sul Mac [I]. Creazione della cartella e commit **solo con il sì di Michele**.

---

## 10. Riepilogo: cosa c'è e cosa manca per ogni simulazione

| # | Simulazione | Già pronto | Manca (dato o modello) |
|---|---|---|---|
| 0 | Tutte | PCB 2.4 letto, stackup, reti; Michele: zona GND da rimettere | **File 2.4 con la zona GND F/B/In2/In3 ripristinata** (lo fa il thread della 2.4, §1.1) |
| 1 | EMI 4 casi | openEMS + antenna + cavo + filtro USB + dBµV, risultati 2.1 per confronto | Nomi sorgenti da aggiornare; variante "senza cavo"; porta alimentazione J5 dopo U11; ampiezze S/PDIF (Tab. 64 ADAU) e PLT237; TPS22916 tR |
| 2 | USB occhio | usb-hs-si completo, maschere, parametri, risultati 2.1 | Nuova corsa A/B sul file 2.4; IBIS S31 non esiste (driver ideale 45 Ω); .s4p di L8 non pubblico |
| 3a | I2C | Specifica UM10204, lunghezze, pull-up | Ci dei 8 chip; velocità nel firmware; IBIS dei chip (esistono in genere, non scaricati) |
| 3b | SPI audio | Tempi Si4684, lunghezze, RC sulla scheda, IBIS ADAU (da scaricare) | Tab. 15 ADAU; IBIS Si4684 e S31 assenti |
| 3c | SPI U3 | Lunghezze, R55 | Tempi e IBIS W25Q128JV; velocità nel firmware |
| 4 | I2S | Tutta la ricerca BoardLab (tempi, metodi, guasti) | IBIS S31/Si4684/BT1058 assenti; Tab. 64 ADAU |
| 5 | Alimentazione | Correnti di picco, dati TPS63031/BQ25896/BOD, padne e KiPI trovati | Modello dinamico TPS63031 (TI, non verificato); lista condensatori 2.4; padne da installare su mikilab |
| 6 | RF | Rete AN851, geometria traccia, porta ANT nel modello | Impedenza d'ingresso VHFI (non pubblicata) |
