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
- **Forma sezonu i forma dnia** — każdy zawodnik losuje formę na cały sezon i na każdy konkurs,
  więc ten sam skoczek może mieć świetny albo słaby sezon.
- **Animacja skoku w terminalu** — kolorowa grafika z półbloków Unicode: rozbieg, lot, lądowanie
  albo upadek, wiatr i wygląd skoczni zależny od kraju (`--verbose`, `--showcase`).

## Model skoku

Dla każdego skoku liczone jest:

1. **Wiatr** — kierunek losowy 50/50, siła 0–3 m/s. Pod narty: `+4 m × siła × windSkill`,
   w plecy: `−2.5 m × siła`.
2. **Odległość** — `K × strength + forma sezonu + forma dnia + szum N(0, 6 m) + wiatr + bonus za BMI`
   (lżejszy zawodnik do +4 m), doping +2 m; wynik zaokrąglany do 0,5 m.
3. **Punkty za odległość** (FIS) — 60 pkt za punkt K (120 na mamucie, K ≥ 170) ± wartość metra
   za każdy metr: 2.0 (K < 100), 1.8 (K 100–169), 1.2 (K ≥ 170).
4. **Rekompensata za wiatr** — znosi efekt wiatru dla przeciętnego zawodnika (pod narty odejmuje
   punkty, w plecy dodaje), więc zysk zostaje tylko zawodnikom z wysokim `windSkill`.
5. **Upadek** — 1% szans, rośnie o 0,5 pkt proc. za każdy metr za HS. Po upadku noty 8–11.
6. **Noty sędziów** — 5 not 14–20 zależnych od `styleSkill`, najwyższa i najniższa odrzucane.
7. **Dyskwalifikacje** — za kombinezon `3% × suitRiskLevel` na skok (0 pkt w konkursie);
   kontrola dopingowa 12% na konkurs dla `usesDoping = 1` (zero punktów i ban do końca sezonu).

Konkurs: każdy zawodnik oddaje 2 skoki, o miejscu decyduje suma punktów, punkty Pucharu Świata
według tabeli FIS (100, 80, 60, 50, 45, … , 1 za miejsca 1–30). Sezon to wszystkie konkursy
z `hills.csv` po kolei; Monte Carlo powtarza sezon N razy i zlicza miejsca w klasyfikacji generalnej
i w TCS.

## Wymagania

- kompilator z obsługą C++20 (GCC 10+, Clang 12+, MSVC 2019+)
- CMake 3.16+

## Budowanie

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

Plik wykonywalny: `build/ski_sim`.

Na Windowsie z Visual Studio budujemy `cmake --build build --config Release`, a program uruchamiamy
jako `build\Release\ski_sim.exe` (z tymi samymi parametrami).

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
| `--verbose`   | przykładowy sezon: animacja najlepszego skoku zwycięzcy, zwycięzcy konkursów, klasyfikacje | wyłączone |
| `--showcase`  | tylko pokaz: animuje najlepszy i najgorszy skok na każdej skoczni jednego sezonu (ok. 4 min), bez Monte Carlo | wyłączone |

Przykłady:

```bash
./build/ski_sim --seasons 1000000 --seed 42 --output results.csv
./build/ski_sim --seasons 10000 --verbose
./build/ski_sim --showcase --seed 7
```

Ten sam `--seed` daje zawsze te same wyniki. 1 000 000 sezonów liczy się ok. 1,5–2 min
(build Release).

Animacja wymaga terminala z kolorami 24-bit i UTF-8 (Terminal/iTerm na macOS, Windows Terminal,
większość terminali na Linuksie) i okna szerokiego na ok. 110 znaków.

## Przykładowy wynik

`./build/ski_sim --seasons 1000000 --seed 42` (fragment):

```
Results after 1000000 simulated seasons

#   Jumper                      Nat      Globe %  Podium %   Top10 %     TCS %
------------------------------------------------------------------------------
1   Domen Prevc                 SLO        42.00     77.97     99.39     37.13
2   Daniel Tschofenig           AUT        20.43     58.09     97.60     19.86
3   Stefan Kraft                AUT        10.48     39.92     94.00     10.97
4   Ryoyu Kobayashi             JPN         7.69     32.75     91.54      8.54
5   Roman Sergeevich Testowy    XXX         6.33     11.82     14.60      5.57
6   Jan Hoerl                   AUT         5.19     25.18     87.80      6.12
...
```

Zmyślony zawodnik `Testowy` stosuje doping: skacze dalej, ale zwykle zostaje złapany w trakcie sezonu.

Wyniki dla wszystkich zawodników trafiają do pliku CSV (`--output`):
`firstName;lastName;country;crystalGlobePercent;podiumPercent;topTenPercent;fourHillsPercent`.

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

## Struktura projektu

| Plik                         | Zawartość                                                        |
|------------------------------|------------------------------------------------------------------|
| `src/Types.hpp`              | struktury: `Hill`, `SkiJumper`, `Wind`, `JumpResult`, `CompetitionEntry` |
| `src/DataLoader.*`           | wczytywanie i walidacja plików CSV                               |
| `src/CommandLineOptions.*`   | parametry wiersza poleceń                                        |
| `src/FisPoints.*`            | punktacja FIS za miejsca                                         |
| `src/JumpSimulation.*`       | pojedynczy skok: wiatr, odległość, noty, upadek, DSQ, doping     |
| `src/Competition.*`          | konkurs: 2 serie, sortowanie, miejsca                            |
| `src/Season.*`               | sezon: punkty PŚ, bany dopingowe, TCS, klasyfikacje              |
| `src/MonteCarlo.*`, `src/Statistics.hpp` | wielokrotna symulacja sezonu i liczniki              |
| `src/ResultsPrinter.*`, `src/ResultsWriter.*` | tabela w konsoli i zapis CSV                    |
| `src/JumpAnimation.*`        | animacja skoku w terminalu                                       |
| `src/main.cpp`               | złożenie programu, `--verbose`, `--showcase`                     |

## Konwencja kodu

- typy (`struct`, `class`, `enum`): `PascalCase`, np. `SkiJumper`, `JumpResult`
- funkcje i zmienne: `camelCase`, np. `simulateCompetition()`, `constructionPoint`
- stałe: `camelCase` z `constexpr`, np. `constexpr int maxScoringPlace = 30;`
- opisowe nazwy, bez skrótów typu `x`, `tmp`, `res`

## Autorzy

- Jakub Wilk ([kub147](https://github.com/kub147)) — model danych, wczytywanie plików, parametry, wyniki
- Miłosz Smyrak ([SMYRDACK](https://github.com/SMYRDACK)) — symulacja skoku, animacja w terminalu
- Agnieszka Węgrzyn ([WegrzynA](https://github.com/WegrzynA)) — konkurs, sezon, Monte Carlo
