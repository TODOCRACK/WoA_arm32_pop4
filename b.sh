cd /home/claude/e8; export WORKSPACE=$PWD/workspace PACKAGES_PATH=/home/claude/edk2:$PWD EDK_TOOLS_PATH=/home/claude/edk2/BaseTools
. /home/claude/edk2/edksetup.sh >/dev/null
GCC5_ARM_PREFIX=arm-linux-gnueabi- timeout 280 build -j$(nproc) -s -n 0 -a ARM -t GCC5 -b DEBUG -p MSM8909Pkg/Devices/pop4.dsc >/tmp/build.log 2>&1
echo exit $?; grep -nE "error|Error " /tmp/build.log | head -15; tail -8 /tmp/build.log
