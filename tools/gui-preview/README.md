# WeatherBar · 284 × 76 px

| 01 · 03 · 05 · 07 | 02 · 04 · 06 · 08 |
|---|---|
| [![Pogoda](rendered/4x/standard-day-4x.png)](rendered/4x/standard-day-4x.png) | [![Prognoza godzinowa](rendered/4x/hourly-4x.png)](rendered/4x/hourly-4x.png) |
| [![Temperatura](rendered/4x/temperature-4x.png)](rendered/4x/temperature-4x.png) | [![Opady](rendered/4x/precipitation-4x.png)](rendered/4x/precipitation-4x.png) |
| [![Zachmurzenie](rendered/4x/clouds-4x.png)](rendered/4x/clouds-4x.png) | [![Prognoza 5-dniowa](rendered/4x/daily-4x.png)](rendered/4x/daily-4x.png) |
| [![Wiatr](rendered/4x/wind-4x.png)](rendered/4x/wind-4x.png) | [![Szczegóły](rendered/4x/details-4x.png)](rendered/4x/details-4x.png) |

[Podgląd 1:1](rendered/1x/standard-day-1x.png) · [Mróz](rendered/4x/cold-4x.png) · [Wiatr](rendered/4x/wind-humidity-4x.png) · [Noc](rendered/4x/night-4x.png)

Z katalogu projektu uruchom

```powershell
python tools/gui-preview/preview.py --screen all
```

Potrzebne są Python z Pillow, g++ (na tym komputerze MinGW z PlatformIO) i źródła GFX Library for Arduino 1.7.0 zainstalowane przez `pio run -e weatherbar`. Skrypt korzysta również z pakietów w `.pio/graphics_py`, jeśli są dostępne. Do samego podglądu nie potrzeba resvg ani ponownego generowania zasobów.

Opcja `--screen all` generuje wszystkie osiem widoków dla dziewięciu scen. Każdy nowy widok ma w galerii jeden przykład. Wszystkie jego sceny znajdziesz w `.pio/gui-preview/<nazwa>/` w katalogach `4x` i `1x`. Do pojedynczego podglądu użyj `--screen` z nazwą `home`, `hourly`, `temperature`, `precipitation`, `clouds`, `daily`, `wind` lub `details`.

Bez argumentów skrypt renderuje Pogodę, tak samo jak z `--screen home`. Nazwy ekranów pochodzą z `SCREENS` w `src/gui.cpp`. Opcja `--screen icons` uruchamia `DEBUG_ICONS` i zapisuje pierwszą planszę w `.pio/gui-preview/icons/`. Niezarejestrowana nazwa powoduje błąd.

Skrypt kompiluje `src/gui.cpp`, `src/gui_common.cpp`, automatycznie wszystkie `src/screens/*.cpp` i oryginalne `Arduino_G.cpp`, `Arduino_GFX.cpp` oraz `Arduino_Canvas.cpp`. Pliki w `host/` dostarczają czas, dane, obsługę Print i zastępstwa sprzętu. Sceny zmieniaj w `host/render.cpp`, układ Pogody w `src/screens/home.cpp`. Python odczytuje RGB565, sprawdza marginesy i zapisuje powiększenia w [rendered/4x/](rendered/4x/) i obrazy 284 × 76 px w [rendered/1x/](rendered/1x/). PNG 4× powstają przez powielanie pikseli. Wygładzanie jest aktywne w zwykłym GUI oraz w `DEBUG_HOME`. Skrypt sprawdza obecność odcieni pośrednich na zegarze, ikonie, temperaturze i małych napisach.

Sprawdzane są start, pobieranie, dzień, niedzielna data z temperaturą odczuwalną −6,4°C, noc, mróz, upał, silny wiatr i nieaktualne dane z wartościami granicznymi. Próbki prognoz powstają wyłącznie w symulatorze. Testy obejmują zmianę godziny i dnia bez nowych danych, powrót po 60 s oraz zgodność odświeżenia z pełnym renderem po zamknięciu popupu. Skrypt porównuje całą ramkę z `DEBUG_HOME=1` z wynikiem zwykłego `gui::update()` dla tej samej próbki. Testy na komputerze sprawdzają też zmianę minuty, przywracanie obrazu po obu popupach i w trybie ikon pauzę oraz przełączanie. Pliki robocze trafiają do `.pio/gui-preview/`.

Podgląd na komputerze pokazuje przykładową pogodę dla Gdyni. Nie odczytuje lokalnego pliku `include/secrets.h`.

W `include/configs/debug_config.h` można ustawić `DEBUG_HOME` na 1 przy `DEBUG_ICONS` równym 0. Po inicjalizacji LCD pojawia się sobota 12 grudnia 2026, 13:32. Powrót do zwykłej pracy wymaga kompilacji z `DEBUG_HOME=0`.

Pełny bufor 43 168 B jest alokowany tylko na komputerze. Odpada przesyłanie obrazu przez USB i wgrywanie firmware przy każdej zmianie. Test obejmuje skład pikseli przed sterownikiem ST7789. Kolory panelu, migotanie i czytelność z dystansu wymagają obserwacji fizycznego LCD.
