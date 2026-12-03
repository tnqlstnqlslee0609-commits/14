//
//  smm_object.h
//  SMMarble object
//
//  Created by Juyeop Kim on 2023/11/05.
//

#ifndef smm_object_h
#define smm_object_h

/* node type (order matches the type code in marbleBoardConfig.txt) */
typedef enum {
    SMMNODE_TYPE_LECTURE = 0,
    SMMNODE_TYPE_RESTAURANT,
    SMMNODE_TYPE_LABORATORY,
    SMMNODE_TYPE_HOME,
    SMMNODE_TYPE_GOTOLAB,
    SMMNODE_TYPE_FOODCHANCE,
    SMMNODE_TYPE_FESTIVAL,
    SMMNODE_TYPE_MAX
} smmNode_e;

/* grade */
typedef enum {
    SMMGRADE_AP = 0,    //A+
    SMMGRADE_A0,
    SMMGRADE_AM,        //A-
    SMMGRADE_BP,
    SMMGRADE_B0,
    SMMGRADE_BM,
    SMMGRADE_CP,
    SMMGRADE_C0,
    SMMGRADE_CM,
    SMMGRADE_DP,
    SMMGRADE_D0,
    SMMGRADE_DM,
    SMMGRADE_F,
    SMMGRADE_MAX
} smmGrade_e;

/* object category */
typedef enum {
    SMMOBJ_BOARDNODE = 0,
    SMMOBJ_GRADE,
    SMMOBJ_FOODCARD,
    SMMOBJ_FESTCARD
} smmObjType_e;


//object generation
void* smmObj_genObject(const char* name, smmObjType_e objType, int type, int credit, int energy, smmGrade_e grade);

//member retrieving
char*       smmObj_getName(void* obj);
int         smmObj_getType(void* obj);
int         smmObj_getCredit(void* obj);
int         smmObj_getEnergy(void* obj);
smmGrade_e  smmObj_getGrade(void* obj);

//element to string / value
char*  smmObj_getTypeName(int type);
char*  smmObj_getGradeName(smmGrade_e grade);
float  smmObj_getGradePoint(smmGrade_e grade);

#endif /* smm_object_h */
