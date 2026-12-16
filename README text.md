# Tallinn-Harku E-Paper Ilmajaam (ESP32)

WiFi-ühendusega ESP32 ilmajaam, mis loeb mälesäästlikult Eesti Keskkonnaagentuuri (Riigi Ilmateenistuse) ametlikust XML-voost reaalajas vaatlusandmeid ja kuvab neid **Waveshare 4.2"** e-paber ekraanil.

## Omadused

* **Reaalajas andmed:** Uuendab ilmaandmeid automaatselt iga 10 minuti järel.
* **Mälesäästlik XML-lugeja:** Loeb suurt XML-faili reahaaval otse võrguvoost (*stream*), koormamata ESP32 operatiivmälu, ja katkestab lugemise kohe pärast vajaliku jaama ploki leidmist.
* **Kuvatavad parameetrid:**
  * Õhutemperatuur (°C)
  * Suhteline õhuniiskus (%)
  * Õhurõhk (hPa)
  * Tuule kiirus (m/s) ja suund (°)
  * Sademed (mm)
  * Süsteemi ja võrguühenduse staatus
* **LED-indikaator:** Plaadi sisseehitatud LED annab märku WiFi ühendamisest, andmete pärimisest ja aktiivsest ühendusest.

## Vajalik riistvara

* **Mikrokontroller:** ESP32 arendusplaat (nt ESP32 DevKit V1)
* **Ekraan:** Waveshare 4.2" E-Paper Module (Rev 2.2 / GDEY042T81)

## Ühendusskeem (Pinout)

Ühenda Waveshare 4.2" ekraani viigud ESP32 plaadiga vastavalt koodis määratud seadistusele:

| Waveshare 4.2" viik | ESP32 viik (GPIO) | Kirjeldus |
| :--- | :--- | :--- |
| **VCC** | `3.3V` | Toide (kasuta ainult 3.3V!) |
| **GND** | `GND` | Maandus |
| **DIN** | `GPIO 23` (MOSI) | SPI andmesisend |
| **CLK** | `GPIO 18` (SCK) | SPI taktsignaal |
| **CS** | `GPIO 5` | Chip Select |
| **DC** | `GPIO 17` | Data / Command |
| **RST** | `GPIO 16` | Reset |
| **BUSY** | `GPIO 4` | Ekraani olekusignaal |

## Vajalikud teegid (Libraries)

Paigalda Arduino IDE *Library Manager*'i kaudu järgmine teek (ülejäänud on ESP32 tuumaga kaasas):

* **GxEPD2** (autor: Jean-Marc Zingg) – e-paber ekraani juhtimiseks.

## Seadistamine ja kasutamine

1. Klooni see repositoorium või lae alla `.ino` koodifail.
2. Ava kood Arduino IDE-s ja sisesta koodi alguses oma WiFi-võrgu andmed:
   ```cpp
   const char* vorgu_nimi = "Sinu_WiFi_Nimi";
   const char* vorgu_parool = "Sinu_WiFi_Parool";
