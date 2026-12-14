# Konstytucja projektu WeatherBar

## Zasady projektowe

### I. Czytelność i prostota

Kod ma być zrozumiały dla początkującego programisty C++. Priorytetem jest łatwość
diagnozowania i modyfikacji. Jeśli wystarczą funkcje i struktury, nie wprowadzamy klas.
Unikamy zbędnych abstrakcji, rozbudowanych wzorców, szablonów i złożonych konstrukcji.

### II. Język i styl

Dokumentację projektu piszemy po polsku, a kod, komentarze i komunikaty commitów
po angielsku. Komentarze wyjaśniają przeznaczenie kodu lub nieoczywiste decyzje.
Teksty interfejsu użytkownika pozostają po polsku.

- W C++ stosujemy styl Allman, cztery spacje na poziom wcięcia i jedną instrukcję
  w wierszu. Bloki warunkowe i pętle zawsze mają klamry.
- Funkcje i zmienne mają pełne, opisowe nazwy w `camelCase`, a stałe konfiguracyjne
  w `UPPER_CASE`. Nazwy katalogów zapisujemy małymi literami.
- Unikamy operatora warunkowego `?:`, głębokiego zagnieżdżania warunków
  i liczb o nieoczywistym znaczeniu.

### III. Podział odpowiedzialności

Każdy moduł odpowiada za jedną funkcję urządzenia. Plik `main.cpp` służy głównie
do inicjalizacji i koordynacji modułów. Parametry sprzętowe i ustawienia przechowujemy
w osobnych plikach konfiguracyjnych. Prostej funkcji nie rozbijamy bez potrzeby
na wiele plików. Preferujemy standardowe rozwiązania Arduino i PlatformIO
i ograniczamy liczbę zależności.

### IV. Niezawodność firmware

- W normalnej pracy urządzenia nie stosujemy blokujących wywołań `delay()`.
  Odstępy czasu mierzymy za pomocą `millis()`, uwzględniając przepełnienie licznika.
- Każda operacja sieciowa ma limit czasu. Utrata Wi-Fi nie może zatrzymać
  pozostałych funkcji urządzenia.
- Obsługujemy błędy i niepoprawne dane. Logi diagnostyczne mają pozwalać
  na rozpoznanie przyczyny problemu.
- Przy każdej zmianie uwzględniamy dostępną pamięć RAM i Flash mikrokontrolera.

### V. Bezpieczeństwo i prywatność

Dane dostępowe i prywatne ustawienia lokalizacji przechowujemy w lokalnym
`include/secrets.h`. Do repozytorium i logów nie trafiają sekrety.
W przykładach i publicznych podglądach używamy danych przykładowych.
Połączenia HTTPS wymagają weryfikacji certyfikatów.

## Zakres zmian i weryfikacja

Realizujemy wyłącznie uzgodniony zakres i zachowujemy zgodność z działającymi
funkcjami. Refaktoryzacja działającego kodu wymaga zgody właściciela projektu.
Zmiany konfiguracji sprzętu, przypisania pinów i bibliotek oraz wprowadzenie
wielowątkowości lub innych mechanizmów współbieżności wymagają uzasadnienia
i uprzedniej akceptacji właściciela.

Przegląd każdej zmiany obejmuje zakres, zgodność z konstytucją, ryzyko regresji,
bezpieczeństwo i niezawodność. Wyniki kompilacji, symulacji i testów na urządzeniu
oceniamy osobno. Dokumentację ograniczamy do informacji potrzebnych do pracy z projektem.

## Historia zmian

Stosujemy [Conventional Commits 1.0.0](https://www.conventionalcommits.org/en/v1.0.0/).
Tytuł ma postać `typ(zakres): opis`. Zakres jest opcjonalny. Krótki, konkretny opis
zaczynamy od angielskiego czasownika w trybie rozkazującym, np.
`fix(wifi): improve reconnection handling`.

| Typ | Zastosowanie |
|---|---|
| `feat` | Nowa funkcja |
| `fix` | Poprawka błędu |
| `refactor` | Reorganizacja kodu bez zmiany zachowania |
| `docs` | Dokumentacja |
| `style` | Formatowanie kodu bez zmiany logiki |
| `test` | Testy |
| `build` | Konfiguracja kompilacji i zależności |
| `ci` | Automatyzacja kompilacji i testów |
| `perf` | Optymalizacja wydajności |
| `chore` | Prace porządkowe |

## Zmiany konstytucji

Konstytucja ma pierwszeństwo przed pozostałymi lokalnymi wytycznymi.
Jej zmiany i odstępstwa wymagają opisu, uzasadnienia i uprzedniej akceptacji
właściciela projektu. Przy zmianie niezgodnej z dotychczasową praktyką
określamy również sposób dostosowania projektu.

Stosujemy SemVer. Zmiana niezgodna z dotychczasowymi zasadami lub usunięcie zasady
zwiększa wersję główną. Dodanie lub istotne rozszerzenie zgodnej zasady zwiększa
wersję poboczną. Doprecyzowanie bez zmiany znaczenia zwiększa numer poprawki.
Daty zapisujemy w formacie ISO 8601 (`YYYY-MM-DD`).

**Wersja**: 2.0.0 | **Przyjęto**: 2026-12-12 | **Ostatnia zmiana**: 2026-12-14
