# ESPHome Hunter X-Core Controller

[![ESPHome](https://img.shields.io/badge/ESPHome-Compatible-blue.svg)](https://esphome.io/)
[![Home Assistant](https://img.shields.io/badge/Home%20Assistant-Compatible-green.svg)](https://www.home-assistant.io/)
[![License: GPL v3](https://img.shields.io/badge/License-GPLv3-blue.svg)](https://www.gnu.org/licenses/gpl-3.0)

An ESPHome-based WiFi controller for Hunter X-Core irrigation systems, enabling smart home integration and remote control of your sprinkler zones.

## Features

- **WiFi Control**: Remote control of up to 8 irrigation zones
- **Home Assistant Integration**: Native ESPHome API with auto-discovery
- **MQTT Support**: Alternative integration for broker-based setups
- **Web Interface**: Built-in web server for direct control (ESP32 only)
- **OTA Updates**: Wireless firmware updates
- **Status Monitoring**: WiFi signal, uptime, and zone status sensors
- **Dual Platform Support**: Works with both ESP8266 and ESP32

## Supported Hardware

### Microcontrollers

- **ESP8266**: Wemos D1 Mini, NodeMCU, or compatible boards
- **ESP32**: ESP32 DevKit, ESP32-WROOM-32, or compatible boards

### Hunter Controllers

- Hunter X-Core 401, 601, 801, and similar models
- Any Hunter controller with a REM (Remote) terminal

## Quick Start

### 1. Hardware Setup

Connect your ESP device to the Hunter X-Core controller:

```
Hunter X-Core    ESP8266 (D1 Mini)    ESP32
REM     -------> D0 (GPIO16)   -----> GPIO18
GND     -------> GND           -----> GND
```

### 2. Software Installation

**Option A: ESPHome Dashboard**

1. Install ESPHome and start the dashboard
2. Create a new device using the provided YAML configuration
3. Update `secrets.yaml` with your WiFi credentials
4. Flash the firmware to your ESP device

**Option B: Command Line**

```bash
git clone <repository-url>
cd esphome-hunter-xcore
cp config.yaml secrets.yaml
# Edit secrets.yaml with your settings
esphome run hunter-xcore-esp8266.yaml  # or hunter-xcore-esp32.yaml
```

### 3. Home Assistant Integration

Once the device is on your network, it appears automatically in Home Assistant's ESPHome integration. If you enable API encryption in the YAML file, paste the key when Home Assistant prompts for it.

## Project Structure

```
esphome-hunter-xcore/
├── hunter-xcore-esp8266.yaml          # ESP8266 entry point
├── hunter-xcore-esp32.yaml            # ESP32 entry point
├── hunter-xcore-common.yaml           # Shared logic included by both
├── config.yaml                        # Secrets template (copy to secrets.yaml)
├── components/
│   ├── hunter_roam/                   # Hunter SmartPort protocol driver
│   └── mqtt_zone_control/             # JSON command handler for MQTT
├── docs/
│   ├── installation.md                # Detailed installation guide
│   └── home-assistant-integration.md  # Home Assistant setup guide
└── README.md
```

## Configuration

### Basic Configuration

The YAML files include pre-configured settings for:

- Zone control via ESPHome services and template switches (1-8 zones)
- WiFi, OTA, and API setup
- MQTT command and status topics
- Status monitoring sensors
- Web server interface (ESP32 only)

### Customization

Common customizations include:

- Changing the `data_pin` substitution for a different GPIO
- Renaming zone switches or updating their icons
- Adding extra sensors, switches, or automations
- Adjusting the default watering time range in the `number` component

### Secrets Configuration

Update `secrets.yaml` with your specific settings:

```yaml
wifi_ssid: "YourWiFiNetwork"
wifi_password: "YourWiFiPassword"
api_encryption_key: "your-32-character-api-key"
ota_password: "your-ota-password"
# ... additional settings

# Hunter X-Core Configuration
zone_count: 8 # Number of zones to expose (1-8)
```

### Zone Count Configuration

The `zone_count` secret controls how many irrigation zones are exposed to Home Assistant and MQTT. Set this value to match the number of zones your physical Hunter X-Core controller supports (e.g. `4` for X-Core 401, `6` for X-Core 601, `8` for X-Core 801), or less, if you have only a subset of zones active.

**How it works:**

- On boot, zones with an index higher than `zone_count` are marked as `internal` in ESPHome, so they will not appear as entities in Home Assistant.
- The `mqtt_zone_control` component also uses this value to validate incoming MQTT commands: any zone number outside the configured range is rejected with an `INVALID_ZONE` error on the `hunter-xcore/result` topic.
- ESPHome services (`start_zone`, `stop_zone`) still accept zones 1–8 for compatibility, but hidden zones won't show up as switches in the UI.

To change the number of active zones, update `zone_count` in `secrets.yaml` and re-flash the firmware.

## Hunter ROAM Protocol

This controller implements the Hunter SmartPort (REM) protocol used by the ROAM remote. The implementation is adapted from [hunter-wifi](https://github.com/ecodina/hunter-wifi) by Eloi Codina, which in turn builds on [Sebastien's OpenSprinkler port](https://github.com/seb821/OpenSprinkler-Firmware-Hunter) and Scott Shumate's original 2015 reverse engineering work.

The protocol is a one-wire, write-only bit-banged signal referenced to the `AC#2` terminal. Because it is write-only, the firmware cannot read back the controller's actual state - it can only report whether the command was transmitted.

## Home Assistant Integration

The Hunter X-Core controller supports two communication methods with Home Assistant:

### Method 1: ESPHome Native Integration (Recommended)

Uses ESPHome's native API for direct communication with Home Assistant.

**Features:**

- Automatic device discovery
- Real-time status updates
- Secure encrypted communication
- Low latency control

**Available Services:**

Control zones through ESPHome services in Home Assistant:

- **`esphome.hunter_xcore_start_zone`** - Parameters: `zone` (1-8), `time` (1-240 minutes)
- **`esphome.hunter_xcore_stop_zone`** - Parameters: `zone` (1-8)
- **`esphome.hunter_xcore_start_program`** - Parameters: `program` (1-4)

Starting a zone automatically stops any other zone that is currently running. When the timer expires, the zone is stopped automatically.

**Available Sensors:**

Status information available as Home Assistant entities:

- **`sensor.hunter_xcore_zone_status`** - Current zone activity ("Zone 1 started for 10 minutes", "Zone 2 stopped")
- **`sensor.hunter_xcore_last_zone_action`** - Last action performed ("start_zone_1_10min", "stop_zone_2")
- **`sensor.hunter_xcore_zone_time_remaining`** - Remaining time in seconds for the currently active zone
- **`sensor.hunter_xcore_wifi_signal`** - WiFi signal strength in dBm
- **`sensor.hunter_xcore_uptime`** - Device uptime in hours
- **`sensor.hunter_xcore_ip_address`** - Device IP address
- **`sensor.hunter_xcore_mac_address`** - Device MAC address
- **`sensor.hunter_xcore_connected_ssid`** - Connected WiFi network name

### Method 2: MQTT Integration

Uses MQTT broker for communication, useful for advanced automation scenarios.

**Features:**

- MQTT broker required
- Manual configuration needed
- MQTT autodiscovery disabled by default to prevent duplicate entities
- JSON-based command structure

**Command Topics:**

Send JSON commands to control zones:

- **Zone Control:** `hunter-xcore/zone/{1-8}`

  ```json
  {"action": "start", "time": 10}  // Start zone for 10 minutes
  {"action": "stop"}               // Stop zone
  ```

- **Program Control:** `hunter-xcore/program`
  ```json
  { "program": 1 } // Start program 1
  ```

**Status Topics:**

The device publishes status updates to:

- **`hunter-xcore/result`** - Command results and status messages
  ```json
  {"message": "Start zone 1 for 10 minutes.", "target": 1}
  {"message": "Error: Invalid zone 9. Valid range: 1-8", "target": 9, "error": "INVALID_ZONE"}
  ```

**Sensor Topics:**

The device also publishes sensor data to MQTT topics:

- **`hunter-xcore/sensor/zone_status/state`** - Current zone activity
  - Example values: `"Zone 3 stopped"`, `"Zone 1 started for 10 minutes"`
- **`hunter-xcore/sensor/last_zone_action/state`** - Last performed action
  - Example values: `"start_zone_1_10min"`, `"stop_zone_3"`
- **`hunter-xcore/sensor/zone_time_remaining/state`** - Remaining time in seconds for the currently active zone
- **`hunter-xcore/sensor/wifi_signal/state`** - WiFi signal strength in dBm
- **`hunter-xcore/sensor/uptime/state`** - Device uptime in hours
- **`hunter-xcore/sensor/ip_address/state`** - Device IP address
- **`hunter-xcore/sensor/mac_address/state`** - Device MAC address
- **`hunter-xcore/sensor/connected_ssid/state`** - Connected WiFi network name

## Advanced Features

### Automation Examples

```yaml
# Morning irrigation schedule using ESPHome services
automation:
  - alias: "Morning Watering"
    trigger:
      platform: time
      at: "06:00:00"
    action:
      - service: esphome.hunter_xcore_start_zone
        data:
          zone: 1
          time: 10 # minutes
```

### Weather Integration

Skip irrigation based on weather conditions:

```yaml
condition:
  - condition: numeric_state
    entity_id: sensor.weather_rain_today
    below: 2 # Skip if more than 2mm rain expected
```

## Documentation

See the [`docs/`](docs/) folder for detailed guides:

- [Installation Guide](docs/installation.md) - Wiring, flashing, and configuration
- [Home Assistant Integration](docs/home-assistant-integration.md) - Native API and MQTT setup, dashboard examples
- [Troubleshooting](docs/installation.md#troubleshooting) - Common issues and fixes

## Acknowledgements

- Based on work by [@Ecodina](https://github.com/ecodina/hunter-wifi) and [@seb821](https://github.com/seb821/OpenSprinkler-Firmware-Hunter)

## Contributing

Contributions are welcome! Please feel free to submit pull requests, report bugs, or suggest new features.

### Development Setup

1. Fork the repository
2. Create a feature branch
3. Make your changes
4. Test with your hardware setup
5. Submit a pull request

## License

Given that [Sebastien](https://github.com/seb821/OpenSprinkler-Firmware-Hunter) published his code under the GNU GPL v3, this project follows the same license - see the [LICENSE](LICENSE) file for details.

## Disclaimer

This project is not affiliated with or endorsed by Hunter Industries. Use at your own risk and ensure proper electrical safety when working with irrigation systems.

---

**Made with ❤️ for the Home Assistant and ESPHome communities**
