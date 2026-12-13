# Pogoda na siatce 284 × 76 px

![Pogoda 1:1](rendered/standard-day-1x.png)

[Podgląd 4×](rendered/standard-day-4x.png) · [Mróz](rendered/cold-4x.png) · [Wiatr](rendered/wind-humidity-4x.png) · [Noc](rendered/night-4x.png)

Z katalogu projektu uruchom

```powershell
python tools/gui-preview/preview.py
```

Potrzebne są Python z Pillow, g++ (na tym komputerze MinGW z PlatformIO) i źródła GFX Library for Arduino 1.7.0 zainstalowane przez `pio run -e weatherbar`. Skrypt korzysta również z pakietów w `.pio/graphics_py`, jeśli są dostępne. Do samego podglądu nie potrzeba resvg ani ponownego generowania zasobów.

Skrypt kompiluje `src/gui.cpp` i oryginalne `Arduino_G.cpp`, `Arduino_GFX.cpp` oraz `Arduino_Canvas.cpp`. Pliki w `host/` dostarczają czas, dane, obsługę Print i zastępstwa sprzętu. Sceny zmieniaj w `host/render.cpp`, układ w `src/gui.cpp`. Python odczytuje RGB565, sprawdza marginesy i zapisuje obrazy w `rendered/`. PNG 4× powstają przez powielanie pikseli. Starsze A/B/C to archiwalne makiety. Wygładzanie jest aktywne w zwykłym GUI oraz w `DEBUG_HOME`. Skrypt sprawdza obecność odcieni pośrednich na zegarze, ikonie, temperaturze i małych napisach.

Sprawdzane są start, pobieranie, dzień, niedzielna data z temperaturą odczuwalną −6,4°C, noc, mróz, upał, silny wiatr i nieaktualne dane z wartościami granicznymi. Skrypt porównuje całą ramkę z `DEBUG_HOME=1` z wynikiem zwykłego `gui::update()` dla tej samej próbki. Pliki robocze trafiają do `.pio/gui-preview/`.

Na Pico można ustawić `DEBUG_HOME` na 1 przy `DEBUG_ICONS` równym 0. Po inicjalizacji LCD pojawia się sobota 12 grudnia 2026, 13:32, Gdynia. Powrót do zwykłej pracy wymaga kompilacji z `DEBUG_HOME=0`.

Pełny bufor 43 168 B jest alokowany tylko na komputerze. Odpada przesyłanie obrazu przez USB i wgrywanie firmware przy każdej zmianie. Test obejmuje skład pikseli przed sterownikiem ST7789. Kolory panelu, migotanie i czytelność z dystansu wymagają obserwacji fizycznego LCD.
