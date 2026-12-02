//
//  main.c
//  SMMarble
//
//  Created by Juyeop Kim on 2023/11/05.
//

#include <time.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h>
#endif
#include "smm_common.h"
#include "smm_object.h"
#include "smm_database.h"

#define BOARDFILEPATH "marbleBoardConfig.txt"
#define FOODFILEPATH "marbleFoodConfig.txt"
#define FESTFILEPATH "marbleFestivalConfig.txt"


//board configuration parameters
static int board_nr;
static int food_nr;
static int festival_nr;
static int player_nr;

typedef struct {
    int credit;
    int energy;
    int position;
    char name[MAX_CHARNAME];
    int isGraduated;     //졸업 여부
    int inExperiment;    //실험 중 여부
    int expThreshold;    //실험 성공 기준값
} smm_player_t;

static smm_player_t player[MAX_PLAYER];


//function prototypes
int isGraduated(void);                                   //졸업한 플레이어 확인 (없으면 -1)
void generatePlayers(int n, int initEnergy);             //플레이어 생성
void printPlayerStatus(void);                            //턴 시작 시 전체 상태 출력
float calcAverageGrade(int pl);                          //평균 평점
int takeLecture(int pl, char *lectureName, int credit);  //수강 (성적 저장)
void* findGrade(int pl, char *lectureName);              //수강 이력 검색
void printGrades(int pl);                                //성적 이력 출력
void goForward(int pl, int step);                        //step 칸 이동
int rolldie(int pl);                                     //주사위
void actionNode(int pl);                                 //도착 노드 동작


//입력 버퍼에 남은 한 줄 비우기
static void flushLine(void)
{
    int c;
    while ((c = getchar()) != '\n' && c != EOF);
}

//아무 키(엔터) 입력 대기
static void waitKey(void)
{
    int c = getchar();
    if (c != '\n' && c != EOF)
        flushLine();
}

//실험실 노드 위치
static int findLabPosition(void)
{
    int i;
    for (i = 0; i < board_nr; i++)
    {
        if (smmObj_getType(smmdb_getData(LISTNO_NODE, i)) == SMMNODE_TYPE_LABORATORY)
            return i;
    }
    return 0;
}


int isGraduated(void)
{
    int i;
    for (i = 0; i < player_nr; i++)
    {
        if (player[i].isGraduated)
            return i;
    }
    return -1;
}


void generatePlayers(int n, int initEnergy)
{
    int i;
    for (i = 0; i < n; i++)
    {
        printf("Input player %i name :", i);
        scanf("%s", player[i].name);
        flushLine();

        player[i].credit = 0;
        player[i].energy = initEnergy;
        player[i].position = 0;
        player[i].isGraduated = 0;
        player[i].inExperiment = 0;
        player[i].expThreshold = 0;
    }
}


void printPlayerStatus(void)
{
    int i;
    printf("========================== PLAYER STATUS ==========================\n");
    for (i = 0; i < player_nr; i++)
    {
        void* node = smmdb_getData(LISTNO_NODE, player[i].position);
        if (player[i].inExperiment)
            printf("%s at %i.%s(exp.), credit: %i, energy: %i\n",
                   player[i].name, player[i].position, smmObj_getName(node),
                   player[i].credit, player[i].energy);
        else
            printf("%s at %i.%s, credit: %i, energy: %i\n",
                   player[i].name, player[i].position, smmObj_getName(node),
                   player[i].credit, player[i].energy);
    }
    printf("========================== PLAYER STATUS ==========================\n");
}


void* findGrade(int pl, char *lectureName)
{
    int i;
    int len = smmdb_len(LISTNO_OFFSET_GRADE + pl);
    for (i = 0; i < len; i++)
    {
        void* g = smmdb_getData(LISTNO_OFFSET_GRADE + pl, i);
        if (g != NULL && strcmp(smmObj_getName(g), lectureName) == 0)
            return g;
    }
    return NULL;
}


float calcAverageGrade(int pl)
{
    int i;
    float sum = 0.0f;
    int len = smmdb_len(LISTNO_OFFSET_GRADE + pl);

    if (len == 0)
        return 0.0f;

    for (i = 0; i < len; i++)
    {
        void* g = smmdb_getData(LISTNO_OFFSET_GRADE + pl, i);
        sum += smmObj_getGradePoint(smmObj_getGrade(g));
    }
    return sum / len;
}


void printGrades(int pl)
{
    int i;
    int len = smmdb_len(LISTNO_OFFSET_GRADE + pl);

    printf("--> Printing player %s's grade (average %f) ::::\n", player[pl].name, calcAverageGrade(pl));
    for (i = 0; i < len; i++)
    {
        void* g = smmdb_getData(LISTNO_OFFSET_GRADE + pl, i);
        printf("  => %s (credit:%i) : %s\n",
               smmObj_getName(g),
               smmObj_getCredit(g),
               smmObj_getGradeName(smmObj_getGrade(g)));
    }
}


//수강: 성적을 랜덤 부여해서 저장, 성공 시 성적 반환 / 실패 시 -1
int takeLecture(int pl, char *lectureName, int credit)
{
    int grade = rand() % MAX_GRADE;
    void* obj = smmObj_genObject(lectureName, SMMOBJ_TYPE_GRADE, 0, credit, 0, grade);

    if (obj == NULL || smmdb_addTail(LISTNO_OFFSET_GRADE + pl, obj) != 0)
        return -1;

    return grade;
}


void goForward(int pl, int step)
{
    int i;

    for (i = 0; i < step; i++)
    {
        void* node;
        player[pl].position = (player[pl].position + 1) % board_nr;
        node = smmdb_getData(LISTNO_NODE, player[pl].position);
        printf("  => Jump to %s\n", smmObj_getName(node));

        //집에 도착하거나 지나가면 에너지 보충, 학점이 충분하면 졸업
        if (smmObj_getType(node) == SMMNODE_TYPE_HOME)
        {
            player[pl].energy += smmObj_getEnergy(node);
            printf("   -> returned to HOME! energy charged by %i (total : %i)\n",
                   smmObj_getEnergy(node), player[pl].energy);

            if (player[pl].credit >= GRADUATE_CREDIT)
            {
                player[pl].isGraduated = 1;
                return;
            }
        }
    }
}


int rolldie(int pl)
{
    char c;
    printf(" Press any key to roll a die (press g to see grade): ");
    c = getchar();
    if (c != '\n' && c != EOF)
        flushLine();

    if (c == 'g')
        printGrades(pl);

    return (rand() % MAX_DIE + 1);
}


//action code when a player stays at a node
void actionNode(int pl)
{
    void* node = smmdb_getData(LISTNO_NODE, player[pl].position);
    int type = smmObj_getType(node);
    char* name = smmObj_getName(node);

    switch (type)
    {
        case SMMNODE_TYPE_LECTURE:
        {
            int credit = smmObj_getCredit(node);
            int need = smmObj_getEnergy(node);
            char answer[MAX_CHARNAME];

            if (player[pl].energy < need)
            {
                printf("   -> %s is too hungry to take the lecture %s (remained:%i, required:%i)\n",
                       player[pl].name, name, player[pl].energy, need);
            }
            else if (findGrade(pl, name) != NULL)
            {
                printf("   -> %s has already taken the lecture %s!!\n", player[pl].name, name);
            }
            else
            {
                printf("   -> Lecture %s (credit:%i, energy:%i) starts! are you going to join? or drop? :",
                       name, credit, need);
                while (1)
                {
                    if (scanf("%s", answer) != 1)
                        strcpy(answer, "drop");
                    flushLine();

                    if (strcmp(answer, "join") == 0)
                    {
                        int grade = takeLecture(pl, name, credit);
                        if (grade >= 0)
                        {
                            player[pl].credit += credit;
                            player[pl].energy -= need;
                            printf("   -> %s successfully takes the lecture %s with grade %s (average : %f), remained energy : %i)\n",
                                   player[pl].name, name, smmObj_getGradeName(grade),
                                   calcAverageGrade(pl), player[pl].energy);
                        }
                        break;
                    }
                    else if (strcmp(answer, "drop") == 0)
                    {
                        printf("   -> Player %s drops the lecture %s!\n", player[pl].name, name);
                        break;
                    }
                    else
                    {
                        printf("   -> invalid input! input \"drop\" or \"join\"!\n");
                    }
                }
            }
            break;
        }

        case SMMNODE_TYPE_RESTURANT:
            player[pl].energy += smmObj_getEnergy(node);
            printf("   -> Let's eat in %s and charge %i energies (remained energy : %i)\n",
                   name, smmObj_getEnergy(node), player[pl].energy);
            break;

        case SMMNODE_TYPE_LABORATORY:
            if (player[pl].inExperiment)
            {
                int die;
                printf("   -> Experiment time! Let's see if you can satisfy professor (threshold: %i)\n",
                       player[pl].expThreshold);
                die = rolldie(pl);
                player[pl].energy -= smmObj_getEnergy(node); //실험 에너지 소모
                printf("   -> Experiment result : %i, ", die);

                if (die >= player[pl].expThreshold)
                {
                    printf("success! %s can exit this lab!\n", player[pl].name);
                    player[pl].inExperiment = 0;
                }
                else
                {
                    printf("fail T_T. %s needs more experiment......\n", player[pl].name);
                }
            }
            else
            {
                printf("   -> This is not experiment time. You can go through this lab.\n");
            }
            break;

        case SMMNODE_TYPE_HOME:
            //집 처리(에너지 충전, 졸업)는 goForward에서 이미 수행
            break;

        case SMMNODE_TYPE_GOTOLAB:
            printf("   -> OMG! This is experiment time!! Player %s goes to the lab.\n", player[pl].name);
            player[pl].inExperiment = 1;
            player[pl].expThreshold = rand() % MAX_DIE + 1;
            player[pl].position = findLabPosition();
            printf("  => Jump to %s\n", smmObj_getName(smmdb_getData(LISTNO_NODE, player[pl].position)));
            break;

        case SMMNODE_TYPE_FOODCHANCE:
        {
            void* card;
            printf("   -> %s gets a food chance! press any key to pick a food card:", player[pl].name);
            waitKey();
            card = smmdb_getData(LISTNO_FOODCARD, rand() % food_nr);
            player[pl].energy += smmObj_getEnergy(card);
            printf("   -> %s picks %s and charges %i (remained energy : %i)\n",
                   player[pl].name, smmObj_getName(card), smmObj_getEnergy(card), player[pl].energy);
            break;
        }

        case SMMNODE_TYPE_FESTIVAL:
        {
            void* card;
            printf("   -> %s participates to Snow Festival! press any key to pick a festival card:", player[pl].name);
            waitKey();
            card = smmdb_getData(LISTNO_FESTCARD, rand() % festival_nr);
            printf("   -> MISSION : %s !!\n", smmObj_getName(card));
            printf("   (Press any key when mission is ended.)");
            waitKey();
            break;
        }

        default:
            break;
    }
}



static int run(void) {

    FILE* fp;
    char name[MAX_CHARNAME];
    int type;
    int credit;
    int energy;
    int turn = 0;
    int winner;

    board_nr = 0;
    food_nr = 0;
    festival_nr = 0;

    srand((unsigned int)time(NULL));


    //1. import parameters ---------------------------------------------------------------------------------
    //1-1. boardConfig
    if ((fp = fopen(BOARDFILEPATH, "r")) == NULL)
    {
        printf("[ERROR] failed to open %s. This file should be in the same directory of SMMarble.exe.\n", BOARDFILEPATH);
        return -1;
    }

    printf("Reading board component......\n");
    while (4 == fscanf(fp, "%s %i %i %i", name, &type, &credit, &energy)) //read a node parameter set
    {
        void* obj = smmObj_genObject(name, SMMOBJ_TYPE_BOARD, type, credit, energy, 0);
        if (obj == NULL || smmdb_addTail(LISTNO_NODE, obj) != 0)
        {
            printf("[ERROR] failed to store board node %s\n", name);
            fclose(fp);
            return -1;
        }
        printf(" => %i. %s (%s), credit:%i, energy:%i\n",
               board_nr, name, smmObj_getTypeName(type), credit, energy);
        board_nr++;
    }
    fclose(fp);
    printf("Total number of board nodes : %i\n", board_nr);

    if (board_nr <= 0)
    {
        printf("[ERROR] board is empty.\n");
        return -1;
    }


    //1-2. food card config
    if ((fp = fopen(FOODFILEPATH, "r")) == NULL)
    {
        printf("[ERROR] failed to open %s. This file should be in the same directory of SMMarble.exe.\n", FOODFILEPATH);
        return -1;
    }

    printf("\n\nReading food card component......\n");
    while (2 == fscanf(fp, "%s %i", name, &energy)) //read a food parameter set
    {
        void* obj = smmObj_genObject(name, SMMOBJ_TYPE_FOOD, 0, 0, energy, 0);
        if (obj == NULL || smmdb_addTail(LISTNO_FOODCARD, obj) != 0)
        {
            printf("[ERROR] failed to store food card %s\n", name);
            fclose(fp);
            return -1;
        }
        printf(" => %i. %s, charge:%i\n", food_nr, name, energy);
        food_nr++;
    }
    fclose(fp);
    printf("Total number of food cards : %i\n", food_nr);


    //1-3. festival card config
    if ((fp = fopen(FESTFILEPATH, "r")) == NULL)
    {
        printf("[ERROR] failed to open %s. This file should be in the same directory of SMMarble.exe.\n", FESTFILEPATH);
        return -1;
    }

    printf("\n\nReading festival card component......\n");
    while (fgets(name, MAX_CHARNAME, fp) != NULL) //read a festival card string (한 줄 = 카드 한 장)
    {
        void* obj;
        name[strcspn(name, "\r\n")] = '\0';
        if (name[0] == '\0')
            continue;

        obj = smmObj_genObject(name, SMMOBJ_TYPE_FEST, 0, 0, 0, 0);
        if (obj == NULL || smmdb_addTail(LISTNO_FESTCARD, obj) != 0)
        {
            printf("[ERROR] failed to store festival card\n");
            fclose(fp);
            return -1;
        }
        printf(" => %i. %s\n", festival_nr, name);
        festival_nr++;
    }
    fclose(fp);
    printf("Total number of festival cards : %i\n", festival_nr);

    if (food_nr <= 0 || festival_nr <= 0)
    {
        printf("[ERROR] food card or festival card is empty.\n");
        return -1;
    }


    //2. Player configuration ---------------------------------------------------------------------------------
    do
    {
        printf("Input No. of players (1 ~ %i) :", MAX_PLAYER);
        if (scanf("%i", &player_nr) != 1)
        {
            if (feof(stdin))
                return -1;
            player_nr = 0;
        }
        flushLine();
    }
    while (player_nr <= 0 || player_nr > MAX_PLAYER);

    //시작 에너지 = 집 노드(0번)의 energy 값
    generatePlayers(player_nr, smmObj_getEnergy(smmdb_getData(LISTNO_NODE, 0)));


    //3. SM Marble game starts ---------------------------------------------------------------------------------
    printf("\n\n");
    printf("###################################################################\n");
    printf("                Sookmyung Marble !! Let's Graduate (total credit : %i)!!\n", GRADUATE_CREDIT);
    printf("###################################################################\n\n");

    while (isGraduated() < 0) //is anybody graduated?
    {
        int die_result;

        //3-1. initial printing
        printPlayerStatus();
        printf("This is %s's turn ::::\n", player[turn].name);

        if (player[turn].inExperiment)
        {
            //실험 중에는 이동하지 않고 실험실에서 판정
            actionNode(turn);
        }
        else
        {
            //3-2. die rolling (if not in experiment)
            die_result = rolldie(turn);
            printf("--> result : %i\n", die_result);

            //3-3. go forward
            goForward(turn, die_result);

            //3-4. take action at the destination node of the board
            if (!player[turn].isGraduated)
                actionNode(turn);
        }

        printf("\n");

        //3-5. next turn
        turn = (turn + 1) % player_nr;
    }

    //4. game over ---------------------------------------------------------------------------------
    winner = isGraduated();
    printf("Congraturation!!!! %s graduates with credits %i (grade:%f)!\n",
           player[winner].name, player[winner].credit, calcAverageGrade(winner));
    printGrades(winner);

    return 0;
}


int main(void)
{
#ifdef _WIN32
    //검은 창(콘솔)에서 한글이 깨지지 않도록 UTF-8로 설정
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);
#endif

    int ret = run();

    //더블클릭으로 실행했을 때 창이 바로 닫히지 않도록 대기
    printf("\nPress enter to exit...");
    getchar();
    return ret;
}
