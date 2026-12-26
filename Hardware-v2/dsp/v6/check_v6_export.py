"""Passo S5 del piano v6 (e v6.1): confronta l'export (PARAM.h) col contratto delle celle, senza SigmaStudio.
Uso: python -I check_v6_export.py export/DigiRadio_ADAU1452_v6_ADAU145xSchematic_0_PARAM.h
Esce con 1 se manca un blocco del contratto, se resta un blocco tolto o se un valore di difetto e' sbagliato."""
import re
import sys

REQUIRED = [
    'TRIM_RADIO_L', 'TRIM_RADIO_R', 'TRIM_BT_L', 'TRIM_BT_R', 'TRIM_ESP32_L', 'TRIM_ESP32_R',
    'INVOL_RADIO_L', 'INVOL_RADIO_R', 'INVOL_BT_L', 'INVOL_BT_R', 'INVOL_ESP32_L', 'INVOL_ESP32_R',
    'INMUTE_RADIO_L', 'INMUTE_RADIO_R', 'INMUTE_BT_L', 'INMUTE_BT_R', 'INMUTE_ESP32_L', 'INMUTE_ESP32_R',
    'INPUTMIX_L', 'INPUTMIX_R', 'MIXHEADROOM_L', 'MIXHEADROOM_R', 'SOURCEMUTE_L', 'SOURCEMUTE_R',
    'SUBSONIC', 'AUTOLEVEL', 'COMPRESSOR4B_L', 'COMPRESSOR4B_R', 'MAKEUP_L', 'MAKEUP_R',
    'EQ_A', 'EQ_B', 'EQFADE_A_L', 'EQFADE_A_R', 'EQFADE_B_L', 'EQFADE_B_R', 'ADAPTIVEEQ',
    'BASSBOOST_L', 'BASSBOOST_R', 'BYPASS_BASS', 'STEREOSPREAD', 'BYPASS_SPREAD', 'STEREOMATRIX',
    'DUCK_L', 'DUCK_R', 'BEEP', 'TEST_SELECT', 'TESTTONE', 'TESTNOISE', 'LOUDNESSLEVEL',
    'OUTMATRIX_BT', 'MASTERVOL_L', 'MASTERVOL_R', 'MUTE_L', 'MUTE_R', 'OUTEQ_BT', 'LIMITER_BT_L', 'LIMITER_BT_R',
    'OUTMATRIX_ESP', 'OUTVOL_ESP_L', 'OUTVOL_ESP_R', 'OUTMUTE_ESP_L', 'OUTMUTE_ESP_R', 'OUTEQ_ESP',
    'LIMITER_LINE_L', 'LIMITER_LINE_R',
    'OUTMATRIX_TOS', 'OUTVOL_TOS_L', 'OUTVOL_TOS_R', 'OUTMUTE_TOS_L', 'OUTMUTE_TOS_R', 'OUTEQ_TOS',
    'LIMITER_TOS_L', 'LIMITER_TOS_R', 'TOSLINKDELAY_L', 'TOSLINKDELAY_R',
    'METER_RADIO_L', 'METER_BT_L', 'METER_ESP32_L', 'METER_OUTBT_L', 'METER_OUTLINE_L', 'METER_OUTTOS_L',
    # v6.1
    'KWEIGHT', 'METER_LUFS_L', 'METER_LUFS_R', 'SPEC_31', 'SPEC_16000', 'METER_SPEC_31', 'METER_SPEC_16000',
    'DCWATCH_BT_L', 'DCWATCH_TOS_R', 'METER_DC_BT_L', 'METER_DC_TOS_R', 'PEAK_BT_L', 'PEAK_TOS_R',
    'METER_PEAK_BT_L', 'METER_PEAK_TOS_R', 'CHIME', 'CHIMETRIGGER', 'TESTSWEEP',
]
# celle che devono esistere per nome intero (non blocchi)
CELLS = ['MOD_OUTEQ_BT_STAGE7_B0_ADDR', 'MOD_TEST_SELECT_INDEX_ADDR']
REMOVED = ['SOURCE_SELECT', 'CHAIN_SELECT', 'BASSENHANCER', 'LIMITER_LINE_TOS']
# (cella, valore FIXPT atteso): esclusioni a 0, banco B chiuso, banco A aperto
DEFAULTS = {
    'MOD_BYPASS_BASS_INDEX': 0, 'MOD_BYPASS_SPREAD_INDEX': 0,
}


def main(path):
    text = open(path, encoding='utf8', errors='replace').read()
    names = set(re.findall(r'#define (MOD_[A-Z0-9_]+?)_COUNT', text))
    errors = []
    for block in REQUIRED:
        if not any(n == 'MOD_' + block or n.startswith('MOD_' + block + '_') for n in names):
            errors.append('manca ' + block)
    for cell in CELLS:
        if cell not in text:
            errors.append('manca la cella ' + cell)
    for block in REMOVED:
        if any(n.startswith('MOD_' + block) for n in names):
            errors.append('resta ' + block)
    for prefix, want in DEFAULTS.items():
        m = re.search(prefix + r'[A-Z_]*_FIXPT\s+0x([0-9A-Fa-f]+)', text)
        if m is None:
            errors.append('valore non trovato ' + prefix)
        elif int(m.group(1), 16) != want:
            errors.append(f'{prefix} vale 0x{m.group(1)}, atteso {want}')
    for e in errors:
        print(e)
    print('OK' if not errors else f'{len(errors)} problemi')
    return 1 if errors else 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1]))
