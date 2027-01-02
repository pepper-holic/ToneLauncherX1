# Footswitches wired to the controller

[한국어](Footswitch.ko.md)

How to switch presets, scenes and Boost with footswitches wired to the 4.3B and the 3.5-inch boards. **Scenes and Boost need version 0.2.2 or later.** Earlier versions only switch presets and effects.

## Choose the connection

| Board | To the board | SX1509 expander |
|---|---|---|
| Waveshare 4.3B | up to 2 | up to 16 |
| JC3248W535 (3.5-inch) | up to 4 | up to 16 |
| Waveshare 3.5B | up to 4 | up to 16 |
| Web menu | **Footswitches** | **External footswitches** |

- Use **momentary** switches, which are closed only while pressed. Latching switches don't work.
- Turn all power off before wiring.
- Don't count the footswitch of the ToneX One itself. Use it as before.

## Option 1: wired to the board

Connect one side of each switch to the terminal below and the other side to GND.

| Board | 1 | 2 | 3 | 4 |
|---|---|---|---|---|
| [4.3B](https://github.com/Builty/TonexOneController/blob/main/HardwarePlatform_Waveshare4.3B.md#footswitches) | DI0 | DI1 | - | - |
| [JC3248W535](https://github.com/Builty/TonexOneController/blob/main/HardwarePlatform_JC3248W535.md#footswitches) | GPIO5 | GPIO6 | GPIO7 | GPIO15 |
| [Waveshare 3.5B](https://github.com/Builty/TonexOneController/blob/main/HardwarePlatform_Waveshare3.5B.md#footswitches) | GPIO38 | GPIO39 | GPIO40 | GPIO41 |

The board names open the wiring pictures of the original project.

On the **4.3B**, use the GND next to DI0 and DI1, and connect nothing to VIN. **Holding switch 1 for more than 8 seconds resets the controller settings.** The 3.5-inch boards don't do this.

![Footswitch wiring of the 4.3B](wiring-43b-footswitch.png)

## Option 2: wired to an SX1509 expander

You need the [SparkFun SX1509 board](https://www.sparkfun.com/sparkfun-16-output-i-o-expander-breakout-sx1509.html). Expanders with another chip don't work.

### 1. Change the address

On the back of the SX1509, at ADD0 and ADD1, **cut the thin track on the 0 side and solder the 1 side**. The address becomes 0x71.

![SX1509 address](https://github.com/user-attachments/assets/84030e88-f6e7-4fc0-8230-3fff6dc1235a)

### 2. Connect the SX1509 to the board

| SX1509 | 4.3B terminal | JC3248W535 | Waveshare 3.5B |
|---|---|---|---|
| 3V3 | VOUT | 3.3 V | 3.3 V |
| GND | the GND of the I2C group | GND | GND |
| SCL | SCL | GPIO17 | GPIO7 |
| SDA | SDA | GPIO18 | GPIO8 |

**Measure the supply before you connect it to 3V3: it must be 3.3 V.** A resistor on the 4.3B sets VOUT to 3.3 V or 5 V, and 5 V can damage the SX1509.

Wiring pictures of the original project:

| 4.3B | JC3248W535 | Waveshare 3.5B |
|---|---|---|
| [![4.3B and SX1509](https://github.com/user-attachments/assets/0cfaa971-6afc-41d9-9ee7-74fc7572e22d)](https://github.com/Builty/TonexOneController/blob/main/HardwarePlatform_Waveshare4.3B.md#footswitches_ext) | [![JC3248W535 and SX1509](https://github.com/user-attachments/assets/6f99255a-0b11-4f05-a92f-8996177533b5)](https://github.com/Builty/TonexOneController/blob/main/HardwarePlatform_JC3248W535.md#footswitches_ext) | [![Waveshare 3.5B and SX1509](https://github.com/user-attachments/assets/b41df9c1-a013-4ab5-a47c-96d3bce64b41)](https://github.com/Builty/TonexOneController/blob/main/HardwarePlatform_Waveshare3.5B.md#footswitches_ext) |

### 3. Connect the switches

Switch 1 goes to input **0**, switch 2 to **1**, switch 3 to **2**, switch 4 to **3**, and so on. The other side of each switch goes to GND of the SX1509.

## Web settings

1. Turn the controller on and connect your phone to the WiFi `TonexConfig` within 60 seconds.
2. Open `http://tonex.local`. If it doesn't open, turn mobile data off or use `http://192.168.4.1`.
3. Open **Footswitches** for switches on the board, or **External footswitches** for an SX1509.
4. For an SX1509, keep the I2C address at **0x71**.
5. Set the preset layout to **Off**.
6. Fill in the table for your number of switches, then press **Save and restart**.

A "-" means that there is no value to choose.

### Two switches

| Row | Switch | Function | Value 1 | Value 2 |
|---|---|---|---|---|
| FX1 | Switch 1 | PRESET UP | - | - |
| FX2 | Switch 2 | SCENE | 1 | 2 |

### Four switches

| Row | Switch | Function | Value 1 | Value 2 |
|---|---|---|---|---|
| FX1 | Switch 1 | PRESET UP | - | - |
| FX2 | Switch 2 | PRESET DOWN | - | - |
| FX3 | Switch 3 | SCENE | 1 | 2 |
| FX4 | Switch 4 | SCENE | 3 | 3 |

To use switch 4 for Boost, choose **BOOST** as its function.

### Six switches (SX1509)

| Row | Switch | Function | Value 1 | Value 2 |
|---|---|---|---|---|
| FX1 | Switch 1 | PRESET UP | - | - |
| FX2 | Switch 2 | PRESET DOWN | - | - |
| FX3 | Switch 3 | SCENE | 1 | 1 |
| FX4 | Switch 4 | SCENE | 2 | 2 |
| FX5 | Switch 5 | SCENE | 3 | 3 |
| FX6 | Switch 6 | BOOST | - | - |

There are four FX rows for switches on the board and eight for an SX1509. With more switches, use a preset layout too. It takes the switches from number 1 on, so give the FX rows the numbers after it: with 1x4, start at switch 5.

## Scenes

- Save the scenes of each preset first. 1 is Rhythm, 2 is Lead and 3 is Solo.
- With two different values, each press goes back and forth between the two scenes. With the same value twice, it loads that one scene.
- Wired switches keep their function in the performance mode.

## Troubleshooting

| Problem | Check |
|---|---|
| SCENE and BOOST aren't in the list | The version is older than 0.2.2. Update it |
| A press only says that nothing is saved | Save that scene in this preset |
| Boost doesn't turn on | The master volume is already at its maximum. Lower it a little |
| A switch chooses a preset instead of its function | Set the preset layout to Off |
| No SX1509 switch works | Check that you used External footswitches, then the address (0x71), SDA, SCL and GND, and restart |
