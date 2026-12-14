# Instrukcje dla agentów AI

Przed każdą modyfikacją kodu przeczytaj aktualną
[konstytucję WeatherBar](.specify/memory/constitution.md) i stosuj jej zasady.
Przy pracy nad GUI sprawdź też [specyfikację interfejsu](docs/ui-specification.md).

## Zakres pracy

- Wykonuj tylko zlecone zmiany. Przed odstępstwem od zasad przedstaw uzasadnienie
  i uzyskaj zgodę użytkownika.
- Ogranicz analizę, użycie narzędzi i zużycie tokenów do potrzeb zadania.
  Nie twórz rozbudowanej dokumentacji bez polecenia.
- Bez wyraźnej zgody nie twórz commitów, nie przepisuj historii i nie wysyłaj zmian
  do zdalnego repozytorium.

## Weryfikacja

- Domyślnie wykonaj jedną kompilację kontrolną poleceniem `pio run -e weatherbar`,
  chyba że użytkownik ją wyłączy. Ponów kompilację po usunięciu błędów.
- Przed uruchomieniem rozbudowanych testów automatycznych uzyskaj zgodę użytkownika.
- Nie wgrywaj firmware ani nie uruchamiaj monitora portu szeregowego bez wyraźnego
  polecenia. Testy fizyczne wykonuje użytkownik. Tylko on potwierdza działanie sprzętu.
- Na zakończenie krótko opisz zmiany, wymień zmodyfikowane pliki i podaj wynik
  kompilacji lub informację o jej pominięciu. Wskaż problemy, ograniczenia,
  niewykonane kontrole i decyzje wymagające akceptacji.
