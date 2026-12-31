
#ifndef MCPSP_WORLD_ENTITY_AI_GOALS_SIT_GOAL_H
#define MCPSP_WORLD_ENTITY_AI_GOALS_SIT_GOAL_H

#include "world/entity/ai/goal.h"

class TamableAnimal;

class SitGoal : public Goal {
public:
    SitGoal(TamableAnimal* mob);
    virtual bool canUse();
    virtual void start();
    virtual void stop();
    virtual void tick();
    void wantToSit(bool v) { _wantToSit = v; }
    bool wantsToSit() const { return _wantToSit; }
private:
    TamableAnimal* mob;
    bool _wantToSit;
};

#endif
