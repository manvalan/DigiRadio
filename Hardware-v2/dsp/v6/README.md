# DigiRadio v2: programma ADAU1452 v6 (mixer, EQ a preset, strisce d'uscita)

Script che costruisce il progetto SigmaStudio+ 3.4 `DigiRadio_ADAU1452_v6.ssprj`. Piano approvato da Michele il
24/12/2026: `firmware-certified/elementi/programma-dsp-v6.md` nella cartella del progetto.

**Stato:** compilato il 24/12/2026 sul portatile con SigmaStudio+ 3.4 (`--ip 127.0.0.1`, nessun target in ascolto):
0 errori, 2 avvisi della libreria RMS4BandCompressor (gli stessi del v5.1), cicli 43%, PM 35%, DM0 8%, DM1 75%
(15288/20480), 2051 istruzioni. `check_v6_export.py` dice `OK`; nessuna riga `ATTENZIONE`. `--limitatori` non usato.
`SPDIF_TX_EN` non compare fra i registri scritti all'avvio: resta il valore di reset (spento), il firmware mette TXEN = 1.
Nessun programma v6 è stato caricato su un DSP: si carica solo col sì
scritto di Michele, e mai sulla scheda 3.

## Cosa cambia rispetto al v5.1
- `Source_Select` diventa un mixer: per ogni canale d'ingresso `InVol_*` e `InMute_*` con rampa HW, poi
  `InputMix_L/R` (6 incroci ciascuno) e `MixHeadroom_L/R`. `Trim_*` e i misuratori d'ingresso restano.
- Passa-alto `Subsonic` (Butterworth 4° ordine, 25 Hz) in un blocco proprio.
- EQ su due banchi `EQ_A`/`EQ_B` (10 stadi doppia precisione, tipo 13) con `EqFade_A/B_L/R` ed `EqSum_L/R`:
  il firmware scrive il preset nel banco muto e sfuma.
- Super Bass tolto; `BassPad`/`BassBoost`/`BassMakeup` e `StereoSpread` con le esclusioni `Bypass_Bass`,
  `Bypass_Spread` (0 = esclusa, difetto).
- Tre strisce d'uscita uguali: `OutMatrix_*`, volume e muto per canale (`MasterVol`/`Mute` per la cassa BT,
  `OutVol_ESP/TOS`, `OutMute_ESP/TOS`), `OutEQ_*` (4 stadi), limitatore (`Limiter_BT`, `Limiter_Line` per
  l'ESP32, `Limiter_TOS`), misuratori `Meter_OutBT/OutLine/OutTOS`.
- TOSLINK spenta di difetto: `SPDIF_TX_EN` = Disabled.

## Domani sul portatile (passi del piano, sezione 7)
1. SigmaStudio+ 3.4 con lo scripting attivo (porta 9090), `pip install thrift`, client Python sul `PYTHONPATH`.
2. Facoltativo: trascinare un Limiter su una tela vuota e lanciare `--scopri` per leggere il nome del pin
   `ActiveInactive`; se è quello, aggiungere `--limitatori` al passo 3.
3. `python build_digiradio_adau1452_v6.py --ip <IP della radio> --compile` (compila ed esporta, non scarica).
   Le righe `ATTENZIONE` dicono quali proprietà non esistono con quel nome.
4. Controlli: 0 errori, cicli ≤ 55%, PM ≤ 50%, DM1 ≤ 90% nel `compiler_output.log`.
5. `python -I check_v6_export.py export/DigiRadio_ADAU1452_v6_ADAU145xSchematic_0_PARAM.h` deve dire `OK`.
6. Commit di progetto, `export/` e cartella del compilatore su questo ramo.

## v6.1 (24/12 sera, scelta di Michele: tutte e 8 le funzioni in più)
Lo script aggiunge: `DcWatch_*` + `Meter_Dc_*` (DC per canale d'uscita), `Peak_*` + `Meter_Peak_*` (picco tenuto),
`KWeight` + `Meter_Lufs_L/R` (loudness BS.1770), `Spec_<f>` + `Meter_Spec_<f>` (10 bande ISO), `Chime` + `ChimeTrigger`
(terzo ingresso di `DuckMix`), `TestSweep` (posizione 3 di `Test_Select`), `OutEQ_BT` a 8 stadi. Il silenzio prolungato lo
decide il firmware coi misuratori d'uscita.

**Prima di ricompilare:** i blocchi `EnvelopePeak`, `ChimeFrequencyLinear` e `SweepLookUpSine` non sono mai stati usati e
i loro nomi di classe e di pin sono dedotti (dizionario `NUOVI` in testa allo script). Trascinarne uno di ciascuno su una tela
vuota, lanciare `--scopri`, correggere `NUOVI` se serve, poi ricompilare come sopra. Se un nome è sbagliato lo script si ferma
prima di salvare. Criterio: cicli ≤ 55% (stima circa 49%).

**Compilato il 24/12 sera (v6.1)** sul portatile, `--ip 127.0.0.1` senza target, nessun download: 0 errori, i soliti 2 avvisi
di RMS4BandCompressor, cicli 51%, PM 43% (3566/8192, 2513 istruzioni), DM0 10%, DM1 76% (15502/20480); `check_v6_export.py`
dice `OK`, nessuna riga `ATTENZIONE`. Nomi letti con `GetAllPlugins('Algorithms')` e `GetPinCollections` (al posto del
trascinamento con `--scopri`): `EnvelopePeak_v1.0.0.0` (pin `Input`/`Output`), `SweepLookUpSine_v1.0.0.0` (pin `Output`,
150-10000 Hz di difetto, celle `MOD_TESTSWEEP_*`). `ChimeFrequencyLinear` non esiste: si usa `ChimeFreq_v1.0.0.0` (pin
`EnableDisableChime`/`ChimeOutput`, curva di 5 punti di frequenza, celle `MOD_CHIME_*`); in alternativa la libreria ha
`ChimeFreqGain` e `ChimeFreqGainContinuousPlay`, con anche la curva di guadagno.
