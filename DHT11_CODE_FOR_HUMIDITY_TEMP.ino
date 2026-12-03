#include <WiFi.h> 
#include <ESPmDNS.h> 
#include <WebServer.h> 
#include <ElegantOTA.h> 
#include <DHT.h> 
// ---------- User settings ---------- 
const char* ssid     
= "Redmi Note 8 Pro";       
// change to your access point 
const char* password = "C61A140D0";   // change to your password 
const char* hostName = "simple_IOT";           
#define DHTPIN  4          
// -> http://simple_IOT.local 
// DHT data pin connected to GPIO4 (D4) 
#define DHTTYPE DHT11      
// change to DHT11 if you use the blue DHT11 sensor 
// DHT22 can be read every 2 s at most, DHT11 every 1 s 
const unsigned long SAMPLE_INTERVAL_MS = 2000; 
DHT dht(DHTPIN, DHTTYPE); 
WebServer server(80); 
float temperature = NAN, humidity = NAN, heatIndex = NAN; 
unsigned long lastSample = 0; 
void readSensor() { 
float h = dht.readHumidity();
float t = dht.readTemperature();          // Celsius 
  if (isnan(h) || isnan(t)) { 
    Serial.println("Failed to read from DHT sensor! Check wiring/pull-up."); 
    return; 
  } 
  humidity    = h; 
  temperature = t; 
  heatIndex   = dht.computeHeatIndex(t, h, false);   // false = Celsius 
 
  Serial.print("Temperature = "); Serial.print(temperature, 2); Serial.println(" *C"); 
  Serial.print("Humidity    = "); Serial.print(humidity, 2);    Serial.println(" %"); 
  Serial.print("Heat index  = "); Serial.print(heatIndex, 2);   Serial.println(" *C"); 
  Serial.println(); 
} 
 
const char index_html[] PROGMEM = R"rawliteral( 
<!DOCTYPE HTML><html><head> 
<meta name="viewport" content="width=device-width, initial-scale=1"> 
<meta http-equiv="refresh" content="5"> 
<title>%SENSOR% Weather Station By Tchinda</title> 
<style> 
 body{font-family:Arial;text-align:center;margin:0;background:#f4f4f4} 
 .top{background:#2f2f2f;color:#fff;padding:14px;font-size:1.5rem;font-weight:bold} 
 .card{background:#fff;max-width:320px;margin:18px auto;padding:14px;box-shadow:2px 
2px 12px rgba(0,0,0,.3)} 
 .lbl{font-size:.9rem;font-weight:bold;color:#555}.val{font-size:2.2rem;margin:6px 0 
14px} 
</style></head><body> 
<div class="top">%SENSOR% Weather Station</div> 
<div class="card"> 
 <div class="lbl">TEMPERATURE</div><div class="val">%TEMPERATURE% &deg;C</div> 
 <div class="lbl">HUMIDITY</div><div class="val">%HUMIDITY% %</div> 
 <div class="lbl">HEAT INDEX</div><div class="val">%HEATINDEX% &deg;C</div> 
</div></body></html>)rawliteral"; 
 
String getPage() { 
  String html = index_html; 
  html.replace("%TEMPERATURE%", isnan(temperature) ? "--" : String(temperature, 2)); 
  html.replace("%HUMIDITY%", isnan(humidity) ? "--" : String(humidity, 2)); 
  html.replace("%HEATINDEX%", isnan(heatIndex) ? "--" : String(heatIndex, 2)); 
  html.replace("%SENSOR%", (DHTTYPE == DHT22) ? "DHT22" : "DHT11"); 
  return html; 
} 
 
void setup() { 
  Serial.begin(9600); 
  dht.begin(); 
 
  WiFi.mode(WIFI_STA); 
  WiFi.begin(ssid, password); 
  Serial.print("Setting as a Wi-Fi Station.."); 
  while (WiFi.status() != WL_CONNECTED) { delay(1000); Serial.print("."); } 
  Serial.println(); 
  Serial.print("Connected to "); Serial.println(ssid); 
  Serial.print("Station IP Address: "); Serial.println(WiFi.localIP()); 
 
  if (MDNS.begin(hostName)) { 
    Serial.print("mDNS responder started, connect using : http://"); 
    Serial.print(hostName); Serial.println(".local"); 
    MDNS.addService("http", "tcp", 80); 
  } 
 
  server.on("/", HTTP_GET, []() { 
    server.send(200, "text/html", getPage()); 
  }); 
  server.on("/temperature", HTTP_GET, []() { 
    server.send(200, "text/plain", String(temperature, 2)); 
  }); 
  server.on("/humidity", HTTP_GET, []() { 
    server.send(200, "text/plain", String(humidity, 2)); 
  }); 
 
  ElegantOTA.begin(&server);   // OTA page at /update 
  server.begin(); 
  Serial.println("HTTP server started"); 
} 
 
void loop() { 
  server.handleClient(); 
  ElegantOTA.loop(); 
 
  if (millis() - lastSample >= SAMPLE_INTERVAL_MS) { 
    lastSample = millis(); 
    readSensor(); 
  } 
} 