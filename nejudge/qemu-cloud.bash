#!/usr/bin/env bash

set -euo pipefail

usage() {
    cat <<'EOF'
Usage: ./qemu-cloud.bash [options] [-- extra qemu args...]

Boot the local Ubuntu cloud image with a temporary local NoCloud seed disk.

Options:
  --image PATH       Path to qcow2 cloud image
  --memory MB        Guest memory in MB (default: 2048)
  --cpus N           Guest CPU count (default: 2)
  --ssh-port PORT    Force host SSH forward port
  --ssh-authorized-key-file PATH
                     Add a public SSH key for the guest user
  --share PATH       Share a host directory with the guest over 9p
  --share-mount PATH Mount point inside the guest (default: /mnt/hostshare)
  --share-tag TAG    9p mount tag visible inside the guest (default: hostshare)
  --share-readonly   Mount the shared directory read-only inside the guest
  --user NAME        Guest username to create (default: ubuntu)
  --password PASS    Guest password to set (default: ubuntu)
  --vm-name NAME     Guest hostname / instance name (default: caos-qemu)
  -h, --help         Show this help

Environment overrides:
  QEMU_BIN, QEMU_MEMORY_MB, QEMU_CPU_COUNT, QEMU_SSH_BASE_PORT,
  QEMU_CLOUD_USER, QEMU_CLOUD_PASSWORD, QEMU_VM_NAME

Notes:
  - The image is launched with -snapshot, so the base qcow2 is not modified.
  - The VM uses serial console on stdio.
  - A temporary local seed disk is created for cloud-init.
  - When --share is used, the directory is exposed via QEMU 9p and mounted by cloud-init.
EOF
}

script_dir="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
project_dir="$(cd -- "${script_dir}/.." && pwd)"

image_path="${project_dir}/caos-ubuntu-runner-amd64.qcow2"
memory_mb="${QEMU_MEMORY_MB:-2048}"
cpu_count="${QEMU_CPU_COUNT:-2}"
ssh_port="${QEMU_SSH_PORT:-}"
ssh_base_port="${QEMU_SSH_BASE_PORT:-2222}"
ssh_authorized_key_file=''
share_path=''
share_mount='/mnt/hostshare'
share_tag='hostshare'
share_readonly=0
vm_user="${QEMU_CLOUD_USER:-ubuntu}"
vm_password="${QEMU_CLOUD_PASSWORD:-ubuntu}"
vm_name="${QEMU_VM_NAME:-caos-qemu}"
extra_qemu_args=()

while (($# > 0)); do
    case "$1" in
        --image)
            image_path="$2"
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
        --ssh-authorized-key-file)
            ssh_authorized_key_file="$2"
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
        --share-tag)
            share_tag="$2"
            shift 2
            ;;
        --share-readonly)
            share_readonly=1
            shift
            ;;
        --user)
            vm_user="$2"
            shift 2
            ;;
        --password)
            vm_password="$2"
            shift 2
            ;;
        --vm-name)
            vm_name="$2"
            shift 2
            ;;
        --)
            shift
            extra_qemu_args=("$@")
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
    printf 'Cloud image not found: %s\n' "${image_path}" >&2
    exit 1
fi

if [[ -n "${ssh_authorized_key_file}" && ! -f "${ssh_authorized_key_file}" ]]; then
    printf 'SSH public key file not found: %s\n' "${ssh_authorized_key_file}" >&2
    exit 1
fi

if [[ -n "${share_path}" && ! -d "${share_path}" ]]; then
    printf 'Shared directory not found: %s\n' "${share_path}" >&2
    exit 1
fi

if command -v "${QEMU_BIN:-}" >/dev/null 2>&1; then
    qemu_bin="${QEMU_BIN}"
elif command -v qemu-kvm >/dev/null 2>&1; then
    qemu_bin="qemu-kvm"
elif command -v qemu-system-x86_64 >/dev/null 2>&1; then
    qemu_bin="qemu-system-x86_64"
else
    printf 'QEMU binary not found. Set QEMU_BIN or install qemu-kvm.\n' >&2
    exit 1
fi

if ! command -v python3 >/dev/null 2>&1; then
    printf 'python3 is required to generate the temporary cloud-init seed.\n' >&2
    exit 1
fi

if ! command -v ss >/dev/null 2>&1; then
    printf 'ss is required to probe local ports.\n' >&2
    exit 1
fi

if ! command -v mkfs.vfat >/dev/null 2>&1; then
    printf 'mkfs.vfat is required to create the local cloud-init seed disk.\n' >&2
    exit 1
fi

if ! command -v mcopy >/dev/null 2>&1; then
    printf 'mcopy is required to populate the local cloud-init seed disk.\n' >&2
    exit 1
fi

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

seed_dir="$(mktemp -d -t caos-qemu-seed.XXXXXX)"
seed_img="${seed_dir}/seed.img"
instance_id="${vm_name}-$(date +%s)-$$"
ssh_authorized_key=''

share_mount_escaped=''
share_mount_shell_escaped=''
share_tag_shell_escaped=''
share_mount_mode='rw'
share_virtfs_opts=''
if [[ "${share_readonly}" -eq 1 ]]; then
    share_mount_mode='ro'
    share_virtfs_opts=',readonly=on'
fi

if [[ -n "${share_path}" ]]; then
    share_mount_escaped="$(python3 - "${share_mount}" <<'PY'
import json
import sys

print(json.dumps(sys.argv[1]))
PY
)"
    share_mount_shell_escaped="$(python3 - "${share_mount}" <<'PY'
import shlex
import sys

print(shlex.quote(sys.argv[1]))
PY
)"
    share_tag_shell_escaped="$(python3 - "${share_tag}" <<'PY'
import shlex
import sys

print(shlex.quote(sys.argv[1]))
PY
)"
fi

if [[ -n "${ssh_authorized_key_file}" ]]; then
    ssh_authorized_key="$(<"${ssh_authorized_key_file}")"
fi

cleanup() {
    rm -rf "${seed_dir}"
}

trap cleanup EXIT INT TERM

cat > "${seed_dir}/meta-data" <<EOF
instance-id: ${instance_id}
local-hostname: ${vm_name}
EOF

cat > "${seed_dir}/user-data" <<EOF
#cloud-config
users:
  - name: ${vm_user}
    gecos: ${vm_user}
    groups: [adm, sudo]
    shell: /bin/bash
    sudo: ALL=(ALL) NOPASSWD:ALL
    lock_passwd: false
    plain_text_passwd: ${vm_password}
EOF

if [[ -n "${ssh_authorized_key}" ]]; then
    cat >> "${seed_dir}/user-data" <<EOF
    ssh_authorized_keys:
      - ${ssh_authorized_key}
EOF
fi

cat >> "${seed_dir}/user-data" <<EOF

ssh_pwauth: true
chpasswd:
  expire: false
  users:
    - {name: ${vm_user}, password: ${vm_password}, type: text}

runcmd:
  - [systemctl, enable, --now, serial-getty@ttyS0.service]
EOF

if [[ -n "${share_path}" ]]; then
    cat >> "${seed_dir}/user-data" <<EOF
  - mkdir -p ${share_mount_shell_escaped}
  - mountpoint -q ${share_mount_shell_escaped} || mount -t 9p -o trans=virtio,version=9p2000.L,msize=104857600,${share_mount_mode} ${share_tag_shell_escaped} ${share_mount_shell_escaped}
EOF
fi

truncate -s 8M "${seed_img}"
mkfs.vfat -n CIDATA "${seed_img}" >/dev/null
mcopy -oi "${seed_img}" "${seed_dir}/meta-data" ::meta-data
mcopy -oi "${seed_img}" "${seed_dir}/user-data" ::user-data

printf 'Starting VM with:\n'
printf '  image: %s\n' "${image_path}"
printf '  qemu: %s\n' "${qemu_bin}"
printf '  seed disk: %s\n' "${seed_img}"
printf '  ssh forward: localhost:%s -> guest:22\n' "${ssh_port}"
printf '  user/password: %s / %s\n' "${vm_user}" "${vm_password}"
if [[ -n "${share_path}" ]]; then
    printf '  shared dir: %s -> %s (%s)\n' "${share_path}" "${share_mount}" "${share_mount_mode}"
fi
printf '\n'
printf 'To exit QEMU monitor: Ctrl-a c\n'
printf 'To stop the VM from serial console: Ctrl-a x\n'
printf '\n'

qemu_cmd=(
    "${qemu_bin}"
    -enable-kvm
    -m "${memory_mb}"
    -smp "${cpu_count}"
    -cpu host
    -snapshot
    -nographic
    -serial mon:stdio
    -nic "user,model=virtio-net-pci,hostfwd=tcp::${ssh_port}-:22"
    -drive "file=${image_path},if=virtio"
    -drive "file=${seed_img},format=raw,if=virtio,readonly=on"
)

if [[ -n "${share_path}" ]]; then
    qemu_cmd+=(
        -virtfs "local,path=${share_path},mount_tag=${share_tag},security_model=none${share_virtfs_opts}"
    )
fi

if ((${#extra_qemu_args[@]} > 0)); then
    qemu_cmd+=("${extra_qemu_args[@]}")
fi

"${qemu_cmd[@]}"
