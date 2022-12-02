#ifndef UACSTA_HOOK_H
#define UACSTA_HOOK_H

#include <stddef.h>

typedef int (*CSTA_INFORM_SEND)(int line, char *informBody);
typedef void (*CSTA_SIP_REG_GET)(int cstaLine, char *out, int num, size_t size);

typedef int (*CSTA_DND_GET)(int cstaLine);
typedef void (*CSTA_DND_SET)(int cstaLine, int status);

typedef int (*CSTA_FWD_NO_ANS_GET)(int cstaLine, char * destination,  size_t size, int *timeout);
typedef void (*CSTA_FWD_NO_ANS_SET)(int cstaLine, char * destination,  int timeout, int status);

typedef int (*CSTA_FWD_BUSY_GET)(int cstaLine, char *destination, size_t size);
typedef void (*CSTA_FWD_BUSY_SET)(int cstaLine, char *destination, int status);

typedef int (*CSTA_FWD_ALWAYS_GET)(int cstaLine, char *destination, size_t size);
typedef void (*CSTA_FWD_ALWAYS_SET)(int cstaLine, char *destination, int status);

typedef int (*CSTA_MWI_STAT_GET)(int cstaLine);
typedef void (*CSTA_MWI_STAT_SET)(int cstaLine, int status);

typedef int (*CSTA_MAKE_CALL)(int cstaLine, char *destNum,  int doNotPrompt, unsigned int callId);
typedef void (*CSTA_CALL_HANG_UP)(int chan);
typedef void (*CSTA_ANSWER_CALL)(int chan);
typedef void (*CSTA_HOLD_CALL)(int chan);
typedef void (*CSTA_RETRIEVE_CALL)(int chan);
typedef void (*CSTA_DEFLECT_CALL)(int chan, char *divertNum);
typedef int (*CSTA_CONSULT_CALL)(int cstaLine, int chan, char *destNum, unsigned int callId);
typedef void (*CSTA_TRANSFER_CALL)(int fromChan, int toChan);
typedef void (*CSTA_BLIND_TRANSFER_CALL)(int chan, char *transferNum);
typedef int (*CSTA_GEN_DIGIT)(int chan, char *digits);
typedef int (*CSTA_CONFERENCE_CALL)(int activeChan, int holdChan);

typedef struct UACSTA_OP
{
    CSTA_INFORM_SEND cstaInformSend;
    CSTA_SIP_REG_GET cstaSipRegGet;

    /*DND Get/Set*/
    CSTA_DND_GET cstaDndGet;
    CSTA_DND_SET cstaDndSet;

    /*Forward Get/Set*/
    CSTA_FWD_NO_ANS_GET cstaFwdNoAnsGet;
    CSTA_FWD_NO_ANS_SET cstaFwdNoAnsSet;

    CSTA_FWD_BUSY_GET cstaFwdBusyGet;
    CSTA_FWD_BUSY_SET cstaFwdBusySet;

    CSTA_FWD_ALWAYS_GET cstaFwdAlwaysGet;
    CSTA_FWD_ALWAYS_SET cstaFwdAlwaysSet;

    CSTA_MWI_STAT_GET cstaMwiGet;
    CSTA_MWI_STAT_SET cstaMwiSet;

    CSTA_MAKE_CALL cstaMakeCall;
    CSTA_CALL_HANG_UP cstaPhoneHangUp;
    CSTA_ANSWER_CALL cstaAnswerCall;
    CSTA_HOLD_CALL cstaHoldCall;
    CSTA_RETRIEVE_CALL cstaRetrieveCall;
    CSTA_DEFLECT_CALL cstaDeflectCall;
    CSTA_CONSULT_CALL cstaConsultCall;
    CSTA_TRANSFER_CALL cstaTransferCall;
    CSTA_BLIND_TRANSFER_CALL cstaBlindTransferCall;
    CSTA_GEN_DIGIT cstaGenDigit;
    CSTA_CONFERENCE_CALL cstaConferenceCall;
}UACSTA_OP, *PUACSTA_OP;


#endif

