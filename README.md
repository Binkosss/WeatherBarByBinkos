# WeatherBar

WeatherBar to biurkowy zegar z prognozą pogody na Raspberry Pi Pico W. Na ekranie 284 × 76 px obok godziny i daty widać temperaturę powietrza i temperaturę odczuwalną, wilgotność, prędkość wiatru oraz godziny wschodu i zachodu słońca.

**Etap rozwoju** - firmware i symulator obsługują osiem ekranów. Ich czytelność wymaga jeszcze sprawdzenia na fizycznym wyświetlaczu LCD.

![Ekran główny WeatherBar z przykładową pogodą dla Gdyni](tools/gui-preview/rendered/4x/standard-day-4x.png)

Wszystkie grafiki w tym README pochodzą z symulatora GUI i pokazują dane przykładowe.

Pico W pobiera [dane pogodowe z Open-Meteo](https://open-meteo.com/) przez Wi-Fi co 15 minut. Do użytku hobbystycznego nie potrzebujesz zewnętrznych czujników ani klucza API.

## Ekrany i sterowanie

WeatherBar pokazuje prognozę na sześć najbliższych godzin i na pięć dni. Na osobnych ekranach można sprawdzić, jak w ciągu doby zmienią się temperatura, prawdopodobieństwo opadów, zachmurzenie i prędkość wiatru.

| Prognoza godzinowa i pięciodniowa | Wykresy na 24 godziny |
|---|---|
| ![Temperatura i szansa opadów na kolejne sześć godzin](tools/gui-preview/rendered/4x/hourly-4x.png) | ![Wykres temperatury na 24 godziny](tools/gui-preview/rendered/4x/temperature-4x.png) |
| ![Minimalna i maksymalna temperatura na pięć dni](tools/gui-preview/rendered/4x/daily-4x.png) | ![Prawdopodobieństwo opadów w kolejnych godzinach](tools/gui-preview/rendered/4x/precipitation-4x.png) |

[Galeria ośmiu ekranów i instrukcja podglądu na komputerze](tools/gui-preview/README.md) · [Specyfikacja GUI i sterowania](docs/ui-specification.md)

| Gest | Działanie |
|---|---|
| Krótkie dotknięcie | Przejście do następnego ekranu |
| Przytrzymanie przez co najmniej 1 s i zwolnienie przed upływem 5 s | Regulacja jasności |
| Przytrzymanie przez 5 s | Zapis bieżącego ekranu jako domyślnego |

Gdy pojawi się pasek jasności, krótkimi dotknięciami wybierz 10%, 25%, 50%, 75% lub 100%. Po 10 s bezczynności urządzenie zapisze ustawienie i zamknie pasek.

WeatherBar wraca do domyślnego ekranu po minucie bezczynności. Po ponownym włączeniu pamięta wybrany ekran i jasność.

## Podłączenie

Projekt wykorzystuje wyświetlacz SPI ze sterownikiem ST7789P3 oraz chwilowy przycisk dotykowy z wyjściem cyfrowym 3,3 V. W tabeli podano numery GPIO Pico W.

| Sygnał | GPIO |
|---|---|
| LCD SCK | GP18 |
| LCD MOSI | GP19 |
| LCD CS | GP17 |
| LCD RESET | GP20 |
| LCD DC | GP21 |
| Podświetlenie LCD (PWM) | GP22 |
| Wyjście przycisku | GP4 |

Komunikacja z wyświetlaczem odbywa się jednokierunkowo przez SPI, dlatego linia MISO nie jest wymagana. Podświetlenie LCD jest sterowane sygnałem PWM o odwróconej polaryzacji (Active Low), natomiast przycisk dotykowy sygnalizuje aktywację stanem wysokim (Active High). Polaryzację obu sygnałów można skonfigurować w [hardware_config.h](include/configs/hardware_config.h).

## Pierwsze uruchomienie

Potrzebujesz Gita i PlatformIO. Polecenia wykonaj w terminalu PlatformIO w katalogu z plikiem [platformio.ini](platformio.ini).

1. Skopiuj [include/secrets.example.h](include/secrets.example.h) jako `include/secrets.h`. W kopii wpisz nazwę sieci w `WIFI_SSID` i hasło w `WIFI_PASSWORD`. Git ignoruje ten plik.
2. W tym samym pliku zastąp przykładową Gdynię swoją miejscowością. Ustaw nazwę na ekranie w `WEATHER_LOCATION_NAME` oraz szerokość i długość geograficzną w `WEATHER_LATITUDE` i `WEATHER_LONGITUDE`. Urządzenie wysyła współrzędne do Open-Meteo. Wystarczą współrzędne centrum miejscowości.
3. Podłącz Pico W przez USB. Skompiluj projekt i wgraj go na płytkę.

   ```sh
   pio run -e weatherbar
   pio run -e weatherbar -t upload
   ```

Po połączeniu z Wi-Fi urządzenie synchronizuje zegar przez NTP, a następnie pobiera pogodę. Zegar i prognoza korzystają z czasu polskiego, z uwzględnieniem zmiany czasu letniego i zimowego.

Nie udostępniaj plików firmware zbudowanych z własnym `secrets.h`. Zawierają dane dostępowe do Wi-Fi i ustawienia lokalizacji.

## Gdy brakuje danych

Gdy na ekranie głównym pojawi się „Brak Wi-Fi”, urządzenie zachowa ostatnie poprawne dane do kolejnej aktualizacji lub restartu. Jeśli sieć działa, ale od ostatniej udanej aktualizacji minęła godzina, pojawi się napis „Nieaktualne”.

Polecenie `pio device monitor -b 115200` pozwala sprawdzić w logach, czy urządzenie połączyło się z siecią, ustawiło czas i pobrało prognozę.

## Licencja

Copyright 2026 Paweł Binkowski. Kod autorski WeatherBar jest dostępny na licencji [Apache 2.0](LICENSE).

**Dane pogodowe** dostarcza [Open-Meteo](https://open-meteo.com/) na licencji [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). WeatherBar zaokrągla wartości, dobiera ikony i rysuje wykresy. [Warunki bezpłatnego API](https://open-meteo.com/en/terms) ograniczają jego użycie do celów niekomercyjnych.

| Składnik repozytorium | Autor lub właściciel praw | Licencja lub warunki |
|---|---|---|
| [Meteocons SVG Static 0.1.0](https://github.com/basmilius/meteocons) i dostosowane ikony 48 px | Bas Milius | [MIT](assets/meteocons-flat/LICENSE) |
| [Roboto](https://github.com/googlefonts/roboto-classic) i wygenerowane maski znaków | The Roboto Project Authors | [SIL OFL 1.1](assets/fonts/OFL.txt) |
| [GitHub Spec Kit](https://github.com/github/spec-kit) w `.specify/` i `.agents/skills/` | GitHub, Inc. | [MIT](.specify/LICENSE) |
| [Certyfikat ISRG Root X1](include/configs/weather_ca.h) | Internet Security Research Group | [Dystrybucja w całości, pkt 9.5](https://letsencrypt.org/documents/isrg-cp-cps-v6.1/) |

PlatformIO pobiera osobno [Arduino-Pico (LGPL 2.1)](https://github.com/earlephilhower/arduino-pico/blob/master/LICENSE), [Arduino_GFX 1.7.0 (BSD-2-Clause)](https://github.com/moononournation/Arduino_GFX/blob/v1.7.0/license.txt) i [ArduinoJson 6.21.5 (MIT)](https://github.com/bblanchon/ArduinoJson/blob/v6.21.5/LICENSE.txt). Przy dystrybucji gotowego firmware uwzględnij również warunki tych zależności.
