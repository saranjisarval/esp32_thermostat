# ESP32 Smart Thermostat

A fully-featured thermostat system built on ESP32 with web-based control, temperature monitoring, and smart plug integration.

![Version](https://img.shields.io/badge/version-1.0-blue)
![Platform](https://img.shields.io/badge/platform-ESP32-green)
![License](https://img.shields.io/badge/license-MIT-brightgreen)

---

## 📋 Table of Contents

- [Features](#-features)
- [Hardware Requirements](#-hardware-requirements)
- [Wiring Diagram](#-wiring-diagram)
- [Software Setup](#-software-setup)
- [Configuration](#-configuration)
- [Web Interface](#-web-interface)
- [OLED Display](#-oled-display)
- [Usage](#-usage)
- [Troubleshooting](#-troubleshooting)
- [Technical Specifications](#-technical-specifications)

---

## ✨ Features

### Core Functionality
- ✅ **Real-time Temperature Monitoring** - BMP280/BME280 sensor with 0.1°C accuracy
- ✅ **Automatic Heater Control** - Hysteresis-based temperature regulation
- ✅ **WiZ Smart Plug Integration** - UDP-based control of heating devices
- ✅ **OLED Display** - 128x64 pixel display with status icons
- ✅ **Web Interface** - Mobile-responsive configuration portal
- ✅ **Persistent Storage** - All settings saved to flash memory

### Advanced Features
- 🌐 **WiFi Configuration** - Update credentials via web interface
- 🔄 **Automatic WiFi Fallback** - Falls back to "Amber12" if primary fails
- 🔌 **Plug Connectivity Monitor** - Real-time ping-based status checking
- 📊 **Adjustable Hysteresis** - Fine-tune heating control (0.1-3.0°C)
- ⏱️ **System Uptime Tracking** - Monitor device runtime
- 💾 **Low Memory Footprint** - Uses only ~80KB flash, ~50KB RAM
- 🔒 **Reliable Operation** - Auto-reconnect for WiFi and sensor recovery

### Display Features
- 📟 **Graphical Icons** - WiFi and plug connectivity indicators
- 🌡️ **Large Temperature Display** - Easy-to-read current temperature
- 🎯 **Target Temperature** - Shows desired setpoint
- 🔥 **Heater Status** - Visual indication (HEATING/IDLE)
- 📡 **10-Second IP Display** - Shows IP address on boot for easy access

---

## 🛠️ Hardware Requirements

### Components

| Component | Specification | Quantity | Est. Cost |
|-----------|--------------|----------|-----------|
| ESP32 DevKit | AZ-Delivery ESP-32 Dev Kit C V4 | 1 | £6-8 |
| BMP280/BME280 | I2C Temperature Sensor | 1 | £2-4 |
| SSD1306 OLED | 128x64 I2C Display | 1 | £4-6 |
| WiZ Smart Plug | Any WiZ-compatible plug | 1 | £12-20 |
| Jumper Wires | Male-to-Female | 8 | £1.50 |
| USB Cable | Micro-USB for programming | 1 | £2 |
| **Total** | | | **~£30** |

### Optional
- Power adapter (5V 2A) for standalone operation
- Enclosure for mounting

---

## 🔌 Wiring Diagram

```
┌─────────────────────────────────────────────────────────────┐
│                        ESP32 DevKit                         │
│                                                             │
│  3.3V ──┬──────────────────→ VCC (BMP280)                 │
│         └──────────────────→ VCC (SSD1306)                 │
│                                                             │
│  GND  ──┬──────────────────→ GND (BMP280)                 │
│         └──────────────────→ GND (SSD1306)                 │
│                                                             │
│  GPIO21 (SDA) ──┬──────────→ SDA (BMP280)                 │
│                 └──────────→ SDA (SSD1306)                 │
│                                                             │
│  GPIO22 (SCL) ──┬──────────→ SCL (BMP280)                 │
│                 └──────────→ SCL (SSD1306)                 │
│                                                             │
└─────────────────────────────────────────────────────────────┘

Notes:
- Both BMP280 and SSD1306 share the same I2C bus
- Use 3.3V power (NOT 5V) for sensors
- Keep wire lengths under 30cm for reliable I2C communication
```

### I2C Addresses
- **BMP280**: 0x76 or 0x77 (auto-detected)
- **SSD1306**: 0x3C (default)

---

## 💻 Software Setup

### Prerequisites
- [PlatformIO](https://platformio.org/) (VS Code extension or CLI)
- USB drivers for ESP32 (CP2102/CH340)

### Installation Steps

1. **Clone or Download Project**
   ```bash
   cd /path/to/projects
   git clone <your-repo-url>
   cd esp32_thermostat
   ```

2. **Install Dependencies**
   ```bash
   pio lib install
   ```

3. **Connect ESP32**
   - Connect ESP32 to computer via USB
   - Note the serial port (e.g., `/dev/cu.SLAB_USBtoUART`)

4. **Build Project**
   ```bash
   pio run
   ```

5. **Upload Firmware**
   ```bash
   pio run --target upload
   ```

6. **Monitor Serial Output**
   ```bash
   pio device monitor
   ```

### Libraries Used
- ESPAsyncWebServer ^1.2.3
- AsyncTCP ^1.1.1
- Adafruit BMP280 Library ^2.6.8
- Adafruit SSD1306 ^2.5.9
- Adafruit GFX Library ^1.11.9
- ArduinoJson ^6.21.0

---

## ⚙️ Configuration

### Initial Setup

1. **Default WiFi Credentials**
   - SSID: `Amber12`
   - Password: `tw182dz@Amber`
   - Device will connect to this by default

2. **First Boot**
   - Watch OLED display for IP address (shown for 10 seconds)
   - Note the IP address displayed
   - Open web browser to `http://<IP_ADDRESS>`

3. **Configure WiZ Plug**
   - Find your WiZ plug's IP address (check WiZ app or router)
   - Enter IP in web interface under "WiZ Plug Configuration"

### Configuration Options

All configuration is done via the web interface:

#### Temperature Control
- **Target Temperature**: 15-30°C (adjustable in 0.5°C steps)
- **Hysteresis**: ±0.1-3.0°C (default: ±0.5°C)

#### WiZ Plug
- **IP Address**: Configure plug's static IP
- **Connectivity Status**: Real-time ping check every 30 seconds

#### WiFi Settings
- **SSID**: Your WiFi network name
- **Password**: Network password
- **Note**: Device restarts after WiFi update
- **Fallback**: Automatically tries Amber12 if connection fails

---

## 🌐 Web Interface

### Access
Open your web browser and navigate to:
```
http://<ESP32_IP_ADDRESS>
```

### Features

#### Status Section
Displays real-time information:
- Current Temperature (large display)
- Target Temperature
- Hysteresis (±°C)
- Heater Status (HEATING/IDLE)
- WiZ Plug IP + Connectivity (✓/✗)
- System Uptime
- Free Heap Memory

#### Temperature Control
- **Target Temperature Input**: Set desired temperature
- **Hysteresis Input**: Adjust control sensitivity

#### WiZ Plug Configuration
- **IP Address Input**: Update plug's IP address
- **Connection Test**: Automatic after save

#### WiFi Configuration
- **SSID Input**: Change WiFi network
- **Password Input**: Update WiFi password
- **Auto-Restart**: Device restarts after update
- **Fallback Notice**: Shows Amber12 as fallback

### Auto-Refresh
- Page automatically refreshes every 10 seconds
- No manual reload needed for status updates

---

## 📟 OLED Display

### Display Layout

```
┌────────────────────────┐
│Thermostat       [🔌][📶]│ ← Icons: Plug & WiFi status
│                       │
│ 20.8°C                │ ← Current temperature (large)
│                       │
│Target: 21.0°C         │ ← Target temperature
│                       │
│HEATING                │ ← Status (HEATING or IDLE)
└───────────────────────┘
```

### Status Icons
- **📶 WiFi Connected**: Solid WiFi icon (top right)
- **📶 WiFi Disconnected**: WiFi icon with X
- **🔌 Plug Connected**: Plug icon visible (when ping successful)
- **🔌 Plug Disconnected**: Plug icon hidden

### Startup Sequence
1. **Boot Message** (2 seconds)
   ```
   ESP32 Thermostat
   Starting...
   ```

2. **WiFi Connection** (during connection)
   ```
   Connecting...
   ```

3. **IP Address Display** (10 seconds)
   ```
   WiFi Connected!
   
   IP Address:
   192.168.1.123
   
   Open in browser
   to configure
   ```

4. **Normal Operation** (continuous)
   - Updates every 1 second
   - Shows temperature, target, and status

---

## 🎮 Usage

### Basic Operation

1. **Power On**
   - Device boots and connects to WiFi
   - IP address displayed on OLED for 10 seconds
   - Loads saved configuration from flash

2. **Automatic Control**
   - Reads temperature every 10 seconds
   - Compares with target ± hysteresis
   - Controls heater via WiZ plug as needed

3. **Manual Adjustments**
   - Open web interface
   - Change target temperature or hysteresis
   - Click "Set" button
   - Settings saved automatically

### Heating Logic

**Default:** Target = 21.0°C, Hysteresis = ±0.5°C

```
Heater ON:  When temperature < 20.5°C (Target - Hysteresis)
Heater OFF: When temperature > 21.5°C (Target + Hysteresis)
Maintain:   When between 20.5°C and 21.5°C
```

**Example Scenarios:**

| Hysteresis | Turn ON Below | Turn OFF Above | Use Case |
|------------|---------------|----------------|----------|
| ±0.2°C | 20.8°C | 21.2°C | Precise control, frequent switching |
| ±0.5°C | 20.5°C | 21.5°C | Balanced (recommended) |
| ±1.0°C | 20.0°C | 22.0°C | Comfortable, fewer cycles |
| ±1.5°C | 19.5°C | 22.5°C | Wide range, minimal switching |

### WiFi Fallback Behavior

**Primary Network Configuration:**
1. Device tries to connect to configured SSID
2. Waits 15 seconds for connection
3. If fails → automatically tries "Amber12"
4. Waits another 15 seconds
5. Connects to whichever succeeds

**Update WiFi via Web:**
1. Enter new SSID and password
2. Click "Update WiFi"
3. Device restarts
4. Tries new network first
5. Falls back to Amber12 if needed

### WiZ Plug Monitoring

**Connectivity Check:**
- Runs every 30 seconds
- Sends UDP `getPilot` command
- Waits 500ms for response
- Updates icon and web status

**What Happens When Plug Disconnects:**
- Icon disappears from display
- Web shows ✗ instead of ✓
- Control commands still sent (for when plug returns)
- Serial monitor logs status

---

## 🔧 Troubleshooting

### WiFi Issues

**Problem**: Can't connect to WiFi
- **Check**: SSID and password correct (case-sensitive)
- **Check**: Using 2.4GHz network (ESP32 doesn't support 5GHz)
- **Check**: Router not blocking new devices
- **Solution**: Device will fallback to Amber12 automatically

**Problem**: Can't access web interface
- **Check**: Same network as ESP32
- **Check**: Using IP address, not hostname
- **Try**: Ping the IP address
- **Try**: Disable firewall temporarily
- **Check**: Serial monitor for actual IP address

### Sensor Issues

**Problem**: Temperature reading incorrect
- **Check**: Wiring (SDA=GPIO21, SCL=GPIO22)
- **Check**: 3.3V power (not 5V)
- **Check**: I2C address (should be 0x76 or 0x77)
- **Solution**: Run I2C scanner to detect devices

**Problem**: "Sensor reading error" in serial monitor
- **Check**: Sensor connections
- **Check**: Sensor not too hot/cold
- **Solution**: Valid range is -40°C to +85°C

### Display Issues

**Problem**: OLED display blank
- **Check**: Wiring correct
- **Check**: I2C address (default 0x3C)
- **Check**: Power connected
- **Solution**: Run I2C scanner

**Problem**: Icons not appearing
- **Check**: WiFi connected
- **Check**: Plug connectivity (takes up to 30 seconds to check)
- **Normal**: Plug icon only shows when ping succeeds

### WiZ Plug Issues

**Problem**: Plug not responding
- **Check**: Plug IP address correct
- **Check**: Plug on same network
- **Check**: Plug powered on
- **Try**: Ping plug IP from computer
- **Check**: Firewall not blocking UDP port 38899

**Problem**: Plug connects then disconnects
- **Check**: Network stability
- **Check**: Plug WiFi signal strength
- **Solution**: Move plug closer to router or use WiFi extender

### General Issues

**Problem**: Device keeps restarting
- **Check**: Power supply adequate (5V 2A recommended)
- **Check**: USB cable quality
- **Check**: Sensor not causing I2C bus lockup

**Problem**: Settings not saved
- **Check**: Clicking "Set" button after changes
- **Check**: Page redirects after save
- **Check**: Serial monitor for "saved" messages

---

## 📊 Technical Specifications

### Performance
- **Temperature Update Rate**: 10 seconds
- **Display Update Rate**: 1 second
- **WiZ Plug Check Rate**: 30 seconds
- **WiFi Reconnect Check**: 30 seconds
- **Web Auto-Refresh**: 10 seconds

### Memory Usage
- **Flash**: ~1,045 KB / 1,310 KB (79.7%)
- **RAM**: ~46 KB / 532 KB (8.7%)
- **Free Heap**: ~250 KB (dynamic)

### Power Consumption
- **Active**: ~120-150 mA @ 5V
- **WiFi Transmit**: ~240 mA (peak)
- **Standby**: ~80 mA

### Temperature Accuracy
- **Sensor**: ±0.5°C (BMP280)
- **Control**: ±0.1°C (configurable hysteresis)
- **Update Rate**: Every 10 seconds
- **Range**: -40°C to +85°C

### Network
- **WiFi**: 802.11 b/g/n (2.4GHz only)
- **Web Server**: Asynchronous (non-blocking)
- **UDP Port**: 38899 (WiZ plug communication)
- **HTTP Port**: 80 (web interface)

### Storage
- **Configuration**: NVS (Non-Volatile Storage)
- **Persistence**: Flash-based (survives reboots)
- **Settings Stored**:
  - Target temperature
  - Hysteresis
  - WiZ plug IP
  - WiFi credentials

---

## 🔍 Serial Monitor Output

### Normal Operation
```
==================================================
ESP32 Thermostat Starting...
==================================================
I2C initialized (SDA=21, SCL=22)
Initializing BMP280 sensor... OK
Initializing SSD1306 display... OK
Configuration loaded
  Target: 21.0°C
  Hysteresis: ±0.5°C
  WiZ IP: 192.168.1.72
  WiFi: Amber12

Connecting to WiFi
  Primary SSID: Amber12
......
✓ WiFi connected!
  IP Address: 192.168.1.123
  Signal: -52 dBm
Web server started
  Web Interface: http://192.168.1.123

Displaying IP address for 10 seconds...

==================================================
Thermostat Ready!
==================================================

[10] Temperature: 20.3°C | Target: 21.0°C | Status: IDLE
→ Temperature below target, turning heater ON
WiZ plug command sent: ON
Heater: ON
WiZ plug: Connected ✓

[20] Temperature: 20.8°C | Target: 21.0°C | Status: HEATING
[30] Temperature: 21.2°C | Target: 21.0°C | Status: HEATING
[40] Temperature: 21.6°C | Target: 21.0°C | Status: HEATING
→ Temperature above target, turning heater OFF
WiZ plug command sent: OFF
Heater: OFF
```

---

## 📝 Configuration Files

### PlatformIO Configuration
```ini
[env:az-delivery-devkit-v4]
platform = espressif32
board = az-delivery-devkit-v4
framework = arduino
monitor_speed = 115200

lib_deps = 
    me-no-dev/ESPAsyncWebServer@^1.2.3
    me-no-dev/AsyncTCP@^1.1.1
    adafruit/Adafruit BMP280 Library@^2.6.8
    adafruit/Adafruit Unified Sensor@^1.1.14
    adafruit/Adafruit SSD1306@^2.5.9
    adafruit/Adafruit GFX Library@^1.11.9
    bblanchon/ArduinoJson@^6.21.0
```

---

## 🚀 Future Enhancements

Potential features for future versions:
- [ ] MQTT integration for home automation
- [ ] Temperature logging and graphs
- [ ] Scheduling (different temps for different times)
- [ ] Multiple sensor support
- [ ] Weather compensation
- [ ] Mobile app
- [ ] Voice control integration
- [ ] Energy usage tracking
- [ ] Multi-zone control
- [ ] OTA (Over-The-Air) updates

---

## 🤝 Contributing

Contributions are welcome! Please feel free to submit issues or pull requests.

---

## 📄 License

This project is licensed under the MIT License - see the LICENSE file for details.

---

## 👤 Author

**Your Name**
- GitHub: [@saranjisarval](https://github.com/saranjisarval)
- Email: sarvalece71@gmail.com

---

## 🙏 Acknowledgments

- ESP32 Arduino Core team
- Adafruit for sensor libraries
- ESPAsyncWebServer library contributors
- WiZ Lighting for UDP protocol documentation

---

## 📞 Support

For issues, questions, or suggestions:
1. Check [Troubleshooting](#-troubleshooting) section
2. Open an issue on GitHub
3. Check serial monitor output for error messages
4. Verify hardware connections

---

**Built with ❤️ using ESP32 and Arduino**

*Last Updated: February 15, 2026*
