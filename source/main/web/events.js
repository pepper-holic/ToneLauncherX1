// What the controller has noted down. The numbers are those of event_log.h
const EVENT_TEXTS = {
    1: '전압이 낮아져 다시 켜짐',
    2: '프로그램 오류로 다시 켜짐',
    3: '저장하지 못함',
    4: '프리셋 {0}: 컨트롤러 없이 톤이 바뀜',
    5: '프리셋 {0}: 다른 프리셋으로 바뀜',
    6: '프리셋 {0}: 페달 톤을 씀',
    7: '프리셋 {0}: 컨트롤러 톤을 씀',
    8: '프리셋 {0}: Scene에도 반영함',
    9: '프리셋 {0}: Scene을 지움',
    10: 'Boost가 켜진 채로 꺼졌음',
    11: '페달 연결이 끊김',
    12: '블루투스 연결이 끊김',
    13: '블루투스 연결에 실패함',
    14: '블루투스 장치를 늦게 찾음'
};
const RESTART_EVENTS = [1, 2];
const BLUETOOTH_FAILED = 13;
const BLUETOOTH_SEARCHED = 14;

// as in bluetooth_log.c: the reason and the seconds of the search. Older notes have neither
function describeBluetooth(event) {
    const seconds = translate('찾는 데 {0}초', event.DETAIL & 0xFF);
    if (event.TYPE === BLUETOOTH_SEARCHED) {
        return ` (${seconds})`;
    }
    return event.TYPE === BLUETOOTH_FAILED && event.VALUE > 0 ? ` (${translate('이유 {0}', `${event.VALUE}-${event.DETAIL >> 8}`)}, ${seconds})` : '';
}

function describeEvent(event) {
    const known = translate(EVENT_TEXTS[event.TYPE] ?? '알 수 없음 ({0})', EVENT_TEXTS[event.TYPE] ? event.VALUE + 1 : event.TYPE);
    // older notes have no reason
    const text = RESTART_EVENTS.includes(event.TYPE) && event.VALUE > 0 ? `${known} (${event.VALUE})` : known + describeBluetooth(event);
    return event.COUNT > 1 ? `${text} ×${event.COUNT}` : text;
}

// the controller has no clock, only the time since it was switched on
function describeEventTime(event, start) {
    const time = `${Math.floor(event.SECONDS / 60)}:${String(event.SECONDS % 60).padStart(2, '0')}`;
    const ago = start - event.START;
    return ago === 0 ? translate('이번에 켠 뒤 {0}', time) : translate('{0}번 전에 켰을 때', ago) + ` ${time}`;
}

function describeRestart(events, start) {
    const restart = events.find(event => event.START === start && RESTART_EVENTS.includes(event.TYPE));
    return translate(restart ? EVENT_TEXTS[restart.TYPE] : '정상');
}

const KILOBYTE = 1024;
// less than this has room for nothing unexpected
const LOW_INTERNAL = 16 * KILOBYTE;
const LOW_EXTERNAL = 256 * KILOBYTE;
const LOW_STACK = 400;

function describeMemory(memory) {
    if (!memory) {
        return '-';
    }
    const isLow = memory.INTERNAL < LOW_INTERNAL || memory.EXTERNAL < LOW_EXTERNAL || memory.STACK < LOW_STACK;
    const sizes = [memory.INTERNAL, memory.BLOCK, memory.EXTERNAL].map(size => `${Math.floor(size / KILOBYTE)} KB`);
    return `${translate(isLow ? '부족' : '충분')} (${sizes.join(' / ')} / ${memory.TASK} ${memory.STACK} B)`;
}

function showCrash(crash, start) {
    document.getElementById('crash').hidden = !crash;
    if (crash) {
        const ago = (start - crash.START + 65536) % 65536;
        document.getElementById('crash_time').textContent = translate('{0}번 전에 켰을 때', ago);
        document.getElementById('crash_text').textContent = crash.TEXT;
    }
}

function showEvents(data) {
    showCrash(data.CRASH, data.START);
    document.getElementById('memory').textContent = describeMemory(data.MEMORY);
    const rows = data.EVENTS.map(event => {
        const row = document.createElement('li');
        const time = document.createElement('small');
        time.textContent = describeEventTime(event, data.START);
        row.append(describeEvent(event), time);
        return row;
    });
    document.getElementById('restart_reason').textContent = describeRestart(data.EVENTS, data.START);
    document.getElementById('events').replaceChildren(...rows);
    document.getElementById('no_events').hidden = rows.length > 0;
}
