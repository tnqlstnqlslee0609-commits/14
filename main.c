//
//  main.c
//  SMMarble
//
//  Created by Juyeop Kim on 2023/11/05.
//

#include <time.h>
#include <string.h>
#include "smm_object.h"
#include "smm_database.h"
#include "smm_common.h"

#define BOARDFILEPATH "marbleBoardConfig.txt"
#define FOODFILEPATH "marbleFoodConfig.txt"
#define FESTFILEPATH "marbleFestivalConfig.txt"


//board configuration parameters
static int board_nr;
static int food_nr;
static int festival_nr;

//player information
typedef struct {
    char name[MAX_CHARNAME];
    int position;
    int credit;
    int energy;
    int flag_experiment;    //1 : in experiment state
    int exp_threshold;      //experiment success threshold (fixed while staying in the lab)
} smmPlayer_t;

static smmPlayer_t cur_player[MAX_PLAYER];
static int player_nr;
static int home_energy;
static int lab_pos;         //board index of the laboratory node (-1 if none)


//function prototypes
int isGraduated(void); //check if any player is graduated (returns player index or -1)
void generatePlayers(int n, int initEnergy); //generate players
void goForward(int player, int step); //make player go "step" steps on the board
void printPlayerStatus(void); //print all player status
float calcAverageGrade(int player); //calculate average grade of the player
smmGrade_e takeLecture(int player, char *lectureName, int credit); //take the lecture (insert a grade of the player)
void* findGrade(int player, char *lectureName); //find the grade from the player's grade history
void printGrades(int player); //print all the grade history of the player



//read a line from stdin, strip the newline (exit the game on EOF)
static void readLine(char* buf, int size)
{
    size_t len;

    if (fgets(buf, size, stdin) == NULL)
    {
        printf("\n[EOF] input closed. Bye!\n");
        exit(0);
    }

    len = strlen(buf);
    if (len > 0 && buf[len-1] == '\n')
    {
        buf[--len] = '\0';
    }
    else
    {
        int c; //line was longer than the buffer : drain the rest
        while ((c = getchar()) != '\n' && c != EOF);
    }
    if (len > 0 && buf[len-1] == '\r')
        buf[--len] = '\0';
}

static void waitKey(void)
{
    char buf[MAX_CHARNAME];
    readLine(buf, MAX_CHARNAME);
}

//remove trailing newline / carriage return characters
static void stripLine(char* str)
{
    size_t len = strlen(str);
    while (len > 0 && (str[len-1] == '\n' || str[len-1] == '\r' || str[len-1] == ' ' || str[len-1] == '\t'))
        str[--len] = '\0';
}



int isGraduated(void)
{
    int i;
    //graduated = enough credit AND arrived at home
    for (i = 0; i < player_nr; i++)
    {
        if (cur_player[i].credit >= GRADUATE_CREDIT && cur_player[i].position == 0)
            return i;
    }
    return -1;
}


void generatePlayers(int n, int initEnergy)
{
    int i;
    char buf[MAX_CHARNAME];

    for (i = 0; i < n; i++)
    {
        do
        {
            printf("Input player %i name :", i);
            readLine(buf, MAX_CHARNAME);
        } while (buf[0] == '\0');

        strncpy(cur_player[i].name, buf, MAX_CHARNAME - 1);
        cur_player[i].name[MAX_CHARNAME - 1] = '\0';
        cur_player[i].position = 0;
        cur_player[i].credit = 0;
        cur_player[i].energy = initEnergy;
        cur_player[i].flag_experiment = 0;
        cur_player[i].exp_threshold = 0;
    }
}


void printPlayerStatus(void)
{
    int i;

    printf("\n\n========================== PLAYER STATUS ==========================\n");
    for (i = 0; i < player_nr; i++)
    {
        void* boardPtr = smmdb_getData(LISTNO_NODE, cur_player[i].position);
        printf("%s at %i.%s%s, credit: %i, energy: %i\n",
               cur_player[i].name,
               cur_player[i].position,
               smmObj_getName(boardPtr),
               cur_player[i].flag_experiment ? "(exp.)" : "",
               cur_player[i].credit,
               cur_player[i].energy);
    }
    printf("========================== PLAYER STATUS ==========================\n");
}


//credit-weighted average grade point
float calcAverageGrade(int player)
{
    int i;
    int len = smmdb_len(LISTNO_OFFSET_GRADE + player);
    int totalCredit = 0;
    float sum = 0.0f;

    for (i = 0; i < len; i++)
    {
        void* gradePtr = smmdb_getData(LISTNO_OFFSET_GRADE + player, i);
        int credit = smmObj_getCredit(gradePtr);
        sum += smmObj_getGradePoint(smmObj_getGrade(gradePtr)) * credit;
        totalCredit += credit;
    }

    if (totalCredit == 0)
        return 0.0f;
    return sum / totalCredit;
}


void* findGrade(int player, char* lectureName)
{
    int i;
    int len = smmdb_len(LISTNO_OFFSET_GRADE + player);

    for (i = 0; i < len; i++)
    {
        void* gradePtr = smmdb_getData(LISTNO_OFFSET_GRADE + player, i);
        if (strcmp(smmObj_getName(gradePtr), lectureName) == 0)
            return gradePtr;
    }
    return NULL;
}


smmGrade_e takeLecture(int player, char* lectureName, int credit)
{
    //grade is one of A+ ~ C- (no D, F)
    smmGrade_e grade = (smmGrade_e)(rand() % (SMMGRADE_CM + 1));
    void* gradePtr = smmObj_genObject(lectureName, SMMOBJ_GRADE, SMMNODE_TYPE_LECTURE, credit, 0, grade);

    smmdb_addTail(LISTNO_OFFSET_GRADE + player, gradePtr);
    return grade;
}


void printGrades(int player)
{
    int i;
    int len = smmdb_len(LISTNO_OFFSET_GRADE + player);

    printf("--> Printing player %s's grade (average %f) ::::\n",
           cur_player[player].name, calcAverageGrade(player));
    for (i = 0; i < len; i++)
    {
        void* gradePtr = smmdb_getData(LISTNO_OFFSET_GRADE + player, i);
        printf("  => %s (credit:%i) : %s\n",
               smmObj_getName(gradePtr),
               smmObj_getCredit(gradePtr),
               smmObj_getGradeName(smmObj_getGrade(gradePtr)));
    }
}



int rolldie(int player)
{
    char buf[MAX_CHARNAME];

    printf(" Press any key to roll a die (press g to see grade): ");
    readLine(buf, MAX_CHARNAME);

    if (buf[0] == 'g' || buf[0] == 'G')
        printGrades(player);

    return (rand()%MAX_DIE + 1);
}


void goForward(int player, int step)
{
    int i;

    for (i = 0; i < step; i++)
    {
        void* boardPtr;

        cur_player[player].position = (cur_player[player].position + 1) % board_nr;
        boardPtr = smmdb_getData(LISTNO_NODE, cur_player[player].position);
        printf("  => Jump to %s\n", smmObj_getName(boardPtr));

        //passing by or arriving at home : charge energy
        if (smmObj_getType(boardPtr) == SMMNODE_TYPE_HOME)
        {
            cur_player[player].energy += home_energy;
            printf("   -> returned to HOME! energy charged by %i (total : %i)\n",
                   home_energy, cur_player[player].energy);

            //enough credit + home : the game ends immediately (stop moving here)
            if (cur_player[player].credit >= GRADUATE_CREDIT)
                return;
        }
    }
}


//action code when a player stays at a node
void actionNode(int player)
{
    void* boardPtr = smmdb_getData(LISTNO_NODE, cur_player[player].position);
    int type = smmObj_getType(boardPtr);
    char* name = smmObj_getName(boardPtr);
    int credit = smmObj_getCredit(boardPtr);
    int energy = smmObj_getEnergy(boardPtr);

    switch(type)
    {
        case SMMNODE_TYPE_LECTURE:
        {
            char buf[MAX_CHARNAME];

            while (1)
            {
                printf("   -> Lecture %s (credit:%i, energy:%i) starts! are you going to join? or drop? :",
                       name, credit, energy);
                readLine(buf, MAX_CHARNAME);

                if (strcmp(buf, "join") == 0)
                {
                    smmGrade_e grade;

                    if (findGrade(player, name) != NULL)
                    {
                        printf("   -> %s has already taken the lecture %s!!\n",
                               cur_player[player].name, name);
                        break;
                    }
                    if (cur_player[player].energy < energy)
                    {
                        printf("   -> %s is too hungry to take the lecture %s (remained:%i, required:%i)\n",
                               cur_player[player].name, name, cur_player[player].energy, energy);
                        break;
                    }

                    cur_player[player].credit += credit;
                    cur_player[player].energy -= energy;
                    grade = takeLecture(player, name, credit);

                    printf("   -> %s successfully takes the lecture %s with grade %s (average : %f), remained energy : %i)\n",
                           cur_player[player].name, name, smmObj_getGradeName(grade),
                           calcAverageGrade(player), cur_player[player].energy);
                    break;
                }
                else if (strcmp(buf, "drop") == 0)
                {
                    printf("   -> Player %s drops the lecture %s!\n", cur_player[player].name, name);
                    break;
                }
                else
                {
                    printf("   -> invalid input! input \"drop\" or \"join\"!\n");
                }
            }
            break;
        }

        case SMMNODE_TYPE_RESTAURANT:
            cur_player[player].energy += energy;
            printf("   -> Let's eat in %s and charge %i energies (remained energy : %i)\n",
                   name, energy, cur_player[player].energy);
            break;

        case SMMNODE_TYPE_LABORATORY:
            if (cur_player[player].flag_experiment == 0)
                printf("   -> This is not experiment time. You can go through this lab.\n");
            break;

        case SMMNODE_TYPE_HOME:
            //energy is already charged (and printed) in goForward()
            break;

        case SMMNODE_TYPE_GOTOLAB:
            if (lab_pos < 0)
            {
                printf("   -> %s : but there is no laboratory on the board.\n", name);
                break;
            }
            cur_player[player].position = lab_pos;
            cur_player[player].flag_experiment = 1;
            cur_player[player].exp_threshold = rand() % MAX_DIE + 1;
            printf("   -> OMG! This is experiment time!! Player %s goes to the lab.\n",
                   cur_player[player].name);
            break;

        case SMMNODE_TYPE_FOODCHANCE:
        {
            void* foodPtr;
            int foodEnergy;

            if (food_nr == 0)
            {
                printf("-> %s : but there is no food card.\n", name);
                break;
            }
            printf("   -> %s gets a food chance! press any key to pick a food card:",
                   cur_player[player].name);
            waitKey();

            foodPtr = smmdb_getData(LISTNO_FOODCARD, rand() % food_nr);
            foodEnergy = smmObj_getEnergy(foodPtr);
            cur_player[player].energy += foodEnergy;
            printf("   -> %s picks %s and charges %i (remained energy : %i)\n",
                   cur_player[player].name, smmObj_getName(foodPtr), foodEnergy, cur_player[player].energy);
            break;
        }

        case SMMNODE_TYPE_FESTIVAL:
        {
            void* festPtr;

            if (festival_nr == 0)
            {
                printf("-> %s : but there is no festival card.\n", name);
                break;
            }
            printf("   -> %s participates to Snow Festival! press any key to pick a festival card:",
                   cur_player[player].name);
            waitKey();

            festPtr = smmdb_getData(LISTNO_FESTCARD, rand() % festival_nr);
            printf("   -> MISSION : %s !!\n", smmObj_getName(festPtr));
            printf("   (Press any key when mission is ended.)");
            waitKey();
            break;
        }

        default:
            break;
    }
}


//experiment turn : roll a die against a random threshold
static void doExperiment(int player)
{
    void* labPtr = smmdb_getData(LISTNO_NODE, lab_pos);
    int labEnergy = smmObj_getEnergy(labPtr);
    int threshold = cur_player[player].exp_threshold;
    int die_result;

    printf("\n   -> Experiment time! Let's see if you can satisfy professor (threshold: %i)\n", threshold);
    die_result = rolldie(player);

    cur_player[player].energy -= labEnergy; //every experiment consumes lab energy

    if (die_result >= threshold)
    {
        cur_player[player].flag_experiment = 0;
        printf("   -> Experiment result : %i, success! %s can exit this lab!\n",
               die_result, cur_player[player].name);
    }
    else
    {
        printf("   -> Experiment result : %i, fail T_T. %s needs more experiment......\n",
               die_result, cur_player[player].name);
    }
}



int main(int argc, const char * argv[]) {

    FILE* fp;
    char name[MAX_CHARNAME];
    int type;
    int credit;
    int energy;
    int turn;
    int winner;
    int i;

    board_nr = 0;
    food_nr = 0;
    festival_nr = 0;

    srand(time(NULL));


    //1. import parameters ---------------------------------------------------------------------------------
    //1-1. boardConfig
    if ((fp = fopen(BOARDFILEPATH,"r")) == NULL)
    {
        printf("[ERROR] failed to open %s. This file should be in the same directory of SMMarble.exe.\n", BOARDFILEPATH);
        getchar();
        return -1;
    }

    printf("Reading board component......\n");
    while (fscanf(fp, "%199s %i %i %i", name, &type, &credit, &energy) == 4) //read a node parameter set
    {
        //store the parameter set
        void* boardObj = smmObj_genObject(name, SMMOBJ_BOARDNODE, type, credit, energy, 0);
        smmdb_addTail(LISTNO_NODE, boardObj);
        printf(" => %i. %s (%s), credit:%i, energy:%i\n",
               board_nr, name, smmObj_getTypeName(type), credit, energy);
        board_nr++;
    }
    fclose(fp);
    printf("Total number of board nodes : %i\n", board_nr);

    if (board_nr == 0)
    {
        printf("[ERROR] no board node was read from %s.\n", BOARDFILEPATH);
        return -1;
    }



    //2. food card config
    if ((fp = fopen(FOODFILEPATH,"r")) == NULL)
    {
        printf("[ERROR] failed to open %s. This file should be in the same directory of SMMarble.exe.\n", FOODFILEPATH);
        return -1;
    }

    printf("\n\nReading food card component......\n");
    while (fscanf(fp, "%199s %i", name, &energy) == 2) //read a food parameter set
    {
        //store the parameter set
        void* foodObj = smmObj_genObject(name, SMMOBJ_FOODCARD, 0, 0, energy, 0);
        smmdb_addTail(LISTNO_FOODCARD, foodObj);
        printf(" => %i. %s, charge:%i\n", food_nr, name, energy);
        food_nr++;
    }
    fclose(fp);
    printf("Total number of food cards : %i\n", food_nr);



    //3. festival card config
    if ((fp = fopen(FESTFILEPATH,"r")) == NULL)
    {
        printf("[ERROR] failed to open %s. This file should be in the same directory of SMMarble.exe.\n", FESTFILEPATH);
        return -1;
    }

    printf("\n\nReading festival card component......\n");
    while (fgets(name, MAX_CHARNAME, fp) != NULL) //read a festival card string
    {
        void* festObj;

        stripLine(name);
        if (name[0] == '\0')
            continue;

        //store the parameter set
        festObj = smmObj_genObject(name, SMMOBJ_FESTCARD, 0, 0, 0, 0);
        smmdb_addTail(LISTNO_FESTCARD, festObj);
        printf(" => %i. %s\n", festival_nr, name);
        festival_nr++;
    }
    fclose(fp);
    printf("Total number of festival cards : %i\n", festival_nr);


    //board-derived parameters (home energy, lab position)
    home_energy = smmObj_getEnergy(smmdb_getData(LISTNO_NODE, 0));
    lab_pos = -1;
    for (i = 0; i < board_nr; i++)
    {
        if (smmObj_getType(smmdb_getData(LISTNO_NODE, i)) == SMMNODE_TYPE_LABORATORY)
        {
            lab_pos = i;
            break;
        }
    }



    //opening banner
    printf("\n\n\n\n");
    printf("=======================================================================\n");
    printf("-----------------------------------------------------------------------\n");
    printf("                Sookmyung Marble !! Let's Graduate (total credit : %i)!!\n", GRADUATE_CREDIT);
    printf("-----------------------------------------------------------------------\n");
    printf("=======================================================================\n");
    printf("\n\n\n\n");


    //2. Player configuration ---------------------------------------------------------------------------------
    player_nr = 0;
    do
    {
        //input player number to player_nr
        printf("Input No. of players (1 ~ %i) :", MAX_PLAYER);
        readLine(name, MAX_CHARNAME);
        if (sscanf(name, "%i", &player_nr) != 1)
            player_nr = 0;
        if (player_nr < 1 || player_nr > MAX_PLAYER)
            printf("[WARNING] invalid player number!\n");
    }
    while (player_nr < 1 || player_nr > MAX_PLAYER);
    generatePlayers(player_nr, home_energy);



    //3. SM Marble game starts ---------------------------------------------------------------------------------
    turn = 0;
    while ((winner = isGraduated()) < 0) //is anybody graduated?
    {
        int die_result;

        //4-1. initial printing
        printPlayerStatus();

        printf("\n\nThis is %s's turn ::::", cur_player[turn].name);

        if (cur_player[turn].flag_experiment && lab_pos >= 0)
        {
            //4-2'. experiment instead of moving
            doExperiment(turn);
        }
        else
        {
            //4-2. die rolling (if not in experiment)
            die_result = rolldie(turn);
            printf("--> result : %i\n", die_result);

            //4-3. go forward
            goForward(turn, die_result);

            //graduated at home : end the game immediately
            if (isGraduated() >= 0)
                break;

            //4-4. take action at the destination node of the board
            actionNode(turn);
        }

        //4-5. next turn
        turn = (turn + 1) % player_nr;
    }


    //5. game end ---------------------------------------------------------------------------------
    //a player with enough credit arrived at home : print the lectures the player took
    winner = isGraduated();
    printf("\n\n-> %s has graduated!! (credit : %i)\n",
           cur_player[winner].name, cur_player[winner].credit);
    printGrades(winner);

    return 0;
}
