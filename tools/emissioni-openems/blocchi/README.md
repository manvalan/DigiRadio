# Modello a blocchi per il placement v3

Il rame della v2.1 (PCB 28/12 14:59, commit 013e4e1f) viene tagliato in zone rettangolari, che si spostano o si specchiano rigidamente. GND diventa un piano pieno, In2 diventa una serie di rettangoli di alimentazione e le net fra le zone vengono ri-sbrogliate con un maze router su In2/In3.

Uso:

    python blocks.py layout/b5a_pwr_left.json OUT --pcb Digiradio-v21-1459.kicad_pcb --usb acp1k,he1k5
    python bandavg.py OUT/sparams.json risultati/b0.sparams.json

Validità (calibrazione su b0 contro il modello dettagliato): cavo entro 0,1 dB, U4 e U10 entro 1 dB, U5 e U11 fino a 6 dB. Il modello non vale per i bus.
