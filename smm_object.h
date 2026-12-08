#ifndef smm_object_h
#define smm_object_h

typedef struct smmPlayer SmmPlayer;

void *smmObj_create(const char *name, int type, int credit, int energy);
const char *smmObj_getName(const void *object);
int smmObj_getType(const void *object);
int smmObj_getCredit(const void *object);
int smmObj_getEnergy(const void *object);
int smmObj_randomGrade(void);
const char *smmObj_getGradeName(int grade);

SmmPlayer *smmPlayer_create(const char *name, int energy);
const char *smmPlayer_getName(const SmmPlayer *player);
int smmPlayer_getPosition(const SmmPlayer *player);
long long smmPlayer_getEnergy(const SmmPlayer *player);
long long smmPlayer_getCredit(const SmmPlayer *player);
int smmPlayer_getExperimentTarget(const SmmPlayer *player);
void smmPlayer_setPosition(SmmPlayer *player, int position);
void smmPlayer_setExperimentTarget(SmmPlayer *player, int target);
void smmPlayer_addEnergy(SmmPlayer *player, int energy);
void smmPlayer_addCredit(SmmPlayer *player, int credit);

#endif