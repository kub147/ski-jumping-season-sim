# Symulacja sezonu Pucharu Świata w skokach narciarskich

Projekt zaliczeniowy — C++ IGP 2026.

Program symuluje cały sezon Pucharu Świata w skokach narciarskich (stała stawka zawodników,
każdy startuje w każdym konkursie, punktacja FIS za miejsca 1–30), a następnie powtarza
symulację sezonu wiele razy (np. 1 000 000) i liczy dla każdego zawodnika prawdopodobieństwo:

- wygrania Kryształowej Kuli (1. miejsce w klasyfikacji generalnej),
- zajęcia miejsca na podium klasyfikacji generalnej,
- zajęcia miejsca w pierwszej dziesiątce,
- wygrania Turnieju Czterech Skoczni.

## Nasze dodatki (twist)

- **Wiatr** — losowy kierunek (pod narty / w plecy) i siła; zawodnik ma parametr `windSkill`,
  który mówi, jak dobrze wykorzystuje wiatr pod narty.
- **Waga i strój** — lżejszy zawodnik (niskie BMI) skacze dalej, ale ryzykowny strój
  (`suitRiskLevel`) daje szansę na **dyskwalifikację za kombinezon** w danym konkursie.
- **Doping** — zawodnik z `usesDoping = 1` jest silniejszy, ale w każdym konkursie może
  trafić na kontrolę; wykrycie = **dyskwalifikacja i utrata wszystkich punktów w sezonie**.
- **Upadki** — mała szansa na upadek, który drastycznie obniża noty sędziów.
- **Turniej Czterech Skoczni** — osobna klasyfikacja z konkursów oznaczonych w pliku skoczni.

## Wymagania

- kompilator z obsługą C++20 (GCC 10+, Clang 12+, MSVC 2019+)
- CMake 3.16+

## Budowanie

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

Plik wykonywalny: `build/ski_sim`.

## Uruchomienie

```bash
./build/ski_sim --jumpers data/jumpers.csv --hills data/hills.csv --seasons 1000000 --seed 42
```

| Parametr      | Opis                                              | Domyślnie            |
|---------------|---------------------------------------------------|----------------------|
| `--jumpers`   | plik CSV z zawodnikami                            | `data/jumpers.csv`   |
| `--hills`     | plik CSV z konkursami (kolejność = kalendarz)     | `data/hills.csv`     |
| `--seasons`   | liczba symulowanych sezonów                       | `100000`             |
| `--seed`      | ziarno generatora losowego (powtarzalność)        | losowe               |
| `--output`    | plik CSV z wynikami prawdopodobieństw             | `results.csv`        |
| `--verbose`   | wypisuje szczegóły jednego przykładowego sezonu   | wyłączone            |

## Pliki wejściowe

Oba pliki to CSV z separatorem `;` i wierszem nagłówka.

### `data/hills.csv` — kalendarz konkursów

| Kolumna                 | Znaczenie                                        |
|-------------------------|--------------------------------------------------|
| `city`                  | miasto                                           |
| `country`               | kod kraju                                        |
| `hillSize`              | rozmiar skoczni HS [m]                           |
| `constructionPoint`     | punkt konstrukcyjny K [m]                        |
| `isFourHillsTournament` | `1` jeśli konkurs należy do TCS                  |

### `data/jumpers.csv` — stawka zawodników

| Kolumna         | Znaczenie                                                          |
|-----------------|--------------------------------------------------------------------|
| `firstName`, `lastName`, `country` | dane zawodnika                                  |
| `strength`      | mnożnik odległości względem punktu K (np. 0.8 słaby – 1.2 dobry)   |
| `styleSkill`    | 0–1, jak dobry styl (wpływa na noty sędziów)                       |
| `windSkill`     | 0–1, jak dobrze wykorzystuje wiatr pod narty                       |
| `weightKg`, `heightCm` | waga i wzrost (BMI wpływa na odległość)                     |
| `suitRiskLevel` | 0–1, jak bardzo „na granicy” jest kombinezon (ryzyko DSQ)          |
| `usesDoping`    | `1` jeśli zawodnik stosuje doping                                  |

## Konwencja kodu

- typy (`struct`, `class`, `enum`): `PascalCase`, np. `SkiJumper`, `JumpResult`
- funkcje i zmienne: `camelCase`, np. `simulateCompetition()`, `constructionPoint`
- stałe: `camelCase` z `constexpr`, np. `constexpr int maxScoringPlace = 30;`
- opisowe nazwy, bez skrótów typu `x`, `tmp`, `res`

## Autorzy

<!-- uzupełnić: imię nazwisko (login GitHub) -->
