#pragma once

#include "Other.h"
#include <fstream>
#include <filesystem>
#include <iostream>
#include <string>
#include <sstream>
#include <tuple>



class Map {
private:
	char layout[MAPSIZE][MAPSIZE]{};	// map[X][Y]
	std::tuple <size_t, size_t> pacmanPos, greenGhostPos, orangeGhostPos, purpleGhostPos, redGhostPos;
	std::tuple <size_t, size_t> exitPos;
public:
	Map(std::string difficulty);

	char GetTile(size_t x, size_t y) const;

	void SetTile(size_t x, size_t y, char tile);

	std::tuple <size_t, size_t> GetPacManPos() const;

	std::tuple <size_t, size_t> GetGreenGhostPos() const;

	std::tuple <size_t, size_t> GetOrangeGhostPos() const;

	std::tuple <size_t, size_t> GetPurpleGhostPos() const;
	
	std::tuple <size_t, size_t> GetRedGhostPos() const;

	std::tuple <size_t, size_t> GetExitPos() const;

	bool HasDots() const;
};