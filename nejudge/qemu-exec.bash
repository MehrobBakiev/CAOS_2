#!/usr/bin/env bash

set -euo pipefail

usage() {
    cat <<'EOF'
Usage: ./qemu-exec.bash [options] [-- command args...]

Boot the prepared QEMU runner image, wait for SSH, and execute a command inside it.

Options:
  --image PATH             Path to runner qcow2 image
  --share PATH             Host directory to share with the guest
  --share-mount PATH       Guest mount point for the shared directory (default: /mnt/caos)
  --guest-workdir PATH     Working directory inside the guest before running the command
  --memory MB              Guest memory in MB (default: 2048)
  --cpus N                 Guest CPU count (default: 2)
  --ssh-port PORT          Force host SSH forward port
  --boot-timeout SECONDS   Wait this long for SSH/cloud-init (default: 180)
  --shutdown-timeout SEC   Wait this long for VM shutdown (default: 120)
  --user NAME              Guest user used for SSH (default: ubuntu)
  --vm-name NAME           Guest hostname / instance name (default: caos-qemu-exec)
  --share-readonly         Mount shared directory read-only
  --tty                    Allocate a PTY for the remote command (interactive shell)
  -h, --help               Show this help

Notes:
  - If no command is given, the guest runs `bash`.
  - The script generates a temporary SSH key and injects it via cloud-init.
EOF
}

script_dir="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
project_dir="$(cd -- "${script_dir}/.." && pwd)"

image_path="${project_dir}/caos-ubuntu-runner-amd64.qcow2"
share_path="${project_dir}"
share_mount="/mnt/caos"
guest_workdir=''
memory_mb="${QEMU_MEMORY_MB:-2048}"
cpu_count="${QEMU_CPU_COUNT:-2}"
ssh_port="${QEMU_SSH_PORT:-}"
ssh_base_port="${QEMU_SSH_BASE_PORT:-2222}"
boot_timeout="${QEMU_BOOT_TIMEOUT:-180}"
shutdown_timeout="${QEMU_SHUTDOWN_TIMEOUT:-120}"
vm_user="${QEMU_CLOUD_USER:-ubuntu}"
vm_name="${QEMU_VM_NAME:-caos-qemu-exec}"
share_readonly=0
tty_mode=0
remote_command=(bash)

while (($# > 0)); do
    case "$1" in
        --image)
            image_path="$2"
            shift 2
            ;;
        --share)
            share_path="$2"
            shift 2
            ;;
        --share-mount)
            share_mount="$2"
            shift 2
            ;;
        --guest-workdir)
            guest_workdir="$2"
            shift 2
            ;;
        --memory)
            memory_mb="$2"
            shift 2
            ;;
        --cpus)
            cpu_count="$2"
            shift 2
            ;;
        --ssh-port)
            ssh_port="$2"
            shift 2
            ;;
        --boot-timeout)
            boot_timeout="$2"
            shift 2
            ;;
        --shutdown-timeout)
            shutdown_timeout="$2"
            shift 2
            ;;
        --user)
            vm_user="$2"
            shift 2
            ;;
        --vm-name)
            vm_name="$2"
            shift 2
            ;;
        --share-readonly)
            share_readonly=1
            shift
            ;;
        --tty)
            tty_mode=1
            shift
            ;;
        --)
            shift
            if (($# > 0)); then
                remote_command=("$@")
            fi
            break
            ;;
        -h|--help)
            usage
            exit 0
            ;;
        *)
            printf 'Unknown argument: %s\n\n' "$1" >&2
            usage >&2
            exit 1
            ;;
    esac
done

if [[ ! -f "${image_path}" ]]; then
    printf 'Runner image not found: %s\n' "${image_path}" >&2
    exit 1
fi

if [[ ! -d "${share_path}" ]]; then
    printf 'Shared directory not found: %s\n' "${share_path}" >&2
    exit 1
fi

for required_cmd in ssh ssh-keygen ss timeout; do
    if ! command -v "${required_cmd}" >/dev/null 2>&1; then
        printf 'Required command not found: %s\n' "${required_cmd}" >&2
        exit 1
    fi
done

port_in_use() {
    local port="$1"
    ss -ltn | awk -v port=":${port}" '$4 ~ port"$" {found=1} END {exit found ? 0 : 1}'
}

find_free_port() {
    local start_port="$1"
    local port
    for ((port = start_port; port < start_port + 200; port++)); do
        if ! port_in_use "${port}"; then
            printf '%s\n' "${port}"
            return 0
        fi
    done

    printf 'Could not find a free port near %s\n' "${start_port}" >&2
    exit 1
}

if [[ -z "${ssh_port}" ]]; then
    ssh_port="$(find_free_port "${ssh_base_port}")"
elif port_in_use "${ssh_port}"; then
    printf 'Requested SSH port is already in use: %s\n' "${ssh_port}" >&2
    exit 1
fi

tmp_dir="$(mktemp -d -t caos-qemu-exec.XXXXXX)"
key_path="${tmp_dir}/id_ed25519"
log_path="${tmp_dir}/qemu-cloud.log"
known_hosts_path="${tmp_dir}/known_hosts"
launcher_pid=''

cleanup() {
    if [[ -n "${launcher_pid}" ]] && kill -0 "${launcher_pid}" >/dev/null 2>&1; then
        kill "${launcher_pid}" >/dev/null 2>&1 || true
        pkill -P "${launcher_pid}" >/dev/null 2>&1 || true
        wait "${launcher_pid}" 2>/dev/null || true
    fi
    rm -rf "${tmp_dir}"
}

trap cleanup EXIT INT TERM

ssh-keygen -q -t ed25519 -N "" -f "${key_path}" >/dev/null

ssh_opts=(
    -i "${key_path}"
    -o BatchMode=yes
    -o StrictHostKeyChecking=no
    -o UserKnownHostsFile="${known_hosts_path}"
    -o ConnectTimeout=5
    -p "${ssh_port}"
)

ssh_cmd=(ssh "${ssh_opts[@]}" "${vm_user}@localhost")
ssh_tty_cmd=(ssh -tt "${ssh_opts[@]}" "${vm_user}@localhost")

remote_bash() {
    local script="$1"
    "${ssh_cmd[@]}" bash -lc "$(printf '%q' "${script}")"
}

remote_bash_tty() {
    local script="$1"
    "${ssh_tty_cmd[@]}" bash -lc "$(printf '%q' "${script}")"
}

command_string="$(printf '%q ' "${remote_command[@]}")"
command_string="${command_string% }"
if [[ -n "${guest_workdir}" ]]; then
    remote_script="cd $(printf '%q' "${guest_workdir}") && ${command_string}"
else
    remote_script="${command_string}"
fi

launcher_cmd=(
    "${script_dir}/qemu-cloud.bash"
    --image "${image_path}"
    --memory "${memory_mb}"
    --cpus "${cpu_count}"
    --ssh-port "${ssh_port}"
    --user "${vm_user}"
    --vm-name "${vm_name}"
    --ssh-authorized-key-file "${key_path}.pub"
    --share "${share_path}"
    --share-mount "${share_mount}"
)

if [[ "${share_readonly}" -eq 1 ]]; then
    launcher_cmd+=(--share-readonly)
fi

printf 'Starting QEMU command runner:\n'
printf '  image: %s\n' "${image_path}"
printf '  shared dir: %s -> %s\n' "${share_path}" "${share_mount}"
printf '  ssh forward: localhost:%s -> guest:22\n' "${ssh_port}"
printf '  guest workdir: %s\n' "${guest_workdir:-<none>}"
printf '  command: %s\n' "${command_string}"
printf '\n'

"${launcher_cmd[@]}" >"${log_path}" 2>&1 &
launcher_pid=$!

boot_deadline=$((SECONDS + boot_timeout))
while ((SECONDS < boot_deadline)); do
    if ! kill -0 "${launcher_pid}" >/dev/null 2>&1; then
        printf 'QEMU launcher exited before SSH became ready.\n' >&2
        printf 'Launcher log:\n' >&2
        sed -n '1,200p' "${log_path}" >&2 || true
        exit 1
    fi

    if "${ssh_cmd[@]}" true >/dev/null 2>&1; then
        break
    fi
    sleep 2
done

if ! "${ssh_cmd[@]}" true >/dev/null 2>&1; then
    printf 'Timed out waiting for SSH after %ss.\n' "${boot_timeout}" >&2
    printf 'Launcher log:\n' >&2
    sed -n '1,200p' "${log_path}" >&2 || true
    exit 1
fi

remote_bash "sudo cloud-init status --wait >/dev/null 2>&1 || true"
remote_bash "mountpoint -q $(printf '%q' "${share_mount}")"

set +e
if (( tty_mode )); then
    remote_bash_tty "${remote_script}"
else
    remote_bash "${remote_script}"
fi
remote_exit_code=$?
set -e

remote_bash "sudo poweroff" >/dev/null 2>&1 || true

shutdown_deadline=$((SECONDS + shutdown_timeout))
while kill -0 "${launcher_pid}" >/dev/null 2>&1; do
    if ((SECONDS >= shutdown_deadline)); then
        printf 'Timed out waiting for the VM to shut down after %ss.\n' "${shutdown_timeout}" >&2
        printf 'Launcher log:\n' >&2
        sed -n '1,200p' "${log_path}" >&2 || true
        exit 1
    fi
    sleep 1
done

wait "${launcher_pid}" || true

exit "${remote_exit_code}"
