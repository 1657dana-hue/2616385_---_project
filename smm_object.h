//
//  smm_object.h
//  SMMarble object
//
//  Created by Juyeop Kim on 2023/11/05.
//

#ifndef smm_object_h
#define smm_object_h

/* node type :
    lecture, restaurant, laboratory, home, gotoLab(experiment), foodChance, festival
*/
#define SMMNODE_TYPE_LECTURE     0
#define SMMNODE_TYPE_RESTURANT   1
#define SMMNODE_TYPE_LABORATORY  2
#define SMMNODE_TYPE_HOME        3
#define SMMNODE_TYPE_GOTOLAB     4
#define SMMNODE_TYPE_FOODCHANCE  5
#define SMMNODE_TYPE_FESTIVAL    6
#define MAX_NODETYPE             7

/* object type : 어떤 용도의 객체인지 구분 */
#define SMMOBJ_TYPE_BOARD        0
#define SMMOBJ_TYPE_FOOD         1
#define SMMOBJ_TYPE_FEST         2
#define SMMOBJ_TYPE_GRADE        3

/* grade : A+, A0, A-, B+, B0, B-, C+, C0, C- */
typedef enum {
    SMMGRADE_AP = 0,
    SMMGRADE_A0,
    SMMGRADE_AM,
    SMMGRADE_BP,
    SMMGRADE_B0,
    SMMGRADE_BM,
    SMMGRADE_CP,
    SMMGRADE_C0,
    SMMGRADE_CM
} smmGrade_e;
#define MAX_GRADE                9


//object generation (보드 노드 / 음식카드 / 축제카드 / 성적 모두 이 함수로 생성)
void* smmObj_genObject(char* name, int objType, int type, int credit, int energy, int grade);

//member retrieving
char* smmObj_getName(void* obj);
int   smmObj_getObjType(void* obj);
int   smmObj_getType(void* obj);
int   smmObj_getCredit(void* obj);
int   smmObj_getEnergy(void* obj);
int   smmObj_getGrade(void* obj);

//element to string / value
char*  smmObj_getTypeName(int type);
char*  smmObj_getGradeName(int grade);
float  smmObj_getGradePoint(int grade);

#endif /* smm_object_h */