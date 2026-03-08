#pragma once

#include "Character.h"
#include "Map.h"

class PacMan : public Character {
private:
    Direction desiredDirection = Direction::NONED;
    bool canEat = false;
    float powerPelletTimer = 0.0f;
public:
    PacMan(size_t GivenX, size_t GivenY, float GivenSpeed);

    void SetDesiredDirection(Direction newDirection);
    Direction GetDesiredDirection() const;

    void SetCanEat(bool trueorfalse);
    bool GetCanEat() const;

    void SetPowerPelletTimer(float value);
    float GetPowerPelletTimer() const;

    void HandleSpecialBehavior(Map* map, unsigned int& score, GameState& state) override;
};