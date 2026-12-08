//
//  smm_object.c
//  SMMarble
//

#include "smm_common.h"
#include <string.h>

typedef struct {
    char name[MAX_CHARNAME];
    int type;       // 노드 유형 또는 수강 기록의 성적 번호
    int credit;
    int energy;
} SmmObject;

typedef struct smmPlayer {
    char name[MAX_CHARNAME];
    int position;
    long long energy;
    long long credit;
    int experimentTarget;
} SmmPlayer;

static const char *const gradeNames[] = {
    "A+", "A0", "A-", "B+", "B0", "B-", "C+", "C0", "C-"
};

void *smmObj_create(const char *name, int type, int credit, int energy)
{
    SmmObject *object = malloc(sizeof(*object));

    if (object == NULL)
        return NULL;

    strcpy(object->name, name);
    object->type = type;
    object->credit = credit;
    object->energy = energy;
    return object;
}

const char *smmObj_getName(const void *object)
{
    const SmmObject *data = object;
    return data->name;
}

int smmObj_getType(const void *object)
{
    const SmmObject *data = object;
    return data->type;
}

int smmObj_getCredit(const void *object)
{
    const SmmObject *data = object;
    return data->credit;
}

int smmObj_getEnergy(const void *object)
{
    const SmmObject *data = object;
    return data->energy;
}

int smmObj_randomGrade(void)
{
    return rand() % (sizeof(gradeNames) / sizeof(gradeNames[0]));
}

const char *smmObj_getGradeName(int grade)
{
    return gradeNames[grade];
}

SmmPlayer *smmPlayer_create(const char *name, int energy)
{
    SmmPlayer *player = calloc(1, sizeof(*player));

    if (player != NULL) {
        strcpy(player->name, name);
        player->energy = energy;
    }
    return player;
}

const char *smmPlayer_getName(const SmmPlayer *player)
{
    return player->name;
}

int smmPlayer_getPosition(const SmmPlayer *player)
{
    return player->position;
}

long long smmPlayer_getEnergy(const SmmPlayer *player)
{
    return player->energy;
}

long long smmPlayer_getCredit(const SmmPlayer *player)
{
    return player->credit;
}

int smmPlayer_getExperimentTarget(const SmmPlayer *player)
{
    return player->experimentTarget;
}

void smmPlayer_setPosition(SmmPlayer *player, int position)
{
    player->position = position;
}

void smmPlayer_setExperimentTarget(SmmPlayer *player, int target)
{
    player->experimentTarget = target;
}

void smmPlayer_addEnergy(SmmPlayer *player, int energy)
{
    player->energy += energy;
}

void smmPlayer_addCredit(SmmPlayer *player, int credit)
{
    player->credit += credit;
}