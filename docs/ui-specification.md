# WeatherBar — specyfikacja GUI i sterowania

**Wersja** 1.1 · Osiem ekranów w firmware i symulatorze, do sprawdzenia na LCD
**Podgląd interfejsu** [Galeria ośmiu ekranów](../tools/gui-preview/README.md)

## 1. Cel i zasady projektu

WeatherBar jest niewielkim urządzeniem biurkowym (Desk Buddy), które stale pokazuje aktualną pogodę. Użytkownik ma odczytać najważniejsze informacje jednym spojrzeniem, a po dotknięciu przycisku uzyskać szczegóły i wykresy. Interfejs ma być spokojny, minimalistyczny i nie rozpraszać podczas pracy przy komputerze.

Podglądy powstają z kodu interfejsu w rozdzielczości 284 × 76 px. Czytelność należy sprawdzić na fizycznym LCD.

Przed implementacją należy przeczytać `AGENTS.md` i `.specify/memory/constitution.md`. Kod C++ ma być prosty, w stylu Allman, z opisowymi nazwami angielskimi i polskimi komentarzami. Nie wprowadzać zbędnych klas, frameworków GUI, wielowątkowości ani dodatkowych zależności. Nie zmieniać działającego LCD, Wi-Fi, NTP i API poza zakresem koniecznym do realizacji danego etapu.

## 2. Sprzęt

| Element | Parametr |
|---|---|
| MCU | Raspberry Pi Pico W / RP2040 |
| Środowisko | PlatformIO, Arduino-Pico (Earle Philhower) |
| LCD | ST7789P3, 76 × 284 px natywnie, 284 × 76 px poziomo |
| Biblioteka LCD | Istniejąca Arduino_GFX |
| Orientacja, SPI, offsety, PWM | Zachować działającą konfigurację projektu |
| Przycisk | Jeden chwilowy przycisk dotykowy z cyfrowym wyjściem 0/1 |
| GPIO przycisku | GP4 (GPIO4, fizyczny pin 6 Pico W) |

Przycisk nie jest przełącznikiem bistabilnym. Wstępnie przyjąć aktywność stanem HIGH, a polaryzację udostępnić jako stałą konfiguracyjną. Potwierdzić ją podczas testu sprzętowego. GP4 skonfigurować jako wejście; sposób podciągania dobrać do typu wyjścia modułu (dla wyjścia push-pull wystarczy INPUT). Sygnał na wejściu Pico musi być zgodny z logiką 3,3 V. Nie używać wewnętrznych peryferiów dotykowych ani dodatkowych GPIO.

## 3. Sterowanie jednym przyciskiem

| Gest | Działanie |
|---|---|
| Krótkie kliknięcie poniżej 1000 ms | Następny zaimplementowany ekran |
| Przytrzymanie od 1000 ms do poniżej 5000 ms | Wejście w tryb regulacji jasności po zwolnieniu |
| Przytrzymanie od 5000 ms | Natychmiastowe ustawienie aktualnego ekranu jako domyślnego |
| Brak aktywności przez 60 s | Powrót do zapisanego ekranu domyślnego |

### Rozpoznawanie gestów

- Debounce: 30 ms. Nie rozpoznawać dwukliku; każdy krótki gest jest niezależnym kliknięciem.
- Przytrzymanie od 1000 ms do poniżej 5000 ms klasyfikować po zwolnieniu. Po osiągnięciu 5000 ms ustawić ekran domyślny bez czekania na zwolnienie; dalsze trzymanie i zwolnienie nie wywołują następnego zdarzenia. Jeden gest wywołuje jedną akcję.
- Obsługę realizować nieblokująco przy użyciu `millis()`, z uwzględnieniem przepełnienia licznika. Żadnego `delay()` na potrzeby obsługi przycisku.
- Kliknięcie raportować także wtedy, gdy jedynym dostępnym ekranem jest Pogoda. Nawigacja obejmuje wyłącznie zaimplementowane ekrany.
- Czas mierzyć od pierwszego zaobserwowanego stanu przycisku do pierwszego zaobserwowanego zwolnienia. Diagnostyka pokazuje długość gestu i największą przerwę między odczytami GP4.
- Identyfikator ekranu domyślnego przechowywać w EEPROM niezależnie od jasności; nieprawidłowy identyfikator oznacza ekran Pogoda. Zapis tylko po zmianie wartości. Potwierdzenie „Ustawiono ekran domyślny” pokazać przez 2 s także wtedy, gdy ekran był już domyślny. Po komunikacie odtworzyć pełny widok i pamięć częściowego renderowania.

### Jasność

Po przytrzymaniu od 1000 ms do poniżej 5000 ms i zwolnieniu przycisku na aktualnym widoku pojawia się niewielki popup w stylu potwierdzenia ekranu domyślnego: „Jasność” z procentem i cienkim paskiem poziomu. Pozostałe informacje pozostają widoczne. Popup nie pokazuje czasu ani informacji o zapisie. Krótkie kliknięcia zmieniają jasność cyklicznie: 10%, 25%, 50%, 75%, 100%. Każde kliknięcie restartuje licznik bezczynności. Po 10 s bezczynności urządzenie zapisuje zmienioną wartość do emulowanego EEPROM, usuwa popup i odtwarza zasłonięte elementy widoku. Podczas regulacji nie działa automatyczny powrót do ekranu domyślnego. Domyślna jasność przy braku poprawnego zapisu: 75%. Jasność jest odczytywana przed wyświetleniem ekranu Pogoda. Automatyczny tryb nocny wdrożyć później (wg wschodu/zachodu słońca); przed wdrożeniem ustalić priorytet ręcznej regulacji i trybu automatycznego.

## 4. Nawigacja i ekrany

```text
START → POGODA
          ↓ kliknięcie
        PROGNOZA GODZINOWA
          ↓ kliknięcie
        TEMPERATURA
          ↓ kliknięcie
        OPADY
          ↓ kliknięcie
        ZACHMURZENIE
          ↓ kliknięcie
        PROGNOZA 5-DNIOWA
          ↓ kliknięcie
        WIATR
          ↓ kliknięcie
        SZCZEGÓŁY
          ↓ kliknięcie
        POGODA

Bezczynność 60 s → zapisany ekran domyślny
```

Brak automatycznej rotacji ekranów. Urządzenie po uruchomieniu pokazuje zapisany ekran domyślny, także przed uzyskaniem danych sieciowych. Wszystkie osiem widoków uczestniczy w nawigacji. [Galeria renderów z C++](../tools/gui-preview/README.md).

### 01 — Pogoda (widok początkowy)

- Po lewej: godzina HH:MM, mała data i miejscowość.
- Środek: duża ikona aktualnej pogody oraz aktualna temperatura z jednym miejscem po przecinku.
- Pod temperaturą: temperatura odczuwalna.
- Po prawej: małe ikony i wartości wilgotności, prędkości wiatru oraz wschodu/zachodu słońca. Jeżeli miejsce okaże się niewystarczające, wschód/zachód pozostawić wyłącznie w Details, a nie zmniejszać głównej temperatury.
- Proponowany podział szerokości: 0–79 px czas i miejscowość, 80–201 px ikona i temperatura, 202–283 px wskaźniki pomocnicze. To punkt wyjścia do dostrojenia na fizycznym LCD.
- Temperatura i godzina są najważniejsze. Nie dodawać stale wyświetlanych tytułów, zbędnych ramek ani sekund zegara.

### 02 — Prognoza godzinowa

Sześć równych kolumn (ok. 47 px każda). Każda zawiera godzinę, ikonę pogody, temperaturę i prawdopodobieństwo opadów. Pierwsza kolumna odpowiada najbliższej pełnej godzinie w przyszłości; nie prezentować przeszłych godzin jako przyszłej prognozy. Separatory bardzo subtelne. Bez dużego nagłówka zabierającego miejsce.

### 03 — Temperatura

Wykres temperatury w następnych 24 h. Po lewej kompaktowy opis i min./maks. z prezentowanego przedziału. Po prawej linia z delikatnym wypełnieniem, 24 punkty i subtelna siatka; etykiety godzin co 3–4 h. Zachować rzeczywiste wartości ujemne, uwzględniać 0°C, jeżeli mieści się w zakresie. Nie używać interpolacji tworzącej sztuczne ekstremum. Przy stałej temperaturze zapewnić niezerowy zakres osi Y.

### 04 — Opady

Wykres słupkowy prawdopodobieństwa opadów na 24 h (24 słupki, zakres osi Y 0–100%). Po lewej maksimum z przedziału. Etykiety czasu wspólne stylistycznie z Temperature. Jednoznacznie oznaczać procenty; nie mylić prawdopodobieństwa z ilością opadów w mm.

### 05 — Zachmurzenie

Miniaturowy meteogram inspirowany ICM Meteo, z trzema niezależnymi rzędami zachmurzenia (wysokie, średnie, niskie) na kolejne 24 h. Każdy rząd składa się z 24 segmentów, po jednym na godzinę. Intensywność pastelowego koloru rośnie proporcjonalnie do zachmurzenia 0–100%; 0% oznacza prawie czarne tło, 100% jasny kolor warstwy. Brak danych oznaczać inaczej niż 0% (np. cienkim krzyżykiem). Wspólna oś czasu, czytelne skrócone etykiety warstw. Bez sumowania procentów trzech warstw. Dane pochodzą z Open-Meteo, nie z ICM; grafika jest inspiracją, nie identyczną prognozą.

### 06 — Prognoza 5-dniowa

Pięć równych kolumn (ok. 56 px każda). Dzień tygodnia i data, ikona prognozy, minimalna i maksymalna temperatura. Uwzględnić bieżący dzień i kolejne cztery dni zgodnie z obecnym API. Dzień wyznaczać z rzeczywistej daty lokalnej; nie kopiować dat z grafiki referencyjnej.

### 07 — Wiatr

Po lewej aktualna prędkość w km/h oraz kierunek (skrót kompasowy lub stopnie). Po prawej wykres godzinowej prędkości wiatru na 24 h, subtelna miętowa linia i wypełnienie. Kierunek meteorologiczny oznacza kierunek, z którego wieje wiatr. Bez sztucznych danych.

### 08 — Szczegóły

Cztery zbliżone wielkością sekcje: wilgotność (%), ciśnienie (hPa), wschód (HH:MM), zachód (HH:MM). Dla ciśnienia zastosować ciśnienie zredukowane do poziomu morza (`pressure_msl`) i jednoznacznie je opisać, np. MSL. Wartości w jednej hierarchii typograficznej z małymi ikonami. Nie wyświetlać zbędnych opisów kosztem czytelności.

## 5. Styl graficzny

| Rola | Kolor HEX |
|---|---|
| Tło | `#080B10` |
| Tekst główny | `#E2E8F0` |
| Tekst pomocniczy | `#94A3B8` |
| Chłód / temperatura niska | `#A5D8F3` |
| Ciepło / temperatura wysoka | `#F4C7A1` |
| Słońce | `#F5D98B` |
| Zachmurzenie wysokie | `#C4B5FD` |
| Zachmurzenie średnie | `#94B9E0` |
| Zachmurzenie niskie / opady | `#A5D8F3` |
| Wiatr | `#A7DFC4` |
| Separatory / siatka | `#252D38` |

- Konwersja palety do RGB565. Kolory pomocnicze stosować oszczędnie; większość tekstu pozostaje neutralna.
- Ikony pogody spójne, proste, pastelowe. Obsłużyć kody WMO oraz stan nieznany. Słońce/księżyc dobierać z `is_day`, jeżeli dostępne, lub na podstawie poprawnych czasów wschodu/zachodu. Nie używać słońca przy pełnym zachmurzeniu WMO 3.
- Proponowana wysokość tekstu głównego 22–30 px, wartości pomocniczych 10–14 px, etykiet 8–10 px. Sprawdzić rzeczywiste wymiary fontów i szerokość najdłuższych wartości, np. `-15.5°C`, `100%`, `1032 hPa`.
- UI po polsku, krótkie etykiety. Preferować font obsługujący polskie znaki i symbol stopnia; jeśli brak glifów, zastosować konsekwentnie krótkie etykiety ASCII, zamiast wyświetlać uszkodzone znaki.
- Brak migających elementów, jaskrawych ostrzeżeń, nadmiernych gradientów i ozdobnych ramek. Nie kopiować renderowanej obudowy do grafiki na LCD.
- Subtelne animacje ikon są późniejszym, opcjonalnym etapem. Brak ciągłej animacji wykresów lub przejść, które rozpraszają użytkownika.

## 6. Dane pogodowe i stany połączenia

Istniejąca integracja Open-Meteo dostarcza temperaturę, odczuwalną, wilgotność, kod WMO, wiatr aktualny, prawdopodobieństwo opadów, prognozę godzinową 24 h, dzienną 5 dni i wschód/zachód słońca. Nie zmieniać sprawdzonej obsługi HTTPS, NTP, retry ani parsowania poza koniecznym rozszerzeniem.

Dodatkowe pola [Open-Meteo](https://open-meteo.com/en/docs) pobierane w tym samym żądaniu

| Widok | Dodatkowe pola Open-Meteo |
|---|---|
| Zachmurzenie | `hourly=cloud_cover_low,cloud_cover_mid,cloud_cover_high` |
| Wiatr | `hourly=wind_speed_10m` |
| Szczegóły | `current=pressure_msl` |
| Prognoza godzinowa | `hourly=is_day` |

Pobieramy 26 kolejnych godzin. Wykresy korzystają z 24 pełnych godzin po bieżącej, a widok godzinowy z pierwszych sześciu. Dodatkowy rekord zabezpiecza zmianę godziny między aktualizacjami. Wszystkie serie są indeksowane według wspólnego czasu Unix. Etykiety używają lokalnej strefy Europe/Warsaw. Po wyczerpaniu prognozy puste miejsca pozostają bez wartości. Brak zachmurzenia w danych oznaczamy krzyżykiem, a 0% ciemnym polem. Nieobecny pomiar wiatru przerywa linię wykresu.

Po 60 minutach bez aktualizacji Pogoda sygnalizuje nieaktualność tekstem, a pozostałe widoki cienką bursztynową linią przy dolnej krawędzi.

- Start: Pogoda z placeholderami `--` dla nieznanych wartości. Nie wyświetlać 0°C lub 0% jako zastępnika braku danych.
- Brak NTP: `--:--` do uzyskania wiarygodnego czasu.
- Błąd API lub brak Wi-Fi: zachować ostatnią poprawną prognozę. Stan połączenia i aktualność danych są niezależne. Pojedynczy błąd nie oznacza danych jako nieaktualnych; wskaźnik „Nieaktualne” pojawia się po 60 min od ostatniego poprawnego pobrania. Nie zastępować danych ekranem błędu.
- Wykresy korzystają z rzeczywistych znaczników czasu; nie przesuwać starych danych tak, jakby były nową prognozą.
- Po odzyskaniu połączenia aktualizować dane automatycznie zgodnie z istniejącą logiką. Nie wykonywać nowego zapytania przy każdym przełączeniu ekranu.
- Domyślna aktualizacja pogody: zgodnie z obecnym firmware (15 min); zegar odświeżać przy zmianie minuty.

## 7. Implementacja i wydajność

- Wydzielić prostą obsługę przycisku i interfejsu GUI; zachować przejrzysty `main.cpp` oraz obecne moduły komunikacyjne. Nazwy i liczba plików powinny pasować do istniejącego projektu.
- Oddzielić rysowanie od pobierania danych. GUI korzysta z ostatnich poprawnych danych przechowywanych przez moduł pogody.
- Nie czyścić i nie rysować całego ekranu w każdej iteracji `loop()`. Pełne przerysowanie przy zmianie widoku, aktualizacja zmienionych obszarów przy zmianie danych lub minuty. Zachować brak migotania.
- Pełny bufor RGB565 ma 284 × 76 × 2 = 43 168 B (~42,16 KiB). Na RP2040 RAM jest współdzielony z obsługą Wi-Fi/TLS i JSON. Preferować bezpośrednie rysowanie i małe bufory lokalne; pełny framebuffer tylko po uzasadnieniu zużycia pamięci. Nie stosować podwójnego pełnego buforowania bez potrzeby.
- Zachować responsywność sterowania. Istniejące synchroniczne operacje sieciowe mogą chwilowo blokować pętlę; nie deklarować pełnej nieblokującej obsługi bez weryfikacji. Nie dodawać wielowątkowości bez zgody.
- Nie zmieniać pinów LCD, jego polaryzacji podświetlenia ani biblioteki. Jedynym nowym pinem jest GP4.
- Nie dodawać KP, zorzy polarnej ani pozostałych funkcji AstroPanelu. Są poza obecnym zakresem.

### Podział kodu i dodawanie ekranów

Konfiguracja sprzętu, GUI, diagnostyki i pogody oraz certyfikat HTTPS znajdują się w `include/configs/`. Dane Wi-Fi, nazwę miejscowości i współrzędne wpisz do lokalnego `include/secrets.h` według wzoru `include/secrets.example.h`.

- `src/gui.cpp` zarządza aktywnym widokiem, gestami, popupami i czasem bezczynności. Kolejność wpisów w `SCREENS` wyznacza kolejność nawigacji. W EEPROM pozostaje bajt `ScreenId` z `include/gui.h` (Pogoda = 0, kolejne widoki od 1 do 7 w kolejności z sekcji 4). Przy odczycie i zapisie akceptowane są wyłącznie zarejestrowane identyfikatory. Błędny odczyt oznacza start od Pogody.
- `src/gui_common.cpp` udostępnia paletę, rysowanie glifów, tekstu, ikon WMO i separatorów przez `include/gui_common.h`. Bufor jednego glifu jest wspólny dla widoków i popupów.
- Każdy ekran ma plik w `src/screens/`. `renderHome()` wywołuje dotychczasowe `home::invalidate()`, `home::draw()` i `home::update()`. Pozostałe widoki mają wspólne deklaracje w `include/screens/forecast.h`. Przy wejściu i po zamknięciu popupu otrzymują `full = true`. Zmiana godziny, rewizji lub stanu aktualności danych odświeża zawartość aktywnego widoku bez czyszczenia całego LCD.
- `forecast.cpp` wybiera okno czasu i rysuje wspólną oś. `chart.cpp` renderuje po jednej kolumnie RGB565. Krzywe używają interpolacji Hermite’a z ograniczeniem nachyleń i wygładzaniem krawędzi.
- Nowy ekran wymaga trwałego ID, nazwy dla `--screen` i funkcji rysującej w `SCREENS`. Nazwy `icons` i `all` są zarezerwowane przez symulator.
- `weatherManager::getHourly(index)` i `getDaily(index)` zwracają wskaźnik tylko do odczytu na ostatnią poprawną prognozę lub `nullptr` przy braku danych bądź poza zakresem. Indeksy zaczynają się od zera, liczby rekordów określają `HOURLY_COUNT` i `DAILY_COUNT`. Po zmianie `revision()` odczytaj wartości ponownie.

## 8. Plan wdrożenia

Dokument definiuje docelowe GUI, ale nie jest poleceniem implementacji wszystkich funkcji jednocześnie. Każdy etap wymaga osobnego polecenia użytkownika.

| Etap | Zakres | Kryterium odbioru |
|---|---|---|
| GUI-1 | Pogoda, wspólna paleta, podstawowe ikony i obsługa GP4, nawigacja | Ekran Pogoda czytelny na LCD, gesty rozpoznawane bez konfliktów, działają Wi-Fi/NTP/API |
| GUI-2 | Hourly, Temperature, Precipitation, Daily | Poprawne wartości i osie czasu, pełne dopasowanie do LCD |
| GUI-3 | Zachmurzenie, Wiatr, Szczegóły; rozszerzenie API | Rzeczywiste dane nowych pól, czytelne wykresy, poprawna obsługa braku danych |
| GUI-4 | Dopieszczenie jasności, tryb nocny, opcjonalne animacje, stany offline | Spokojny wygląd, brak migotania, przewidywalne sterowanie |
| GUI-5 | Test długotrwały i końcowy odbiór sprzętowy | Stabilność aktualizacji, reconnect, brak zawieszeń i regresji |

W GUI-1 nawigować wyłącznie między faktycznie zaimplementowanymi ekranami. Nie dodawać pustych stron w finalnym firmware. Jeżeli potrzebny jest tymczasowy drugi widok do ręcznego testu nawigacji, ustalić to w poleceniu dla danego etapu. Istniejący cykl testowy LCD nie powinien automatycznie uruchamiać się w docelowym GUI; zachować go jako osobny tryb tylko jeżeli użytkownik tego potrzebuje.

## 9. Zasady weryfikacji i współpracy z Codexem

- Jedna kompilacja kontrolna na etap, powtórzenie tylko po poprawieniu błędów.
- Bez wgrywania firmware, uruchamiania portu szeregowego i rozbudowanych testów automatycznych bez zgody użytkownika.
- Użytkownik wykonuje testy fizyczne: wygląd, czytelność, rzeczywiste działanie GP4, PWM i gestów.
- Przed zakończeniem danego etapu podać krótko zmienione pliki, wynik kompilacji, nieweryfikowane elementy i decyzje wymagające akceptacji. Nie deklarować wyniku testu sprzętowego bez potwierdzenia użytkownika.
- Ograniczyć zużycie tokenów i nie refaktoryzować niezwiązanej części projektu.

## 10. Zasoby graficzne etapu dopracowania

- Ekran Pogoda używa statycznych ikon Meteocons SVG Static 0.1.0, wariant `flat` (MIT, Bas Milius). Źródłowe SVG i licencja znajdują się w `assets/meteocons-flat/`. Kolory zostały dostosowane do palety WeatherBar.
- Ekran Pogoda ma jeden separator przy x=207. Zegar zajmuje lewą sekcję, ikona pole 48 × 48 px od (80, 14), a temperatura i odczuwalna są centrowane wokół x=167. Duże bitmapy RGB565 powstają z SVG po usunięciu pustych marginesów i wygładzeniu krawędzi na tle ekranu. Prognoza godzinowa i dzienna korzystają z osobnych konturowych ikon 24 × 24 px generowanych z prostych kształtów SVG.
- `drawWeatherIcon()` przyjmuje kod WMO, wariant dnia/nocy i rozmiar. Dla bieżącej pogody wariant wynika z czasu lokalnego oraz wschodu i zachodu słońca. Przy przyszłej prognozie godzinowej należy przekazać wariant obliczony dla czasu prognozowanej godziny, nie dla chwili bieżącej.
- Mapowanie obejmuje wszystkie 29 kodów z aktualnej tabeli Open-Meteo: 0–3, 45, 48, 51, 53, 55–57, 61, 63, 65–67, 71, 73, 75, 77, 80–82, 85–86, 95–97, 99. Nieznany kod ma oddzielną ikonę. Bliskie warunki mogą współdzielić obraz, np. 57 i 66 oraz 80 i 81.
- `DEBUG_ICONS=1` pokazuje kolejno 35 unikalnych wariantów ikon, każdy równocześnie w obu rozmiarach, z polską nazwą i kodami WMO. Zachowane są automatyczne przełączanie co 3 s, krótki dotyk do przejścia dalej oraz przytrzymanie do pauzy. W tym trybie nie ma zapytań pogodowych.
- Ekran Pogoda używa Roboto o dobranych szerokościach i grubościach. Zegar i temperatura mają cyfry wysokości 19 px (krój 27 px), a małe napisy korzystają z kroju 13 px. Godziny wschodu i zachodu oraz wyjątkowo długie wartości odczuwalne mają węższy krój 12 px. Źródło i licencja SIL OFL 1.1 znajdują się w `assets/fonts/`. Podpisy prognozy używają kroju 11 px, a większe wartości wiatru i szczegółów 19 px.
- Generator zapisuje w `include/home_graphics.h` maski liter, cyfr, małych symboli i narożników komunikatów. Każdy piksel ma 16 poziomów krycia. Firmware miesza kolory z tłem RGB565 w buforze 768 B używanym ponownie dla każdego znaku. Przy zmianie minuty zegar nadal odświeża tylko zmienione komórki.
- `DEBUG_HOME=1` w `include/configs/debug_config.h` pokazuje stałą próbkę bez połączenia z siecią. Domyślnie obie flagi diagnostyczne są wyłączone. Należy włączyć najwyżej jedną z nich. [Podgląd z kodu C++](../tools/gui-preview/README.md) działa lokalnie bez Pico.
- `tools/generate_weather_graphics.py` odtwarza zasoby z lokalnych źródeł; do wykonania wymaga pakietów Pythona Pillow 13+ i resvg-py. `--preview` tworzy [podgląd reprezentatywnych ikon](weather-icons-preview.png) w docelowych rozmiarach.
