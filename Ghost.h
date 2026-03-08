#pragma once

#include "Character.h"
#include "Map.h"


class Ghost : public Character {
private:
    Direction nextWantedDirection = Direction::NONED;
    float directionChangeTimer = 0.0f;
    float directionChangeCooldown = 1.0f;
    bool inSpawn = true;
public:
    Ghost();
    Ghost(size_t GivenX, size_t GivenY, float GivenSpeed);

    void SetNextWantedDirection(Direction where);
    Direction GetNextWantedDirection() const;

    void UpdateDirectionTimer(float deltaTime);
    void ResetDirectionTimer();
    float GetDirectionTimer() const;
    float GetDirectionCooldown() const;
    void SetDirectionCooldown(float cooldown);

    bool IsInSpawn() const;
    void SetInSpawn(bool value);

    void HandleSpecialBehavior(Map* map, unsigned int& score, GameState& state) override;
};