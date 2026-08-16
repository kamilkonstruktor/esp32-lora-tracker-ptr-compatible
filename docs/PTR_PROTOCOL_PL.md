# Zgodność z protokołem trackera PTR

**Polski** | [English](PTR_PROTOCOL.md)

Ten dokument opisuje pakiet trackera nadawany przez projekt. Jest to niezależny
opis opracowany na podstawie publicznego kodu trackera i GroundStation PTR,
wskazanego w sekcji [Źródła](#źródła).

## Ramka radiowa

Cały payload aplikacyjny ma dokładnie **29 bajtów (232 bity)**. Wszystkie liczby
wielobajtowe są kodowane w kolejności **little-endian**. Nie ma paddingu
struktury C ani poprzedzającego bajtu długości.

| Offset | Rozmiar | Pole | Kodowanie i znaczenie |
|---:|---:|---|---|
| 0 | 1 bajt | `msg_type` | `0x03` = `PACKET_TRACKER` |
| 1 | 1 bajt | `flags` | Normalnie `0x04`; układ bitów poniżej |
| 2 | 2 bajty | `sender_id` | 16-bitowe ID trackera bez znaku |
| 4 | 2 bajty | `dest_id` | 16-bitowy adres odbiorcy; tracker wysyła `0` |
| 6 | 2 bajty | `packet_no` | Numer kolejny bez znaku; rośnie i zawija się po 65535 |
| 8 | 4 bajty | `timestamp_ms` | Milisekundy od uruchomienia trackera, bez znaku |
| 12 | 2 bajty | `CRC16` / `redu` | Pole zachowane dla zgodności, ale ustawione na `0` i nieweryfikowane przez analizowany parser GroundStation |
| 14 | 1 bajt | `retransmission_cnt` | `0` dla oryginalnej transmisji; przekaźnik może zwiększyć wartość |
| 15 | 1 bajt | `vbat_10` | Napięcie w dziesiątych częściach wolta: wartość = V × 10 |
| 16 | 4 bajty | `latitude` | Szerokość geograficzna ze znakiem: stopnie × 10 000 000 |
| 20 | 4 bajty | `longitude` | Długość geograficzna ze znakiem: stopnie × 10 000 000 |
| 24 | 2 bajty | `altitude` | Wartość bez znaku; wysokość w metrach = wartość − 1000 |
| 26 | 2 bajty | `max_altitude` | Wartość bez znaku; maksymalna wysokość w metrach = wartość − 1000 |
| 28 | 1 bajt | `sats_fix` | Fix i liczba satelitów spakowane według tabeli poniżej |

Logiczny podział w kodzie upstream to **14-bajtowy nagłówek** i **15-bajtowy
payload trackera**. Oryginalny kontener w RAM-ie zawiera także pole
`packet_len`, ale transmisja zaczyna się od nagłówka. Ten bajt **nie jest
nadawany** i nie wolno dodawać go do 29-bajtowej ramki.

## Układ bitów

Bity są numerowane od najmniej znaczącego (`b0`) do najbardziej znaczącego
(`b7`).

### Flagi pod offsetem 1

| Bity | Znaczenie | Wartość normalna |
|---|---|---:|
| `b1..b0` | Wersja protokołu | `0` |
| `b2` | Obsługa/włączenie retransmisji | `1` |
| `b3` | Zakodowany payload | `0` |
| `b7..b4` | Zarezerwowane | `0` |

Wynikiem jest bajt `0b00000100`, czyli `0x04`.

### Stan GNSS pod offsetem 28

| Bity | Znaczenie | Zakres |
|---|---|---:|
| `b5..b0` | Liczba satelitów | 0..63 |
| `b7..b6` | Wartość fixa | 0..3 |

Ta implementacja wysyła fix `1` dla aktualnej, poprawnej pozycji GNSS i `0` w
pozostałych przypadkach. Zachowuje pełne dwubitowe pole dla zgodności ramki.

## ID trackera i konflikty

`sender_id` jest 16-bitowym polem bez znaku, więc jego techniczny zakres to
0..65535. Analizowany kod GroundStation używa filtra ID `0` jako wartości
**odbieraj wszystkie trackery**. Projekt rezerwuje więc `0` i dopuszcza ID
trackera tylko z zakresu **1..65535**.

Protokół radiowy nie negocjuje ID, nie pobiera ich z rejestru, nie losuje i nie
wykrywa konfliktów. Gdy dwa nadajniki mają to samo ID i słyszy je ten sam
odbiornik, ich ramki mogą wyglądać jak jeden przeplatany strumień telemetrii.
Numery pakietów tego nie rozwiązują, bo każdy nadajnik ma własny licznik.

ID ustawia się podczas kompilacji w `platformio.ini`:

```ini
-DPTR_TRACKER_ID=1234
```

Domyślna wartość w repozytorium to `65535`. Jest to wyłącznie nieprzydzielony
numer deweloperski, a nie deklaracja, że ID jest wolne. Do prywatnego testu
wybierz dowolne niezerowe ID, unikalne w obrębie własnego zestawu. Przed
oficjalnym wydarzeniem PTR lub użyciem wspólnej infrastruktury skontaktuj się z
projektem PTR albo opiekunami/autorami firmware trackera PTR w sprawie
przydzielonego ID lub potwierdzonego wolnego zakresu. Projekt nie zna
publicznie udokumentowanego rejestru ID.

## Sumy kontrolne

16-bitowe pole aplikacyjne pod offsetem 12..13 jest wysyłane jako zero, zgodnie
ze sprawdzonym zachowaniem upstream. Integralność zabezpiecza włączony
**sprzętowy CRC pakietu LoRa**. Nie należy obliczać CRC aplikacyjnego i wpisywać
go w to pole bez równoczesnej zmiany wszystkich odbiorników.

## Profil radiowy

| Ustawienie | Wartość |
|---|---|
| Częstotliwości | Kanał 0: 434,250 MHz; 1: 434,375 MHz; 2: 434,500 MHz; 3: 434,625 MHz |
| Pasmo | 125 kHz |
| Spreading factor | SF8 |
| Coding rate | 4/5 |
| Tryb nagłówka | Jawny (explicit) |
| IQ | Normalne, nieodwrócone |
| Fizyczny CRC | Włączony |
| Preambuła TX | 8 symboli |
| Domyślny odstęp | 2000 ms |
| Domyślna moc portu | 10 dBm |
| Sync word portu | `0x12` |

Oryginalny tracker z SX1262 pozostawia prywatny sync word LoRa w domyślnym
stanie SX126x `0x1424`, tradycyjnie odpowiadającym jednobajtowej wartości
SX127x `0x12`. Niektóre publiczne wersje GroundStation jawnie ustawiają
`0x14`. Zgodność bajtów ramki nie zapewni zatem odbioru, jeśli odbiornik używa
innego sync word. Ten port został pomyślnie przetestowany radiowo z nadajnikiem
SX1262 i odbiornikiem SX1278 należącymi do zgodnej rodziny prywatnego sync word
`0x12`.

## Zasada serializacji

Nie należy nadawać natywnej struktury C/C++ bezpośrednio. Rozmiar enuma,
kolejność pól bitowych, wyrównanie i padding różnią się między oryginalnym
kompilatorem ARM a toolchainem ESP32. Projekt zapisuje każde pole pod jawnie
określonym offsetem, używając typów o stałej szerokości. Rozmiar `TrackerFrame`
jest kontrolowany podczas kompilacji i musi wynosić dokładnie 29 bajtów.

## Źródła

Opis porównano z następującymi, przypiętymi rewizjami upstream:

- [Definicja pakietu trackera PTR](https://github.com/PTR-projects/PTR_tracker_firmware/blob/3c4c441db894018c0251255850aa0330d54b2b50/Inc/dataPacket.h)
- [Budowa i transmisja pakietu trackera PTR](https://github.com/PTR-projects/PTR_tracker_firmware/blob/3c4c441db894018c0251255850aa0330d54b2b50/Src/kplora.c)
- [Definicje pakietów GroundStation PTR](https://github.com/PTR-projects/PTR_GroundStation_firmware/blob/1100093d126dd3b26f1b3e80e650bd4a6a10e011/include/LORA_typedefs.h)
- [Parser telemetrii GroundStation PTR](https://github.com/PTR-projects/PTR_GroundStation_firmware/blob/1100093d126dd3b26f1b3e80e650bd4a6a10e011/src/TeleMetry.cpp)
