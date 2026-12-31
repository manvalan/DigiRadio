# Verifica SI della USB HS 480 Mb/s (v2.1)

Modello openEMS della coppia D+/D- J1 -> U15 -> L8 -> ESP32-S31 pad 40/41
dalla PCB `tools/emissioni-openems/pcb/Digiradio-v21-20261230-2242.kicad_pcb`
(sola lettura). Blocco A: J1..L8 ingresso (con GND_J1, L9, guscio J1);
blocco B: L8 uscita..pad 40/41. L8 e L9 entrano in post-elaborazione.

    python si_model.py pcb A out/A_e0 --exc 0 --threads 3
