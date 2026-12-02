//
//  smm_object.c
//  SMMarble
//
//  Created by Juyeop Kim on 2023/11/05.
//

#include "smm_common.h"
#include "smm_object.h"
#include <string.h>

//노드 타입 이름
static char smmNodeName[MAX_NODETYPE][MAX_CHARNAME] = {
    "lecture",
    "restaurant",
    "laboratory",
    "home",
    "gotoLab",
    "foodChance",
    "festival"
};

//성적 이름
static char smmGradeName[MAX_GRADE][MAX_CHARNAME] = {
    "A+", "A0", "A-", "B+", "B0", "B-", "C+", "C0", "C-"
};

//성적 평점
static float smmGradePoint[MAX_GRADE] = {
    4.3f, 4.0f, 3.7f, 3.3f, 3.0f, 2.7f, 2.3f, 2.0f, 1.7f
};

//객체 구조체 (외부에는 void* 로만 노출)
typedef struct {
    char name[MAX_CHARNAME];
    int objType;
    int type;
    int credit;
    int energy;
    int grade;
} smmObj_t;


//object generation
void* smmObj_genObject(char* name, int objType, int type, int credit, int energy, int grade)
{
    smmObj_t* obj = (smmObj_t*)malloc(sizeof(smmObj_t));
    if (obj == NULL)
        return NULL;

    strncpy(obj->name, name, MAX_CHARNAME - 1);
    obj->name[MAX_CHARNAME - 1] = '\0';
    obj->objType = objType;
    obj->type = type;
    obj->credit = credit;
    obj->energy = energy;
    obj->grade = grade;

    return (void*)obj;
}


//member retrieving
char* smmObj_getName(void* obj)    { return ((smmObj_t*)obj)->name; }
int smmObj_getObjType(void* obj)   { return ((smmObj_t*)obj)->objType; }
int smmObj_getType(void* obj)      { return ((smmObj_t*)obj)->type; }
int smmObj_getCredit(void* obj)    { return ((smmObj_t*)obj)->credit; }
int smmObj_getEnergy(void* obj)    { return ((smmObj_t*)obj)->energy; }
int smmObj_getGrade(void* obj)     { return ((smmObj_t*)obj)->grade; }


//element to string
char* smmObj_getTypeName(int type)
{
    if (type < 0 || type >= MAX_NODETYPE)
        return "unknown";
    return smmNodeName[type];
}

char* smmObj_getGradeName(int grade)
{
    if (grade < 0 || grade >= MAX_GRADE)
        return "?";
    return smmGradeName[grade];
}

float smmObj_getGradePoint(int grade)
{
    if (grade < 0 || grade >= MAX_GRADE)
        return 0.0f;
    return smmGradePoint[grade];
}











