#!/usr/bin/env bash
# Build the selected firmware and package WS43B releases. Only an explicit flash command writes a board.
set -euo pipefail
cd "$(dirname "$0")"

board=WS43B
if [[ ${1:-} == --board ]]; then
    case ${2:-} in
        WS43B|WS35B|WS349|JC3248W535) board=$2 ;;
        *) echo "Expected --board WS43B, WS35B, WS349 or JC3248W535" >&2; exit 2 ;;
    esac
    shift 2
fi

device=()
if [[ $# == 2 && $1 == flash ]]; then
    port=$(readlink -f -- "$2") || exit 1
    if [[ ! -c $port || ! $port =~ ^/dev/tty(ACM|USB)[0-9]+$ ]]; then
        echo "Expected a connected USB serial port, got $2" >&2
        exit 1
    fi
    device=(--device "$port" --group-add "$(stat -c %g "$port")" --env "ESPPORT=$port")
elif [[ $# != 0 ]]; then
    echo "Usage: $0 [--board WS43B|WS35B|WS349|JC3248W535] [flash /dev/ttyACM0]" >&2
    exit 2
fi

docker run --rm --user "$(id -u):$(id -g)" \
    "${device[@]}" --env HOME=/tmp --env IDF_PRESET="$board" \
    --volume "$PWD:/project" --workdir /project/source \
    espressif/idf:v6.1 bash -ec '
        git config --global --add safe.directory "$IDF_PATH/components/openthread/openthread"
        idf.py build
        case "$IDF_PRESET" in
            WS43B) (cd /project && python release.py) ;;
            WS35B) out=build_ws35b ;;
            WS349) out=build_ws349 ;;
            JC3248W535) out=build_jc3248w ;;
        esac
        if [[ -n ${out:-} ]]; then
            (cd "$out" && python -m esptool --chip esp32s3 merge-bin -o first_install.bin @flash_args)
        fi
        if [[ -n ${ESPPORT:-} ]]; then
            idf.py -p "$ESPPORT" flash
        fi
    '
