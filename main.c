//
//  main.c
//  SMMarble
//

#include <errno.h>
#include <limits.h>
#include <string.h>
#include <time.h>
#include "smm_common.h"
#include "smm_database.h"
#include "smm_object.h"

#define BOARDFILEPATH "marbleBoardConfig.txt"
#define FOODFILEPATH "marbleFoodConfig.txt"
#define FESTFILEPATH "marbleFestivalConfig.txt"
#define FESTFILE_ALTERNATE "marbleFestConfig.txt"
#define LINE_SIZE 512
#define FIELD_SEPARATORS " \t\r\n\v\f"

enum NodeType {
    LECTURE, RESTAURANT, LABORATORY, HOME, EXPERIMENT, FOOD_CHANCE, FESTIVAL
};

enum TurnResult {
    NEXT_TURN, GRADUATED, END_INPUT, GAME_ERROR
};

static int parseInt(const char *text, int *value)
{
    char *end;
    long number;

    if (text == NULL)
        return 0;

    errno = 0;
    number = strtol(text, &end, 10);
    if (end == text || *end != '\0' || errno == ERANGE ||
        number < INT_MIN || number > INT_MAX)
        return 0;

    *value = (int)number;
    return 1;
}

static int storeObject(int list, const char *name, int type, int credit, int energy)
{
    void *object = smmObj_create(name, type, credit, energy);

    if (object == NULL || smmdb_addTail(list, object) != 0) {
        free(object);
        fprintf(stderr, "데이터를 저장할 수 없습니다.\n");
        return 0;
    }
    return 1;
}

static int loadConfig(const char *path, int list)
{
    char line[LINE_SIZE];
    int lineNumber = 0;
    FILE *file = fopen(path, "r");

    if (file == NULL && list == LISTNO_FESTCARD && errno == ENOENT) {
        path = FESTFILE_ALTERNATE;
        file = fopen(path, "r");
    }
    if (file == NULL) {
        perror(path);
        return 0;
    }

    while (fgets(line, sizeof(line), file) != NULL) {
        char *name;
        int type = 0;
        int credit = 0;
        int energy = 0;

        lineNumber++;
        if (strchr(line, '\n') == NULL && !feof(file))
            goto invalid;

        name = strtok(line, FIELD_SEPARATORS);
        if (name == NULL)
            continue;
        if (strlen(name) >= MAX_CHARNAME)
            goto invalid;

        if (list == LISTNO_NODE) {
            if (!parseInt(strtok(NULL, FIELD_SEPARATORS), &type) ||
                !parseInt(strtok(NULL, FIELD_SEPARATORS), &credit) ||
                !parseInt(strtok(NULL, FIELD_SEPARATORS), &energy) ||
                type < LECTURE || type > FESTIVAL ||
                (type == LECTURE && credit < 0) ||
                (type <= HOME && energy < 0))
                goto invalid;
        } else if (list == LISTNO_FOODCARD) {
            if (!parseInt(strtok(NULL, FIELD_SEPARATORS), &energy))
                goto invalid;
        }
        if (strtok(NULL, FIELD_SEPARATORS) != NULL)
            goto invalid;

        if (!storeObject(list, name, type, credit, energy)) {
            fclose(file);
            return 0;
        }
    }

    if (ferror(file))
        goto invalid;
    fclose(file);
    return 1;

invalid:
    fprintf(stderr, "%s: %d번째 줄을 읽을 수 없습니다.\n", path, lineNumber);
    fclose(file);
    return 0;
}

static int validateBoard(int *labPosition)
{
    int count = smmdb_len(LISTNO_NODE);
    int hasExperiment = 0;

    if (count == 0 || smmObj_getType(smmdb_getData(LISTNO_NODE, 0)) != HOME) {
        fprintf(stderr, "보드의 첫 칸은 집이어야 합니다.\n");
        return 0;
    }

    *labPosition = -1;
    for (int i = 0; i < count; i++) {
        int type = smmObj_getType(smmdb_getData(LISTNO_NODE, i));
        if (type == LABORATORY && *labPosition == -1)
            *labPosition = i;
        if (type == EXPERIMENT)
            hasExperiment = 1;
        if ((type == FOOD_CHANCE && smmdb_len(LISTNO_FOODCARD) == 0) ||
            (type == FESTIVAL && smmdb_len(LISTNO_FESTCARD) == 0)) {
            fprintf(stderr, "보드에서 사용하는 음식 또는 축제 카드가 비어 있습니다.\n");
            return 0;
        }
    }
    if (hasExperiment && *labPosition == -1) {
        fprintf(stderr, "실험 칸을 사용하려면 실험실 칸이 필요합니다.\n");
        return 0;
    }
    return 1;
}

static int readLine(const char *prompt, char *line, size_t size)
{
    printf("%s", prompt);
    fflush(stdout);
    if (fgets(line, size, stdin) == NULL)
        return 0;

    if (strchr(line, '\n') == NULL && !feof(stdin)) {
        int character;
        do {
            character = getchar();
        } while (character != '\n' && character != EOF);
        line[0] = '\0';
    }
    line[strcspn(line, "\r\n")] = '\0';
    return 1;
}

static void printGrades(int playerIndex)
{
    int list = LISTNO_OFFSET_GRADE + playerIndex;
    int count = smmdb_len(list);

    puts("수강 내역");
    if (count == 0)
        puts("  수강한 강의가 없습니다.");
    for (int i = 0; i < count; i++) {
        const void *record = smmdb_getData(list, i);
        printf("  %s | %d학점 | %s\n", smmObj_getName(record),
               smmObj_getCredit(record), smmObj_getGradeName(smmObj_getType(record)));
    }
}

static void printPlayerStatus(SmmPlayer *const players[], int count)
{
    puts("\n플레이어 상태");
    for (int i = 0; i < count; i++) {
        const SmmPlayer *player = players[i];
        const void *node = smmdb_getData(LISTNO_NODE, smmPlayer_getPosition(player));
        printf("  %s | 위치 %s | 실험 %s | %lld학점 | 에너지 %lld\n",
               smmPlayer_getName(player), smmObj_getName(node),
               smmPlayer_getExperimentTarget(player) > 0 ? "중" : "없음",
               smmPlayer_getCredit(player), smmPlayer_getEnergy(player));
    }
}

static int rollDie(int playerIndex)
{
    char line[LINE_SIZE];

    while (readLine("Enter로 주사위, g로 수강 내역 > ", line, sizeof(line))) {
        if (strcmp(line, "g") == 0 || strcmp(line, "G") == 0) {
            printGrades(playerIndex);
        } else {
            int die = rand() % MAX_DIE + 1;
            printf("주사위: %d\n", die);
            return die;
        }
    }
    return 0;
}

static int goForward(SmmPlayer *player, int steps)
{
    int count = smmdb_len(LISTNO_NODE);

    for (int step = 0; step < steps; step++) {
        int position = (smmPlayer_getPosition(player) + 1) % count;
        const void *node = smmdb_getData(LISTNO_NODE, position);
        smmPlayer_setPosition(player, position);
        printf("이동: %s\n", smmObj_getName(node));
        if (smmObj_getType(node) == HOME) {
            int energy = smmObj_getEnergy(node);
            smmPlayer_addEnergy(player, energy);
            printf("집 에너지 %+d\n", energy);
            if (smmPlayer_getCredit(player) >= GRADUATE_CREDIT)
                return GRADUATED;
        }
    }
    return NEXT_TURN;
}

static int takeLecture(SmmPlayer *player, int playerIndex, const void *node)
{
    const char *name = smmObj_getName(node);
    int energy = smmObj_getEnergy(node);
    int credit = smmObj_getCredit(node);
    int list = LISTNO_OFFSET_GRADE + playerIndex;
    char input[LINE_SIZE];

    for (int i = 0; i < smmdb_len(list); i++) {
        const void *record = smmdb_getData(list, i);
        if (strcmp(smmObj_getName(record), name) == 0) {
            printf("이미 수강한 강의입니다. %s\n", name);
            return NEXT_TURN;
        }
    }
    if (smmPlayer_getEnergy(player) < energy) {
        printf("에너지가 부족합니다. 필요 에너지: %d\n", energy);
        return NEXT_TURN;
    }

    printf("%s (%d학점, 에너지 %d 소모)\n", name, credit, energy);
    while (readLine("수강 1 / 드랍 2 > ", input, sizeof(input))) {
        if (strcmp(input, "2") == 0) {
            puts("드랍했습니다.");
            return NEXT_TURN;
        }
        if (strcmp(input, "1") == 0) {
            int grade = smmObj_randomGrade();
            if (!storeObject(list, name, grade, credit, 0))
                return GAME_ERROR;
            smmPlayer_addEnergy(player, -energy);
            smmPlayer_addCredit(player, credit);
            printf("수강 완료: %s, %d학점, %s\n", name, credit,
                   smmObj_getGradeName(grade));
            return NEXT_TURN;
        }
        puts("1 또는 2를 입력하세요.");
    }
    return END_INPUT;
}

static int actionNode(SmmPlayer *player, int playerIndex, int labPosition)
{
    const void *node = smmdb_getData(LISTNO_NODE, smmPlayer_getPosition(player));
    const void *card;
    char input[LINE_SIZE];
    int energy;

    switch (smmObj_getType(node)) {
    case LECTURE:
        return takeLecture(player, playerIndex, node);
    case RESTAURANT:
        energy = smmObj_getEnergy(node);
        smmPlayer_addEnergy(player, energy);
        printf("식당 에너지 %+d\n", energy);
        break;
    case EXPERIMENT:
        smmPlayer_setExperimentTarget(player, rand() % MAX_DIE + 1);
        smmPlayer_setPosition(player, labPosition);
        printf("이동: %s\n", smmObj_getName(smmdb_getData(LISTNO_NODE, labPosition)));
        printf("다음 턴에 실험합니다. 성공 기준: %d 이상\n",
               smmPlayer_getExperimentTarget(player));
        break;
    case FOOD_CHANCE:
        card = smmdb_getData(LISTNO_FOODCARD, rand() % smmdb_len(LISTNO_FOODCARD));
        energy = smmObj_getEnergy(card);
        smmPlayer_addEnergy(player, energy);
        printf("음식 카드: %s | 에너지 %+d\n", smmObj_getName(card), energy);
        break;
    case FESTIVAL:
        card = smmdb_getData(LISTNO_FESTCARD, rand() % smmdb_len(LISTNO_FESTCARD));
        printf("축제 미션: %s\n", smmObj_getName(card));
        if (!readLine("미션을 수행한 뒤 Enter > ", input, sizeof(input)))
            return END_INPUT;
        break;
    case LABORATORY:
    case HOME:
        break;
    }

    return NEXT_TURN;
}

static int playTurn(SmmPlayer *player, int playerIndex, int labPosition)
{
    int target = smmPlayer_getExperimentTarget(player);
    printf("\n%s의 턴\n", smmPlayer_getName(player));
    if (target > 0)
        printf("실험 시도: %d 이상이면 성공\n", target);

    int die = rollDie(playerIndex);
    if (die == 0)
        return END_INPUT;

    if (target > 0) {
        const void *lab = smmdb_getData(LISTNO_NODE, smmPlayer_getPosition(player));
        int cost = smmObj_getEnergy(lab);
        smmPlayer_addEnergy(player, -cost);
        if (die >= target) {
            smmPlayer_setExperimentTarget(player, 0);
            printf("실험 성공! 에너지 %d 소모\n", cost);
        } else {
            printf("실험 실패. 실험실에 남습니다. 에너지 %d 소모\n", cost);
        }
        return NEXT_TURN;
    }

    if (goForward(player, die) == GRADUATED)
        return GRADUATED;
    return actionNode(player, playerIndex, labPosition);
}

static int runGame(void)
{
    SmmPlayer *players[MAX_PLAYER] = {NULL};
    char line[LINE_SIZE];
    int count;
    int labPosition;
    int status = EXIT_SUCCESS;

    if (!loadConfig(BOARDFILEPATH, LISTNO_NODE) ||
        !loadConfig(FOODFILEPATH, LISTNO_FOODCARD) ||
        !loadConfig(FESTFILEPATH, LISTNO_FESTCARD) ||
        !validateBoard(&labPosition))
        return EXIT_FAILURE;

    puts("숙명 마블");
    do {
        printf("플레이어 수 (1~%d)\n", MAX_PLAYER);
        if (!readLine("> ", line, sizeof(line)))
            return EXIT_SUCCESS;
    } while (!parseInt(line, &count) || count < 1 || count > MAX_PLAYER);

    int initialEnergy = smmObj_getEnergy(smmdb_getData(LISTNO_NODE, 0));
    for (int i = 0; i < count; i++) {
        printf("%d번 플레이어 이름\n", i + 1);
        do {
            if (!readLine("> ", line, sizeof(line)))
                goto cleanup;
        } while (line[strspn(line, FIELD_SEPARATORS)] == '\0' ||
                 strlen(line) >= MAX_CHARNAME);

        players[i] = smmPlayer_create(line, initialEnergy);
        if (players[i] == NULL) {
            fprintf(stderr, "플레이어를 만들 수 없습니다.\n");
            status = EXIT_FAILURE;
            goto cleanup;
        }
    }

    for (int i = 0; ; i = (i + 1) % count) {
        printPlayerStatus(players, count);
        int result = playTurn(players[i], i, labPosition);
        if (result == GRADUATED) {
            printf("\n%s 졸업! 총 %lld학점\n", smmPlayer_getName(players[i]),
                   smmPlayer_getCredit(players[i]));
            printGrades(i);
            break;
        }
        if (result != NEXT_TURN) {
            if (result == GAME_ERROR)
                status = EXIT_FAILURE;
            break;
        }
    }

cleanup:
    for (int i = 0; i < count; i++)
        free(players[i]);
    return status;
}

int main(void)
{
    srand((unsigned int)time(NULL));
    int status = runGame();

    for (int list = LISTNO_NODE; list < LISTNO_OFFSET_GRADE + MAX_PLAYER; list++) {
        int count = smmdb_len(list);
        if (count > 0) {
            // 제공된 DB의 탐색 캐시를 첫 노드에 두고 꼬리부터 삭제한다.
            smmdb_getData(list, 0);
            for (int i = count - 1; i >= 0; i--)
                smmdb_deleteData(list, i);
        }
    }
    return status;
}