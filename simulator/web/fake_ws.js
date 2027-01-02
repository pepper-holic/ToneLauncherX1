// Replaces the controller's WebSocket. Logs what the page sends in window.simSent
(function () {
    const PRESET_COUNT = 20;
    const NAMES = ['Clean Twin', 'Edge of Breakup', 'Vintage Crunch', 'British Lead', 'High Gain Rhythm', 'Modern Heavy', 'Bright Chime'];
    const range = (count, value) => Array.from({ length: count }, (_, i) => value(i));

    const config = {
        BT_MODE: 1, BT_CHOC_EN: 1, BT_MD1_EN: 1, BT_CUST_EN: 0, BT_CUST_NAME: '', BT_PERIPH_NAME: 'TnxBT',
        TOGGLE_BYPASS: 0, LOOP_AROUND: 0, S_MIDI_EN: 0, S_MIDI_CH: 1, MIDI_FEEDBACK: 0, BT_MIDI_CC: 0, FOOTSW_MODE: 0,
        WIFI_MODE: 0, WIFI_POWER: 0, WIFI_SSID: 'TonexConfig', MDNS_NAME: 'tonex',
        SCREEN_ROT: 0, PRESET_SLOT: 3, HIGH_TCH_SNS: 0, DISABLE_BPM: 0, TONE_SYNC: 0,
        EXTFS_PS_LAYOUT: 0, SX1509_ADDR: 113, LCDPAN_CLOCK: 160, LCDPAN_PORCH: 8,
        PRESET_ORDER: range(PRESET_COUNT, i => i), PRESET_COLORS: range(PRESET_COUNT, () => '#00ff00'), PC_MAP: range(128, i => Math.min(i, PRESET_COUNT - 1))
    };
    const addSwitches = (prefix, count) => {
        for (let i = 1; i <= count; i++) {
            Object.assign(config, { [`${prefix}_ES${i}_SW`]: 255, [`${prefix}_ES${i}_CC`]: 0, [`${prefix}_ES${i}_V1`]: 0, [`${prefix}_ES${i}_V2`]: 0 });
        }
    };
    addSwitches('EXTFS', 8);
    addSwitches('INTFS', 4);

    const replies = {
        GETMODELLERDATA: () => ({ MAX_PRESETS: PRESET_COUNT, START_PRESET: 1 }),
        GETSYNCCOMPLETE: () => ({ SYNC: 1 }),
        GETCONFIG: () => config,
        GETEVENTS: () => ({
            START: 12,
            CRASH: { START: 9, TEXT: '0.1.3 1a2b3c4d5 | Dsp | LoadProhibited | 3725 s | 0x4200abcd 0x42001234' },
            MEMORY: { INTERNAL: 45000, BLOCK: 31000, EXTERNAL: 2100000, STACK: 1200, TASK: 'Dsp' },
            EVENTS: [{ TYPE: 4, VALUE: 2, COUNT: 1, START: 12, SECONDS: 4 }, { TYPE: 1, VALUE: 0, COUNT: 1, START: 12, SECONDS: 0 }, { TYPE: 12, VALUE: 0, COUNT: 3, START: 9, SECONDS: 3725 }, { TYPE: 77, VALUE: 0, COUNT: 1, START: 2, SECONDS: 60 }] }),
        GETEXTRAS: () => ({ PC_MAP: range(128, i => i), SKINS: range(PRESET_COUNT, i => i), TEXTS: range(PRESET_COUNT, i => (i === 2 ? '솔로용 "크런치"' : '')), FAVORITES: range(PRESET_COUNT, i => (i < 2 ? 1 : 0)), SETLIST: [4, 0, 2] }),
        GETSETLISTS: () => ({ SELECTED: 0, LISTS: window.simSetlists }),
        SETSETLIST: ({ LIST, NAME, SONGS }) => {
            window.simSetlists = window.simSetlists.with(LIST, { NAME, SONGS });
            return null;
        },
        GETTONESTATE: () => ({ PRESETS: PRESET_COUNT, SAVED: 1, READING: 0, STORED: window.simSent.some(({ CMD }) => CMD === 'SAVETONES') ? (window.simStoreResult ?? 1) : 0, COUNT: window.simSent.filter(({ CMD }) => CMD === 'BACKUPTONES').length }),
        GETTONES: ({ PRESET }) => ({ OK: 1, PRESET, NAME: `Preset ${PRESET + 1}`, TONE: range(100, i => i / 8), SCENES: [range(100, i => i), [], []] }),
        SETTONES: () => ({ OK: 1 }),
        GETPRESETNAMES: () => ({ PRESET_NAMES: Object.fromEntries(range(PRESET_COUNT, i => [i, `${i + 1}: ${NAMES[i] || `Preset ${i + 1}`}`])) })
    };

    window.simSetlists = [
        { NAME: 'Saturday', SONGS: [{ PRESET: 4, SCENE: 1, BPM: 128, BOOST: 2, TITLE: 'Opener' }, { PRESET: 0, SCENE: 0, BPM: 0, BOOST: 0, TITLE: '' }, { PRESET: 2, SCENE: 3, BPM: 92, BOOST: 0, TITLE: 'Slow Blues' }] },
        ...range(3, () => ({ NAME: '', SONGS: [] }))];
    window.simSent = [];
    window.WebSocket = class {
        constructor() {
            setTimeout(() => this.onopen({}), 50);
        }

        send(text) {
            const message = JSON.parse(text);
            window.simSent.push(message);
            const reply = replies[message.CMD]?.(message);
            if (reply) {
                setTimeout(() => this.onmessage({ data: JSON.stringify({ CMD: message.CMD, ...reply }) }), 20);
            }
        }
    };
})();
