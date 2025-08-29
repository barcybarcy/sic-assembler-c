# SIC Assembler in C

## 프로젝트 개요

이 프로젝트는 C 언어로 구현된 SIC (Simplified Instructional Computer) 아키텍처를 위한 2-패스 어셈블러입니다. 어셈블리 언어로 작성된 소스 코드를 기계어로 번역하여 목적 파일(object file)을 생성합니다.

## 주요 기능

- **2-패스 어셈블러:**
    - **Pass 1:** 소스 코드를 읽어 심볼 테이블(Symbol Table)을 생성하고, 각 명령어에 주소를 할당하여 중간 파일을 생성합니다.
    - **Pass 2:** 중간 파일과 심볼 테이블을 이용하여 목적 코드(Object Code)를 생성하고, 리스팅 파일(Listing File)과 목적 파일(Object File)을 출력합니다.
- **SIC 명령어 처리:** SIC 아키텍처의 기본 명령어 세트를 지원합니다.
- **어셈블러 지시어 처리:** `START`, `END`, `BYTE`, `WORD`, `RESB`, `RESW`와 같은 주요 어셈블러 지시어를 처리합니다.
- **에러 처리:** 중복된 심볼, 정의되지 않은 심볼, 잘못된 명령어 등과 같은 에러를 감지하고 처리합니다.

## 프로젝트 구조

```
.
├── main.c              # 어셈블러의 메인 소스 코드
├── source.asm          # 입력 어셈블리 소스 파일
├── intermediate.txt    # Pass 1의 결과물인 중간 파일
├── listing.lst         # Pass 2의 결과물인 리스팅 파일
├── output.obj          # 최종 목적 파일
└── README.md           # 프로젝트 설명 파일
```

## 사용법

### 컴파일

GCC 컴파일러를 사용하여 `main.c` 파일을 컴파일합니다.

```bash
gcc main.c -o main
```

### 실행

컴파일된 실행 파일을 실행하여 `source.asm` 파일을 어셈블합니다.

```bash
./main
```

실행이 완료되면 `intermediate.txt`, `listing.lst`, `output.obj` 파일이 생성됩니다.

### 입력 및 출력

- **입력:** `source.asm` 파일에 SIC 어셈블리 코드를 작성합니다.
- **출력:**
    - `intermediate.txt`: Pass 1의 결과로, 주소가 할당된 소스 코드가 저장됩니다.
    - `listing.lst`: 어셈블리 리스팅 파일로, 소스 코드와 함께 생성된 목적 코드를 보여줍니다.
    - `output.obj`: 최종 결과물인 목적 파일입니다.

## 예제

`source.asm` 파일에 다음과 같은 코드를 작성하고 실행할 수 있습니다.

```assembly
COPY    START   1000
FIRST   STL     RETADR
CLOOP   JSUB    RDREC
        LDA     LENGTH
        COMP    ZERO
        JEQ     ENDFIL
        JSUB    WRREC
        J       CLOOP
ENDFIL  LDA     EOF
        STA     BUFFER
        LDA     THREE
        STA     LENGTH
        JSUB    WRREC
        J       @RETADR
EOF     BYTE    C'EOF'
THREE   WORD    3
ZERO    WORD    0
RETADR  RESW    1
LENGTH  RESW    1
BUFFER  RESB    4096
.
. (SUBROUTINE RDREC, WRREC)
.
```
