# Gra typu Pac-Man

Klasyczna gra zręcznościowa wzorowana na legendarnym Pac-Manie, napisana w języku C++ z wykorzystaniem biblioteki graficznej **raylib**. Gra oferuje różne poziomy trudności, system punktacji oraz unikalne zachowania przeciwników (Duchów).

## 🌟 Główne cechy
* **Dwa poziomy trudności:** Tryb łatwy (Easy) oraz trudny (Hard) z limitem czasowym (300 sekund) i agresywniejszymi duchami.
* **4 Unikalne Duchy:** Czerwony, Pomarańczowy, Fioletowy i Zielony. Każdy posiada własny czas odnowienia zmiany kierunku i parametry ruchu.
* **Super kropki (Power Pellets):** Zjedzenie ich pozwala Pac-Manowi na krótkoterminowe pożeranie duchów.
* **Tabela wyników (Leaderboard):** System zapisywania najlepszych wyników wraz z pseudonimem gracza (zapisywane do pliku `Scores/scores.txt`).
* **Zarządzanie stanem gry:** W pełni funkcjonalne menu główne, ekran pauzy oraz ekrany wygranej i przegranej.

## 🛠️ Wymagania i technologie
* **Język:** C++ (Standard C++20)
* **Biblioteka graficzna:** [raylib](https://www.raylib.com/)
* **Środowisko:** MS Visual Studio (projekt zawiera gotowe pliki `.sln` oraz `.vcxproj`)

## 🎮 Sterowanie

**Menu:**
* `Strzałki`: Nawigacja po opcjach
* `ENTER`: Zatwierdzenie wyboru
* `BACKSPACE`: Powrót / Cofnij
* `ESC`: Wyjście z gry

**Rozgrywka:**
* `Strzałka w górę` / `w dół` / `w lewo` / `w prawo`: Poruszanie się Pac-Manem
* `BACKSPACE`: Aktywacja aktywnej pauzy

**Pauza:**
* `C`: Wznów grę (Continue)
* `M`: Powrót do menu głównego

**Zapisywanie wyniku (Ekran Wygranej):**
* Klawiatura numeryczna/alfabetyczna: Wpisywanie pseudonimu (maks. 10 znaków)
* `ENTER`: Zapisanie wyniku
* `ESC` / `N`: Wyjście bez zapisywania

## 📁 Struktura plików
Aby gra uruchomiła się poprawnie, plik wykonywalny musi mieć dostęp do następujących folderów w swoim głównym katalogu:
* `Maps/` - zawiera pliki z układem plansz (`easy_map.txt`, `hard_map.txt`).
* `Sprites/` - zawiera animacje i grafiki duszka Pac-Mana oraz duchów.
* `Textures/` - zawiera logo gry (`Logo.png`).
* `Scores/` - folder, w którym gra generuje plik `scores.txt` z zapisanymi wynikami.

## 🚀 Jak uruchomić?
1. Upewnij się, że masz zainstalowane środowisko **Visual Studio** oraz pobraną/podlinkowaną bibliotekę **raylib**.
2. Otwórz plik `PacMan.sln` w Visual Studio.
3. Skompiluj projekt (zalecane w trybie *Release* / *x64*).
4. Pamiętaj, aby plik `.exe` znajdował się na tym samym poziomie, co foldery `Maps`, `Sprites` i `Textures`, aby silnik gry mógł poprawnie załadować zasoby.

## 📝 Mechanika gry
* Zbieraj mniejsze kropki (`.`), aby zdobywać po 100 punktów.
* Zjedzenie większej super-kropki (`p`) daje Pac-Manowi moc zjadania duchów na 10 sekund (każdy zjedzony duch to 1000 punktów).
* Ukończenie planszy polega na wyczyszczeniu jej ze wszystkich kropek. W trybie trudnym należy zdążyć przed upływem 5 minut.
