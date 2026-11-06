set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_PROCESSOR aarch64)

set(CMAKE_SYSROOT "${CMAKE_CURRENT_LIST_DIR}/sysroot")

set(CMAKE_C_COMPILER clang)
set(CMAKE_C_COMPILER_TARGET aarch64-redhat-linux-gnu)

set(CMAKE_EXE_LINKER_FLAGS_INIT "-fuse-ld=lld")
set(CMAKE_SHARED_LINKER_FLAGS_INIT "-fuse-ld=lld")
set(CMAKE_MODULE_LINKER_FLAGS_INIT "-fuse-ld=lld")

set(CMAKE_FIND_ROOT_PATH "${CMAKE_SYSROOT}")
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)

# NOTE: To install dependencies to sysroot on fedora use:
# mkdir -p "$PWD/sysroot/usr/"{bin,sbin,lib,lib64}
# ln -s usr/bin   "$PWD/sysroot/bin"
# ln -s usr/sbin  "$PWD/sysroot/sbin"
# ln -s usr/lib   "$PWD/sysroot/lib"
# ln -s usr/lib64 "$PWD/sysroot/lib64"
# sudo dnf install \
#     --installroot="$PWD/sysroot" \
#     --releasever="$(rpm -E %fedora)" \
#     --forcearch=aarch64 \
#     --use-host-config \
#     --disablerepo="*" \
#     --enablerepo="fedora,updates" \
#     --setopt=tsflags=noscripts \
#     --setopt=install_weak_deps=False \
#     --setopt=cachedir="$PWD/.cache/dnf/pkg" \
#     --setopt=logdir="$PWD/.cache/dnf/logs" \
#     -y \
#     gcc
