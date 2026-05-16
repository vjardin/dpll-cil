# dpll-cli

Minimal userspace CLI for the kernel DPLL Generic Netlink family
(`linux/dpll.h`, `Documentation/netlink/specs/dpll.yaml`). Reads DPLL
device and pin state from drivers like `zl3073x-spi` (Microchip
ZL30733/4/5) but using the kernel driver.

## Build

```sh
# Host build (verifies the C compiles + runs on this machine):
make LINUX_DIR=/path/to/linux
./dpll-cli help

# Static aarch64 build for a target initramfs:
make CROSS_COMPILE=aarch64-linux-gnu- LINUX_DIR=/path/to/linux STATIC=1
file dpll-cli  # -> "ELF 64-bit LSB executable, ARM aarch64, ... statically linked"
```

`LINUX_DIR` must point at a kernel tree with the YNL artefacts
generated, i.e. `$LINUX_DIR/tools/net/ynl/generated/dpll-user.{c,h}`
must already exist. To produce them (one-time host step per
kernel-version):

```sh
sudo apt-get install -y python3-jsonschema python3-yaml
make -C $LINUX_DIR/tools/net/ynl generated
```

The build pre-includes `$LINUX_DIR/include/uapi/linux/dpll.h` so the
kernel tree's UAPI wins over a potentially-older `/usr/include/linux/dpll.h`
shipped by libc. See the `Makefile` comment for the underlying
`-D_LINUX_DPLL_H -include ...` trick.

## Use

```sh
# Dump every DPLL device the kernel knows about:
dpll-cli dev get

# Dump every DPLL pin + its per-parent state:
dpll-cli pin get
```

Sample output:

```
dpll 0
  module       : zl3073x
  type         : pps
  mode         : automatic
  lock-status  : locked-ho-acq
  clock-id     : 0x00007cbf30000000
pin 0
  module       : zl3073x
  board-label  : REF0
  type         : ext
  frequency    : 10000000 Hz
  parent dpll 0: dir=input state=selectable prio=8
```

## Coexistence

The tool talks netlink, not raw SPI. In fact it needs the
kernel driver bound so a DPLL device gets registered with the
netlink subsystem in the first place. This is the opposite of
`zl30733_id` (which is a raw-SPI bring-up fallback).
