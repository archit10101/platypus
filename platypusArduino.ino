#include <WiFi.h>
#include <WebServer.h>
#include <ESP32Servo.h>

int buzztimer = 0;
const int motor1 = D8;
int current_val = 1000;
Servo ESC;
// Access Point credentials
const char* ap_ssid = "ESP32-C3-AP";
const char* ap_password = "12345678";  // Minimum 8 characters for WPA2

// Create WebServer object on port 80
WebServer server(80);
bool isOn = false;

// LED pin (built-in LED on most ESP32-C3 boards)
const int LED_PIN = 2;  // Change this if your board uses a different pin
bool ledState = false;

void setup() {
  Serial.begin(115200);
  ESC.attach(motor1,1000,2000);

  delay(1000);
  ESC.write(1000);
  // Initialize LED pin
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);
  
  // Configure Access Point
  Serial.println("Setting up Access Point...");
  WiFi.mode(WIFI_AP);
  
  // Start Access Point
  bool apStarted = WiFi.softAP(ap_ssid, ap_password);
  
  if (apStarted) {
    Serial.println("Access Point started successfully!");
    Serial.print("AP SSID: ");
    Serial.println(ap_ssid);
    Serial.print("AP Password: ");
    Serial.println(ap_password);
    Serial.print("AP IP address: ");
    Serial.println(WiFi.softAPIP());
  } else {
    Serial.println("Failed to start Access Point!");
    return;
  }
  
  // Configure server routes
  server.on("/", HTTP_GET, handleRoot);
  server.on("/status", HTTP_GET, handleStatus);
  server.onNotFound(handleNotFound);
  
  // Start server
  server.begin();
  Serial.println("HTTP server started");
  Serial.println("Ready to receive messages from iOS app");
  Serial.println("================================");
}

void loop() {
  buzztimer+=1;
  if (current_val>=1480 ){
    if (buzztimer%2000 <1200){
      ESC.write(current_val);
      if (isOn){
        Serial.println("vibr");
      }
    }else{
      ESC.write(1480);
      if (isOn){
        Serial.println("vibr");
    }
  }
  }
  

  server.handleClient();
 
}

void handleRoot() {
  String message = "";
  String response = "";
  
  // Check if there's a message parameter
  if (server.hasArg("message")) {
    message = server.arg("message");
    Serial.println("Received message: " + message);
    
    // Process the message
    response = processMessage(message);
  } else {
    response = "ESP32-C3 Access Point Server\nSend messages using: /?message=your_message";
  }
  
  // Send response
  server.send(200, "text/plain", response);
  
  // Print to serial for debugging
  if (message != "") {
    Serial.println("Response sent: " + response);
    Serial.println("--------------------------------");
  }
}

void handleStatus() {
  String statusInfo = "ESP32-C3 Status:\n";
  statusInfo += "Uptime: " + String(millis() / 1000) + " seconds\n";
  statusInfo += "Free Heap: " + String(ESP.getFreeHeap()) + " bytes\n";
  statusInfo += "Connected Clients: " + String(WiFi.softAPgetStationNum()) + "\n";
  statusInfo += "LED State: " + String(ledState ? "ON" : "OFF") + "\n";
  statusInfo += "AP IP: " + WiFi.softAPIP().toString();
  
  server.send(200, "text/plain", statusInfo);
  Serial.println("Status request handled");
}

void handleNotFound() {
  String message = "File Not Found\n\n";
  message += "URI: " + server.uri() + "\n";
  message += "Method: ";
  message += (server.method() == HTTP_GET ? "GET" : "POST");
  message += "\n";
  message += "Arguments: " + String(server.args()) + "\n";
  
  for (uint8_t i = 0; i < server.args(); i++) {
    message += " " + server.argName(i) + ": " + server.arg(i) + "\n";
  }
  
  server.send(404, "text/plain", message);
  Serial.println("404 - Page not found");
}

String processMessage(String message) {
  String response = "";

  // Normalize spacing
  message.trim();

  // Handle "X trigger alarm" or "X off alarm"
  int firstSpace = message.indexOf(' ');
  int secondSpace = message.indexOf(' ', firstSpace + 1);

  if (firstSpace > 0 && secondSpace > firstSpace) {
    String numberStr = message.substring(0, firstSpace);
    String commandStr = message.substring(firstSpace + 1, secondSpace);
    String wordAlarm = message.substring(secondSpace + 1);

    int number = numberStr.toInt();

    if (commandStr.equalsIgnoreCase("trigger") && wordAlarm.equalsIgnoreCase("alarm")) {
      ESC.write(1460);
      delay(1000);
      ESC.write(1480);
      delay(1000);

      ESC.write(1500);
      current_val = 1500;
      for (int i = 0;i<number;i++){
        current_val +=20;
        ESC.write(current_val);

      }
      ESC.write(current_val);
      response = "Alarm TRIGGERED: current_val set to " + String(current_val);
      isOn = true;

    } else if (commandStr.equalsIgnoreCase("off") && wordAlarm.equalsIgnoreCase("alarm")) {
      if (isOn){
        current_val = 1480;
        ESC.write(current_val);
        response = "Alarm OFF: current_val reset to 1500";
        isOn = false;
      }

    } else {
      response = "Invalid alarm format. Use: '<num> trigger alarm' or '<num> off alarm'";
    }

  } else {
    // Fallback to other commands
    message.toUpperCase();
    if (message == "LED_ON") {
      digitalWrite(LED_PIN, HIGH);
      ledState = true;
      response = "LED turned ON";

    } else if (message == "LED_OFF") {
      digitalWrite(LED_PIN, LOW);
      ledState = false;
      response = "LED turned OFF";

    } else if (message == "UP") {
      current_val += 20;
      ESC.write(current_val);
      response = "Motor increased, current_val=" + String(current_val);

    } else if (message == "DOWN") {
      current_val -= 20;
      ESC.write(current_val);
      response = "Motor decreased, current_val=" + String(current_val);

    } else if (message == "STOP") {
      ESC.write(1500);
      current_val = 1500;
      response = "Alarm and motor stopped";

    } else {
      response = "Unknown command. Available:\n";
      response += "- LED_ON / LED_OFF\n- UP / DOWN / STOP\n";
      response += "- '<num> trigger alarm'\n- '<num> off alarm'\n";
    }
  }

  return response;
}

void blinkLED(int count) {
  bool originalState = ledState;
  
  for (int i = 0; i < count; i++) {
    digitalWrite(LED_PIN, HIGH);
    delay(200);
    digitalWrite(LED_PIN, LOW);
    delay(200);
  }
  
  // Restore original LED state
  digitalWrite(LED_PIN, originalState ? HIGH : LOW);
  Serial.println("LED blinked " + String(count) + " times");
}

