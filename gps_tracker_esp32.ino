#include <WiFi.h>
#include <TinyGPSPlus.h>
#include <Firebase_ESP_Client.h>

// -------- WIFI --------
#define WIFI_SSID "aaaa"
#define WIFI_PASSWORD "12345678"
#define ledbrd 26

// -------- FIREBASE --------
#define API_KEY "AIzaSyAAvbbkb5K-vAc0WTXIO24-rVWwD1rRTOc"
#define DATABASE_URL "https://banjir-694eb-default-rtdb.asia-southeast1.firebasedatabase.app/"

// -------- GPS --------
#define RXD2 16
#define TXD2 17

TinyGPSPlus gps;
HardwareSerial gpsSerial(2);

// Firebase objects
FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig config;

// Timing
unsigned long lastSend = 0;
const unsigned long interval = 5000;  // send every 5s
static bool sentNotReady = false;

void setup() {
  Serial.begin(115200);

  // GPS UART
  gpsSerial.begin(9600, SERIAL_8N1, RXD2, TXD2);

  pinMode(ledbrd, OUTPUT);
  digitalWrite(ledbrd, HIGH);
  delay(500);
  digitalWrite(ledbrd, LOW);
  delay(500);
  digitalWrite(ledbrd, HIGH);
  delay(500);
  digitalWrite(ledbrd, LOW);
  delay(500);
  // WiFi
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Connecting WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi connected");

  // Firebase config
  config.api_key = API_KEY;
  config.database_url = DATABASE_URL;

  // Optional but recommended
  config.token_status_callback = nullptr;

  // Anonymous sign-in
  if (Firebase.signUp(&config, &auth, "", "")) {
    Serial.println("Firebase anonymous auth OK");
  } else {
    Serial.printf("Firebase auth error: %s\n",
                  config.signer.signupError.message.c_str());
  }

  // Start Firebase AFTER auth
  Firebase.begin(&config, &auth);
  Firebase.reconnectWiFi(true);

  Serial.println("Firebase connected");
}

void loop() {
  while (gpsSerial.available()) {
    gps.encode(gpsSerial.read());
  }

  if (gps.location.isUpdated()) {
    double latitude = gps.location.lat();
    double longitude = gps.location.lng();
    digitalWrite(ledbrd, HIGH);

    Serial.print("Lat: ");
    Serial.print(latitude, 6);
    Serial.print(" | Lng: ");
    Serial.println(longitude, 6);

    if (millis() - lastSend > interval) {
      lastSend = millis();

      Firebase.RTDB.setDouble(&fbdo, "/gps/latitude", latitude);
      Firebase.RTDB.setDouble(&fbdo, "/gps/longitude", longitude);

      if (fbdo.httpCode() == 200) {
        Serial.println("GPS data uploaded to Firebase");
      } else {
        Serial.print("Firebase error: ");
        Serial.println(fbdo.errorReason());
      }
    }
  }

  if (!gps.location.isValid()) {

    Serial.println("gps not fix");
    digitalWrite(ledbrd, HIGH);
    delay(1000);
    digitalWrite(ledbrd, LOW);
    delay(1000);
    digitalWrite(ledbrd, HIGH);
    delay(1000);
    digitalWrite(ledbrd, LOW);

    delay(5000);
    return;
  }

  delay(5000);
}
