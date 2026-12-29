# igiRadio v2.1 case

Case della scheda v2.1, ricavato dal case v2 (`../../case`, versione con tasto
ON/OFF su BOOT1 e scritte sui fianchi). Il case v2 non è stato toccato.

Misure esterne 65,6 x 84,6 x 25 mm, come la v2: il contorno della scheda v2.1
è lo stesso (60 x 80 mm) e USB-C, TOSLINK, J3, RESET1, BOOT1 e LED D3 sono
nelle stesse posizioni.

## Cosa cambia rispetto al case v2

Dati presi da `../board/kicad/Digiradio.kicad_pcb` del 29/12 07:10.

| Elemento | v2 | v2.1 |
|---|---|---|
| Foro SMA (J2) sul lato sinistro | y 119,39 | y 135,49 (16,1 mm verso la batteria), 0,2 mm più dentro |
| Scritta ANT | sotto il vecchio foro | segue il foro |
| Costola sinistra centrale | 135-145 | 140,2-146,4 (tra U6 e SMA) |
| Costole destre | 166-176 e 140-150 | 171,2-176 e 141,2-152 (libere da R33 e R21 nuove) |
| Ganci lato sinistro | 3 (168, 135, 106) | 4 (168, 147, 124, 106): quello a 135 cadeva sull'SMA |
| Scritta sul fondo | igiRadio v2 | igiRadio v2.1 |

## Verifica

- Costole, LED e pulsanti contro i courtyard di tutti i componenti v2.1: nessuna interferenza.
- Gusci contro la scheda (STEP v2 con l'SMA spostato al posto v2.1), tra loro e con la batteria 755060 nei due versi: 0 mm³ di interferenza, solidi validi.
- Manca uno STEP della scheda v2.1 esportato da KiCad: quando c'è, si rifà il controllo su quello.

## File

| File | Contenuto |
|---|---|
| `igiradio_v21_case.3mf` | I due gusci sul piatto, filamenti come il case stampato (slot 4 bianco traslucido sopra, slot 3 nero sotto) |
| `stl/` | Gusci a un colore, orientati per la stampa |
| `step/` | Ogni parte, nelle coordinate dello STEP della scheda |
| `digiradio_v21_case.py` | Modello CadQuery che genera tutto: `python digiradio_v21_case.py .` |
| `check_fit_v21.py` | Controllo interferenze |
