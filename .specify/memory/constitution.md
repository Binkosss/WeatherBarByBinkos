<!--
Sync Impact Report
- Wersja: szablon bez wersji → 1.0.0 (pierwsze przyjęcie konstytucji).
- Zmienione zasady: pięć pól szablonu → osiem zasad WeatherBar (I–VIII).
- Dodane sekcje: Zasady stosowania; Kontrola zgodności.
- Usunięte sekcje: brak.
- Dalsze TODO: brak.
Ten raport jest materiałem do przeglądu; należy go usunąć przed zatwierdzeniem pliku.
-->
# WeatherBar Constitution

## Core Principles

### I. Prostota i czytelność

- Kod MUSI być zrozumiały dla początkującego programisty C++.
- Czytelność i łatwość modyfikacji MAJĄ pierwszeństwo przed elegancją techniczną.
- Należy stosować KISS i unikać nadmiernej abstrakcji, rozbudowanych wzorców
  projektowych, szablonów oraz skomplikowanych konstrukcji językowych.
- Nie należy stosować klas, gdy wystarczają zwykłe funkcje i struktury.

Uzasadnienie: prosty kod łatwiej diagnozować i rozwijać w projekcie firmware.

### II. Styl kodowania

- Kod C++ MUSI używać stylu Allman: klamry otwierające w osobnych liniach,
  wcięcia po 4 spacje, każda instrukcja w osobnej linii.
- Instrukcje warunkowe i pętle MUSZĄ zawsze mieć klamry.
- Nazwy zmiennych i funkcji MUSZĄ być pełne, opisowe, angielskie i zapisane
  w camelCase. Stałe konfiguracyjne MUSZĄ używać UPPER_CASE.
- Należy unikać operatorów trójargumentowych, wielokrotnie zagnieżdżonych
  warunków oraz magicznych liczb.
- Komentarze MUSZĄ być po polsku i wyjaśniać przeznaczenie kodu lub
  nieoczywistą logikę.

Uzasadnienie: jednolity styl ułatwia czytanie i bezpieczne zmiany.

### III. Architektura

- Każdy moduł MUSI odpowiadać za jedną funkcjonalność; `main.cpp` służy przede
  wszystkim do inicjalizacji i koordynacji modułów.
- Parametry sprzętowe i konfiguracyjne MUSZĄ znajdować się w wydzielonych plikach.
- Nie należy dzielić prostej funkcjonalności na niepotrzebnie wiele plików.
- Należy preferować standardowe rozwiązania Arduino i PlatformIO oraz
  ograniczać liczbę bibliotek zewnętrznych.

Uzasadnienie: wyraźne odpowiedzialności pomagają utrzymać mały firmware.

### IV. Firmware i niezawodność

- W normalnej pracy urządzenia nie należy używać blokujących `delay()`.
- Harmonogramowanie MUSI używać `millis()` w sposób poprawny przy przepełnieniu licznika.
- Operacje sieciowe MUSZĄ mieć timeout; utrata Wi-Fi nie może zatrzymywać
  pozostałych funkcjonalności.
- Kod MUSI obsługiwać błędy i niepoprawne dane oraz zapewniać czytelne logi
  diagnostyczne.
- Zmiany MUSZĄ uwzględniać ograniczenia RAM i Flash mikrokontrolera.
- Wielowątkowości ani dodatkowych mechanizmów współbieżności nie wolno
  wprowadzać bez uzasadnienia i zgody użytkownika.

Uzasadnienie: urządzenie ma działać przewidywalnie mimo awarii sieci i ograniczeń sprzętu.

### V. Bezpieczeństwo

- Dane dostępowe MUSZĄ być przechowywane w `secrets.h`.
- Sekretów nie wolno umieszczać w repozytorium ani logach.
- Połączenia HTTPS MUSZĄ weryfikować certyfikaty.

Uzasadnienie: chroni to dane dostępowe i integralność połączeń sieciowych.

### VI. Zakres zmian

- Wolno implementować wyłącznie funkcjonalności zlecone przez użytkownika;
  nie wolno dodawać funkcjonalności z własnej inicjatywy.
- Nie wolno refaktoryzować działającego kodu bez zgody użytkownika.
- Zmiana konfiguracji sprzętowej, pinów lub bibliotek wymaga uzasadnienia
  i akceptacji użytkownika.
- Należy zachować kompatybilność z wcześniej uruchomionymi funkcjonalnościami.

Uzasadnienie: mały zakres ogranicza ryzyko regresji na fizycznym urządzeniu.

### VII. Testowanie i oszczędność zasobów AI

- Domyślnie należy wykonać jedną kompilację kontrolną; wolno ją ponowić
  po usunięciu błędów. Wyraźne polecenie użytkownika może wyłączyć kompilację.
- Nie wolno wgrywać firmware ani uruchamiać monitora portu szeregowego
  bez wyraźnego polecenia.
- Rozbudowane testy automatyczne wymagają zgody użytkownika.
- Testy fizyczne wykonuje użytkownik; nie wolno deklarować poprawnego działania
  sprzętu bez jego potwierdzenia.
- Analiza, operacje narzędziowe i zużycie tokenów MUSZĄ być ograniczone
  do zakresu niezbędnego do wykonania zadania.

Uzasadnienie: weryfikacja ma być proporcjonalna do zmiany i nie zastępować testu sprzętu.

### VIII. Dokumentacja zmian

- Po każdym zadaniu należy przedstawić krótkie podsumowanie, listę
  zmodyfikowanych plików, wynik kompilacji oraz problemy, ograniczenia
  i decyzje wymagające akceptacji.
- Gdy kompilacja nie była wykonywana, należy wyraźnie podać ten fakt.
- Nie należy tworzyć rozbudowanej dokumentacji bez polecenia użytkownika.

Uzasadnienie: użytkownik musi wiedzieć, co faktycznie zmieniono i sprawdzono.

## Zasady stosowania

Przed każdą modyfikacją kodu wykonawca MUSI zapoznać się z aktualną konstytucją.
Jeśli polecenie użytkownika wyłącza czynność domyślną, taką jak kompilacja,
stosuje się polecenie użytkownika. Odstępstwa od pozostałych zasad wymagają
uzasadnienia i akceptacji użytkownika przed zmianą.

## Kontrola zgodności

Przed zakończeniem zadania należy sprawdzić, czy zmiana obejmuje wyłącznie
zlecony zakres, zachowuje zgodność z działającymi funkcjami i spełnia
odpowiednie zasady bezpieczeństwa oraz niezawodności. Wynik weryfikacji
i niewykonane czynności należy wskazać w podsumowaniu.

## Governance

Konstytucja ma pierwszeństwo przed pozostałymi lokalnymi wytycznymi projektu.
Każda zmiana konstytucji wymaga opisu, uzasadnienia i akceptacji użytkownika;
przy zmianie niezgodnej z dotychczasową praktyką należy wskazać sposób
dostosowania projektu. Przegląd każdej zmiany kodu MUSI uwzględniać zgodność
z konstytucją, a odstępstwa wymagają jawnej akceptacji.

Wersję zmienia się zgodnie z SemVer: MAJOR dla niezgodnych zmian lub usunięcia
zasad, MINOR dla nowych zasad lub istotnego rozszerzenia wymagań, PATCH dla
doprecyzowań bez zmiany znaczenia. Daty ratyfikacji i ostatniej zmiany
zapisuje się w formacie ISO 8601 (`YYYY-MM-DD`).

**Version**: 1.0.0 | **Ratified**: 2026-12-12 | **Last Amended**: 2026-12-12
