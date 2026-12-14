# WeatherBar

WeatherBar to biurkowy zegar z prognozą pogody na Raspberry Pi Pico W. Na ekranie 284 × 76 px obok godziny i daty widać temperaturę powietrza i temperaturę odczuwalną, wilgotność, prędkość wiatru oraz godziny wschodu i zachodu słońca.

![Ekran główny WeatherBar z przykładową pogodą dla Gdyni](tools/gui-preview/rendered/4x/standard-day-4x.png)

Pico W pobiera dane z [Open-Meteo](https://open-meteo.com/) przez Wi-Fi co 15 minut. Nie potrzebujesz zewnętrznych czujników ani klucza API.

## Ekrany i sterowanie

WeatherBar pokazuje prognozę na sześć najbliższych godzin i na pięć dni. Na osobnych ekranach można sprawdzić, jak w ciągu doby zmienią się temperatura, prawdopodobieństwo opadów, zachmurzenie i prędkość wiatru.

| Prognoza godzinowa i pięciodniowa | Wykresy na 24 godziny |
|---|---|
| ![Temperatura i szansa opadów na kolejne sześć godzin](tools/gui-preview/rendered/4x/hourly-4x.png) | ![Wykres temperatury na 24 godziny](tools/gui-preview/rendered/4x/temperature-4x.png) |
| ![Minimalna i maksymalna temperatura na pięć dni](tools/gui-preview/rendered/4x/daily-4x.png) | ![Prawdopodobieństwo opadów w kolejnych godzinach](tools/gui-preview/rendered/4x/precipitation-4x.png) |

[Galeria ośmiu ekranów i instrukcja podglądu na komputerze](tools/gui-preview/README.md)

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

Wyświetlacz nie wymaga połączenia MISO. Domyślnie stan niski włącza podświetlenie, a stan wysoki oznacza dotknięcie przycisku. Oba ustawienia można zmienić w [hardware_config.h](include/Configs/hardware_config.h).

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

## Gdy brakuje danych

Gdy na ekranie głównym pojawi się „Brak Wi-Fi”, urządzenie zachowa ostatnie poprawne dane do kolejnej aktualizacji lub restartu. Jeśli sieć działa, ale od ostatniej udanej aktualizacji minęła godzina, pojawi się napis „Nieaktualne”.

Polecenie `pio device monitor -b 115200` pozwala sprawdzić w logach, czy urządzenie połączyło się z siecią, ustawiło czas i pobrało prognozę.

## Licencja

Copyright 2026 Paweł Binkowski

Kod projektu jest dostępny na licencji [Apache 2.0](LICENSE). Ikony Meteocons autorstwa Basa Miliusa są dostępne na licencji [MIT](assets/meteocons-flat/LICENSE), a krój pisma Roboto na licencji [SIL Open Font License 1.1](assets/fonts/OFL.txt).
