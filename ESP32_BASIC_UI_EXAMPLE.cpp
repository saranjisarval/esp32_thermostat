/**
 * ESP32 Thermostat - Basic Web UI Implementation
 * 
 * This example shows how to use the basic HTML template with ESP32.
 * The HTML is stored in PROGMEM (flash) to save RAM.
 */

#include <WiFi.h>
#include <ESPAsyncWebServer.h>
#include <Preferences.h>
#include <Wire.h>
#include <Adafruit_BMP280.h>
#include <Adafruit_SSD1306.h>

// WiFi credentials
const char* ssid = "YOUR_SSID";
const char* password = "YOUR_PASSWORD";

// Hardware
Adafruit_BMP280 bmp;
Adafruit_SSD1306 display(128, 64, &Wire, -1);
AsyncWebServer server(80);
Preferences prefs;

// Global state
float currentTemp = 20.0;
float targetTemp = 21.0;
bool heaterOn = false;
bool systemEnabled = true;
unsigned long bootTime = 0;

// HTML Template stored in PROGMEM (flash memory, not RAM)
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
        .status-disabled { color: #95a5a6; }
        .control-group { margin-bottom: 20px; padding: 15px; background: #f8f9fa; border-radius: 8px; }
        .control-group label { display: block; font-weight: 600; color: #555; margin-bottom: 10px; }
        .input-group { display: flex; gap: 10px; }
        input[type="number"] { flex: 1; padding: 12px; font-size: 16px; border: 2px solid #ddd; 
                               border-radius: 6px; }
        button { padding: 12px 24px; font-size: 16px; font-weight: 600; border: none; 
                 border-radius: 6px; cursor: pointer; transition: all 0.3s; }
        .btn-primary { background: #667eea; color: white; }
        .btn-primary:hover { background: #5568d3; }
        .btn-secondary { background: #e0e0e0; color: #333; width: 100%; }
        .btn-danger { background: #e74c3c; color: white; width: 100%; }
        .btn-success { background: #27ae60; color: white; width: 100%; }
        .footer { text-align: center; padding: 15px; font-size: 12px; color: #999; background: #f8f9fa; }
        .refresh-note { background: #e3f2fd; padding: 10px; border-radius: 6px; font-size: 13px; 
                        color: #1976d2; margin-top: 15px; text-align: center; }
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
                    <span class="status-label">Heater Status</span>
                    <span class="status-value status-%STATUS_CLASS%">%HEATER_STATUS%</span>
                </div>
                <div class="status-row">
                    <span class="status-label">System</span>
                    <span class="status-value">%SYSTEM_STATE%</span>
                </div>
                <div class="status-row">
                    <span class="status-label">Uptime</span>
                    <span class="status-value">%UPTIME%</span>
                </div>
            </div>
            <div class="controls-section">
                <div class="control-group">
                    <label>Set Target Temperature</label>
                    <form action="/set_target" method="GET">
                        <div class="input-group">
                            <input type="number" name="temp" value="%TARGET_TEMP%" 
                                   min="15" max="30" step="0.5" required>
                            <button type="submit" class="btn-primary">Set</button>
                        </div>
                    </form>
                </div>
                <div class="control-group">
                    <label>System Control</label>
                    <form action="/toggle" method="GET">
                        <button type="submit" class="btn-%TOGGLE_CLASS%">%TOGGLE_TEXT%</button>
                    </form>
                </div>
            </div>
            <div class="refresh-note">ℹ️ Page auto-refreshes every 10 seconds</div>
        </div>
        <div class="footer">ESP32 Thermostat v1.0 | %FREE_HEAP% KB free</div>
    </div>
</body>
</html>
)rawliteral";

// Function to generate uptime string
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

// Process template with current values
String processTemplate() {
    String html = String(HTML_TEMPLATE);
    
    // Replace placeholders
    html.replace("%CURRENT_TEMP%", String(currentTemp, 1));
    html.replace("%TARGET_TEMP%", String(targetTemp, 1));
    
    // Heater status
    String status, statusClass;
    if (!systemEnabled) {
        status = "DISABLED";
        statusClass = "disabled";
    } else if (heaterOn) {
        status = "HEATING";
        statusClass = "heating";
    } else {
        status = "IDLE";
        statusClass = "idle";
    }
    html.replace("%HEATER_STATUS%", status);
    html.replace("%STATUS_CLASS%", statusClass);
    
    // System state
    html.replace("%SYSTEM_STATE%", systemEnabled ? "Enabled" : "Disabled");
    
    // Uptime
    html.replace("%UPTIME%", getUptimeString());
    
    // Toggle button
    html.replace("%TOGGLE_TEXT%", systemEnabled ? "Disable System" : "Enable System");
    html.replace("%TOGGLE_CLASS%", systemEnabled ? "danger" : "success");
    
    // Free heap
    html.replace("%FREE_HEAP%", String(ESP.getFreeHeap() / 1024));
    
    return html;
}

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
    
    // Toggle system enable/disable
    server.on("/toggle", HTTP_GET, [](AsyncWebServerRequest *request) {
        systemEnabled = !systemEnabled;
        
        // Save to preferences
        prefs.begin("thermostat", false);
        prefs.putBool("enabled", systemEnabled);
        prefs.end();
        
        Serial.printf("System %s\n", systemEnabled ? "enabled" : "disabled");
        
        // Turn off heater if system disabled
        if (!systemEnabled && heaterOn) {
            controlHeater(false);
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

void controlHeater(bool shouldBeOn) {
    // TODO: Implement WiZ plug control via UDP
    // See ESP32_CODE_EXAMPLES.md for WiZ UDP implementation
    
    heaterOn = shouldBeOn;
    Serial.printf("Heater: %s\n", shouldBeOn ? "ON" : "OFF");
}

void loadConfig() {
    prefs.begin("thermostat", true);
    targetTemp = prefs.getFloat("target_temp", 21.0);
    systemEnabled = prefs.getBool("enabled", true);
    prefs.end();
    
    Serial.println("Configuration loaded");
}

void setup() {
    Serial.begin(115200);
    Serial.println("\n\nESP32 Thermostat Starting...");
    
    bootTime = millis();
    
    // Initialize I2C
    Wire.begin(21, 22);
    
    // Initialize sensor
    if (!bmp.begin(0x76) && !bmp.begin(0x77)) {
        Serial.println("BMP280 not found!");
    } else {
        Serial.println("BMP280 initialized");
    }
    
    // Initialize display
    if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
        Serial.println("SSD1306 not found!");
    } else {
        display.clearDisplay();
        display.display();
        Serial.println("Display initialized");
    }
    
    // Load configuration
    loadConfig();
    
    // Connect WiFi
    WiFi.mode(WIFI_STA);
    WiFi.begin(ssid, password);
    Serial.print("Connecting to WiFi");
    
    int timeout = 30;
    while (WiFi.status() != WL_CONNECTED && timeout-- > 0) {
        delay(500);
        Serial.print(".");
    }
    
    if (WiFi.status() == WL_CONNECTED) {
        Serial.println("\nWiFi connected!");
        Serial.print("IP Address: ");
        Serial.println(WiFi.localIP());
        
        // Setup web server
        setupWebServer();
    } else {
        Serial.println("\nWiFi connection failed!");
    }
    
    Serial.println("\nThermostat ready!");
}

void loop() {
    static unsigned long lastSensorRead = 0;
    static unsigned long lastDisplayUpdate = 0;
    
    unsigned long now = millis();
    
    // Read sensor every 10 seconds
    if (now - lastSensorRead >= 10000) {
        float temp = bmp.readTemperature();
        if (!isnan(temp)) {
            currentTemp = temp;
            Serial.printf("Temperature: %.1f°C\n", currentTemp);
        }
        lastSensorRead = now;
        
        // Control logic
        if (systemEnabled) {
            float hysteresis = 0.5;
            
            if (currentTemp < targetTemp - hysteresis && !heaterOn) {
                controlHeater(true);
            } else if (currentTemp > targetTemp + hysteresis && heaterOn) {
                controlHeater(false);
            }
        }
    }
    
    // Update display every second
    if (now - lastDisplayUpdate >= 1000) {
        display.clearDisplay();
        
        display.setTextSize(1);
        display.setTextColor(SSD1306_WHITE);
        display.setCursor(0, 0);
        display.println("Thermostat");
        
        display.setTextSize(2);
        display.setCursor(0, 15);
        display.printf("%.1f", currentTemp);
        display.print((char)247);
        display.println("C");
        
        display.setTextSize(1);
        display.setCursor(0, 38);
        display.printf("Target: %.1f", targetTemp);
        display.print((char)247);
        display.println("C");
        
        display.setCursor(0, 50);
        if (!systemEnabled) {
            display.print("DISABLED");
        } else if (heaterOn) {
            display.print("HEATING");
        } else {
            display.print("IDLE");
        }
        
        display.display();
        lastDisplayUpdate = now;
    }
    
    // Keep WiFi alive
    if (WiFi.status() != WL_CONNECTED) {
        Serial.println("WiFi disconnected, reconnecting...");
        WiFi.reconnect();
    }
    
    delay(100);
}
