# Hunter X-Core ESPHome Installation Guide

This guide will walk you through installing the ESPHome firmware on your ESP8266 or ESP32 to control your Hunter X-Core irrigation controller.

## Hardware Requirements

### Supported Microcontrollers

- **ESP8266**: Wemos D1 Mini, NodeMCU, or similar
- **ESP32**: ESP32 DevKit, ESP32-WROOM-32, or similar

### Hunter X-Core Controller

- Hunter X-Core 401, 601, 801, or similar models
- Access to the REM (Remote) terminal on the controller

### Additional Components

- 2-wire hookup wire to connect `REM` and `AC#2`
- Isolated 5V DC power supply (USB charger or dedicated)
- Resistors: 1x 470 Ω–1 kΩ (reference tie), 1x 1–4.7 kΩ (series on `REM`)
- Optional: breadboard, PCB, ESD clamp diodes

## Wiring Diagram and SmartPort Connection

The Hunter SmartPort uses three terminals:

- **AC#1 and AC#2** - 24 VAC supply
- **REM** - one-wire data line, signalling referenced to `AC#2`

> **Warning:** Keep the ESP's power supply fully isolated. Do not plug the ESP into a computer while it is wired into the controller unless you maintain galvanic isolation. A common ground between the PC and the Hunter unit defeats the floating reference and can damage the controller or the ESP.

### Determine Your Unit's Logic Level

Depending on your X-Core revision, the internal logic rails sit approximately −3.3 V or −5 V relative to `AC#2`, and `REM` signaling is referenced to `AC#2`. Before wiring permanently, you must verify your unit:

1. Power the ESP from an isolated charger **only** (do not connect to a PC).
2. Temporarily tie `3V3` to `AC#2` through a ~1 kΩ resistor.
3. Measure with a Digital Multimeter (DMM):
   - If ESP GND reads about −3.3 V relative to `AC#2`, you have a **−3.3 V unit**.
   - If tying `+5 V` to `AC#2` yields ~−5 V at ESP GND, you have a **−5 V unit**.

### Wiring Option 1: External Power Supply (Recommended)

Use an isolated 5V phone charger to power the ESP board.

**For −3.3 V units:**

1. Tie ESP `3V3` to `AC#2` through a 470 Ω–1 kΩ resistor (do not hard-short).
2. Connect `GPIO16` (ESP8266) or `GPIO18` (ESP32) to `REM` through a 1–4.7 kΩ series resistor.
3. _(Optional)_ Add an ESD clamp on `REM` (USB‑grade ESD diode pair to `3V3` and ESP GND).

**For −5 V units:**

1. Tie charger `+5 V` to `AC#2` through a 470 Ω–1 kΩ resistor.
2. Connect `GPIO16` (ESP8266) or `GPIO18` (ESP32) to `REM` through a 1–4.7 kΩ series resistor.
3. _(Optional)_ Add an ESD clamp on `REM`.

### Wiring Option 2: Using 24 VAC from SmartPort

You can power the ESP directly from the AC terminals using an isolated 24 VAC → 5 V (or 3.3 V) converter module.

- Maintain isolation and then apply the exact same reference‑tie method as in Option 1 (using +3.3 V for −3.3 V units or +5 V for −5 V units, both through 470 Ω–1 kΩ).
- Avoid non‑isolated rectifiers that reference one side of the 24 VAC to the ESP.

## Software Installation

### Prerequisites

1. Install [ESPHome](https://esphome.io/guides/installing_esphome.html)
2. Install [Home Assistant](https://www.home-assistant.io/installation/) (optional, for integration)

### Method 1: ESPHome Dashboard (Recommended)

1. **Start the ESPHome Dashboard**

   ```bash
   esphome dashboard .
   ```

2. **Copy this repository into your ESPHome config directory** so the dashboard can see the YAML files and the `components/` folder.

3. **Create `secrets.yaml`** by copying `config.yaml` and filling in your values:

   ```bash
   cp config.yaml secrets.yaml
   ```

4. **Adopt the configuration** in the dashboard by opening `hunter-xcore-esp8266.yaml` or `hunter-xcore-esp32.yaml`.

5. **Install the firmware**
   - Connect the ESP device via USB
   - Click **Install** → **Plug into this computer**
   - Follow the on-screen wizard

### Method 2: Command Line

1. **Clone the repository**

   ```bash
   git clone <repository-url>
   cd esphome-hunter-xcore
   ```

2. **Create your secrets file**

   ```bash
   cp config.yaml secrets.yaml
   # Edit secrets.yaml with your WiFi, MQTT, and device credentials
   ```

3. **Compile and upload**

   ```bash
   # ESP8266 (Wemos D1 Mini)
   esphome run hunter-xcore-esp8266.yaml

   # ESP32
   esphome run hunter-xcore-esp32.yaml
   ```

   The first flash requires a USB cable. Subsequent updates can be delivered over the air.

## Configuration

### WiFi Setup

Update your `secrets.yaml` file with your network credentials:

```yaml
wifi_ssid: "YourWiFiNetwork"
wifi_password: "YourWiFiPassword"
```

### API Encryption

API encryption is commented out by default. To enable it, uncomment the `encryption` block in `hunter-xcore-common.yaml` and add a generated key to `secrets.yaml`:

```yaml
api_encryption_key: "your-32-character-base64-key"
```

You can generate a key with `openssl rand -base64 32` or let the ESPHome dashboard create one when you add the device to Home Assistant.

### Pin Configuration

The data pin is exposed as a substitution in the platform-specific YAML files:

- **ESP8266** (`hunter-xcore-esp8266.yaml`): `data_pin: "16"` - GPIO16 (D0 on the Wemos D1 Mini)
- **ESP32** (`hunter-xcore-esp32.yaml`): `data_pin: "18"` - GPIO18

To use a different pin, change the `data_pin` value under `substitutions`. The pin is then applied to the `hunter_roam` component in `hunter-xcore-common.yaml`:

```yaml
hunter_roam:
  id: hunter_roam_instance
  pin:
    number: ${data_pin}
    mode: OUTPUT
```

### Zone Count

The firmware exposes up to 8 zones, but you can limit how many are advertised to Home Assistant and MQTT by setting the `zone_count` secret in `secrets.yaml`:

```yaml
# Hunter X-Core Configuration
zone_count: 8 # Number of zones to expose (1-8)
```

Choose a value that matches your physical controller:

- `4` → Hunter X-Core 401
- `6` → Hunter X-Core 601
- `8` → Hunter X-Core 801

**Behavior:**

- On boot, any zone switch (`switch.hunter_xcore_zone_X`) beyond `zone_count` is marked `internal` and hidden from Home Assistant.
- The `mqtt_zone_control` component rejects MQTT commands targeting zones outside the allowed range with an `INVALID_ZONE` error on `hunter-xcore/result`.
- `zone_count` is a compile-time substitution. Changing it requires recompiling and re-flashing the firmware. OTA works fine for the upload step.

## Testing the Installation

1. **Power on**
   - Connect the ESP device to its power source
   - Check the ESPHome logs for a successful WiFi connection

2. **Web interface (ESP32 only)**
   - Open a browser and navigate to the device IP address
   - Log in with `web_username` / `web_password` from `secrets.yaml`
   - Toggle a zone switch to verify control

3. **Home Assistant integration**
   - The device auto-discovers in Home Assistant's ESPHome integration
   - Approve the device and, if prompted, paste the API encryption key

## Troubleshooting

### Common Issues

**Device won't connect to WiFi**

- Verify `wifi_ssid` and `wifi_password` in `secrets.yaml`
- Check WiFi signal strength at the controller's location
- Use a 2.4 GHz SSID (the ESP8266 does not support 5 GHz)
- If all else fails, connect to the `HunterXCoreAP` fallback hotspot

**Zones not responding**

- Verify the `REM` and `AC#2` wiring, including the series and reference resistors
- Confirm the Hunter X-Core has power and is not in `OFF` mode
- Check the ESPHome logs for `hunter_roam` messages when sending a command
- If the D1 Mini works but the ESP32 does not (or vice versa), double-check the `data_pin` substitution

**Compilation errors**

- Update ESPHome: `pip install -U esphome`
- Verify the YAML indentation and that the `components/` directory is in the project root
- Make sure `secrets.yaml` defines every key referenced by the YAML files

**OTA updates failing**

- Ensure the device and the host are on the same subnet
- Verify `ota_password` in `secrets.yaml`
- Fall back to USB flashing if OTA fails

### Debug Mode

Enable debug logging by changing the logger level:

```yaml
logger:
  level: DEBUG
```

### Recovering from a Bad Configuration

If the device fails to connect to WiFi or API after an update, ESPHome automatically reverts to safe mode after a few reboots. While in safe mode, the fallback hotspot `HunterXCoreAP` becomes available:

1. Connect to `HunterXCoreAP` with a phone or laptop
2. Visit `http://192.168.4.1` in a browser to reconfigure WiFi
3. Alternatively, re-flash over USB with a known-good configuration

## Next Steps

- Review the [Home Assistant Integration](home-assistant-integration.md) guide for dashboards and automation examples
- Customize zone names, icons, and the default watering time in `hunter-xcore-common.yaml`

## Support

For issues and questions:

- Check the [troubleshooting section](#troubleshooting)
- Review the [ESPHome documentation](https://esphome.io/)
- Open an issue on the project repository
