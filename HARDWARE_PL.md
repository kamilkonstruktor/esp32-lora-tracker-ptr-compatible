# Sprzęt i połączenia

**Polski** | [English](HARDWARE.md)

Wszystkie opisane sygnały i zasilanie mają poziom **3,3 V**. Przed włączeniem
radia LoRa podłącz odpowiednią antenę 433 MHz.

## Heltec Wireless Stick Lite V3 — wariant przetestowany

Użyj wersji Helteca 433 MHz z wbudowanym SX1262. Radio nie wymaga zewnętrznych
przewodów SPI.

| Moduł GNSS | Heltec | Uwagi |
|---|---:|---|
| TX | GPIO47 | Dane NMEA z GNSS do ESP32-S3 |
| RX | Niepodłączony | Firmware nie konfiguruje GNSS |
| VCC | 3,3 V | Sprawdź wymagania konkretnej płytki GNSS |
| GND | GND | Wspólna masa |
| PPS | Niepodłączony | Nieużywany |

Firmware oczekuje NMEA **9600 baud, 8N1**. ATGM336H został przetestowany
sprzętowo; inne odbiorniki NMEA, w tym wiele modułów u-blox, mogą działać po
ustawieniu tej samej prędkości. Wystarczy odbiór: **TX modułu łączy się z RX
ESP, czyli GPIO47**.

![ATGM336H zamontowany nad Heltekiem na czterech goldpinach](images/soldering.jpg)

Zdjęcie dokumentuje jeden z możliwych kompaktowych sposobów montażu. Cztery
krótkie goldpiny podpierają płytkę GNSS nad Heltekiem. Przed lutowaniem zawsze
sprawdź opisy na konkretnej wersji modułu GNSS.

### Opcjonalny BMP280 albo BMP180

| Barometr | Heltec |
|---|---:|
| SDA | GPIO41 |
| SCL | GPIO42 |
| VCC | 3,3 V |
| GND | GND |

I²C wymaga rezystorów podciągających; większość gotowych modułów już je ma.
Firmware szuka BMP280 pod adresem `0x76` lub `0x77`, a następnie BMP180. Po
wykryciu kalibruje wysokość ciśnieniową na podstawie poprawnych próbek
wysokości GPS. Wysokość bieżąca i maksymalna zastępują wartości GPS bez zmiany
ramki PTR.

## ESP32-C3 Super Mini Plus + Ra-01 — wariant eksperymentalny

Ten wariant kompiluje się, ale przed lotem wymaga pełnego testu nadajnika,
zasilania i zasięgu. Użyta wersja Ra-01 nie wyprowadza DIO1; firmware nadajnika
go nie potrzebuje.

| Ra-01 / SX1278 | GPIO ESP32-C3 | Funkcja |
|---|---:|---|
| SCK | 4 | Zegar SPI |
| MISO | 5 | Dane radio → ESP |
| MOSI | 6 | Dane ESP → radio |
| NSS / CS | 7 | Wybór układu radia |
| DIO0 | 3 | Przerwanie radia |
| RESET | 10 | Reset radia |
| DIO1 | Niepodłączony | Nieużywany w tym firmware TX |
| VCC | 3,3 V | Nigdy nie podłączaj Ra-01 do 5 V |
| GND | GND | Wspólna masa; podłącz wszystkie dostępne masy radia |
| ANT | Antena 433 MHz | Podłącz przed zasileniem |

| Moduł GNSS | GPIO ESP32-C3 |
|---|---:|
| TX | 20 |
| RX | Niepodłączony |
| VCC | 3,3 V |
| GND | GND |

| Opcjonalny barometr | GPIO ESP32-C3 |
|---|---:|
| SDA | 0 |
| SCL | 2 |
| VCC | 3,3 V |
| GND | GND |

GPIO2 jest pinem strappingowym. Standardowe podciągnięcie magistrali I²C
utrzymuje go wysoko, ale trzeba sprawdzić poprawny start z konkretnym modułem.
Diagnostyka korzysta z natywnego USB CDC, a wejście UART na GPIO20 odbiera
GNSS. Pomiar baterii nie jest zaimplementowany dla C3, dlatego `vbat_10`
obecnie ma wartość zero.

## Kontrola zasilania i sprzętu

- Nie zasilaj gołego Ra-01 ani modułu GNSS 3,3 V napięciem 5 V.
- Transmisja powoduje krótkie skoki poboru prądu. Jeśli ESP się resetuje,
  popraw zasilanie 3,3 V i dodaj odsprzęganie blisko radia.
- Przewody SPI powinny być krótkie; wszystkie moduły muszą mieć wspólną masę.
- GPS testuj na zewnątrz z widokiem nieba; zimny start może potrwać kilka minut.
- Przed próbą zasięgu sprawdź fix, satelity, długość ramki i odebraną pozycję.
