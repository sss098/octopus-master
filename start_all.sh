#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
TIMESTAMP="$(date '+%Y%m%d_%H%M%S')"

# Workspaces (override with environment variables when needed)
CAMERA_WS="${CAMERA_WS:-/home/s/realsense_ws}"
TELEOP_WS="${TELEOP_WS:-/home/s/ros2_ws}"
OCTOPUS_WS="${OCTOPUS_WS:-${SCRIPT_DIR}/octopus}"

# Devices / serial numbers
LEFT_SERIAL="${LEFT_SERIAL:-_233522072433}"
RIGHT_SERIAL="${RIGHT_SERIAL:-_348522073348}"
TOP_SERIAL="${TOP_SERIAL:-_348522072651}"
LEFT_PORT="${LEFT_PORT:-/dev/ttyUSB0}"
RIGHT_PORT="${RIGHT_PORT:-/dev/ttyUSB1}"

# Other configurables
ROS_SETUP="${ROS_SETUP:-/opt/ros/humble/setup.bash}"
CAMERA_DELAY="${CAMERA_DELAY:-3}"
TELEOP_DELAY="${TELEOP_DELAY:-5}"
CAMERA_EXTRA_ARGS="${CAMERA_EXTRA_ARGS:-}"
LOG_DIR="${LOG_DIR:-${SCRIPT_DIR}/log/start_all/${TIMESTAMP}}"
mkdir -p "${LOG_DIR}"
export ROS_LOG_DIR="${ROS_LOG_DIR:-${LOG_DIR}/ros}"

log() {
    printf "[%s] %s\n" "$(date '+%Y-%m-%d %H:%M:%S')" "$*"
}

fail() {
    echo "ERROR: $*" >&2
    exit 1
}

require_cmd() {
    command -v "$1" >/dev/null 2>&1 || fail "未找到命令：$1"
}

require_dir() {
    [[ -d "$1" ]] || fail "目录不存在：$1"
}

require_file() {
    [[ -f "$1" ]] || fail "文件不存在：$1"
}

source_safe() {
    require_file "$1"
    set +u
    # shellcheck disable=SC1090
    source "$1"
    set -u
}

# PIDs to clean up on exit
PIDS=()
cleanup() {
    if [[ ${#PIDS[@]} -gt 0 ]]; then
        log "Stopping spawned processes..."
        for pid in "${PIDS[@]}"; do
            if kill -0 "$pid" >/dev/null 2>&1; then
                kill "${pid}" >/dev/null 2>&1 || true
            fi
        done
        wait "${PIDS[@]}" >/dev/null 2>&1 || true
    fi
    # 确保 Ctrl+C 中断后 7000 端口被清理
    ensure_port_free 7000 "HandRetarget/遥操作服务" soft
}
trap cleanup EXIT INT TERM

start_bg() {
    local name="$1"
    local logfile="$2"
    shift 2
    mkdir -p "$(dirname "${logfile}")"

    log "启动 ${name}... 日志: ${logfile}"
    set +e
    "$@" >>"${logfile}" 2>&1 &
    local pid=$!
    sleep 1
    if ! kill -0 "$pid" >/dev/null 2>&1; then
        local status=1
        wait "$pid" >/dev/null 2>&1
        status=$?
        set -e
        log "${name} 日志 (末尾 20 行):"
        tail -n 20 "${logfile}" || true
        fail "${name} 启动失败，退出码 ${status}。"
    fi
    set -e
    PIDS+=("$pid")
}

check_workspace() {
    local path="$1"
    local label="$2"
    require_dir "$path"
    require_file "${path}/install/setup.bash"
    log "${label} 已找到：${path}"
}

print_config() {
    cat <<EOF
使用配置：
  CAMERA_WS=${CAMERA_WS}
  TELEOP_WS=${TELEOP_WS}
  OCTOPUS_WS=${OCTOPUS_WS}
  LEFT_SERIAL=${LEFT_SERIAL}
  RIGHT_SERIAL=${RIGHT_SERIAL}
  TOP_SERIAL=${TOP_SERIAL}
  LEFT_PORT=${LEFT_PORT}
  RIGHT_PORT=${RIGHT_PORT}
  ROS_SETUP=${ROS_SETUP}
  LOG_DIR=${LOG_DIR}
EOF
}

ensure_port_free() {
    local port="$1"
    local desc="${2:-}"
    local mode="${3:-soft}" # strict: 如果无法释放则 fail；soft: 仅日志提示
    if ! command -v lsof >/dev/null 2>&1; then
        log "未安装 lsof，跳过端口 ${port} 的自动检测。"
        return
    fi

    local pids
    pids=$(lsof -t -i TCP:"${port}" -sTCP:LISTEN 2>/dev/null | sort -u | tr '\n' ' ')
    if [[ -n "${pids}" ]]; then
        log "检测到端口 ${port} 被占用${desc:+ (${desc})}：${pids}"
        log "尝试结束占用端口的进程..."
        kill ${pids} 2>/dev/null || true
        sleep 1

        local remaining=()
        for pid in ${pids}; do
            if kill -0 "${pid}" 2>/dev/null; then
                remaining+=("${pid}")
            fi
        done

        if [[ ${#remaining[@]} -gt 0 ]]; then
            log "进程未退出，发送 SIGKILL: ${remaining[*]}"
            kill -9 "${remaining[@]}" 2>/dev/null || true
            sleep 1
        fi

        if lsof -t -i TCP:"${port}" -sTCP:LISTEN >/dev/null 2>&1; then
            if [[ "${mode}" == "soft" ]]; then
                log "端口 ${port} 仍被占用${desc:+ (${desc})}，请手动释放。"
            else
                fail "端口 ${port} 仍被占用，请手动释放后重试。"
            fi
        fi
        log "端口 ${port} 已释放。"
    fi
}

start_cameras() {
    check_workspace "${CAMERA_WS}" "Realsense 工作空间"
    pushd "${CAMERA_WS}" >/dev/null
    source_safe install/setup.bash
    require_cmd ros2

    start_bg "左手 Realsense (${LEFT_SERIAL})" "${LOG_DIR}/camera_left.log" \
        ros2 launch realsense2_camera rs_launch.py camera_namespace:=realsense camera_name:=left_hand serial_no:="${LEFT_SERIAL}" ${CAMERA_EXTRA_ARGS}
    start_bg "右手 Realsense (${RIGHT_SERIAL})" "${LOG_DIR}/camera_right.log" \
        ros2 launch realsense2_camera rs_launch.py camera_namespace:=realsense camera_name:=right_hand serial_no:="${RIGHT_SERIAL}" ${CAMERA_EXTRA_ARGS}
    start_bg "顶置 Realsense (${TOP_SERIAL})" "${LOG_DIR}/camera_top.log" \
        ros2 launch realsense2_camera rs_launch.py camera_namespace:=realsense camera_name:=top serial_no:="${TOP_SERIAL}" ${CAMERA_EXTRA_ARGS}

    popd >/dev/null
    log "相机节点已启动，等待 ${CAMERA_DELAY} 秒..."
    sleep "${CAMERA_DELAY}"
}

start_teleop() {
    check_workspace "${TELEOP_WS}" "遥操作工作空间"
    [[ -e "${LEFT_PORT}" ]] || fail "未找到左手串口：${LEFT_PORT}"
    [[ -e "${RIGHT_PORT}" ]] || fail "未找到右手串口：${RIGHT_PORT}"

    pushd "${TELEOP_WS}" >/dev/null
    source_safe install/setup.bash
    require_cmd ros2

    start_bg "遥操作节点" "${LOG_DIR}/teleop.log" ros2 launch linkhand_teleop retarget_teleop.launch.py \
        run_arm_control:=true \
        left_hand_port:="${LEFT_PORT}" \
        right_hand_port:="${RIGHT_PORT}" \
        udp_ip:=192.168.101.58

    popd >/dev/null
    log "遥操作节点已启动，等待 ${TELEOP_DELAY} 秒..."
    sleep "${TELEOP_DELAY}"
}

start_octopus() {
    require_dir "${OCTOPUS_WS}"
    require_file "${ROS_SETUP}"
    require_file "${OCTOPUS_WS}/install/setup.bash"

    pushd "${OCTOPUS_WS}" >/dev/null
    source_safe "${ROS_SETUP}"
    source_safe "${OCTOPUS_WS}/install/setup.bash"
    require_cmd ros2
    start_bg "Octopus 上位机" "${LOG_DIR}/octopus.log" ros2 run octopus octopus
    popd >/dev/null
    log "Octopus 已启动（后台运行）。"
}

print_config
start_cameras
start_teleop
start_octopus

if [[ ${#PIDS[@]} -gt 0 ]]; then
    log "全部启动完成，后台进程正在运行。按 Ctrl+C 结束并清理。"
    log "等待后台进程退出..."
    wait "${PIDS[@]}" || true
fi

log "检测到脚本结束，执行清理。"
