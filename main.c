#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

// SYMTAB
#define SYMTAB_SIZE 100
#define OPTAB_SIZE 32
#define MAX_TEXT_RECORD 30

// Data Structure
// Symbol table
typedef struct {
    char label[10];
    int address;
} Symbol;

// OPcode Table
typedef struct {
    char mnemonic[8];
    int opcode;
} Opcode;

// Global Variables
// Symbol Table and its count
Symbol symtab[SYMTAB_SIZE];
int symtab_count = 0;

// OPcode Table
Opcode optab[OPTAB_SIZE] = {
    {"ADD", 0x18},
    {"AND", 0x40},
    {"COMP", 0x28},
    {"DIV", 0x24},
    {"J", 0x3C},
    {"JEQ", 0x30},
    {"JGT", 0x34},
    {"JLT", 0x38},
    {"JSUB", 0x48},
    {"LDA", 0x00},
    {"LDCH", 0x50},
    {"LDL", 0x08},
    {"LDX", 0x04},
    {"MUL", 0x20},
    {"OR", 0x44},
    {"RD", 0xD8},
    {"RSUB", 0x4C},
    {"STA", 0x0C},
    {"STCH", 0x54},
    {"STL", 0x14},
    {"STX", 0x10},
    {"SUB", 0x1C},
    {"TD", 0xE0},
    {"TIX", 0x2C},
    {"WD", 0xDC},
    // 어셈블러 지시자
    {"START", -1},
    {"END", -1},
    {"BYTE", -1},
    {"RESW", -1},
    {"RESB", -1},
    {"WORD", -1}
};

// Variables for tracking
int LOCCTR = 0;
int startAddress = 0;
int programLength = 0;
char label[10], opcode[10], operand[10], programName[10];

// Variables for PASS2
char textRecord[200] = "";
int textRecordStart = 0;
int textRecordLength = 0;
int firstExecutableAddress = 0;
int endRecordAddress = 0;
FILE *listFile = NULL;
FILE *objFile = NULL;
int objectCode = 0;
int lineNumber = 1;
int lineAddress = 0;
int objCodeLength = 0; // Object Code의 길이 (byte 단위)

// FUnction Declarations
int P1_read_source(FILE *sourceFile);

void P1_assign_loc();

void P1_assign_sym();

int isOpcode(char *opcode);

void Pass_1(FILE *sourceFile);

void Pass_2();

FILE *Access_int_file(const char *mode);

void init_symtab();

void add_symbol(char *label, int address);

int search_symbol(char *label);

int P2_search_optab(char *mnemonic);

void P2_write_list(FILE *listFile, int lineNumber);

void P2_write_obj(FILE *objFile);

void P2_assemble_inst();

int main(void) {
    // 파일 열기
    FILE *sourceFile = fopen("source.asm", "r");

    if (!sourceFile) {
        perror("파일 열기 실패");
        return EXIT_FAILURE;
    }

    // Pass 1 실행
    Pass_1(sourceFile);

    // Pass 2 실행
    Pass_2();

    // 파일 닫기
    fclose(sourceFile);
    // 프로그램 종료
    return 0;
}

FILE *Access_int_file(const char *mode) {
    // Intermediate file

    FILE *interFile = fopen("intermediate.txt", mode);
    if (!interFile) {
        perror("중간 파일 열기 실패");
        exit(EXIT_FAILURE);
    }
    return interFile;
}

void Pass_1(FILE *sourceFile) {
    // Pass 1 (define symbols)
    // 1. Assign addresses to all statements in the program (모든 명령문에 주소를 할당함)
    // 2. Save the values (addresses) assigned to all labels for use in Pass 2 (Pass 2에서 사용할 수 있도록 모든 label에 할당된 주소를 저장함)
    // 3. Perform some processing of assembler directives (어셈블러 지시어를 처리함)// 초기 LOCCTR 설정

    FILE *interFile = Access_int_file("w");
    init_symtab();

    // START 여러번 방지
    int startDirectiveFound = 0;

    while (P1_read_source(sourceFile)) {
        // OPcode가 START일 경우 특별히 관리 NO need to call funcs (Special)
        if (strcmp(opcode, "START") == 0) {
            if (startDirectiveFound) {
                printf("Error : Multiple START");
                exit(1);
            }
            startDirectiveFound = 1;
            startAddress = (int) strtol(operand, NULL, 16);
            LOCCTR = startAddress;
            strcpy(programName, label);
            fprintf(interFile, "%04X\t%-10s\t%-10s\t%-10s\n", LOCCTR, label, opcode, operand);
        } else {
            fprintf(interFile, "%04X\t%-10s\t%-10s\t%-10s\n", LOCCTR, label, opcode, operand);
            P1_assign_sym();
            P1_assign_loc();
        }
    }
    // CHECK START MISSING
    if (!startDirectiveFound) {
        printf("Error: No START directive Found!");
        exit(1);
    }
    programLength = LOCCTR - startAddress;
    fclose(interFile);
}

void init_symtab() {
    symtab_count = 0;
}

int P1_read_source(FILE *sourceFile) {
    // 소스 코드에서 한 줄 읽기
    // 레이블, 명령어, 오퍼랜드로 분리
    char line[100];
    while (1) {
        if (!fgets(line, sizeof(line), sourceFile)) {
            // End of File
            return 0;
        }

        // 반복하니까 Initialize label, opcode, and operand
        label[0] = '\0';
        opcode[0] = '\0';
        operand[0] = '\0';
        line[strcspn(line, "\n")] = '\0';

        char *trimmedLine = line;

        // 선행 공백 제거
        while (isspace((unsigned char)*trimmedLine)) {
            trimmedLine++;
        }

        // 빈 줄이나 주석인지 확인
        if (trimmedLine[0] == '\0' || trimmedLine[0] == '#') {
            continue; // 다음 라인으로 이동
        }
        // Tokenize the line
        char *token;
        int numTokens = 0;
        token = strtok(trimmedLine, " \t");

        while (token != NULL) {
            numTokens++;
            // First token
            if (numTokens == 1) {
                if (isOpcode(token)) {
                    strcpy(opcode, token);
                } else {
                    strcpy(label, token);
                }
            } else if (numTokens == 2) {
                if (opcode[0] == '\0') {
                    // If label was assigned
                    strcpy(opcode, token);
                } else {
                    strcpy(operand, token);
                }
            } else if (numTokens == 3) {
                strcpy(operand, token);
            } else {
                strcat(operand, " ");
                strcat(operand, token);
            }
            token = strtok(NULL, " \t");
        }

        // If no tokens were found, skip processing
        if (numTokens == 0) {
            continue;
        }

        // Successfully read a line
        return 1;
    }
}

void P1_assign_loc() {
    // 명령어에 따른 LOCCTR 증가
    // START 지시어일 경우 시작 주소 설정
    // strcmp = string compare, and if two string equal, result 0;
    // strtol = converts it to a long integer
    if (strcmp(opcode, "START") == 0) {
        // already directively handled
    } else if (strcmp(opcode, "WORD") == 0) {
        LOCCTR += 3;
    } else if (strcmp(opcode, "RESW") == 0) {
        // atoi = string to int (ASCII to Integer)
        LOCCTR += 3 * atoi(operand);
    } else if (strcmp(opcode, "RESB") == 0) {
        LOCCTR += atoi(operand);
    } else if (strcmp(opcode, "BYTE") == 0) {
        // Character
        if (operand[0] == 'C') {
            // delete C,',' -> -3
            LOCCTR += strlen(operand) - 3;
        } else if (operand[0] == 'X') {
            // 0x -> 1자리수에 4bit -> divide by 2
            // also delete X,','
            LOCCTR += (strlen(operand) - 3) / 2;
        } else {
            printf("Error : Invalid operation code %s\n", opcode);
            exit(1);
        }
    } else if (strcmp(opcode, "END") == 0) {
    } else if (isOpcode(opcode)) {
        LOCCTR += 3;
    } else if (strlen(opcode) == 0 && strlen(operand) == 0) {
        //빈 line
    } else {
        perror("Wrong OPCODE!");
        exit(1);
    }
}

void P1_assign_sym() {
    // 레이블이 있을 경우
    // 중복 확인 후 심볼 테이블에 추가
    if (strlen(label) > 0) {
        // Symbol duplicate error
        if (search_symbol(label) != -1) {
            printf("Error : Duplicate Symbol %s\n", label);
            exit(1);
        }
        add_symbol(label, LOCCTR);
    }
}

int isOpcode(char *token) {
    if (strlen(token) == 0) {
        //Empty string
        return 0;
    }
    for (int i = 0; i < OPTAB_SIZE; i++) {
        if (strcmp(optab[i].mnemonic, token) == 0) {
            return 1;
        }
    }
    // Not valid opcode
    return 0;
}

void add_symbol(char *label, int address) {
    // Overflow Error
    if (symtab_count >= SYMTAB_SIZE) {
        printf("Error : Symbol table overflow Error!");
        exit(1);
    }
    strcpy(symtab[symtab_count].label, label);
    symtab[symtab_count].address = address;
    symtab_count++;
}

// return symtab index
int search_symbol(char *label) {
    for (int i = 0; i < symtab_count; i++) {
        if (strcmp(symtab[i].label, label) == 0)
            // symbol index num
            return i;
    }
    // symbol not found
    return -1;
}

void Pass_2() {
    // Pass 2 (assemble instructions and generate object program)
    // 1.Assemble instructions (translating operation codes and looking up addresses) (명령어를 조립함)
    // 2.Generate data values defined by BYTE, WORD, etc.(데이터 포맷 지시어에 따른 데이터 값을 생성함)
    // 3.Perform processing of assembler directives not done during Pass 1(Pass 1동안에 처리가 안된 어셈블러 지시어를 처리함)
    // 4.Write the object program and the assembly listing(목적 프로그램과 어셈블리 리스트를 작성함)
    // 중간 파일 열기
    // 각 레코드에 대해 반복

    FILE *interFile = Access_int_file("r");
    // assembly listing
    FILE *listFile = fopen("listing.lst", "w");
    // obj file
    FILE *objFile = fopen("output.obj", "w");

    // 파일 못읽을 시
    if (!listFile || !objFile) {
        perror("Failed to open listing file");
        exit(1);
    }
    // RECORD
    // H^프로그램명^시작주소^프로그램길이
    // T^시작주소^길이^기계어코드...
    // E^첫실행주소

    // 헤더 레코드 작성
    // PASS1 으로부터 마지막 라인의 주소가 LOCCTR에 저장되어 있을 듯
    fprintf(objFile, "H^%s^%06X^%06X\n", programName, startAddress, programLength);

    // Initialize variables
    textRecord[0] = '\0';
    textRecordStart = 0;
    textRecordLength = 0;
    // END RECORD에 first executable address 들어가야한다.
    firstExecutableAddress = -1;

    char line[100];
    // for listing file 라인넘버 추적

    LOCCTR = startAddress;
    lineNumber = 1;


    // Read each line from the intermediate file
    while (fgets(line, sizeof(line), interFile)) {
        // Remove newline character
        line[strcspn(line, "\n")] = '\0';

        // Initialize label, opcode, and operand
        label[0] = '\0';
        opcode[0] = '\0';
        operand[0] = '\0';
        // interfile format = Address label opcode operand!
        int tokens = sscanf(line, "%x %s %s %s", &lineAddress, label, opcode, operand);

        // Label 없을 경우
        if (tokens == 4) {

        } else if (tokens == 3) {
            strcpy(operand, opcode);
            strcpy(opcode, label);
            label[0] = '\0';
        } // token 두개일 때
        else if (tokens == 2) {
            strcpy(opcode, label);
            label[0] = '\0';
        } else {
            printf("Error: INvalid line format in intermediate file at line %d\n", lineNumber);
            exit(1);
        }

        printf("%x %s %s %s\n", lineAddress, label, opcode, operand);
        fflush(stdout);
        LOCCTR = lineAddress;

        P2_assemble_inst();
        P2_write_list(listFile, lineNumber);
        P2_write_obj(objFile);
        lineNumber++;

        if (firstExecutableAddress == -1 && objectCode != -1 && strcmp(opcode, "END") != 0) {
            firstExecutableAddress = LOCCTR;
        }
    }
    // 만약 remaining text record 남아 있으면
    if (textRecordLength > 0) {
        fprintf(objFile, "T^%06X^%02X%s\n", textRecordStart, textRecordLength / 2, textRecord);
    }

    // End record 작성
    // 만약 excutable command가 없을 경우... (예외)
    if (firstExecutableAddress == -1) {
        firstExecutableAddress = startAddress;
    }
    fprintf(objFile, "E^%06X\n", firstExecutableAddress);

    fclose(interFile);
    fclose(listFile);
    fclose(objFile);
}

void P2_assemble_inst() {
    objectCode = -1; // Default value indicating no object code generated
    objCodeLength = 0;

    int opcodeValue = P2_search_optab(opcode);
    if (opcodeValue != -1) {
        //유효한 명령어인 경우
        int operandAddress = 0;
        int isIndexed = 0;
        if (strlen(operand) > 0) {
            char tempOperand[30];
            strcpy(tempOperand, operand);

            // Check for indexed addressing
            // strchr => 첫번째 , 문자의 주소(포인터)
            // commaPos은 comma가 나온 위치
            char *commaPos = strchr(tempOperand, ',');
            if (commaPos != NULL) {
                // 콤마 없애기
                *commaPos = '\0';
                //Index Mode
                isIndexed = 1;
            }
            int symIndex = search_symbol(tempOperand);
            if (symIndex != -1) {
                operandAddress = symtab[symIndex].address;
            } else {
                printf("Error : Undefined symbol '%s' at address %04X\n", tempOperand, LOCCTR);
                exit(EXIT_FAILURE);
            }

            // Set x bit for indexed addressing
            if (isIndexed) {
                // 최상위 비트 1
                operandAddress += 0x8000;
            }

            // Generate object Code
            objectCode = (opcodeValue << 16) | (operandAddress & 0xFFFF);
            objCodeLength = 3;
        }
    } else if (strcmp(opcode, "BYTE") == 0) {
        // Handle BYTE directive
        if (operand[0] == 'C' && operand[1] == '\'') {

            char tempOperand[30];
            strcpy(tempOperand, operand);

            // C'EX' 이런식으로 operand 될 때
            char *start = tempOperand + 2;
            // 끝 ' 나오는 address
            char *end = strchr(start, '\'');
            if (end == NULL) {
                // 끝 ' 없을때
                printf("Error : Invalid operand '%s' for BYTE at address %04X\n", operand, LOCCTR);
                exit(EXIT_FAILURE);
            }
            *end = '\0';
            int len = end - start;
            objCodeLength = len;
            objectCode = 0;
            for (char *c = start; *c != '\0'; c++) {
                // 왼쪽으로 2칸 옮기고, char 아스키코드 하위 2칸에 합성
                objectCode = (objectCode << 8) | (*c & 0xFF);
            }
        } else if (operand[0] == 'X' && operand[1] == '\'') {

            char tempOperand[30];
            strcpy(tempOperand, operand);

            // Handling Hexadecimal
            char *start = tempOperand + 2;
            char *end = strchr(start, '\'');
            if (end == NULL) {
                printf("Error : Invalid operand '%s' for BYTE at address %04X\n", operand, LOCCTR);
                exit(EXIT_FAILURE);
            }
            *end = '\0';
            int len = strlen(start);
            if (len % 2 != 0) {
                printf("Error : Invalid hex string length in operand '%s' at address %04X\n", operand, LOCCTR);
                exit(EXIT_FAILURE);
            }
            objectCode = (int) strtol(start, NULL, 16);
            objCodeLength = len / 2;
        } else {
            printf("Error: Invalid operand '%s' for BYTE at address %04X\n", operand, LOCCTR);
            exit(EXIT_FAILURE);
        }
    } else if (strcmp(opcode, "WORD") == 0) {
        // Handle WORD directively
        // 3byte
        objectCode = atoi(operand) & 0xFFFFFF;
        objCodeLength = 3;
    } else if (strcmp(opcode, "RESW") == 0 || strcmp(opcode, "RESB") == 0 || strcmp(opcode, "END") == 0 ||
               strcmp(opcode, "START") == 0) {
        // objectcode를 만들 필요가 없다.
        // 공간을 비워두면 됌
        objectCode = -1;
        objCodeLength = 0;
    } else {
        printf("Error: Invalid opcode '%s' at address %04X\n", opcode, LOCCTR);
        exit(EXIT_FAILURE);
    }
}

void P2_write_list(FILE *listFile, int lineNumber) {
    // 리스팅 파일에 소스 코드와 객체 코드 출력
    // line은 intermediate file 라인
    char objCodeStr[20] = "";
    if (objectCode != -1) {
        sprintf(objCodeStr, "%0*X", objCodeLength * 2, objectCode);
    }

    // 원하는 열(column) 형식으로 출력
    fprintf(listFile, "%-4d\t%04X\t%-6s\t%-4X\t%-10s\t%-10s\t%-10s\n",
            lineNumber, LOCCTR, objCodeStr, LOCCTR, label, opcode, operand);
}


int P2_search_optab(char *mnemonic) {
    // 명령어 테이블에서 검색하여 opcode 반환
    for (int i = 0; i < OPTAB_SIZE; i++) {
        if (strcmp(mnemonic, optab[i].mnemonic) == 0) {
            return optab[i].opcode;
        }
    }
    return -1;
}

void P2_write_obj(FILE *objFile) {
    // 텍스트 레코드 생성
    // 출력 파일에 기록
    if (objectCode != -1) {
        char objCodeStr[10];
        //자리수 동적으로 지정
        sprintf(objCodeStr, "%0*X", objCodeLength * 2 ,objectCode);

        // If text record is empty
        if (textRecordLength == 0) {
            textRecordStart = LOCCTR;
            strcpy(textRecord, "");
        }

        // Check if adding the object code would exceed the maximum text record
        if ((textRecordLength + objCodeLength) > MAX_TEXT_RECORD) {
            // Write current text record to file
            fprintf(objFile, "T^%06X^%02X%s\n", textRecordStart, textRecordLength, textRecord);

            // Reset text record
            textRecordLength = 0;
            textRecord[0] = '\0';
            textRecordStart = LOCCTR;
        }
        // strcat -> 문자열 이어 붙이기
        strcat(textRecord, "^");
        strcat(textRecord, objCodeStr);
        textRecordLength += objCodeLength;
    } else {
        // When objectCode is -1, it means it's a directive like RESW or RESB
        if (textRecordLength > 0) {
            // Write current text record to file
            fprintf(objFile, "T^%06X^%02X%s\n", textRecordStart, textRecordLength / 2, textRecord);
            // Reset text record
            textRecordLength = 0;
            textRecord[0] = '\0';
        }
    }
}
