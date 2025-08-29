TEST    START   1000
FIRST   LDA     ALPHA
        ADD     BETA
        STA     GAMMA
        LDCH    CHARZ
        STCH    CHARZ
        LDA     ALPHA,X
        ADD     BETA,X
        STA     GAMMA,X

ALPHA   WORD    1
BETA    WORD    2
GAMMA   RESW    1
CHARZ   BYTE    C'ZA'
END     TEST