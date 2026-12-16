#include <WiFi.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <GxEPD2_BW.h>

// Võrguseadistus (Sinu Hotspot)
const char* vorgu_nimi = "Wifi nimi";
const char* vorgu_parool = "Wifi parool";

// Riigi Ilmateenistuse ametlik XML vaatlusandmete aadress
const char* fileUrl = "https://www.ilmateenistus.ee/ilma_andmed/xml/observations.php";
String city = "Tallinn (Harku)"; 

// Viigud (Pins) Waveshare 4.2" Rev 2.2 V2 jaoks
const uint8_t EPD_CS   = 5;
const uint8_t EPD_DC   = 17;
const uint8_t EPD_RST  = 16;
const uint8_t EPD_BUSY = 4;

#ifndef LED_BUILTIN
#define LED_BUILTIN 2
#endif

GxEPD2_BW<GxEPD2_420_GDEY042T81, GxEPD2_420_GDEY042T81::HEIGHT> display(GxEPD2_420_GDEY042T81(EPD_CS, EPD_DC, EPD_RST, EPD_BUSY));

// Globaalsed muutujad ilmaandmete hoidmiseks
float reaalne_temp = 0.0;
float reaalne_humidity = 0.0; // Muudetud floatiks, kuna XML-is on see komaga (nt 59.6)
float reaalne_pressure = 0.0;
float reaalne_wind_speed = 0.0;
int reaalne_wind_deg = 0; 
float reaalne_rain = 0.0;
String reaalne_olek = "Korras,andmed OK";

unsigned long lastTime = 0;
unsigned long timerDelay = 600000; // 10 minutit

unsigned long ledLastTime = 0;
const unsigned long ledBlinkInterval = 5000; 
const unsigned long ledOnDuration = 100;     

// Funktsioonide eeldeklaratsioonid
void UuendaPiltEkraanil();
void VilgutaKiiresti(int kordi);
bool LoeIlmaAndmedXMLStream();
String PuhastaTagiSisu(String rida, String tagi);

void setup() {
  Serial.begin(115200);
  delay(2000); 
  Serial.println("\n=== KÄIVITAN STREAM-ILMAJAAMA ===");

  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, LOW);

  WiFi.mode(WIFI_STA);
  WiFi.disconnect(true); 
  delay(1000);

  WiFi.begin(vorgu_nimi, vorgu_parool);
  Serial.print("Ühendun võrku: ");
  Serial.println(vorgu_nimi);

  int katsed = 0;
  while (WiFi.status() != WL_CONNECTED && katsed < 50) {
    digitalWrite(LED_BUILTIN, HIGH);
    delay(250);
    digitalWrite(LED_BUILTIN, LOW);
    delay(250);
    Serial.print(".");
    katsed++;
  }

  display.init(115200);

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\n[INFO] WiFi ühendatud edukalt!");
    VilgutaKiiresti(4); 
  } else {
    Serial.println("\n[VIGA] WiFi puudub!");
    reaalne_olek = "NO WIFI";
    UuendaPiltEkraanil();
  }
}

void loop() {
  unsigned long currentMillis = millis();

  if ((currentMillis - lastTime > timerDelay) || lastTime == 0) {
    if (WiFi.status() == WL_CONNECTED) {
      
      VilgutaKiiresti(6);
      digitalWrite(LED_BUILTIN, HIGH); 
      
      if (LoeIlmaAndmedXMLStream()) {
        reaalne_olek = "Korras,andmed OK";
        digitalWrite(LED_BUILTIN, LOW);
        UuendaPiltEkraanil();
        VilgutaKiiresti(3);
      } else {
        digitalWrite(LED_BUILTIN, LOW);
        UuendaPiltEkraanil();
      }
    }
    lastTime = millis();
  }

  if (WiFi.status() == WL_CONNECTED) {
    if (currentMillis - ledLastTime >= ledBlinkInterval) {
      ledLastTime = currentMillis;
      digitalWrite(LED_BUILTIN, HIGH);
    }
    if ((currentMillis - ledLastTime >= ledOnDuration)) {
      digitalWrite(LED_BUILTIN, LOW);
    }
  }
}

// Mälesäästlik ja lollikindel XML voo lugeja
bool LoeIlmaAndmedXMLStream() {
  WiFiClientSecure client;
  client.setInsecure(); // Sülitame sertifikaatide kontrollile, et vältida tõrkeid

  HTTPClient http;
  Serial.println("\nPärin reaalajas andmeid Ilmateenistuse XML-voost...");
  
  http.begin(client, fileUrl);
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  http.setTimeout(15000);
  
  int httpResponseCode = http.GET();
  
  if (httpResponseCode == 200) {
    Serial.print("HTTP Vastuse kood: ");
    Serial.println(httpResponseCode);
    
    WiFiClient* stream = http.getStreamPtr();
    
    bool jaamLeitud = false;
    
    // Loeme suurt XML faili rearea haaval otse võrgust, hoides ESP32 mälu vaba
    while (http.connected() && (stream->available() || stream->connected())) {
      if (stream->available()) {
        String rida = stream->readStringUntil('\n');
        rida.trim();
        
        // Otsime ametlikku jaama nime XML-i seest (Riigi koodis on selleks Tallinn-Harku)
        if (!jaamLeitud && rida.indexOf("<name>Tallinn-Harku</name>") != -1) {
          jaamLeitud = true;
          Serial.println("[INFO] Tallinn-Harku jaama andmeplokk leitud! Parsin...");
          continue;
        }
        
        // Kui jaam on leitud, töötleme järgmisi ridu kuni jaama bloki lõpuni </station>
        if (jaamLeitud) {
          if (rida.indexOf("</station>") != -1) {
            break; // Jaama andmed said läbi, katkestame lugemise, et säästa aega
          }
          
          if (rida.indexOf("<airtemperature>") != -1) {
            reaalne_temp = PuhastaTagiSisu(rida, "airtemperature").toFloat();
          }
          else if (rida.indexOf("<relativehumidity>") != -1) {
            reaalne_humidity = PuhastaTagiSisu(rida, "relativehumidity").toFloat();
          }
          else if (rida.indexOf("<airpressure>") != -1) {
            reaalne_pressure = PuhastaTagiSisu(rida, "airpressure").toFloat();
          }
          else if (rida.indexOf("<windspeed>") != -1) {
            reaalne_wind_speed = PuhastaTagiSisu(rida, "windspeed").toFloat();
          }
          else if (rida.indexOf("<winddirection>") != -1) {
            reaalne_wind_deg = PuhastaTagiSisu(rida, "winddirection").toInt();
          }
          else if (rida.indexOf("<precipitations>") != -1) {
            reaalne_rain = PuhastaTagiSisu(rida, "precipitations").toFloat();
          }
        }
      }
    }
    
    http.end();
    
    if (jaamLeitud) {
      Serial.println("--- PARSITUD RIIGILMA XML ANDMED ---");
      Serial.print("Temp: "); Serial.print(reaalne_temp); Serial.println(" °C");
      Serial.print("Niiskus: "); Serial.print(reaalne_humidity); Serial.println(" %");
      Serial.print("Rõhk: "); Serial.print(reaalne_pressure); Serial.println(" hPa");
      Serial.print("Tuul: "); Serial.print(reaalne_wind_speed); Serial.println(" m/s");
      Serial.print("Tuule suund: "); Serial.print(reaalne_wind_deg); Serial.println(" deg");
      Serial.print("Sademed: "); Serial.print(reaalne_rain); Serial.println(" mm");
      Serial.println("------------------------------------");
      return true;
    } else {
      Serial.println("[VIGA] Jaama 'Tallinn-Harku' ei leitud XML failist!");
      reaalne_olek = "JAAM PUUDUB";
      return false;
    }
    
  } else {
    Serial.print("Serveri tõrge. HTTP Kood: ");
    Serial.println(httpResponseCode);
    reaalne_olek = "HTTP ERR: " + String(httpResponseCode);
    http.end();
    return false;
  }
}

// Abifunktsioon tagide vahelt puhta teksti kättesaamiseks (nt <tag>väärtus</tag>)
String PuhastaTagiSisu(String rida, String tagi) {
  String avav = "<" + tagi + ">";
  String sulgev = "</" + tagi + ">";
  int algus = rida.indexOf(avav);
  int lopp = rida.indexOf(sulgev);
  if (algus != -1 && lopp != -1) {
    return rida.substring(algus + avav.length(), lopp);
  }
  return "0.0";
}

void VilgutaKiiresti(int kordi) {
  for (int i = 0; i < kordi; i++) {
    digitalWrite(LED_BUILTIN, HIGH);
    delay(80);
    digitalWrite(LED_BUILTIN, LOW);
    delay(80);
  }
}

// Funktsioon, mis kuvab andmed Waveshare 4.2" ekraanile
void UuendaPiltEkraanil() {
  Serial.println("[DISPLAY] Värskendan e-Paper ekraani uute andmetega...");
  display.setFullWindow();
  display.firstPage();
  do {
    display.fillScreen(GxEPD_WHITE); 
    display.drawRect(0, 0, display.width(), display.height(), GxEPD_BLACK);
    display.setTextColor(GxEPD_BLACK); 
    
    // Pealkiri / Linn
    display.setTextSize(3);
    display.setCursor(20, 45); 
    display.print(city);
    
    display.setTextSize(2); 
    
    // Temperatuur
    display.setCursor(20, 95);
    display.print("Temperatuur: "); display.print(reaalne_temp, 1); display.print(" C");

    // Õhuniiskus
    display.setCursor(20, 130);
    display.print("Niiskus: "); display.print(reaalne_humidity, 1); display.print(" %");

    // Õhurõhk
    display.setCursor(20, 165);
    display.print("Rohk: "); display.print(reaalne_pressure, 1); display.print(" hPa");

    // Tuule andmed
    display.setCursor(20, 200);
    display.print("Tuul: "); display.print(reaalne_wind_speed, 1); display.print(" m/s ("); display.print(reaalne_wind_deg); display.print(" deg)");

    // Sademed
    display.setCursor(20, 235);
    display.print("Sademed: "); display.print(reaalne_rain, 1); display.print(" mm");
    
    // Süsteemi olek (nt. "Korras, andmed OK" või veateated)
    display.setTextSize(2);
    display.setCursor(20, 280);
    display.print("Staatus: "); display.print(reaalne_olek);

  } while (display.nextPage()); // e-Paper spetsiifiline tsükkel pildi joonistamiseks
  
  Serial.println("[DISPLAY] Ekraan värskendatud!");
}