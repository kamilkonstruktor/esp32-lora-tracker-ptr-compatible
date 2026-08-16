# Tracker LoRa zgodny z PTR

**Polski** | [English](README.md)

![Kompletny tracker LoRa GPS zbudowany na płytce Heltec](docs/images/tracker.jpg)

Nieoficjalna, niezależna implementacja trackera telemetrycznego LoRa GPS,
zgodna z publicznym [firmware trackera PTR](https://github.com/PTR-projects/PTR_tracker_firmware)
oraz [firmware GroundStation PTR](https://github.com/PTR-projects/PTR_GroundStation_firmware).
Nadaje tę samą 29-bajtową ramkę przez LoRa 433 MHz. Obecnie obsługuje wybrane
płytki ESP32 i może być w przyszłości rozszerzana o kolejne platformy.

To nie jest oficjalny produkt PTR-projects. Informacje o autorstwie i licencji
znajdują się w [NOTICE.md](NOTICE.md).

## Projekt źródłowy i zgodność z PTR

Protokół oraz parametry radiowe opracowano na podstawie publicznych
repozytoriów organizacji [PTR-projects](https://github.com/PTR-projects).
Autorstwo oryginalnego trackera, GroundStation, formatu pakietów i ekosystemu
PTR należy do odpowiednich autorów i współtwórców tych projektów. To
repozytorium jest osobną implementacją na inny sprzęt i nie jest oficjalnym
projektem PTR.

## Obsługiwany sprzęt

| Wariant | Radio | GNSS | Stan |
|---|---|---|---|
| Heltec Wireless Stick Lite V3 | wbudowany SX1262, wersja 433 MHz | ATGM336H lub inny GNSS NMEA 9600 baud | Przetestowany sprzętowo |
| ESP32-C3 Super Mini Plus | zewnętrzny Ai-Thinker Ra-01/SX1278, 433 MHz | ATGM336H, u-blox lub inny GNSS NMEA 9600 baud | Kompiluje się; zalecany pełny test nadajnika |

Nadajnik Heltec/SX1262 został sprawdzony radiowo z odbiornikiem ESP32-C3 +
SX1278 wykorzystującym parser GroundStation PTR. Poprawnie odebrano kolejne
29-bajtowe ramki, pozycję GPS, liczbę satelitów, wysokość i napięcie baterii.
Nie sprawdzono jeszcze każdej wersji oficjalnego sprzętu i firmware GroundStation.

## Możliwości

- dokładna serializacja 29-bajtowej ramki PTR `PACKET_TRACKER`;
- cztery kanały PTR od 434,250 do 434,625 MHz;
- SF8, pasmo 125 kHz, kodowanie 4/5 i sprzętowy CRC LoRa;
- domyślny odstęp transmisji 2 sekundy;
- wejście GNSS NMEA 9600 baud — potrzebny jest tylko przewód TX z GPS;
- opcjonalny BMP280 lub BMP180 z automatyczną kalibracją do GPS;
- ręczna serializacja typów o stałej szerokości;
- ID, kanał, moc i odstęp transmisji ustawiane podczas kompilacji.

## Szybkie podłączenie Helteca

Wbudowany SX1262 nie wymaga żadnych przewodów radiowych.

| Pin GNSS | Heltec Wireless Stick Lite V3 |
|---|---:|
| TX | GPIO47 |
| RX | Niepodłączony |
| VCC | 3,3 V |
| GND | GND |

![ATGM336H zamontowany na Heltecu przy użyciu goldpinów](docs/images/soldering.jpg)

Na zdjęciu płytka GNSS została mechanicznie zamocowana nad Heltekiem na czterech
krótkich goldpinach. Połączenia elektryczne wykonuj według tabeli i opisów na
konkretnym module; firmware potrzebuje jedynie wyjścia danych TX odbiornika
GNSS. Pełne podłączenie, opcjonalny barometr oraz wariant ESP32-C3 opisano w
[docs/HARDWARE_PL.md](docs/HARDWARE_PL.md).

## Wybierz unikalne ID trackera

ID jest 16-bitowym polem `sender_id` wysyłanym w każdej ramce. Nie istnieje
automatyczne przydzielanie ani wykrywanie konfliktów. Dwa aktywne trackery o tym
samym ID mogą zostać potraktowane jak jeden pomieszany strumień telemetrii.

Kod ma domyślnie ustawione `65535`, czyli największe możliwe ID, jako wyraźny
**nieprzydzielony numer deweloperski**. Nie jest to numer przydzielony przez PTR
i nie gwarantuje unikalności. Przed użyciem wspólnej infrastruktury zmień w
`platformio.ini`:

```ini
-DPTR_TRACKER_ID=1234
```

Używaj niezerowego ID, unikalnego w obrębie własnego zestawu. GroundStation
używa filtra ID `0` w znaczeniu **odbieraj wszystkie**, dlatego projekt
rezerwuje ID 0. Przed wydarzeniem PTR lub użyciem wspólnej infrastruktury
skontaktuj się z projektem PTR albo opiekunami/autorami firmware trackera PTR w
sprawie przydziału lub potwierdzenia wolnego zakresu. Nie znaleziono
publicznego rejestru przydziałów.

Pełna budowa ramki, znaczenie bitów, obsługa ID i parametry radiowe znajdują się
w [docs/PTR_PROTOCOL_PL.md](docs/PTR_PROTOCOL_PL.md).

## Kompilacja i wgrywanie

1. Zainstaluj [Visual Studio Code](https://code.visualstudio.com/) oraz
   rozszerzenie [PlatformIO](https://platformio.org/install/ide?install=vscode).
2. Otwórz w VS Code cały folder repozytorium.
3. Ustaw `PTR_TRACKER_ID`, a w razie potrzeby `PTR_CHANNEL` i
   `PTR_TX_POWER_DBM`, w pliku `platformio.ini`.
4. Podłącz płytkę przewodem USB obsługującym dane.
5. Wybierz właściwe środowisko PlatformIO i kliknij **Upload**.

```bash
# Heltec Wireless Stick Lite V3
pio run -e heltec_wsl_v3_tracker -t upload

# ESP32-C3 Super Mini Plus + Ra-01
pio run -e esp32c3_ra01_tracker -t upload
```

Monitor portu szeregowego pracuje z prędkością 115200 baud. Poprawna transmisja:

```text
[TX] result=0 len=29 ... fix=1 sats=6 ...
```

## Konfiguracja radiowa

Domyślnie używany jest kanał 0 — 434,250 MHz, sync word `0x12`, moc 10 dBm i
odstęp 2 sekundy. Przed nadawaniem sprawdź lokalne przepisy radiowe. Nigdy nie
uruchamiaj nadajnika bez właściwej anteny 433 MHz.

## Opcjonalny barometr

BMP280 i BMP180 są automatycznie wykrywane przez I²C. Po wykryciu wysokość
barometryczna zastępuje wysokość GPS w istniejących polach PTR bez zmiany
formatu ramki. Fix i liczba satelitów nadal pochodzą z GNSS.

## Zdjęcia prototypu

![Szczegóły lutowania i montażu ATGM336H na goldpinach](docs/images/soldering.jpg)

Płytka GNSS została zamocowana nad Heltekiem na czterech krótkich goldpinach.

![Tracker na wadze wskazującej 22 gramy](docs/images/weight.jpg)

Pokazany zestaw: płytka Heltec, moduł GNSS i anteny, waży około **22 g bez
akumulatora**. Dokładna masa zależy od zastosowanych złączy, przewodów, anten i
wersji modułu GNSS.

## Stan testów terenowych

Aktualna wersja firmware nie została jeszcze przetestowana w rzeczywistych
warunkach lotu i pracy terenowej. Po przeprowadzeniu testów praktycznych ich
wyniki zostaną opublikowane w tym repozytorium.

## Licencja

Oryginalny kod tego repozytorium udostępniono na licencji MIT. Biblioteki
zewnętrzne zachowują własne licencje. Według stanu na 2026-08-17 repozytorium
źródłowe trackera PTR nie miało głównego pliku licencji; przed redystrybucją
materiałów upstream przeczytaj [NOTICE.md](NOTICE.md).
