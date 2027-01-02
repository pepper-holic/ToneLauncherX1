// What a footswitch can control: MIDI CC number, name and values. Without values it is a range from 0 to 127
const TOGGLE = 'toggle';

const TONEX_FUNCTIONS = {
    'SCENE / BOOST': [
        [97, 'SCENE', { 0: '1', 1: '2', 2: '3' }],
        [96, 'BOOST', TOGGLE]
    ],
    'MAIN': [
        [102, 'GAIN'],
        [103, 'VOLUME'],
        [104, 'MODEL MIX'],
        [23, 'BASS'],
        [24, 'BASS HZ'],
        [25, 'MID'],
        [26, 'MID Q'],
        [27, 'MID HZ'],
        [28, 'TREBLE'],
        [29, 'TREBLE HZ'],
        [30, 'EQ POSITION'],
        [106, 'PRESENCE'],
        [107, 'DEPTH']
    ],
    'GATE': [
        [14, 'GATE POWER', TOGGLE],
        [15, 'GATE THRESHOLD'],
        [16, 'GATE RELEASE'],
        [17, 'GATE DEPTH'],
        [13, 'GATE POSITION', { 0: 'FIRST', 127: 'POST AMP' }]
    ],
    'COMP': [
        [18, 'COMP POWER', TOGGLE],
        [19, 'COMP THRESHOLD'],
        [20, 'COMP GAIN'],
        [21, 'COMP ATTACK'],
        [22, 'COMP POSITION', { 0: 'PRE AMP', 127: 'POST AMP' }]
    ],
    'VIR': [
        [108, 'VIR RESO'],
        [109, 'VIR MIC 1', { 0: 'COND', 1: 'DYN', 2: 'RBN' }],
        [110, 'VIR MIC 1 X'],
        [111, 'VIR MIC 1 Z'],
        [112, 'VIR MIC 2', { 0: 'COND', 1: 'DYN', 2: 'RBN' }],
        [113, 'VIR MIC 2 X'],
        [114, 'VIR MIC 2 Z'],
        [115, 'VIR BLEND']
    ],
    'MOD': [
        [32, 'MOD POWER', TOGGLE],
        [33, 'MOD TYPE', { 0: 'CHORUS', 1: 'TREMOLO', 2: 'PHASER', 3: 'FLANGER', 4: 'ROTARY' }],
        [31, 'MOD POSITION', { 0: 'PRE AMP', 127: 'POST AMP' }]
    ],
    'MOD / CHORUS': [
        [34, 'MOD CHORUS SYNC', TOGGLE],
        [35, 'MOD CHORUS RATE (TIMESIGN)'],
        [36, 'MOD CHORUS DEPTH'],
        [37, 'MOD CHORUS LEVEL']
    ],
    'MOD / TREMOLO': [
        [38, 'MOD TREMOLO SYNC', TOGGLE],
        [39, 'MOD TREMOLO RATE (TIMESIGN)'],
        [40, 'MOD TREMOLO SHAPE'],
        [41, 'MOD TREMOLO SPREAD'],
        [42, 'MOD TREMOLO LEVEL']
    ],
    'MOD / PHASER': [
        [43, 'MOD PHASER SYNC', TOGGLE],
        [44, 'MOD PHASER RATE (TIMESIGN)'],
        [45, 'MOD PHASER DEPTH'],
        [46, 'MOD PHASER LEVEL']
    ],
    'MOD / FLANGER': [
        [47, 'MOD FLANGER SYNC', TOGGLE],
        [48, 'MOD FLANGER RATE (TIMESIGN)'],
        [49, 'MOD FLANGER DEPTH'],
        [50, 'MOD FLANGER FEEDBACK'],
        [51, 'MOD FLANGER LEVEL']
    ],
    'MOD / ROTARY': [
        [52, 'MOD ROTARY SYNC', TOGGLE],
        [53, 'MOD ROTARY SPEED (TIMESIGN)'],
        [54, 'MOD ROTARY RADIUS'],
        [55, 'MOD ROTARY SPREAD'],
        [56, 'MOD ROTARY LEVEL']
    ],
    'DELAY': [
        [2, 'DELAY POWER', TOGGLE],
        [3, 'DELAY TYPE', { 0: 'DIGITAL', 1: 'TAPE' }],
        [1, 'DELAY POSITION', { 0: 'PRE AMP', 127: 'POST AMP' }]
    ],
    'DELAY / DIGITAL': [
        [4, 'DELAY DIGITAL SYNC', TOGGLE],
        [5, 'DELAY DIGITAL TIME (TIMESIGN)'],
        [6, 'DELAY DIGITAL FEEDBACK'],
        [7, 'DELAY DIGITAL MODE', { 0: 'NORMAL', 64: 'PING.PONG' }],
        [8, 'DELAY DIGITAL MIX']
    ],
    'DELAY / TAPE': [
        [91, 'DELAY TAPE SYNC', TOGGLE],
        [92, 'DELAY TAPE TIME (TIMESIGN)'],
        [93, 'DELAY TAPE FEEDBACK'],
        [94, 'DELAY TAPE MODE', { 0: 'NORMAL', 64: 'PING.PONG' }],
        [95, 'DELAY TAPE MIX']
    ],
    'REVERB': [
        [75, 'REVERB POWER', TOGGLE],
        [85, 'REVERB TYPE', { 0: 'SPRING 1', 1: 'SPRING 2', 2: 'SPRING 3', 3: 'SPRING 4', 4: 'ROOM', 5: 'PLATE' }],
        [84, 'REVERB POSITION', { 0: 'POST AMP', 127: 'LAST' }]
    ],
    'REVERB / SPRING 1': [
        [59, 'REVERB SPRING 1 TIME'],
        [60, 'REVERB SPRING 1 PRE.DELAY'],
        [61, 'REVERB SPRING 1 COLOR'],
        [62, 'REVERB SPRING 1 MIX']
    ],
    'REVERB / SPRING 2': [
        [63, 'REVERB SPRING 2 TIME'],
        [64, 'REVERB SPRING 2 PRE.DELAY'],
        [65, 'REVERB SPRING 2 COLOR'],
        [66, 'REVERB SPRING 2 MIX']
    ],
    'REVERB / SPRING 3': [
        [67, 'REVERB SPRING 3 TIME'],
        [68, 'REVERB SPRING 3 PRE.DELAY'],
        [69, 'REVERB SPRING 3 COLOR'],
        [70, 'REVERB SPRING 3 MIX']
    ],
    'REVERB / SPRING 4': [
        [80, 'REVERB SPRING 4 TIME'],
        [81, 'REVERB SPRING 4 PRE.DELAY'],
        [82, 'REVERB SPRING 4 COLOR'],
        [83, 'REVERB SPRING 4 MIX']
    ],
    'REVERB / ROOM': [
        [71, 'REVERB ROOM TIME'],
        [72, 'REVERB ROOM PRE.DELAY'],
        [73, 'REVERB ROOM COLOR'],
        [74, 'REVERB ROOM MIX']
    ],
    'REVERB / PLATE': [
        [76, 'REVERB PLATE TIME'],
        [77, 'REVERB PLATE PRE.DELAY'],
        [78, 'REVERB PLATE COLOR'],
        [79, 'REVERB PLATE MIX']
    ],
    'GLOBAL': [
        [0, 'MIDI PATCH BANK', { 0: '000', 1: '001' }],
        [86, 'PRESET DOWN', TOGGLE],
        [87, 'PRESET UP', TOGGLE],
        [88, 'BPM'],
        [10, 'TAP TEMPO', TOGGLE],
        [116, 'INPUT TRIM'],
        [117, 'CABSIM BYPASS', TOGGLE],
        [118, 'TEMPO SOURCE', TOGGLE],
        [119, 'TUNING REFERENCE'],
        [122, 'GLOBAL VOLUME'],
        [127, 'SET PRESET']
    ]
};
