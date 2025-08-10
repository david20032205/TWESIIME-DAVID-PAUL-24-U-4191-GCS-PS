#include <WiFi.h>

// WiFi credentials
const char* ssid = "AndroidAPdbf7";
const char* password = "give me fire22";

// GPIO pins
#define GRID_RELAY 14
#define SOLAR_RELAY 27
#define BATTERY_RELAY 26
#define GRID_VOLTAGE_PIN 34  // ADC pin for voltage divider

// Indicator LEDs
#define GRID_LED 25
#define SOLAR_LED 33
#define BATTERY_LED 32

WiFiServer server(80);
String currentSource = "None";

// Simulated voltages for Solar and Battery
float solarVoltage = 18.5;
float batteryVoltage = 12.3;

// Voltage divider values (100k and 22k)
const float R1 = 100000.0;
const float R2 = 22000.0;
const float ADC_MAX = 4095.0;
const float V_REF = 3.3;

float readGridVoltage() {
  int adcValue = analogRead(GRID_VOLTAGE_PIN);
  float voltageAtPin = (adcValue / ADC_MAX) * V_REF;
  float actualVoltage = voltageAtPin * ((R1 + R2) / R2);
  return actualVoltage;
}

void switchSource(String source) {
  // Turn off all relays and LEDs
  digitalWrite(GRID_RELAY, LOW);
  digitalWrite(SOLAR_RELAY, LOW);
  digitalWrite(BATTERY_RELAY, LOW);
  digitalWrite(GRID_LED, LOW);
  digitalWrite(SOLAR_LED, LOW);
  digitalWrite(BATTERY_LED, LOW);

  if (source == "grid") {
    digitalWrite(GRID_RELAY, HIGH);
    digitalWrite(GRID_LED, HIGH);
    currentSource = "Grid";
  } else if (source == "solar") {
    digitalWrite(SOLAR_RELAY, HIGH);
    digitalWrite(SOLAR_LED, HIGH);
    currentSource = "Solar";
  } else if (source == "battery") {
    digitalWrite(BATTERY_RELAY, HIGH);
    digitalWrite(BATTERY_LED, HIGH);
    currentSource = "Battery";
  } else {
    currentSource = "None";
  }

  Serial.println("Switched to: " + currentSource);
}

void setup() {
  Serial.begin(115200);
  
  // Setup relay pins
  pinMode(GRID_RELAY, OUTPUT);
  pinMode(SOLAR_RELAY, OUTPUT);
  pinMode(BATTERY_RELAY, OUTPUT);

  // Setup LED pins
  pinMode(GRID_LED, OUTPUT);
  pinMode(SOLAR_LED, OUTPUT);
  pinMode(BATTERY_LED, OUTPUT);

  pinMode(GRID_VOLTAGE_PIN, INPUT);

  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\nConnected!");
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());

  switchSource("grid");
  server.begin();
}

void loop() {
  float gridVoltage = readGridVoltage();

  WiFiClient client = server.available();
  if (client) {
    Serial.println("New Client.");
    String request = "";
    while (client.connected()) {
      if (client.available()) {
        char c = client.read();
        request += c;

        if (c == '\n') {
          if (request.length() == 1) break;

          // Routing
          if (request.indexOf("GET /switch/grid") >= 0) switchSource("grid");
          else if (request.indexOf("GET /switch/solar") >= 0) switchSource("solar");
          else if (request.indexOf("GET /switch/battery") >= 0) switchSource("battery");

          // Respond
          client.println("HTTP/1.1 200 OK");
          client.println("Content-type:text/html");
          client.println();

          if (request.indexOf("GET /monitor") >= 0) {
            // Voltage Monitoring Page
            client.println("<!DOCTYPE html><html><head><title>Voltage Monitoring</title>");
            client.println("<script src='https://cdn.jsdelivr.net/npm/chart.js'></script>");
            client.println("<meta http-equiv='refresh' content='3'>");
            client.println("</head><body style='font-family:Arial;text-align:center;'>");
            client.println("<h2>Voltage Monitoring</h2>");
            client.println("<canvas id='voltageChart' width='400' height='200'></canvas>");
            client.println("<script>");
            client.println("const ctx = document.getElementById('voltageChart').getContext('2d');");
            client.println("new Chart(ctx, { type: 'bar', data: {");
            client.println("labels: ['Grid', 'Solar', 'Battery'],");
            client.println("datasets: [{ label: 'Voltage (V)',");
            client.println("data: [" + String(gridVoltage) + "," + String(solarVoltage) + "," + String(batteryVoltage) + "],");
            client.println("backgroundColor: ['#007BFF', '#28a745', '#ffc107'] }] },");
            client.println("options: {scales: {y: {beginAtZero: true, max: 250}}}});");
            client.println("</script>");
            client.println("<br><a href=\"/\"><button style='padding:10px 20px;margin-top:20px;'>Back to Dashboard</button></a>");
            client.println("</body></html>");
          } else {
            // Main Dashboard (unchanged)
            client.println("<!DOCTYPE html><html><head><title>Adaptive Power Control</title>");
            client.println("<style>");
            client.println("body{font-family:Arial;background:#e0f7fa;text-align:center;padding:20px}");
            client.println("h1{color:#00796b}button{padding:12px 24px;margin:10px;border:none;background:#00796b;color:white;border-radius:10px;cursor:pointer}button:hover{background:#004d40}");
            client.println(".led{display:inline-block;width:20px;height:20px;margin-left:10px;border-radius:50%;background:gray}");
            client.println(".on{background:red}");
            client.println("</style></head><body>");
            client.println("<h1>Adaptive Power Control</h1>");
            client.println("<p>Current Power Source: <strong>" + currentSource + "</strong></p>");
            client.println("<p>");
            client.println("Grid <span class='led " + String(currentSource == "Grid" ? "on" : "") + "'></span>");
            client.println("&nbsp;&nbsp;Solar <span class='led " + String(currentSource == "Solar" ? "on" : "") + "'></span>");
            client.println("&nbsp;&nbsp;Battery <span class='led " + String(currentSource == "Battery" ? "on" : "") + "'></span>");
            client.println("</p>");
            client.println("<a href=\"/switch/grid\"><button>Switch to Grid</button></a>");
            client.println("<a href=\"/switch/solar\"><button>Switch to Solar</button></a>");
            client.println("<a href=\"/switch/battery\"><button>Switch to Battery</button></a><br>");
            client.println("<a href=\"/monitor\"><button>Go to Voltage Monitoring</button></a>");
            client.println("</body></html>");
          }
          break;
        }
      }
    }
    delay(1);
    client.stop();
    Serial.println("Client Disconnected.");
  }
}
















