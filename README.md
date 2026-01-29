# CH32V006F4P6 WS2812C LED Controller

A fully functional WS2812C (NeoPixel) LED strip controller based on the **CH32V006F4P6** microcontroller with advanced features like battery monitoring and various LED effects.

## Features

✨ **WS2812C LED Control**
- 8x addressable RGB LEDs (WS2812C)
- Multiple color modes (Red, Green, Blue, Yellow, Cyan, Magenta, White)
- Adjustable brightness (0-255)

🔌 **Running Light Effects**
- Cycle 1: Yellow running light forward (1→8)
- Cycle 2: Blinking red brake light
- Cycle 3: Yellow running light backward (8→1)

🔋 **Battery Monitoring**
- ADC-based voltage measurement via PA2
- 2x 10kΩ voltage divider for battery monitoring
- Calibrated output in volts

💻 **Serial Menu**
- Interactive control via UART (115200 Baud)
- Helpful debug output

## Hardware Pin Assignment

| Function | Pin | Description |
|----------|-----|-------------|
| **WS2812C Data** | PC6 (WLEDIN) | LED strip data line |
| **Status LED** | PC1 | Test LED for debugging |
| **Battery ADC** | PA2 (BATADC) | Battery voltage measurement |
| **UART TX** | PD5 | Serial communication (TX) |
| **UART RX** | PD6 | Serial communication (RX) |

## Serial Commands

Connect to the UART interface (115200 Baud) and use the following commands:

| Command | Function |
|---------|----------|
| `i` | Show chip information |
| `h` | Show help menu |
| `l` | Blink test LED on PC1 (5x) |
| `w` | WS2812C full test (all colors) |
| `s` | WS2812C running light test (3 cycles) |
| `a` | Read battery voltage |
| `r` | Set all LEDs RED |
| `y` | Set all LEDs YELLOW (Orange-Yellow) |
| `g` | Set all LEDs GREEN |
| `b` | Set all LEDs BLUE |
| `o` | Turn all LEDs OFF |

## ADC Calibration

Battery voltage measurement is calibrated to:
- **Vref_mV = 4900** (measured: 3.3V BAT → ADC 1377)
- **Formula**: `V_battery = ADC_value * 2 * 4900 / 4095`

If you need different reference voltage, measure:
1. Known voltage with multimeter
2. Read ADC value (command: `a`)
3. Calculate new calibration constant: `Vref_mV = (battery_V * 4095) / (ADC_value * 2)`
4. Update value in `src/main.cpp` at `read_battery_adc()`

## Brightness Settings

Default brightness is set to **20/255** (approx. 8%) to save power consumption.

To change, edit `src/main.cpp` line ~25:
```cpp
#define BRIGHTNESS 20   // Values: 10=very dark, 20=comfortable, 50=medium, 255=maximum
```

## WS2812C Timing

The code uses precise **bitbanging** for WS2812C signals:
- **High-time 1-bit**: ~0.7µs (25 NOP instructions)
- **High-time 0-bit**: ~0.35µs (5 NOP instructions)
- **Latch-time**: 60µs pause between frames

Timing is optimized for **24MHz system clock**.

---

**Enjoy your LED project!** 🎉
