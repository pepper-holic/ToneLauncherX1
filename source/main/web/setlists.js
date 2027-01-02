// The titles, scenes, tempos and boosts of the songs. The songs themselves are chosen on the LCD
const SETLIST_MAX = 60;
const SETLIST_TEXT_MAX_BYTES = 42;
const SCENE_NAMES = ['Scene 유지', 'Scene 1 (Rhythm)', 'Scene 2 (Lead)', 'Scene 3 (Solo)'];
const BOOST_NAMES = ['Boost 유지', 'Boost Off', 'Boost On'];
const BPM_MIN = 40;
const BPM_MAX = 240;
const SETLIST_REPLY_MS = 5000;

// "loaded" is what the controller had when they were read
const setlists = { lists: [], loaded: [], shown: 0, isChanged: false };
let setlistRequest = null;

const isBpm = bpm => bpm === 0 || (Number.isInteger(bpm) && bpm >= BPM_MIN && bpm <= BPM_MAX);
// files of version 0.2.1 don't have it
const isSongBoost = (boost = 0) => Number.isInteger(boost) && boost >= 0 && boost < BOOST_NAMES.length;
const isSetlistText = text => typeof text === 'string' && new TextEncoder().encode(text).length <= SETLIST_TEXT_MAX_BYTES;

function isSongValid(song, presetCount) {
    return song !== null && typeof song === 'object'
        && Number.isInteger(song.PRESET) && song.PRESET >= 0 && song.PRESET < presetCount
        && Number.isInteger(song.SCENE) && song.SCENE >= 0 && song.SCENE < SCENE_NAMES.length
        && isBpm(song.BPM) && isSongBoost(song.BOOST) && isSetlistText(song.TITLE);
}

function areSetlistsValid(lists, count, presetCount) {
    return Array.isArray(lists) && lists.length === count && lists.every(list => list !== null && typeof list === 'object'
        && isSetlistText(list.NAME) && Array.isArray(list.SONGS) && list.SONGS.length <= SETLIST_MAX
        && list.SONGS.every(song => isSongValid(song, presetCount)));
}

function createSetlistMessage(list, index) {
    const songs = list.SONGS.map(({ PRESET, SCENE, BPM, BOOST = 0, TITLE }) => ({ PRESET, SCENE, BPM, BOOST, TITLE: TITLE.trim() }));
    return { CMD: 'SETSETLIST', LIST: index, NAME: list.NAME.trim(), SONGS: songs };
}

// Returns why the list can't be saved, or null
function findSetlistProblem(list) {
    const tooLong = [list.NAME, ...list.SONGS.map(song => song.TITLE)].find(text => !isSetlistText(text.trim()));
    if (tooLong !== undefined) {
        return translate('제목이나 이름 길이 초과: {0}\n(한글 14자까지)', tooLong);
    }
    return list.SONGS.every(song => isBpm(song.BPM)) ? null : 'BPM은 40~240만 가능';
}

function askForSetlists() {
    return new Promise((resolve, reject) => {
        const timer = setTimeout(() => {
            setlistRequest = null;
            reject(new Error('컨트롤러 응답 없음'));
        }, SETLIST_REPLY_MS);
        setlistRequest = { resolve, timer };
        sendWS({ CMD: 'GETSETLISTS' });
    });
}

// the LCD can have changed them, but what is being typed must stay
function readSetlists() {
    if (!setlists.isChanged) {
        sendWS({ CMD: 'GETSETLISTS' });
    }
}

function useSetlists(lists) {
    setlists.lists = lists;
    setlists.loaded = lists;
    setlists.isChanged = false;
    drawSetlist();
}

function showSetlists(data) {
    if (setlistRequest !== null) {
        const { resolve, timer } = setlistRequest;
        clearTimeout(timer);
        setlistRequest = null;
        resolve(data.LISTS);
        return;
    }
    if (setlists.isChanged) {
        return;
    }
    setlists.shown = setlists.lists.length > 0 ? setlists.shown : data.SELECTED;
    useSetlists(data.LISTS);
}

function changeSetlist(changes) {
    if (setlists.lists.length > 0) {
        setlists.lists = setlists.lists.with(setlists.shown, { ...setlists.lists[setlists.shown], ...changes });
        setlists.isChanged = true;
    }
}

function changeSong(index, changes) {
    const songs = setlists.lists[setlists.shown].SONGS;
    changeSetlist({ SONGS: songs.with(index, { ...songs[index], ...changes }) });
}

function createSongRow(song, index) {
    const row = document.createElement('div');
    const name = document.createElement('span');
    const title = document.createElement('input');
    const scene = document.createElement('select');
    const boost = document.createElement('select');
    const bpm = document.createElement('input');
    row.className = 'song';
    name.textContent = `${index + 1}. ${getPresetName(song.PRESET)}`;
    Object.assign(title, { type: 'text', value: song.TITLE, maxLength: SETLIST_TEXT_MAX_BYTES, placeholder: translate('곡 제목'), ariaLabel: translate('곡 제목') });
    title.oninput = () => changeSong(index, { TITLE: title.value });
    scene.ariaLabel = 'Scene';
    scene.append(...SCENE_NAMES.map((text, value) => new Option(translate(text), value, false, value === song.SCENE)));
    scene.onchange = () => changeSong(index, { SCENE: Number(scene.value) });
    boost.ariaLabel = 'Boost';
    boost.append(...BOOST_NAMES.map((text, value) => new Option(translate(text), value, false, value === song.BOOST)));
    boost.onchange = () => changeSong(index, { BOOST: Number(boost.value) });
    Object.assign(bpm, { type: 'number', min: BPM_MIN, max: BPM_MAX, value: song.BPM || '', placeholder: 'BPM', ariaLabel: 'BPM' });
    bpm.oninput = () => changeSong(index, { BPM: Number(bpm.value) });
    row.append(name, title, scene, boost, bpm);
    return row;
}

function drawSetlist() {
    const list = setlists.lists[setlists.shown];
    if (!list) {
        return;
    }
    const names = setlists.lists.map(({ NAME }, index) => (NAME ? `${index + 1}. ${NAME}` : translate('세트리스트 {0}', index + 1)));
    document.getElementById('setlist_choice').replaceChildren(...names.map((name, index) => new Option(name, index, false, index === setlists.shown)));
    document.getElementById('setlist_name').value = list.NAME;
    const empty = document.createElement('p');
    empty.textContent = translate('곡 없음');
    document.getElementById('setlist_songs').replaceChildren(...(list.SONGS.length > 0 ? list.SONGS.map(createSongRow) : [empty]));
}

function chooseSetlist(select) {
    if (setlists.isChanged && !confirm(translate('저장되지 않은 변경이 있습니다. 취소할까요?'))) {
        select.value = setlists.shown;
        return;
    }
    setlists.shown = Number(select.value);
    useSetlists(setlists.loaded);
    readSetlists();
}

const isSameSetlist = (one, other) => JSON.stringify([one.NAME, one.SONGS]) === JSON.stringify([other.NAME, other.SONGS]);

// Songs may have been added on the LCD since the page was opened, and the answer tells if the controller took it
async function sendSetlist(list, index) {
    const message = createSetlistMessage(list, index);
    const current = await askForSetlists();
    if (!isSameSetlist(current[index], setlists.loaded[index])
        && !confirm(translate('컨트롤러에서 변경된 세트리스트입니다. 덮어쓸까요?'))) {
        useSetlists(current);
        return;
    }
    sendWS(message);
    const saved = await askForSetlists();
    if (!isSameSetlist(saved[index], message)) {
        throw new Error('세트리스트 저장 실패');
    }
    if (setlists.lists[index] === list) {
        useSetlists(saved);
    } else {
        // typed on meanwhile
        setlists.loaded = saved;
    }
    setToast('세트리스트 저장 완료');
}

async function saveSetlist() {
    const list = setlists.lists[setlists.shown];
    if (!isReady() || !list || setlistRequest !== null) {
        return;
    }
    const problem = findSetlistProblem(list);
    if (problem !== null) {
        setToast(problem);
        return;
    }
    try {
        await sendSetlist(list, setlists.shown);
    } catch (error) {
        setToast(error.message);
    }
}
