#include "PacMan.h"
#include "Map.h"
#include "Other.h"

PacMan::PacMan(size_t GivenX, size_t GivenY, float GivenSpeed) : Character(GivenX, GivenY, GivenSpeed) {}

void PacMan::SetDesiredDirection(Direction newDirection) { desiredDirection = newDirection; }
Direction PacMan::GetDesiredDirection() const { return desiredDirection; }

void PacMan::SetCanEat(bool value) { this->canEat = value; }
bool PacMan::GetCanEat() const { return canEat; }

void PacMan::SetPowerPelletTimer(float value) { this->powerPelletTimer = value; }
float PacMan::GetPowerPelletTimer() const { return powerPelletTimer; }

void PacMan::HandleSpecialBehavior(Map* map, unsigned int& score, GameState& state) {
    if (map->GetTile(GetXPosition(), GetYPosition()) == COINTILE) {
        map->SetTile(GetXPosition(), GetYPosition(), EMPTYTILE);
        score += 100;
        if (!map->HasDots()) {
            state = GameState::WIN;
        }
    }
    else if (map->GetTile(GetXPosition(), GetYPosition()) == POWERPELLETTILE) {
        map->SetTile(GetXPosition(), GetYPosition(), EMPTYTILE);
        SetCanEat(true);
        SetPowerPelletTimer(0.0f);
    }
}