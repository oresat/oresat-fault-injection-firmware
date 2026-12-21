# Oresat Fault Injection App

### Overview
---
## Hardware

### Supported Boards

Supported boards contain Devicetree overlays in `boards/`.
- Oresat mcxn947_protocard
    - SCL:           TP77
    - SDA:           TP76
    - DAC:           TP28
    - ADC channel 0: TP30 (connects to MAX4211 Iout measurement; Iout = Vsense / Rsense; Rsense = 0.1 ohms)
    - ADC channel 1: TP44
    - ADC channel 26A/B: internal temperature; disabled currently in device tree
- Oresat mcxn947 breakout
---

### Building and Running
| Board         | Build Example                                         |
| ------------- | ----------------------------------------------------- |
| mcxn947_protocard | `west build -p always -b mcxn947_protocard/mcxn947/cpu0` |

#### Flashing

Flashing is done via [probe-rs](probe.rs). Follow their [installation instructions](https://probe.rs/docs/getting-started/installation/).
Once installed, follow their [probe setup instructions](https://probe.rs/docs/getting-started/probe-setup/).

If you have previously installed probe-rs and are on an old version (v<0.32), make sure you follow their uninstalling procedure and use their most up-to-date release.

Flash the build using `west flash`.

To fully erase before flashing, do `west flash --erase`

Note: the CMakeLists.txt file sets the `BOARD_ROOT` so that it does not
need to be specified on the command line.

#### pyOCD

Alternatively, flashing or debugging can be done with [pyOCD](github.com/pyocd/pyocd). By default pyOCD does not have support for the mcxn947.
However, it can be added via a [device family pack](https://support.arm.com/documentation/109350/v6/CMSIS/Basic-concepts/CMSIS-Pack) (DFP). Installing DFPs is accomplished using `cpackget`,
a command line Open-CMSIS-Pack package installer.

If you haven't already, install or upgrade to the latest version of pyOCD (>=0.47.0).

##### Setting up cpackget and Downloading the DFP

Go to the [releases page](https://github.com/Open-CMSIS-Pack/cpackget/releases) and download a stable version. Extract and copy the `cpackget` executable into a location on your path.

Do `cpackget` in a terminal to ensure it has worked. You should see something like:

```sh
cpackget version 2.3.0 (C) 2021-2023 Linaro, 2024-2026 Arm Ltd.
```

Along with some help text. To download the device family pack for our mcxn947, do this in a terminal:

```sh
cpackget add NXP::MCXN947_DFP
```

You should see output like this:

```sh
I: Adding pack "NXP::MCXN947_DFP"
I: Extracting files to /home/will/distroboxes/oresat-zephyr/.cache/arm/packs/NXP/MCXN947_DFP/26.09.00...
```

Take note of where it extracted the files to. It should be `$HOME/.cache/arm/packs/`. pyOCD needs to know where these packs are located, so add this to your .bashrc:

```sh
export CMSIS_PACK_ROOT=$HOME/.cache/arm/packs
```

If it extracted elsewhere, you may want to look into why, but ultimately $CMSIS_PACK_ROOT needs to be set to where the packs are located.

##### Using pyOCD with west

Flashing:
```sh
west flash -r pycod
```

Debugging:
```sh
west debug -r pyocd
```

RTT:
```sh
west rtt -r pyocd
```

##### When You Might Want to Use pyOCD Instead of probe-rs

At the time of writing `probe-rs` does not support [rtos aware debugging](https://www.segger.com/products/debug-probes/j-link/tools/j-link-gdb-server/thread-aware-debugging/) while `pyOCD` does.
`pyocd`, as it is a more mature tool than `probe-rs`, also has additional features like `pyocd commander` that may at times be useful.

`probe-rs` is selected as the default runner because it supports the mcxn947 without any additional DFP management.

### Logging

Logging is outputted over [RTT](https://www.segger.com/products/debug-probes/j-link/technology/about-real-time-transfer/).

To see RTT output run `west rtt`
