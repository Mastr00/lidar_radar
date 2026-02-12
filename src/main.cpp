#include <Arduino.h>
#include <AsyncTCP.h>
#include <ESPAsyncWebServer.h>
#include <SPIFFS.h>
#include <SparkFun_VL53L5CX_Library.h>
#include <WiFi.h>
#include <Wire.h>


const char *ssid = "YOUR_WIFI_SSID";
const char *password = "YOUR_WIFI_PASSWORD";

AsyncWebServer server(80);
AsyncWebSocket ws("/ws");
SparkFun_VL53L5CX lidar;
VL53L5CX_ResultsData data;

// Buffer pré-alloué pour éviter malloc/free répétés
char jsonBuffer[256];

void scanI2C() {
  Serial.println("\n=== Scan I2C ===");
  byte error, address;
  int nDevices = 0;

  for (address = 1; address < 127; address++) {
    Wire.beginTransmission(address);
    error = Wire.endTransmission();

    if (error == 0) {
      Serial.print("Device trouvé à 0x");
      if (address < 16)
        Serial.print("0");
      Serial.println(address, HEX);
      nDevices++;
    }
  }

  if (nDevices == 0) {
    Serial.println("AUCUN device I2C trouvé!");
    Serial.println("\nVérifie:");
    Serial.println("  - VL53L5CX VIN -> 3.3V");
    Serial.println("  - VL53L5CX GND -> GND");
    Serial.println("  - VL53L5CX SDA -> GPIO 8");
    Serial.println("  - VL53L5CX SCL -> GPIO 9");
  } else {
    Serial.printf("Total: %d device(s) trouvé(s)\n", nDevices);
  }
}

void notifyClients() {
  int pos = 1;
  jsonBuffer[0] = '[';

  for (int i = 0; i < 64; i++) {
    int d = data.distance_mm[i];
    int s = data.signal_per_spad[i];

    if (d >= 50 && d <= 4000 && s > 10 && data.target_status[i] == 5) {
      pos += sprintf(jsonBuffer + pos, "%.1f", d / 10.0);
    } else {
      jsonBuffer[pos++] = '0';
    }

    if (i < 63)
      jsonBuffer[pos++] = ',';
  }

  jsonBuffer[pos++] = ']';
  jsonBuffer[pos] = '\0';

  ws.textAll(jsonBuffer, pos);
}

void setup() {
  Serial.begin(115200);
  delay(2000);

  Serial.println("\n\n=== LiDAR System Boot ===");

  // Infos système
  Serial.println("\n[1] Infos Système:");
  Serial.printf("  Chip: %s Rev %d\n", ESP.getChipModel(),
                ESP.getChipRevision());
  Serial.printf("  Flash: %d MB\n", ESP.getFlashChipSize() / (1024 * 1024));
  Serial.printf("  Free Heap: %d bytes\n", ESP.getFreeHeap());

  if (psramFound()) {
    Serial.printf("  PSRAM: %d bytes ✓\n", ESP.getPsramSize());
  } else {
    Serial.println("  PSRAM: Non détectée");
  }

  // I2C Init avec plusieurs vitesses possibles
  Serial.println("\n[2] Init I2C:");
  Serial.println("  Pins: SDA=GPIO8, SCL=GPIO9");

  Wire.begin(8, 9);
  Wire.setClock(100000); // Commencer à 100kHz (plus stable)
  Serial.println("  Vitesse: 100kHz");

  delay(100);

  // Scanner I2C
  scanI2C();

  // Init capteur
  Serial.println("\n[3] Init VL53L5CX:");
  Serial.println("  Attente (peut prendre 10s)...");

  if (!lidar.begin()) {
    Serial.println("  ✗ ERREUR: Capteur non détecté!");
    Serial.println("\n  Solutions:");
    Serial.println("  1. Vérifie le branchement");
    Serial.println("  2. Essaye avec Wire.setClock(400000);");
    Serial.println("  3. Vérifie l'alimentation 3.3V (stable)");
    Serial.println("  4. Teste avec des câbles plus courts");
    while (1) {
      delay(1000);
      Serial.print(".");
    }
  }

  Serial.println("  ✓ Capteur détecté!");

  // Config capteur
  Serial.println("\n[4] Configuration:");
  lidar.setResolution(64);
  Serial.println("  Resolution: 8x8 (64 zones) ✓");

  lidar.setRangingFrequency(15);
  Serial.println("  Fréquence: 15Hz ✓");

  lidar.setRangingMode(SF_VL53L5CX_RANGING_MODE::CONTINUOUS);
  Serial.println("  Mode: Continu ✓");

  lidar.startRanging();
  Serial.println("  Ranging: Démarré ✓");

  // Augmenter la vitesse I2C maintenant que ça marche
  Wire.setClock(400000);
  Serial.println("  Vitesse I2C: 400kHz ✓");

  // SPIFFS
  Serial.println("\n[5] SPIFFS:");
  if (!SPIFFS.begin(true)) {
    Serial.println("  ✗ Erreur montage");
  } else {
    Serial.println("  ✓ Monté");
  }

  // WiFi
  Serial.println("\n[6] WiFi:");
  WiFi.begin(ssid, password);

  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 40) {
    delay(500);
    Serial.print(".");
    attempts++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\n  ✓ Connecté!");
    Serial.print("  IP: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("\n  ✗ Échec connexion");
  }

  // WebServer
  Serial.println("\n[7] WebServer:");
  server.serveStatic("/", SPIFFS, "/").setDefaultFile("index.html");
  ws.onEvent([](AsyncWebSocket *s, AsyncWebSocketClient *c, AwsEventType t,
                void *a, uint8_t *d, size_t l) {});
  server.addHandler(&ws);
  server.begin();
  Serial.println("  ✓ Démarré");

  Serial.println("\n=== Système Prêt ===");
  Serial.println("Ouvre: http://" + WiFi.localIP().toString());
  Serial.println("\n--- Stream Data ---");
}

void loop() {
  if (lidar.isDataReady() && lidar.getRangingData(&data)) {
    notifyClients();

    // Debug toutes les 2 secondes
    static unsigned long lastDebug = 0;
    if (millis() - lastDebug > 2000) {
      int validPoints = 0;
      for (int i = 0; i < 64; i++) {
        if (data.distance_mm[i] >= 50 && data.distance_mm[i] <= 4000)
          validPoints++;
      }
      Serial.printf("Points valides: %d/64\n", validPoints);
      lastDebug = millis();
    }
  }
  ws.cleanupClients();
}