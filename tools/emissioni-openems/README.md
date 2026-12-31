# Simulazione openEMS dell'accoppiamento rumore -> antenna J2

Modello costruito direttamente dal `.kicad_pcb` (piani, via, piste di alimentazione,
condensatori/induttori/ferriti come elementi concentrati, antenna 60 cm su J2, cavo USB
1 m con caricatore). Porte: ANT (eccitata), CHARGER o USB_cm, nodi SW di U5/U11/U4/U10, S/PDIF.

Esempio (filtro USB v2.1: ACP3225-102 su VBUS/GND, BLM18HE152 sullo schermo):

    python build_model.py Digiradio.kicad_pcb runs/v21 --usb acp1k,he1k5 --steps 260000
    python compare.py v21          # legge runs/<nome>/sparams.json (percorso in compare.py)

`--dry` costruisce solo il modello. Serve openEMS con i moduli Python, numpy, shapely, matplotlib.
Risultati e resoconti: cartella di progetto emissioni/simulazione.

Bus (USB, SPI, I2C, I2S): due gruppi, perché le piste affiancate a 0,2 mm non si
separano sulla griglia di 0,5 mm. `--buses 1` (D+, SPI_SCLK, I2C_SCL, BCLK di BT, ESP32
e radio, con S/PDIF) e `--buses 2` (D-, SPI_MOSI, SCLK della flash, I2C_SDA, LRCLK BT,
senza S/PDIF). `check_bus.py <pcb> <gruppo>` elenca le reti troppo vicine.
