#!/usr/bin/env bash

set -euo pipefail

usage() {
    cat <<'EOF'
Usage: ./qemu-build-image.bash [options] [-- extra qemu args...]

Build a prepared Ubuntu runner image from the local cloud image.

Options:
  --base-image PATH        Path to source qcow2 cloud image
  --base-image-url URL     Download URL used when base image is missing
  --output-image PATH      Path to resulting qcow2 image
  --disk-size SIZE         Resize output image before first boot (default: 16G)
  --memory MB              Guest memory in MB during build (default: 4096)
  --cpus N                 Guest CPU count during build (default: 2)
  --ssh-port PORT          Force host SSH forward port for debugging
  --user NAME              Admin user created inside image (default: ubuntu)
  --password PASS          Password for admin user (default: ubuntu)
  --vm-name NAME           Instance / hostname used during build (default: caos-image-build)
  --build-timeout SECONDS  Kill build if VM is still running after timeout (default: 3600)
  --force                  Overwrite output image if it already exists
  -h, --help               Show this help

Environment overrides:
  QEMU_BIN, QEMU_MEMORY_MB, QEMU_CPU_COUNT, QEMU_SSH_BASE_PORT,
  QEMU_CLOUD_USER, QEMU_CLOUD_PASSWORD, QEMU_VM_NAME, QEMU_BUILD_TIMEOUT,
  QEMU_BASE_IMAGE_URL

Notes:
  - The output image is a standalone qcow2 copy of the base image.
  - cloud-init provisions packages and users on the first boot, then powers the VM off.
  - The output image can later be booted with ./nejudge/qemu-cloud.bash --image <path>.
EOF
}

script_dir="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
project_dir="$(cd -- "${script_dir}/.." && pwd)"

base_image="${project_dir}/noble-server-cloudimg-amd64.img"
base_image_url="${QEMU_BASE_IMAGE_URL:-https://cloud-images.ubuntu.com/noble/current/noble-server-cloudimg-amd64.img}"
output_image="${project_dir}/caos-ubuntu-runner-amd64.qcow2"
disk_size="16G"
memory_mb="${QEMU_MEMORY_MB:-4096}"
cpu_count="${QEMU_CPU_COUNT:-2}"
ssh_port="${QEMU_SSH_PORT:-}"
ssh_base_port="${QEMU_SSH_BASE_PORT:-2222}"
vm_user="${QEMU_CLOUD_USER:-ubuntu}"
vm_password="${QEMU_CLOUD_PASSWORD:-ubuntu}"
vm_name="${QEMU_VM_NAME:-caos-image-build}"
build_timeout="${QEMU_BUILD_TIMEOUT:-3600}"
force_overwrite=0
extra_qemu_args=()

while (($# > 0)); do
    case "$1" in
        --base-image)
            base_image="$2"
            shift 2
            ;;
        --base-image-url)
            base_image_url="$2"
            shift 2
            ;;
        --output-image)
            output_image="$2"
            shift 2
            ;;
        --disk-size)
            disk_size="$2"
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
        --build-timeout)
            build_timeout="$2"
            shift 2
            ;;
        --force)
            force_overwrite=1
            shift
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

requirements_file="${script_dir}/requirements.txt"
requirements_content=''
if [[ -f "${requirements_file}" ]]; then
    requirements_content="$(sed 's/^/      /' "${requirements_file}")"
fi

base_dir="$(dirname -- "${base_image}")"
output_dir="$(dirname -- "${output_image}")"
if [[ ! -d "${base_dir}" ]]; then
    printf 'Base image directory does not exist: %s\n' "${base_dir}" >&2
    exit 1
fi

if [[ ! -d "${output_dir}" ]]; then
    printf 'Output directory does not exist: %s\n' "${output_dir}" >&2
    exit 1
fi

if [[ -f "${output_image}" && "${force_overwrite}" -ne 1 ]]; then
    printf 'Output image already exists: %s\n' "${output_image}" >&2
    printf 'Use --force to overwrite it.\n' >&2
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

download_tool=''
if command -v curl >/dev/null 2>&1; then
    download_tool='curl'
elif command -v wget >/dev/null 2>&1; then
    download_tool='wget'
fi

for required_cmd in qemu-img timeout ss mkfs.vfat mcopy; do
    if ! command -v "${required_cmd}" >/dev/null 2>&1; then
        printf 'Required command not found: %s\n' "${required_cmd}" >&2
        exit 1
    fi
done

download_base_image() {
    local target_path="$1"
    local source_url="$2"
    local tmp_path="${target_path}.download.$$"

    if [[ -z "${download_tool}" ]]; then
        printf 'Base image is missing and neither curl nor wget is available to download it.\n' >&2
        exit 1
    fi

    rm -f "${tmp_path}"
    printf 'Base image not found, downloading:\n'
    printf '  url: %s\n' "${source_url}"
    printf '  path: %s\n' "${target_path}"
    printf '\n'

    if [[ "${download_tool}" == 'curl' ]]; then
        curl -fL --progress-bar "${source_url}" -o "${tmp_path}"
    else
        wget --progress=bar:force "${source_url}" -O "${tmp_path}"
    fi

    mv "${tmp_path}" "${target_path}"
}

if [[ ! -f "${base_image}" ]]; then
    download_base_image "${base_image}" "${base_image_url}"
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

seed_dir="$(mktemp -d -t caos-qemu-build-seed.XXXXXX)"
seed_img="${seed_dir}/seed.img"

cleanup() {
    rm -rf "${seed_dir}"
}

trap cleanup EXIT INT TERM

cat > "${seed_dir}/meta-data" <<EOF
instance-id: ${vm_name}
local-hostname: ${vm_name}
EOF

cat > "${seed_dir}/user-data" <<EOF
#cloud-config
hostname: ${vm_name}
timezone: Europe/Moscow
package_update: true
package_upgrade: false
resize_rootfs: true
ssh_pwauth: true

packages:
  - wget
  - gnupg
  - python3
  - python3-pip
  - python3-venv
  - firejail
  - git
  - curl
  - lsb-release
  - software-properties-common
  - build-essential
  - cmake
  - ccache
  - ninja-build
  - g++
  - clang
  - clang-format
  - clang-tidy
  - valgrind
  - mysql-common
  - wamerican
  - sudo

users:
  - name: ${vm_user}
    gecos: Build Admin
    groups: [adm, sudo]
    shell: /bin/bash
    sudo: ALL=(ALL) NOPASSWD:ALL
    lock_passwd: false
    plain_text_passwd: ${vm_password}
  - name: ejexec
    gecos: Ejudge Executor
    shell: /bin/bash
    groups: [adm]
    lock_passwd: true

write_files:
  - path: /etc/sudoers.d/ejexec
    permissions: '0440'
    content: |
      ejexec ALL=(ALL) NOPASSWD:SETENV:ALL
EOF

if [[ -n "${requirements_content}" ]]; then
    cat >> "${seed_dir}/user-data" <<EOF
  - path: /root/nejudge-requirements.txt
    permissions: '0644'
    content: |
${requirements_content}
EOF
fi

cat >> "${seed_dir}/user-data" <<EOF

runcmd:
  - [systemctl, enable, --now, serial-getty@ttyS0.service]
EOF

if [[ -n "${requirements_content}" ]]; then
    cat >> "${seed_dir}/user-data" <<'EOF'
  - [bash, -lc, "python3 -m pip install --break-system-packages -r /root/nejudge-requirements.txt"]
EOF
fi

cat >> "${seed_dir}/user-data" <<EOF

final_message: "CAOS runner image provisioning finished after \$UPTIME seconds"

power_state:
  mode: poweroff
  timeout: 30
  condition: true
EOF

truncate -s 8M "${seed_img}"
mkfs.vfat -n CIDATA "${seed_img}" >/dev/null
mcopy -oi "${seed_img}" "${seed_dir}/meta-data" ::meta-data
mcopy -oi "${seed_img}" "${seed_dir}/user-data" ::user-data

if [[ -f "${output_image}" && "${force_overwrite}" -eq 1 ]]; then
    rm -f "${output_image}"
fi

printf 'Creating output image:\n'
printf '  base: %s\n' "${base_image}"
printf '  output: %s\n' "${output_image}"
printf '  resize: %s\n' "${disk_size}"
printf '\n'

qemu-img convert -O qcow2 "${base_image}" "${output_image}"
qemu-img resize "${output_image}" "${disk_size}" >/dev/null

printf 'Booting provisioning VM:\n'
printf '  qemu: %s\n' "${qemu_bin}"
printf '  ssh forward: localhost:%s -> guest:22\n' "${ssh_port}"
printf '  seed disk: %s\n' "${seed_img}"
printf '  build timeout: %ss\n' "${build_timeout}"
printf '\n'
printf 'If provisioning hangs, inspect over SSH with:\n'
printf '  ssh -p %s %s@localhost\n' "${ssh_port}" "${vm_user}"
printf '\n'

qemu_cmd=(
    "${qemu_bin}"
    -enable-kvm
    -m "${memory_mb}"
    -smp "${cpu_count}"
    -cpu host
    -no-reboot
    -nographic
    -serial mon:stdio
    -nic "user,model=virtio-net-pci,hostfwd=tcp::${ssh_port}-:22"
    -drive "file=${output_image},if=virtio"
    -drive "file=${seed_img},format=raw,if=virtio,readonly=on"
)

if ((${#extra_qemu_args[@]} > 0)); then
    qemu_cmd+=("${extra_qemu_args[@]}")
fi

set +e
timeout --foreground "${build_timeout}" "${qemu_cmd[@]}"
qemu_exit_code=$?
set -e

if [[ "${qemu_exit_code}" -eq 124 ]]; then
    printf '\nBuild timed out after %ss.\n' "${build_timeout}" >&2
    printf 'The partially provisioned image was left at: %s\n' "${output_image}" >&2
    exit 1
fi

if [[ "${qemu_exit_code}" -ne 0 ]]; then
    printf '\nQEMU exited with code %s while provisioning the image.\n' "${qemu_exit_code}" >&2
    printf 'The partially provisioned image was left at: %s\n' "${output_image}" >&2
    exit "${qemu_exit_code}"
fi

printf '\nImage build completed successfully.\n'
printf 'Built image: %s\n' "${output_image}"
printf 'Boot it with:\n'
printf '  ./nejudge/qemu-cloud.bash --image %s\n' "${output_image}"
