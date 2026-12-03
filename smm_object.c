//
//  smm_node.c
//  SMMarble
//
//  Created by Juyeop Kim on 2023/11/05.
//

#include "smm_common.h"
#include "smm_object.h"
#include <string.h>

static char* smmNodeName[SMMNODE_TYPE_MAX] = {
    "lecture",
    "restaurant",
    "laboratory",
    "home",
    "gotoLab",
    "foodChance",
    "festival"
};

static char* smmGradeName[SMMGRADE_MAX] = {
    "A+", "A0", "A-",
    "B+", "B0", "B-",
    "C+", "C0", "C-",
    "D+", "D0", "D-",
    "F"
};

static float smmGradePoint[SMMGRADE_MAX] = {
    4.3f, 4.0f, 3.7f,
    3.4f, 3.0f, 2.7f,
    2.4f, 2.0f, 1.7f,
    1.4f, 1.0f, 0.7f,
    0.0f
};

//object structure (hidden from other files)
typedef struct {
    char name[MAX_CHARNAME];
    smmObjType_e objType;
    int type;
    int credit;
    int energy;
    smmGrade_e grade;
} smmObject_t;


//object generation
void* smmObj_genObject(const char* name, smmObjType_e objType, int type, int credit, int energy, smmGrade_e grade)
{
    smmObject_t* ptr = (smmObject_t*)malloc(sizeof(smmObject_t));
    if (ptr == NULL)
        return NULL;

    strncpy(ptr->name, name, MAX_CHARNAME - 1);
    ptr->name[MAX_CHARNAME - 1] = '\0';
    ptr->objType = objType;
    ptr->type = type;
    ptr->credit = credit;
    ptr->energy = energy;
    ptr->grade = grade;

    return ptr;
}


//member retrieving
char* smmObj_getName(void* obj)
{
    return ((smmObject_t*)obj)->name;
}

int smmObj_getType(void* obj)
{
    return ((smmObject_t*)obj)->type;
}

int smmObj_getCredit(void* obj)
{
    return ((smmObject_t*)obj)->credit;
}

int smmObj_getEnergy(void* obj)
{
    return ((smmObject_t*)obj)->energy;
}

smmGrade_e smmObj_getGrade(void* obj)
{
    return ((smmObject_t*)obj)->grade;
}


//element to string / value
char* smmObj_getTypeName(int type)
{
    if (type < 0 || type >= SMMNODE_TYPE_MAX)
        return "unknown";
    return smmNodeName[type];
}

char* smmObj_getGradeName(smmGrade_e grade)
{
    return smmGradeName[grade];
}

float smmObj_getGradePoint(smmGrade_e grade)
{
    return smmGradePoint[grade];
}
