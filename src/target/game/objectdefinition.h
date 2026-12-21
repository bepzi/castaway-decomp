#ifndef TARGET_GAME_OBJECTDEFINITION_H
#define TARGET_GAME_OBJECTDEFINITION_H

struct ObjectDefinition
{
    unsigned int characterID;
    unsigned int modelID;
    unsigned int animationID;
    ObjectDefinition* next;
};

#endif
