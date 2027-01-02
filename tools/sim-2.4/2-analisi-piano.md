# Simulazioni della scheda 2.4: analisi e piano (fasi 3 e 4)

2/1/2027, thread "Analizzare le simulazioni della 2.4". Viene da [1-ricerca.md](1-ricerca.md), che ha solo fonti e dati. Qui: recap, brainstorm su 3 livelli per ogni punto, piano delle corse. Le corse girano **solo su mikilab**. Il PCB non si tocca.

Etichette: **[M]** misurato su una scheda vera · **[F]** letto dal firmware · **[P]** letto dal PCB · **[C]** calcolato qui a mano (livello 1, ±15 %) · **[S]** da simulare.

---

## 0. Obiettivo

Sapere, prima di ordinare la 2.4, se:
1. il rumore che la scheda porta all'antenna resta sotto il livello che disturba FM e DAB, nei quattro casi USB collegata/staccata × ottica accesa/spenta;
2. la USB passa l'occhio HS a 480 Mb/s con margine;
3. I2C, SPI audio e SPI della memoria U3 hanno fronti, tempi e carichi dentro le specifiche dei chip, alle velocità vere del firmware;
4. le linee I2S arrivano pulite (niente doppi fronti sui clock, tempi rispettati);
5. (aggiunta) l'alimentazione regge i picchi del Wi-Fi e la caduta DC su V_USB/VSYS/3V3 è accettabile;
6. (aggiunta) la rete d'ingresso RF e la traccia d'antenna sono come previsto, e i disturbi verso J2 sono quelli del punto 1.

Ogni punto finisce con un verdetto: **PASSA** (con margine numerico), **AL LIMITE** (margine < 20 %), **NON PASSA**, più cosa cambiare.

---

## 1. Recap: cosa sappiamo già

**La scheda 2.4 [P]**
- File del Mac `Hardware/experimental/v2/2.4/board/kicad/Digiradio.kicad_pcb`. Letto alle 18:05 (md5 f9eab9a5…), poi risalvato alle 18:10 (thermal e due piste GND_J1): si simula **l'ultimo salvataggio**, con md5 riletto al momento della copia.
- Zona GND rimessa: F.Cu ≈ 1 785 mm², B.Cu ≈ 3 335, In3 ≈ 3 172, In2 solo nei vuoti (≈ 23 mm²; lo strato resta di alimentazione), In1 4 088 e In4 3 833 pieni.
- Rame USB identico alla 2.1/2.2. Nuovi U23 PCAL6416A e U11 TPS22916C (alimentazione di J5 con OPT_ENABLE). I2C più lungo (≈ 245 mm per linea).

**Velocità vere del firmware (candidata v0.14.6) [F]**
| Bus | Velocità | Dove nel codice |
|---|---|---|
| I2C | 100 kHz | `platform_shell/bus_constants.hpp` kI2cSclHz |
| SPI Si4684 | 10 MHz | `radio_shell/radio_board_constants.hpp` |
| SPI ADAU1452 | 2,5 MHz | `dsp_core/adau_spi_device.hpp` kAdauSpiClock |
| SPI U3 | 10 → 5 → 1 MHz (la prima che risponde) | `storage_shell/u3_bus_constants.hpp` |
| I2S | BCLK 3,072 MHz, LRCLK 48 kHz | [M] scheda 1, 21/12 |
| S/PDIF | 6,144 MHz di cella (bifase a 48 kHz) | [C] |
| USB | 480 Mb/s | [M] scheda 1 e 2, 1/1 |

**Risultati precedenti (2.1/2.2, stesso strumento) [S già fatto]**
- Rumore all'antenna p21: FM 19,0 / DAB 20,3 dBµV, dominato da S/PDIF (18,6/20,1); cavo con filtro 8,6/5,5; obiettivo FM −19, DAB −4 dBµV. Precisione del modello ±3 dB relativa, ±6 dB assoluta.
- Lezione p4_b: togliere lo smorzamento del cavo alza le risonanze della scheda di 9-12 dB in DAB. Quindi il caso **USB staccata non è per forza il migliore**: va simulato.
- USB HS 2.1: 17 casi passano, margine RX 68-108 mV, TX 80-92 mV; Sdd11 −21 dB a 480 MHz.
- Bus a clock continuo nel modello = ≈ 40 dB pessimista rispetto al traffico reale (SPI a riposo, duty ≈ 5·10⁻⁵) [M 29/12].

**Prove sulle schede v2 [M]**
- SPI Si4684 a 10 MHz funziona sulle v2, **ma sulle v2 SCLK e MOSI avevano solo 33 Ω**. Il filtro 150 Ω + 15 pF c'è dalla 2.1 in poi e **non è mai stato provato su una scheda vera**.
- USB 480 Mb/s funziona sulla v2 (stesso rame USB della 2.4, meno la GND esterna).
- I2S ESP32, BT1058, Si4684 ↔ ADAU funzionano sulla v2 (dopo i ponti di saldatura rimossi).

---

## 2. Brainstorm su 3 livelli

I tre livelli sono gli stessi per tutti i punti:
- **Livello 1, calcolo a mano**: formule (impedenza, RC, budget di tempo). Minuti. Dice dove guardare.
- **Livello 2, circuito**: linee di trasmissione ricavate dal PCB (lunghezza per strato, via, stub), driver e carichi a modello comportamentale o IBIS dove esiste, risposta nel tempo e occhio. Python (scikit-rf + simulazione nel tempo) o ngspice. Minuti o ore.
- **Livello 3, onda piena**: openEMS sul rame vero. Ore. Serve dove contano la geometria 3D e il ritorno di corrente (EMI, USB).

### 2.1 EMI, quattro casi

- **L1.** Le sorgenti restano quelle della 2.2 (regolatori U5, U4, U10, S/PDIF, cavo). Con l'ottica spenta sparisce la prima sorgente (S/PDIF ≈ 20 dBµV): il totale atteso scende di ≈ 5-8 dB e diventa dominato dal cavo in FM. La zona GND rimessa su F/B/In3 dovrebbe essere vicina alla 2.2, che l'aveva.
- **L2.** Non serve: il percorso verso l'antenna è 3D.
- **L3 (scelto).** `emissioni-openems` adattato alla 2.4. Una corsa dà l'accoppiamento da tutte le porte verso l'antenna (reciprocità), quindi i casi sono di geometria, non di sorgente:
  - **Cavo sì / cavo no.** "USB collegata" = cavo 1 m + caricatore con filtro L9/L10 montato (`--usb acp1k,he1k5`). "USB staccata" = nessun filo su J1; la scheda è a batteria, la porta U10 (caricatore) si spegne perché il BQ25896 non commuta.
  - **Ottica accesa / spenta.** Accesa: porta S/PDIF attiva e porta sull'alimentazione di J5 dopo U11 (rumore d'alimentazione del PLT237), U11 chiuso (RON piccola verso 3V3_AUDIO). Spenta: nessuna porta S/PDIF (TX_PWR=0), U11 aperto (J5 VCC scaricato a massa tramite il QOD della versione C).
  - **Bus** in due gruppi separati (`--buses 1`, `--buses 2`) come nella 2.1, con cavo e senza cavo. Per i bus si danno due numeri: clock continuo (caso peggiore) e duty reale misurato.
- **Rischi del modello.** Il cavo è un filo, il caricatore una scatola: lo dichiaro. La GND su In2 è quasi nulla: va controllato che il costruttore del modello non la unisca alle zone di alimentazione (priorità delle zone).

### 2.2 USB HS

- **L1.** Rame uguale alla 2.1 → attesi gli stessi margini. La GND su F.Cu accanto alle piste USB (coplanare) abbassa un po' l'impedenza differenziale: da controllare che resti in 90 Ω ±10 %.
- **L2.** Possibile solo con S-parametri estratti; non aggiunge nulla al L3.
- **L3 (scelto).** `usb-hs-si`: blocchi A (J1…L8) e B (L8…pad 40/41) rifatti sul file 2.4, L8/L9 in post, S mixed-mode, TDR, occhio contro Template 1 (TX) e 4 (RX), driver 45 Ω ideale (IBIS dell'S31 non esiste). Casi: cavo corto/lungo come nella 2.1, L9 montato. Confronto diretto con i risultati 2.1 come taratura (la v2 enumera davvero a 480).

### 2.3 I2C

- **L1 [C].** Capacità delle piste: SCL 243 mm (In3 182 mm a ≈ 0,15 pF/mm, esterni 62 mm a ≈ 0,115 pF/mm) + 9 via ≈ **39 pF**; SDA ≈ 39 pF. Pin: 9 dispositivi × 2-10 pF → 20-90 pF. Totale **≈ 60-130 pF**, sotto i 400 pF della specifica. Tempo di salita con 2,2 kΩ: tr = 0,847 · R · C = **110-240 ns**, contro 1 000 ns ammessi a 100 kHz (e 300 ns a 400 kHz: passa anche in Fast mode). Pull-up minimo (3 mA a 0,4 V) = 970 Ω: 2,2 kΩ va bene.
- **L2 (scelto).** Rete RC distribuita con i tratti veri del PCB, capacità di pin dai datasheet (da leggere, oggi mancano), VOL dei dispositivi. Si misurano tr, tf, VIL/VIH a ogni pin, rumore di diafonia da SCLK SPI e clock I2S dove corrono vicini. Occhio a 100 e 400 kHz (margine).
- **L3.** Non serve (le frequenze sono basse).

### 2.4 SPI audio (Si4684 + ADAU1452, condiviso)

- **L1 [C].** SCLK: dopo R49 150 Ω c'è C77 15 pF verso GND sul lato linea [P: R49 pad 2 e C77 pad 2 = SPI_SCLK], poi 145 mm di pista (≈ 20 pF) e due carichi (≈ 7 pF). Carico totale ≈ **42 pF** contro i **50 pF massimi del Si4684**. Costante di tempo ≈ (45 Ω driver + 150 Ω) × 42 pF ≈ 8 ns, fronte 10-90 % ≈ **18 ns** contro **≤ 20 ns** richiesti dal Si4684 sugli ingressi. **Al limite.** Stesso discorso per MOSI (R53 + C86).
- **Budget MISO a 10 MHz (modo 0) [C].** Metà periodo 50 ns. SCLK arriva al Si4684 ≈ 6 ns dopo (RC), il Si4684 risponde in ≤ 20 ns, 1 ns di volo, ≈ 2 ns di fronte: restano ≈ **21 ns** per il ritardo d'ingresso dell'ESP32 (matrice GPIO, valore per l'S31 non pubblicato) più il suo setup. Sulle v2 (senza RC) funziona; nella 2.4 il margine cala di ≈ 6 ns.
- **L2 (scelto).** Linee dal PCB, driver ESP32 a 20 mA (comportamentale: l'IBIS non c'è), ingressi Si4684/ADAU (IBIS ADAU esiste, Si4684 no). Si misurano: fronti a U8.30 e U13.31, carico visto, ringing sugli stub verso TP5/TP6, budget MISO con il ritardo d'ingresso ESP32 spazzato da 0 a 30 ns. Varianti: 150 Ω + 15 pF (oggi), 150 Ω senza C, 100 Ω + 10 pF, 33 Ω (come v2). Per ognuna: fronte e dB di emissione (dal punto 2.1). Occhio di MOSI e MISO con dati casuali a 10 MHz.
- **ADAU a 2,5 MHz:** margini ampi già a L1; lo verifico nella stessa corsa.

### 2.5 SPI della memoria U3

- **L1 [C].** 31 mm su F.Cu (≈ 0,2 ns di volo). Con fronti di ≈ 1-2 ns la linea è corta (lunghezza critica ≈ 80 mm): la posizione di R55 vicino alla memoria, anziché al driver, conta poco. 10 MHz sono lontani dai 133 MHz del W25Q128JV.
- **L2 (scelto, breve).** Stessa catena del punto 2.4 per SCLK e MISO; controllo di overshoot sotto i limiti assoluti dei pin.

### 2.6 I2S

- **L1 [C].** A 3,072 MHz il mezzo periodo è 163 ns: i tempi (ADAU tSODS ≤ 35 ns alla forza più bassa, Si4684 DOUT ≤ 10 ns) passano con molto margine. Il rischio vero è la **forma dei clock**: BCLK e LRCLK del BT1058 fanno 92-102 mm su In3 con un ramo verso due pin dell'ADAU (U13.40 e .60). Con fronti veloci ("fast slew") la lunghezza critica è ≈ 80-150 mm: possibile gradino a metà fronte, cioè un doppio conteggio del clock. Le resistenze R42-R44 del Si4684 stanno dal lato ADAU (ricevitore), non dal lato di chi trasmette. S/PDIF ha R56 dal lato di J5 (ricevitore).
- **Nota GND In3.** Ora la GND corre a 0,25 mm dalle piste I2S da 0,116 mm: l'impedenza scende di qualche ohm rispetto alla stripline pura (da calcolare con la sezione vera).
- **L2 (scelto).** Per ogni linea I2S (BT, ESP32, Si4684, S/PDIF): driver alle forze del progetto DSP (lowest drive/fast slew per l'ADAU; Si4684 e BT1058 comportamentali), linee dal PCB con i rami, resistenze nella posizione vera. Si misurano monotonicità dei fronti ai pin, overshoot/undershoot, tempi di setup/hold al ricevitore, occhio dei dati. Diafonia BCLK → SDATA sulle coppie vicine.
- **L3.** Non serve per la SI; le emissioni dei clock I2S sono nel punto 2.1 (gruppi bus).

### 2.7 Alimentazione (aggiunta)

- **L1 [C].** Piano In2 (alimentazione) a 0,1 mm da In3, che ora ha la GND: la capacità fra i due piani torna alta (ordine di 10 nF sulla superficie comune), buona per il rumore sopra 100 MHz. Picco Wi-Fi 375 mA a ≈ 25 mA/µs.
- **L2 (scelto).** (a) **Caduta DC** con padne (FEM 2,5D su KiCad) su una **copia** del progetto su mikilab, con le direttive di corrente messe solo nella copia: V_USB a 1,5 A (limite BQ), VSYS a 1,2 A, 3V3_DIGITAL a 0,45 A, 3V3_AUDIO e 1V2 ai consumi stimati. (b) **Impedenza del PDN** di 3V3_DIGITAL da 10 kHz a 500 MHz: condensatori veri del PCB con ESL/ESR, capacità fra i piani, confronto con l'impedenza obiettivo (3 % di 3,3 V / 0,35 A ≈ 0,28 Ω). (c) **Transitorio** 3V3 al picco Wi-Fi: con il modello TI del TPS63031 se è scaricabile da mikilab, altrimenti con la risposta delle figure del datasheet; confronto con la soglia del brownout dell'S31.
- **L3.** Non serve.

### 2.8 Ingresso RF (aggiunta)

- **L1 [C].** RCA_ANT 4,9 mm, larga 0,172 mm su F.Cu sopra In1 a 0,1 mm: **≈ 47 Ω**, lunga 1/250 della lunghezza d'onda a 240 MHz: elettricamente trascurabile.
- **L2 (scelto).** Rete AN851 (C20, L1, C22, L2, L3, D5 0,5 pF) con le capacità dei pad dal PCB: trasferimento antenna → VHFI in FM e DAB, con antenna filare da 60 cm (impedenza da modello) e con 50 Ω. Dice se la rete è centrata per questa scheda.
- **L3.** Il rumore verso J2 è già nel punto 2.1.

### 2.9 Aggiunte mie

1. **Continuità dei piani di riferimento.** Script sul PCB: per ogni pista su In3, quali tratti passano sopra un taglio delle zone di In2 (3V3_DIGITAL/AUDIO/BT1058). Lì il ritorno fa un giro largo. Elenco con lunghezze; le linee più veloci (SPI SCLK, BCLK, S/PDIF) in testa.
2. **Diafonia.** Elenco delle coppie di piste parallele con distanza e lunghezza in comune (`check_bus.py` esteso), e simulazione delle peggiori.
3. **Confronto 2.2 → 2.4** per ogni numero, così si vede cosa hanno cambiato U11/U23 e la GND.

---

## 3. Piano delle corse (mikilab)

Velocità di mikilab ≈ 119 MC/s: 1,3-2,5 h per corsa openEMS. Tutto in coda con `systemd-run --user`, una corsa alla volta.

| # | Corsa | Strumento | Tempo stimato | Dipende da |
|---|---|---|---|---|
| 0 | Copia del PCB 18:10 su mikilab, md5, controllo zone (GND F/B/In3 presente) | script | 5 min | mikilab acceso |
| 1 | Adattamento `emissioni-openems` alla 2.4: nomi sorgenti (U11 non è più un regolatore, U4 SW rinominato, MOSI su R53), opzione `--usb none`, porta J5_VCC dopo U11, interruttore U11 aperto/chiuso; prova `--dry` e `check_short.py` | codice | 1-2 h | 0 |
| 2 | E1 cavo + ottica accesa | openEMS | 2 h | 1 |
| 3 | E2 cavo + ottica spenta | openEMS | 2 h | 1 |
| 4 | E3 senza cavo + ottica accesa | openEMS | 2 h | 1 |
| 5 | E4 senza cavo + ottica spenta | openEMS | 2 h | 1 |
| 6-9 | Bus gruppo 1 e 2, con cavo e senza cavo | openEMS | 8 h | 1 |
| 10 | Conversione in dBµV (stima_sorgenti aggiornato), tabelle 4 casi, confronto 2.2 | script | 1 h | 2-9 |
| 11 | USB: blocchi A e B sul file 2.4, post, occhio T1/T4, TDR, confronto 2.1 | usb-hs-si | 6-8 h | 0 |
| 12 | Modelli di linea dal PCB (tratti per strato, via, rami) per I2C, SPI, U3, I2S; Z0 dalla sezione vera (GND coplanare su In3 e F.Cu) | script nuovo | 2 h | 0 |
| 13 | I2C: RC distribuito, tr/tf, occhio 100/400 kHz | script | 1 h | 12 |
| 14 | SPI audio + U3: fronti, carico, budget MISO, 4 varianti RC, occhio | script | 2 h | 12 |
| 15 | I2S + S/PDIF: fronti, monotonicità, tempi, diafonia, occhio dei dati | script | 2 h | 12 |
| 16 | Alimentazione: padne su copia, PDN 3V3, transitorio Wi-Fi | padne + script | 3 h | 0 |
| 17 | RF: rete AN851 con parassiti | script | 30 min | 12 |
| 18 | Piani di riferimento e diafonia (aggiunte §2.9) | script | 1 h | 0 |
| 19 | Report finale con figure | — | 2 h | tutto |

Totale ≈ 30-35 h di macchina, in gran parte openEMS. Ordine: 0 → 1 → parte la coda openEMS (2-9, 11) in sottofondo; mentre gira faccio 12-18, che sono leggeri e non rallentano la coda se lanciati con `nice`.

**Taratura e onestà dei numeri.** Ogni risultato si confronta con la stessa corsa sulla 2.2 (EMI, USB) o con la v2 misurata (SPI 10 MHz con 33 Ω, I2S, USB 480). Dove manca un modello (IBIS di ESP32-S31, Si4684, BT1058; capacità d'ingresso del Si4684) uso un modello comportamentale con valori peggiori e lo scrivo accanto al risultato.

**Dati da leggere prima delle corse 13-15** (da mikilab, dove i datasheet si scaricano): capacità dei pin di PCAL6416A, INA226, TMP1075, TMP461, MAX17048, BQ25896, 24AA025E64; Tab. 15 e 64 dell'ADAU1452; IBIS ADAU1452; tempi AC del W25Q128JV; TPS22916 tON/RON; modello TI del TPS63031.

**Codice.** Gli strumenti adattati vanno sul ramo `claude/project-thread-t8nxc5` di digiradio (non su main). I risultati grezzi restano su mikilab in `~/claude/sim-2.4/`.

**Report.** Un solo documento con figure (occhi, fronti, spettri, tabelle 4 casi), verdetto per punto e lista di modifiche proposte. Va in `Hardware/experimental/v2/2.4/doc/simulazioni/` **solo col tuo sì**.

---

## 4. Cosa già si vede dall'analisi (da confermare con le corse)

1. **SPI SCLK/MOSI verso il Si4684 probabilmente al limite** con il filtro 150 Ω + 15 pF: fronte ≈ 18 ns contro ≤ 20 ns, carico ≈ 42 pF contro 50 pF, margine MISO ridotto di ≈ 6 ns. Il filtro è nuovo dalla 2.1 e non è mai stato provato su una scheda. La corsa 14 dice quale valore tiene insieme emissioni e tempi.
2. **I2C va bene** anche con 245 mm e 9 dispositivi (tr ≈ 110-240 ns contro 1 000 ns).
3. **Ottica spenta** dovrebbe togliere la prima sorgente di rumore: il caso da guardare diventa il cavo USB in FM.
4. **USB staccata** non è per forza migliore in DAB: il cavo smorzava le risonanze della scheda (p4_b, +9-12 dB senza smorzamento).
