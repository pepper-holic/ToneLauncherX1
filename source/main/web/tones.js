// The tones and scenes of all presets in a file. The controller reads the pedal into its own backup first
const TONE_FORMAT = 'tonex-controller-tones';
const TONE_VERSION = 1;
const TONE_FILE_MAX_SIZE = 1024 * 1024;
const TONE_SCENES = 3;
const TONE_REPLY_MS = 5000;
const TONE_POLL_MS = 1000;
const TONE_READ_MS = 60000;
const TONE_START_POLLS = 3;         // until the pedal task has begun
const TONE_STORED = 1;              // see web_tones.c
const TONE_NOT_STORED = 2;
const TONE_STORE_POLL_MS = 300;
const TONE_STORE_MS = 20000;

let toneRequest = null;
let isToneFileBusy = false;

function askForTones(message) {
    return new Promise((resolve, reject) => {
        const timer = setTimeout(() => {
            toneRequest = null;
            reject(new Error('컨트롤러 응답 없음'));
        }, TONE_REPLY_MS);
        toneRequest = { command: message.CMD, resolve, timer };
        sendWS(message);
    });
}

function handleToneReply(data) {
    if (toneRequest !== null && toneRequest.command === data.CMD) {
        const { resolve, timer } = toneRequest;
        clearTimeout(timer);
        toneRequest = null;
        resolve(data);
    }
}

const waitFor = milliseconds => new Promise(resolve => setTimeout(resolve, milliseconds));

async function readPedalTones() {
    const { COUNT: before } = await askForTones({ CMD: 'GETTONESTATE' });
    sendWS({ CMD: 'BACKUPTONES' });
    for (let poll = 1; poll * TONE_POLL_MS <= TONE_READ_MS; poll++) {
        await waitFor(TONE_POLL_MS);
        const state = await askForTones({ CMD: 'GETTONESTATE' });
        if (state.COUNT !== before) {
            return state.PRESETS;
        }
        if (state.READING === 0 && poll >= TONE_START_POLLS) {
            break;
        }
    }
    throw new Error('톤 읽기 실패. 페달 연결을 확인하세요');
}

function areToneValuesValid(values, length) {
    return Array.isArray(values) && values.length === length && values.every(value => Number.isFinite(value));
}

// Returns why the file can't be used, or null
function findToneFileProblem(file, presetCount) {
    if (file === null || typeof file !== 'object' || file.format !== TONE_FORMAT) {
        return '톤 파일 아님';
    }
    if (file.version !== TONE_VERSION) {
        return '미지원 백업 버전';
    }
    const length = file.presets?.[0]?.tone?.length;
    const isPresetValid = preset => preset !== null && typeof preset === 'object' && typeof preset.name === 'string' && length > 0
        && areToneValuesValid(preset.tone, length)
        && Array.isArray(preset.scenes) && preset.scenes.length === TONE_SCENES
        && preset.scenes.every(scene => areToneValuesValid(scene, 0) || areToneValuesValid(scene, length));
    const isValid = Array.isArray(file.presets) && file.presets.length === presetCount && file.presets.every(isPresetValid);
    return isValid ? null : '톤 파일 손상';
}

function showToneProgress(text, value) {
    document.getElementById('tone_progress').textContent = translate(text, value);
}

// one at a time, and the page says how it ended
async function runToneJob(job) {
    if (!isReady() || isToneFileBusy) {
        return;
    }
    isToneFileBusy = true;
    try {
        await job();
    } catch (error) {
        showToneProgress('');
        setToast(error.message);
    } finally {
        isToneFileBusy = false;
    }
}

function saveToneFile() {
    return runToneJob(async () => {
        if (!confirm(translate('페달의 모든 톤을 파일로 저장할까요?\n\n컨트롤러의 톤 백업도 교체됩니다. 읽는 동안 연주나 프리셋 변경은 하지 마세요.'))) {
            return;
        }
        showToneProgress('페달 톤 읽는 중');
        const count = await readPedalTones();
        const presets = [];
        for (let preset = 0; preset < count; preset++) {
            showToneProgress('파일 저장 중 ({0}/20)', preset + 1);
            const reply = await askForTones({ CMD: 'GETTONES', PRESET: preset });
            if (reply.OK !== 1 || reply.PRESET !== preset) {
                throw new Error('톤 읽기 실패. 페달 연결을 확인하세요');
            }
            presets.push({ name: reply.NAME, tone: reply.TONE, scenes: reply.SCENES });
        }
        downloadJson({ format: TONE_FORMAT, version: TONE_VERSION, presets }, 'tonex-tones');
        showToneProgress('톤 파일 저장 완료');
    });
}

async function sendToneFile(file) {
    for (const [index, preset] of file.presets.entries()) {
        showToneProgress('컨트롤러로 전송 중 ({0}/20)', index + 1);
        const reply = await askForTones({ CMD: 'SETTONES', PRESET: index, NAME: preset.name, TONE: preset.tone, SCENES: preset.scenes });
        if (reply.OK !== 1) {
            throw new Error('톤 전송 실패');
        }
    }
    sendWS({ CMD: 'SAVETONES' });
    for (let time = 0; time < TONE_STORE_MS; time += TONE_STORE_POLL_MS) {
        const { STORED: stored } = await askForTones({ CMD: 'GETTONESTATE' });
        if (stored === TONE_STORED) {
            return;
        }
        if (stored === TONE_NOT_STORED) {
            break;
        }
        await waitFor(TONE_STORE_POLL_MS);
    }
    throw new Error('컨트롤러 저장 실패');
}

function restoreToneFile(input) {
    const chosen = input.files[0];
    // so that the same file can be chosen again
    input.value = '';
    return runToneJob(async () => {
        if (!chosen) {
            return;
        }
        if (chosen.size > TONE_FILE_MAX_SIZE) {
            throw new Error('백업 파일 크기 초과');
        }
        const file = await chosen.text().then(JSON.parse).catch(() => { throw new Error('백업 파일 읽기 실패'); });
        const { PRESETS: count } = await askForTones({ CMD: 'GETTONESTATE' });
        const problem = findToneFileProblem(file, count);
        if (problem !== null) {
            throw new Error(problem);
        }
        if (confirm(translate('파일의 톤과 Scene을 불러올까요?\n\n컨트롤러의 Scene과 톤 백업이 교체됩니다. 페달의 톤은 유지됩니다.'))) {
            await sendToneFile(file);
            showToneProgress('복원 완료. Scene은 바로 사용 가능, 톤은 컨트롤러에서 프리셋마다 "백업에서 복원"을 누르세요.');
        }
    });
}
