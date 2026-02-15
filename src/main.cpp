/**
 * ESP32 Thermostat - Complete Implementation
 * 
 * Features:
 * - BMP280 temperature sensor
 * - SSD1306 OLED display
 * - Web-based control interface
 * - WiZ smart plug control via UDP
 * - Configuration persistence
 * - WiFi auto-reconnect
 */

#include <Arduino.h>
#include <WiFi.h>
#include <WiFiUdp.h>
#include <ESPAsyncWebServer.h>
#include <Preferences.h>
#include <Wire.h>
#include <Adafruit_BMP280.h>
#include <Adafruit_SSD1306.h>
#include <ArduinoJson.h>

// Include credentials (not committed to git)
#ifdef __has_include
  #if __has_include("../include/credentials.h")
    #include "../include/credentials.h"
  #else
    #warning "credentials.h not found! Using default values. Copy include/credentials.h.template to include/credentials.h"
    #define DEFAULT_WIFI_SSID "Amber12"
    #define DEFAULT_WIFI_PASSWORD "your_password_here"
    #define WIZ_PLUG_DEFAULT_IP "192.168.1.72"
    #define WIZ_PLUG_PORT 38899
  #endif
#endif

// ============================================================================
// CONFIGURATION - Loaded from credentials.h or defaults
// ============================================================================

char wifiSSID[64] = DEFAULT_WIFI_SSID;           // WiFi name from credentials.h
char wifiPassword[64] = DEFAULT_WIFI_PASSWORD;   // WiFi password from credentials.h
char wizPlugIP[16] = WIZ_PLUG_DEFAULT_IP;        // WiZ plug IP from credentials.h
const int WIZ_PLUG_PORT_NUM = WIZ_PLUG_PORT;     // WiZ plug port from credentials.h

// ============================================================================
// HARDWARE OBJECTS
// ============================================================================

Adafruit_BMP280 bmp;
Adafruit_SSD1306 display(128, 64, &Wire, -1);
AsyncWebServer server(80);
Preferences prefs;
WiFiUDP udp;

// ============================================================================
// DISPLAY ICONS (8x8 bitmaps)
// ============================================================================

// WiFi connected icon
const unsigned char PROGMEM icon_wifi[] = {
  0b00000000,
  0b00111100,
  0b01000010,
  0b10011001,
  0b00100100,
  0b00011000,
  0b00011000,
  0b00000000
};

// WiFi disconnected icon (with X)
const unsigned char PROGMEM icon_wifi_off[] = {
  0b10000001,
  0b01111110,
  0b00100100,
  0b00011000,
  0b00011000,
  0b00100100,
  0b01111110,
  0b10000001
};

// Plug icon
const unsigned char PROGMEM icon_plug[] = {
  0b01100110,
  0b01100110,
  0b01100110,
  0b00111100,
  0b00011000,
  0b00011000,
  0b00111100,
  0b00111100
};

// ============================================================================
// GLOBAL STATE
// ============================================================================

float currentTemp = 20.0;
float targetTemp = 21.0;
float hysteresis = 0.5;
bool heaterOn = false;
bool plugConnected = false;
unsigned long bootTime = 0;
unsigned long lastPlugCheck = 0;

// ============================================================================
// HTML TEMPLATE
// ============================================================================

const char HTML_TEMPLATE[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <meta http-equiv="refresh" content="10">
    <title>ESP32 Thermostat</title>
    <style>
        * { margin: 0; padding: 0; box-sizing: border-box; }
        body { font-family: Arial, sans-serif; background: #f5f5f5; padding: 20px; }
        .container { max-width: 500px; margin: 0 auto; background: white; border-radius: 12px; 
                     box-shadow: 0 2px 8px rgba(0,0,0,0.1); overflow: hidden; }
        .header { background: linear-gradient(135deg, #667eea 0%, #764ba2 100%); color: white; 
                  padding: 30px 20px; text-align: center; }
        .header h1 { font-size: 28px; margin-bottom: 5px; }
        .header p { font-size: 14px; opacity: 0.9; }
        .content { padding: 25px; }
        .status-section { background: #f8f9fa; padding: 20px; border-radius: 8px; margin-bottom: 25px; }
        .status-row { display: flex; justify-content: space-between; padding: 12px 0; 
                      border-bottom: 1px solid #e0e0e0; }
        .status-row:last-child { border-bottom: none; }
        .status-label { font-weight: 600; color: #555; }
        .status-value { font-weight: bold; color: #333; }
        .temp-large { font-size: 36px; color: #667eea; }
        .status-heating { color: #e74c3c; }
        .status-idle { color: #3498db; }
        .control-group { margin-bottom: 20px; padding: 15px; background: #f8f9fa; border-radius: 8px; }
        .control-group label { display: block; font-weight: 600; color: #555; margin-bottom: 10px; }
        .input-group { display: flex; gap: 10px; }
        input[type="number"], input[type="text"], input[type="password"] { 
            flex: 1; padding: 12px; font-size: 16px; border: 2px solid #ddd; border-radius: 6px; }
        button { padding: 12px 24px; font-size: 16px; font-weight: 600; border: none; 
                 border-radius: 6px; cursor: pointer; transition: all 0.3s; }
        .btn-primary { background: #667eea; color: white; }
        .btn-primary:hover { background: #5568d3; }
        .footer { text-align: center; padding: 15px; font-size: 12px; color: #999; background: #f8f9fa; }
        .refresh-note { background: #e3f2fd; padding: 10px; border-radius: 6px; font-size: 13px; 
                        color: #1976d2; margin-top: 15px; text-align: center; }
        .section-title { font-size: 18px; font-weight: 700; color: #333; margin: 25px 0 15px 0; 
                         padding-bottom: 10px; border-bottom: 2px solid #667eea; }
    </style>
</head>
<body>
    <div class="container">
        <div class="header">
            <h1>🌡️ Thermostat Control</h1>
            <p>ESP32 Smart Heating System</p>
        </div>
        <div class="content">
            <div class="status-section">
                <div class="status-row">
                    <span class="status-label">Current Temperature</span>
                    <span class="status-value temp-large">%CURRENT_TEMP%°C</span>
                </div>
                <div class="status-row">
                    <span class="status-label">Target Temperature</span>
                    <span class="status-value">%TARGET_TEMP%°C</span>
                </div>
                <div class="status-row">
                    <span class="status-label">Hysteresis</span>
                    <span class="status-value">±%HYSTERESIS%°C</span>
                </div>
                <div class="status-row">
                    <span class="status-label">Heater Status</span>
                    <span class="status-value status-%STATUS_CLASS%">%HEATER_STATUS%</span>
                </div>
                <div class="status-row">
                    <span class="status-label">WiZ Plug IP</span>
                    <span class="status-value">%WIZ_IP% %PLUG_STATUS%</span>
                </div>
                <div class="status-row">
                    <span class="status-label">Uptime</span>
                    <span class="status-value">%UPTIME%</span>
                </div>
            </div>
            
            <div class="section-title">Temperature Control</div>
            <div class="control-group">
                <label>Target Temperature (°C)</label>
                <form action="/set_target" method="GET">
                    <div class="input-group">
                        <input type="number" name="temp" value="%TARGET_TEMP%" 
                               min="15" max="30" step="0.5" required>
                        <button type="submit" class="btn-primary">Set</button>
                    </div>
                </form>
            </div>
            <div class="control-group">
                <label>Hysteresis (±°C)</label>
                <form action="/set_hysteresis" method="GET">
                    <div class="input-group">
                        <input type="number" name="hyst" value="%HYSTERESIS%" 
                               min="0.1" max="3.0" step="0.1" required>
                        <button type="submit" class="btn-primary">Set</button>
                    </div>
                </form>
            </div>
            
            <div class="section-title">WiZ Plug Configuration</div>
            <div class="control-group">
                <label>WiZ Plug IP Address</label>
                <form action="/set_wiz_ip" method="GET">
                    <div class="input-group">
                        <input type="text" name="ip" value="%WIZ_IP%" 
                               pattern="[0-9.]+" required>
                        <button type="submit" class="btn-primary">Set</button>
                    </div>
                </form>
            </div>
            
            <div class="section-title">WiFi Configuration</div>
            <div class="control-group">
                <label>WiFi SSID (Network Name)</label>
                <form action="/set_wifi" method="GET">
                    <div class="input-group">
                        <input type="text" name="ssid" value="%WIFI_SSID%" 
                               maxlength="63" required>
                    </div>
                    <div class="input-group" style="margin-top: 10px;">
                        <input type="password" name="pass" placeholder="WiFi Password" 
                               maxlength="63" required>
                        <button type="submit" class="btn-primary">Update WiFi</button>
                    </div>
                </form>
                <div style="margin-top: 10px; font-size: 12px; color: #666;">
                    Note: Device will restart after WiFi update. Fallback: Amber12
                </div>
            </div>
            
            <div class="refresh-note">ℹ️ Page auto-refreshes every 10 seconds</div>
        </div>
        <div class="footer">ESP32 Thermostat v1.0 | %FREE_HEAP% KB free</div>
    </div>
</body>
</html>
)rawliteral";

// ============================================================================
// WIZ PLUG CONTROL (UDP)
// ============================================================================

// Check if WiZ plug is reachable
bool checkPlugConnected() {
    // Send a getPilot command to check if plug responds
    StaticJsonDocument<64> doc;
    doc["method"] = "getPilot";
    JsonObject params = doc.createNestedObject("params");
    
    char jsonBuffer[64];
    serializeJson(doc, jsonBuffer);
    
    udp.beginPacket(wizPlugIP, WIZ_PLUG_PORT_NUM);
    udp.write((uint8_t*)jsonBuffer, strlen(jsonBuffer));
    udp.endPacket();
    
    // Wait for response (timeout 500ms)
    unsigned long start = millis();
    while (millis() - start < 500) {
        int packetSize = udp.parsePacket();
        if (packetSize > 0) {
            return true;  // Plug responded
        }
        delay(10);
    }
    return false;  // No response
}

bool controlWizPlug(bool state) {
    // Create JSON command for WiZ plug
    StaticJsonDocument<128> doc;
    doc["method"] = "setPilot";
    doc["params"]["state"] = state;
    
    // Serialize to string
    char jsonBuffer[128];
    serializeJson(doc, jsonBuffer);
    
    // Send UDP packet to WiZ plug
    udp.beginPacket(wizPlugIP, WIZ_PLUG_PORT_NUM);
    udp.write((uint8_t*)jsonBuffer, strlen(jsonBuffer));
    int result = udp.endPacket();
    
    if (result == 1) {
        Serial.printf("WiZ plug command sent: %s\n", state ? "ON" : "OFF");
        return true;
    } else {
        Serial.println("WiZ plug command failed");
        return false;
    }
}

void controlHeater(bool shouldBeOn) {
    if (shouldBeOn != heaterOn) {
        if (controlWizPlug(shouldBeOn)) {
            heaterOn = shouldBeOn;
            Serial.printf("Heater: %s\n", heaterOn ? "ON" : "OFF");
        }
    }
}

// ============================================================================
// HELPER FUNCTIONS
// ============================================================================

String getUptimeString() {
    unsigned long uptime = (millis() - bootTime) / 1000;
    unsigned long days = uptime / 86400;
    unsigned long hours = (uptime % 86400) / 3600;
    unsigned long minutes = (uptime % 3600) / 60;
    
    char buffer[32];
    if (days > 0) {
        snprintf(buffer, sizeof(buffer), "%lud %luh %lum", days, hours, minutes);
    } else if (hours > 0) {
        snprintf(buffer, sizeof(buffer), "%luh %lum", hours, minutes);
    } else {
        snprintf(buffer, sizeof(buffer), "%lum", minutes);
    }
    return String(buffer);
}

String processTemplate() {
    String html = String(HTML_TEMPLATE);
    
    // Replace placeholders
    html.replace("%CURRENT_TEMP%", String(currentTemp, 1));
    html.replace("%TARGET_TEMP%", String(targetTemp, 1));
    html.replace("%HYSTERESIS%", String(hysteresis, 1));
    
    // Heater status
    String status, statusClass;
    if (heaterOn) {
        status = "HEATING";
        statusClass = "heating";
    } else {
        status = "IDLE";
        statusClass = "idle";
    }
    html.replace("%HEATER_STATUS%", status);
    html.replace("%STATUS_CLASS%", statusClass);
    
    // WiZ plug info
    html.replace("%WIZ_IP%", String(wizPlugIP));
    html.replace("%PLUG_STATUS%", plugConnected ? "✓" : "✗");
    
    // WiFi info
    html.replace("%WIFI_SSID%", String(wifiSSID));
    
    // Uptime
    html.replace("%UPTIME%", getUptimeString());
    
    // Free heap
    html.replace("%FREE_HEAP%", String(ESP.getFreeHeap() / 1024));
    
    return html;
}

// ============================================================================
// WEB SERVER SETUP
// ============================================================================

void setupWebServer() {
    // Main page
    server.on("/", HTTP_GET, [](AsyncWebServerRequest *request) {
        String html = processTemplate();
        request->send(200, "text/html", html);
    });
    
    // Set target temperature
    server.on("/set_target", HTTP_GET, [](AsyncWebServerRequest *request) {
        if (request->hasParam("temp")) {
            float newTarget = request->getParam("temp")->value().toFloat();
            
            // Validate range
            if (newTarget >= 15.0 && newTarget <= 30.0) {
                targetTemp = newTarget;
                
                // Save to preferences
                prefs.begin("thermostat", false);
                prefs.putFloat("target_temp", targetTemp);
                prefs.end();
                
                Serial.printf("Target temperature set to: %.1f°C\n", targetTemp);
            }
        }
        
        // Redirect back to main page
        request->redirect("/");
    });
    
    // Set hysteresis
    server.on("/set_hysteresis", HTTP_GET, [](AsyncWebServerRequest *request) {
        if (request->hasParam("hyst")) {
            float newHyst = request->getParam("hyst")->value().toFloat();
            
            // Validate range
            if (newHyst >= 0.1 && newHyst <= 3.0) {
                hysteresis = newHyst;
                
                // Save to preferences
                prefs.begin("thermostat", false);
                prefs.putFloat("hysteresis", hysteresis);
                prefs.end();
                
                Serial.printf("Hysteresis set to: ±%.1f°C\n", hysteresis);
            }
        }
        
        // Redirect back to main page
        request->redirect("/");
    });
    
    // Set WiZ plug IP
    server.on("/set_wiz_ip", HTTP_GET, [](AsyncWebServerRequest *request) {
        if (request->hasParam("ip")) {
            String newIP = request->getParam("ip")->value();
            
            if (newIP.length() > 0 && newIP.length() < 16) {
                newIP.toCharArray(wizPlugIP, sizeof(wizPlugIP));
                
                // Save to preferences
                prefs.begin("thermostat", false);
                prefs.putString("wiz_ip", wizPlugIP);
                prefs.end();
                
                Serial.printf("WiZ plug IP set to: %s\n", wizPlugIP);
                
                // Check new connection
                plugConnected = checkPlugConnected();
            }
        }
        
        // Redirect back to main page
        request->redirect("/");
    });
    
    // Set WiFi credentials
    server.on("/set_wifi", HTTP_GET, [](AsyncWebServerRequest *request) {
        if (request->hasParam("ssid") && request->hasParam("pass")) {
            String newSSID = request->getParam("ssid")->value();
            String newPass = request->getParam("pass")->value();
            
            if (newSSID.length() > 0 && newSSID.length() < 64) {
                newSSID.toCharArray(wifiSSID, sizeof(wifiSSID));
                newPass.toCharArray(wifiPassword, sizeof(wifiPassword));
                
                // Save to preferences
                prefs.begin("thermostat", false);
                prefs.putString("wifi_ssid", wifiSSID);
                prefs.putString("wifi_pass", wifiPassword);
                prefs.end();
                
                Serial.printf("WiFi credentials updated: %s\n", wifiSSID);
                
                // Send response before restart
                request->send(200, "text/html", 
                    "<html><body><h2>WiFi Updated!</h2><p>Device restarting...</p>"
                    "<p>Connect to new network and access the device at its new IP.</p>"
                    "<p>If connection fails, device will fallback to: Amber12</p></body></html>");
                
                delay(2000);
                ESP.restart();
                return;
            }
        }
        
        // Redirect back to main page
        request->redirect("/");
    });
    
    // 404 handler
    server.onNotFound([](AsyncWebServerRequest *request) {
        request->send(404, "text/plain", "Not Found");
    });
    
    server.begin();
    Serial.println("Web server started");
}

// ============================================================================
// CONFIGURATION MANAGEMENT
// ============================================================================

void loadConfig() {
    prefs.begin("thermostat", true);
    targetTemp = prefs.getFloat("target_temp", 21.0);
    hysteresis = prefs.getFloat("hysteresis", 0.5);
    
    String wizIP = prefs.getString("wiz_ip", "192.168.1.72");
    wizIP.toCharArray(wizPlugIP, sizeof(wizPlugIP));
    
    // Load WiFi credentials (will use Amber12 as default if not set)
    String ssid = prefs.getString("wifi_ssid", "");
    String pass = prefs.getString("wifi_pass", "");
    if (ssid.length() > 0) {
        ssid.toCharArray(wifiSSID, sizeof(wifiSSID));
        pass.toCharArray(wifiPassword, sizeof(wifiPassword));
    }
    // Note: If no saved WiFi, wifiSSID already has "Amber12" as default
    
    prefs.end();
    
    Serial.println("Configuration loaded");
    Serial.printf("  Target: %.1f°C\n", targetTemp);
    Serial.printf("  Hysteresis: ±%.1f°C\n", hysteresis);
    Serial.printf("  WiZ IP: %s\n", wizPlugIP);
    Serial.printf("  WiFi: %s\n", wifiSSID);
}

// ============================================================================
// SETUP
// ============================================================================

void setup() {
    Serial.begin(115200);
    delay(1000);
    Serial.println("\n\n==================================================");
    Serial.println("ESP32 Thermostat Starting...");
    Serial.println("==================================================");
    
    bootTime = millis();
    
    // Initialize I2C
    Wire.begin(21, 22);
    Serial.println("I2C initialized (SDA=21, SCL=22)");
    
    // Initialize BMP280 sensor
    Serial.print("Initializing BMP280 sensor... ");
    if (!bmp.begin(0x76) && !bmp.begin(0x77)) {
        Serial.println("FAILED!");
        Serial.println("  Check wiring and I2C address");
    } else {
        Serial.println("OK");
        // Configure BMP280
        bmp.setSampling(Adafruit_BMP280::MODE_NORMAL,
                       Adafruit_BMP280::SAMPLING_X2,
                       Adafruit_BMP280::SAMPLING_X16,
                       Adafruit_BMP280::FILTER_X16,
                       Adafruit_BMP280::STANDBY_MS_500);
    }
    
    // Initialize OLED display
    Serial.print("Initializing SSD1306 display... ");
    if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
        Serial.println("FAILED!");
        Serial.println("  Check wiring and I2C address");
    } else {
        Serial.println("OK");
        display.clearDisplay();
        display.setTextSize(1);
        display.setTextColor(SSD1306_WHITE);
        display.setCursor(0, 0);
        display.println("ESP32 Thermostat");
        display.println("Starting...");
        display.display();
    }
    
    // Load configuration
    loadConfig();
    
    // Connect to WiFi with fallback
    Serial.println("\nConnecting to WiFi");
    Serial.printf("  Primary SSID: %s\n", wifiSSID);
    WiFi.mode(WIFI_STA);
    WiFi.begin(wifiSSID, wifiPassword);
    
    int timeout = 30;
    while (WiFi.status() != WL_CONNECTED && timeout-- > 0) {
        delay(500);
        Serial.print(".");
    }
    Serial.println();
    
    // If failed and not already on Amber12, try fallback
    if (WiFi.status() != WL_CONNECTED && strcmp(wifiSSID, "Amber12") != 0) {
        Serial.println("  Primary WiFi failed, trying fallback: Amber12");
        WiFi.begin("Amber12", "tw182dz@Amber");
        
        timeout = 30;
        while (WiFi.status() != WL_CONNECTED && timeout-- > 0) {
            delay(500);
            Serial.print(".");
        }
        Serial.println();
        
        if (WiFi.status() == WL_CONNECTED) {
            Serial.println("  ✓ Connected to fallback WiFi: Amber12");
        }
    }
    
    if (WiFi.status() == WL_CONNECTED) {
        Serial.println("✓ WiFi connected!");
        Serial.printf("  IP Address: %s\n", WiFi.localIP().toString().c_str());
        Serial.printf("  Signal: %d dBm\n", WiFi.RSSI());
        
        // Setup web server
        setupWebServer();
        Serial.printf("  Web Interface: http://%s\n", WiFi.localIP().toString().c_str());
        
        // Show IP address on display for 10 seconds
        display.clearDisplay();
        display.setTextSize(1);
        display.setCursor(0, 0);
        display.println("WiFi Connected!");
        display.println();
        display.setTextSize(1);
        display.println("IP Address:");
        display.setTextSize(1);
        display.println(WiFi.localIP().toString());
        display.println();
        display.setTextSize(1);
        display.println("Open in browser");
        display.println("to configure");
        display.display();
        
        Serial.println("\nDisplaying IP address for 10 seconds...");
        delay(10000);  // Wait 10 seconds for user to note the IP
        
    } else {
        Serial.println("✗ WiFi connection failed!");
        Serial.println("  Running in standalone mode");
        
        // Show WiFi failed message
        display.clearDisplay();
        display.setCursor(0, 0);
        display.println("WiFi Failed!");
        display.println();
        display.println("Running in");
        display.println("standalone mode");
        display.display();
        delay(3000);  // Show error for 3 seconds
    }
    
    Serial.println("\n==================================================");
    Serial.println("Thermostat Ready!");
    Serial.println("==================================================\n");
}

// ============================================================================
// MAIN LOOP
// ============================================================================

void loop() {
    static unsigned long lastSensorRead = 0;
    static unsigned long lastDisplayUpdate = 0;
    static unsigned long lastWiFiCheck = 0;
    
    unsigned long now = millis();
    
    // ========================================================================
    // SENSOR READING & CONTROL LOGIC (every 10 seconds)
    // ========================================================================
    if (now - lastSensorRead >= 10000) {
        float temp = bmp.readTemperature();
        
        if (!isnan(temp) && temp > -40 && temp < 85) {
            currentTemp = temp;
            Serial.printf("[%lu] Temperature: %.1f°C | Target: %.1f°C | Status: %s\n",
                         millis()/1000, currentTemp, targetTemp, 
                         heaterOn ? "HEATING" : "IDLE");
        } else {
            Serial.println("Sensor reading error!");
        }
        
        lastSensorRead = now;
        
        // Control logic with hysteresis
        if (currentTemp < targetTemp - hysteresis && !heaterOn) {
            Serial.println("→ Temperature below target, turning heater ON");
            controlHeater(true);
        } 
        else if (currentTemp > targetTemp + hysteresis && heaterOn) {
            Serial.println("→ Temperature above target, turning heater OFF");
            controlHeater(false);
        }
        
    }
    
    // ========================================================================
    // PLUG CONNECTIVITY CHECK (every 30 seconds)
    // ========================================================================
    if (now - lastPlugCheck >= 30000) {
        plugConnected = checkPlugConnected();
        if (plugConnected) {
            Serial.println("WiZ plug: Connected ✓");
        } else {
            Serial.println("WiZ plug: Not responding ✗");
        }
        lastPlugCheck = now;
    }
    
    // ========================================================================
    // DISPLAY UPDATE (every 1 second)
    // ========================================================================
    if (now - lastDisplayUpdate >= 1000) {
        display.clearDisplay();
        
        // Title
        display.setTextSize(1);
        display.setTextColor(SSD1306_WHITE);
        display.setCursor(0, 0);
        display.println("Thermostat");
        
        // Current temperature (large)
        display.setTextSize(2);
        display.setCursor(0, 15);
        display.printf("%.1f", currentTemp);
        display.print((char)247);  // Degree symbol
        display.println("C");
        
        // Target temperature
        display.setTextSize(1);
        display.setCursor(0, 38);
        display.printf("Target: %.1f", targetTemp);
        display.print((char)247);
        display.println("C");
        
        // Status
        display.setCursor(0, 50);
        if (heaterOn) {
            display.print("HEATING");
        } else {
            display.print("IDLE");
        }
        
        // WiFi icon (top right)
        if (WiFi.status() == WL_CONNECTED) {
            display.drawBitmap(120, 0, icon_wifi, 8, 8, SSD1306_WHITE);
        } else {
            display.drawBitmap(120, 0, icon_wifi_off, 8, 8, SSD1306_WHITE);
        }
        
        // Plug icon (next to WiFi if connected)
        if (plugConnected) {
            display.drawBitmap(110, 0, icon_plug, 8, 8, SSD1306_WHITE);
        }
        
        display.display();
        lastDisplayUpdate = now;
    }
    
    // ========================================================================
    // WIFI RECONNECT (every 30 seconds)
    // ========================================================================
    if (now - lastWiFiCheck >= 30000) {
        if (WiFi.status() != WL_CONNECTED) {
            Serial.println("WiFi disconnected, attempting reconnect...");
            WiFi.reconnect();
        }
        lastWiFiCheck = now;
    }
    
    delay(100);
}