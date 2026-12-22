# I2C Hanger Pico Test Rig

This is testing firmware targeting a Rpi Pico. It is designed to be a testing rig for the i2c hanger fault routine.

## Circuit Set Up

The easiest way to do this is by putting the pico on a breadboard.
The pico i2c0 and i2c1 need to be on the same i2c bus.
The fault injection board needs to have it's scl-gpios and sda-gpios hooked up to this bus, and the reset-gpios wired to the Pico's GPIO6.
There also needs to be an LED on the pico's gpio22.

![Example Wiring Setup](pics/picohanger.jpg)

## Building and Flashing

### With an RPi Debugger

Make sure you have [probe-rs](https://probe.rs/docs/getting-started/installation/) set up.

With the RPi Debugger attached and the Pico powered, do:

```sh
cargo run -r
```

To both build and flash the program to the pico.

### Without an RPi Debugger

First, install [picotool](https://github.com/raspberrypi/picotool).

Then, in `.cargo/config.toml`, change the `runner` field to:

```toml
runner = "picotool load -u -v -x -t elf"
```

Put the pico into BOOTSEL mode and do:

```sh
cargo run -r
```

To both build and flash the program to the pico.
