#include "Map.h"
#include <tuple>



Map::Map(std::string difficulty) {
    std::filesystem::path mapsFolder = std::filesystem::current_path() / "Maps";
    std::filesystem::path filePath = mapsFolder;

    if (!std::filesystem::exists(mapsFolder) || !std::filesystem::is_directory(mapsFolder)) {
        std::cerr << "Blad: Folder 'Maps' nie istnieje w katalogu projektu!\n";
        exit(1);
    }

    if (difficulty == "hard") {
        filePath = filePath / "hard_map.txt";
    }
    else {
        filePath = filePath / "easy_map.txt";
    }

    if (!std::filesystem::exists(filePath) || !std::filesystem::is_regular_file(filePath)) {
        std::cerr << "Blad: Plik mapy nie istnieje w folderze 'Maps'!\n";
        exit(1);
    }

    std::ifstream file(filePath);
    if (!file)
    {
        std::cerr << "Blad: nie otwarto poprawnie pliku\n";
        exit(1);
    }

    std::string line;
    size_t x = 0;
    size_t y = 0;
    while (std::getline(file, line))
    {
        for (char c : line) {
            switch (c)
            {
            case PACMANTILE:
                this->pacmanPos = std::make_tuple(x, y);
                break;
            case GREENGHOSTTILE:
                this->greenGhostPos = std::make_tuple(x, y);
                break;
            case ORANGEGHOSTTILE:
                this->orangeGhostPos = std::make_tuple(x, y);
                break;
            case PURPLEGHOSTTILE:
                this->purpleGhostPos = std::make_tuple(x, y);
                break;
            case REDGHOSTTILE:
                this->redGhostPos = std::make_tuple(x, y);
                break;
            case GHOSTHOUSEEXITTILE:
                this->exitPos = std::make_tuple(x, y);
                break;
            default:
                break;
            }
            layout[x][y] = c;
            x += 1;
        }
        x = 0;
        y += 1;
    }

    file.close();
}

char Map::GetTile(size_t x, size_t y) const {
	if (x >= 0 && x < MAPSIZE && y >= 0 && y < MAPSIZE) return this->layout[x][y];
	return '-';
}

void Map::SetTile(size_t x, size_t y, char tile) {
    if (x >= 0 && x < MAPSIZE && y >= 0 && y < MAPSIZE) this->layout[x][y] = tile;
}



std::tuple <size_t, size_t> Map::GetPacManPos() const { return this->pacmanPos; }

std::tuple <size_t, size_t> Map::GetGreenGhostPos() const { return this->greenGhostPos; }

std::tuple <size_t, size_t> Map::GetOrangeGhostPos() const { return this->orangeGhostPos; }

std::tuple <size_t, size_t> Map::GetPurpleGhostPos() const { return this->purpleGhostPos; }

std::tuple <size_t, size_t> Map::GetRedGhostPos() const { return this->redGhostPos; }

std::tuple <size_t, size_t> Map::GetExitPos() const { return this->exitPos; }


bool Map::HasDots() const {
    for (size_t y = 0; y < MAPSIZE; ++y) {
        for (size_t x = 0; x < MAPSIZE; ++x) {
            if (layout[x][y] == '.') return true;
        }
    }
    return false;
}