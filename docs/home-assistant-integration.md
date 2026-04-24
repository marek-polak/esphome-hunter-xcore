# Home Assistant Integration Guide

This guide covers integrating the Hunter X-Core ESPHome controller with Home Assistant. Two integration methods are supported: the ESPHome native API (recommended) and MQTT (for broker-based setups).

## ESPHome Native Integration (Recommended)

### Automatic Discovery

1. **Enable the ESPHome integration**
   - In Home Assistant, go to **Settings → Devices & Services**
   - ESPHome should auto-discover the device
   - Click **Configure** and paste the API encryption key (if enabled)

2. **Manual setup** (if auto-discovery fails)
   - Go to **Settings → Devices & Services → Add Integration**
   - Search for **ESPHome**
   - Enter the device IP address and API key

### Available Services

Zone and program control is exposed through ESPHome services:

- **`esphome.hunter_xcore_start_zone`** - Parameters: `zone` (1-8), `time` (1-240 minutes)
- **`esphome.hunter_xcore_stop_zone`** - Parameters: `zone` (1-8)
- **`esphome.hunter_xcore_start_program`** - Parameters: `program` (1-4)

Starting a zone automatically stops any other active zone. When the timer expires, the zone is stopped automatically.

### Available Entities

Status and control information available as Home Assistant entities:

- **`number.hunter_xcore_default_watering_time`** - Default time in minutes to run a zone when started via ESPHome native switch (1-120 mins).
- **`switch.hunter_xcore_zone_1`** to **`switch.hunter_xcore_zone_8`** - Toggle switches for each zone. Turning these on uses the default watering time.
- **`sensor.hunter_xcore_zone_time_remaining`** - Countdown in seconds for the currently active zone. Reaches 0 when finished.
- **`sensor.hunter_xcore_zone_status`** - Current zone activity ("Zone 1 started for 10 minutes", "Zone 2 stopped")
- **`sensor.hunter_xcore_last_zone_action`** - Last action performed ("start_zone_1_10min", "stop_zone_2")
- **`sensor.hunter_xcore_wifi_signal`** - WiFi signal strength in dBm
- **`sensor.hunter_xcore_uptime`** - Device uptime in hours
- **`sensor.hunter_xcore_ip_address`** - Device IP address
- **`sensor.hunter_xcore_mac_address`** - Device MAC address
- **`sensor.hunter_xcore_connected_ssid`** - Connected WiFi network name

**Important note on state tracking:** The Hunter SmartPort protocol is write-only. When Home Assistant reports that a zone started or stopped, it only confirms that the ESPHome node transmitted the command. The firmware cannot query the Hunter controller to verify that the sprinkler hardware actually executed the command.

## Dashboard Configuration

Since ESPHome handles the zone logic natively, setting up a dashboard in Home Assistant is simple.

### Basic Irrigation Card

A minimal dashboard card using the built-in Home Assistant entities card:

```yaml
type: entities
title: "Irrigation Control"
entities:
  - entity: sensor.hunter_xcore_zone_status
    name: "Current Zone Status"
  - entity: sensor.hunter_xcore_zone_time_remaining
    name: "Time Remaining (s)"
  - type: divider
  - entity: number.hunter_xcore_default_watering_time
    name: "Default Watering Time"
  - type: divider
  - entity: switch.hunter_xcore_zone_1
    name: "Zone 1"
  - entity: switch.hunter_xcore_zone_2
    name: "Zone 2"
  - entity: switch.hunter_xcore_zone_3
    name: "Zone 3"
```

### Advanced UI (Mushroom + Button Card)

For a polished dashboard you can combine several [Mushroom UI](https://github.com/piitaya/lovelace-mushroom) cards. The snippet below assumes that `number.hunter_xcore_default_watering_time`, `sensor.hunter_xcore_zone_time_remaining`, and the zone switches are available in Home Assistant.

```yaml
type: vertical-stack
cards:
  - type: custom:mushroom-title-card
    title: Irrigation
  - type: custom:mushroom-number-card
    entity: number.hunter_xcore_default_watering_time
    primary_info: name
    icon: mdi:timer-cog
    layout: horizontal
    name: Duration
    icon_color: ""
  - type: horizontal-stack
    cards:
      - type: custom:mushroom-entity-card
        entity: switch.hunter_xcore_zone_1
        icon_color: ""
        tap_action:
          action: toggle
        name: Zone 1
      - type: custom:mushroom-entity-card
        entity: switch.hunter_xcore_zone_2
        icon_color: ""
        tap_action:
          action: toggle
        name: Zone 2
      - type: custom:mushroom-entity-card
        entity: switch.hunter_xcore_zone_3
        icon_color: ""
        tap_action:
          action: toggle
        name: Zone 3
  - type: horizontal-stack
    cards:
      - type: tile
        features_position: bottom
        vertical: false
        entity: sensor.hunter_xcore_zone_status
        name: Status
        icon: mdi:information-outline
      - type: custom:mushroom-entity-card
        entity: sensor.hunter_xcore_zone_time_remaining
        icon: mdi:timer-sand
        layout: horizontal
        name: Time Remaining
        icon_color: ""
        fill_container: true
```

![Irrigation Dashboard](./images/irrigation-dashboard.png)

## MQTT Integration (Alternative)

### MQTT Configuration

1. MQTT is already configured in the ESPHome YAML files. Fill in `mqtt_broker`, `mqtt_username`, and `mqtt_password` in `secrets.yaml`.
2. Add the **MQTT** integration in Home Assistant under **Settings → Devices & Services → Add Integration** and point it at the same broker.

### MQTT Autodiscovery

MQTT autodiscovery is **disabled by default** to prevent duplicate entities when both the ESPHome native integration and MQTT are in use.

Enable autodiscovery only if you are using MQTT exclusively (no ESPHome native integration):

1. Edit `hunter-xcore-common.yaml` and set `discovery: true` under the `mqtt` block:
   ```yaml
   mqtt:
     id: mqtt_client
     discovery: true
   ```
2. Recompile and upload the firmware.

If both integrations are active with discovery enabled, Home Assistant will create duplicate entities.

### MQTT Topics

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

## Creating Irrigation Automations

The firmware manages zone timers natively through `number.hunter_xcore_default_watering_time` and `sensor.hunter_xcore_zone_time_remaining`. Home Assistant automations can therefore be very simple: toggle the `switch.hunter_xcore_zone_X` entity and the firmware handles the countdown.

### Scheduled Irrigation Automation

```yaml
# automations.yaml
automation:
  - alias: "Morning Irrigation Schedule"
    trigger:
      - platform: time
        at: "06:00:00"
    condition:
      - condition: numeric_state
        entity_id: sensor.openweathermap_rain_today
        below: 2 # Skip if more than 2mm rain expected
    action:
      # Start Zone 1 using default time
      - service: switch.turn_on
        target:
          entity_id: switch.hunter_xcore_zone_1
      # Delay based on default watering time + 1 min padding
      - delay:
          minutes: "{{ states('number.hunter_xcore_default_watering_time') | int + 1 }}"
      # Start Zone 2
      - service: switch.turn_on
        target:
          entity_id: switch.hunter_xcore_zone_2

  - alias: "Emergency Stop All Irrigation"
    trigger:
      - platform: state
        entity_id: input_boolean.irrigation_emergency_stop
        to: "on"
    action:
      - service: esphome.hunter_xcore_stop_zone
        data:
          zone: "{{ states('sensor.hunter_xcore_zone_status').split(' ')[1] | default(1, true) }}"
```

## Notifications and Monitoring

### Irrigation Status Notifications

```yaml
automation:
  - alias: "Irrigation Status Notification"
    trigger:
      - platform: state
        entity_id: sensor.hunter_xcore_zone_status
    action:
      - service: notify.mobile_app_your_phone
        data:
          title: "Irrigation Update"
          message: "{{ trigger.to_state.state }}"
```

### Device Monitoring

```yaml
automation:
  - alias: "Hunter X-Core Offline Alert"
    trigger:
      - platform: state
        entity_id: sensor.hunter_xcore_zone_status
        to: "unavailable"
        for: "00:05:00"
    action:
      - service: notify.mobile_app_your_phone
        data:
          title: "Irrigation Controller Offline"
          message: "Hunter X-Core controller is not responding"
          data:
            priority: high
```

## Integration with Weather Services

### Weather-Based Irrigation Control

```yaml
automation:
  - alias: "Skip Irrigation if Rain Expected"
    trigger:
      - platform: time
        at: "05:30:00" # 30 minutes before irrigation
    condition:
      - condition: numeric_state
        entity_id: sensor.openweathermap_rain_today
        above: 5 # Skip if more than 5mm rain expected
    action:
      - service: input_boolean.turn_off
        target:
          entity_id: input_boolean.irrigation_enabled
      - service: notify.mobile_app_your_phone
        data:
          title: "Irrigation Skipped"
          message: "Rain expected today - irrigation disabled"

  - alias: "Re-enable Irrigation After Rain"
    trigger:
      - platform: numeric_state
        entity_id: sensor.openweathermap_rain_today
        below: 2
        for: "02:00:00" # Rain stopped for 2 hours
    action:
      - service: input_boolean.turn_on
        target:
          entity_id: input_boolean.irrigation_enabled
```

## Troubleshooting Integration Issues

### ESPHome Integration Problems

- Verify API encryption key matches
- Check network connectivity
- Restart Home Assistant ESPHome integration
- Check ESPHome logs for connection errors

### MQTT Integration Problems

- Verify MQTT broker configuration
- Check MQTT topics are publishing correctly
- Ensure Home Assistant MQTT integration is working
- Test with MQTT client tools

### Entity Not Updating

- Check ESPHome device logs
- Verify Home Assistant can reach the device
- Restart the ESPHome device
- Check for network issues or interference
