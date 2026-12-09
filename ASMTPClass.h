/*
**   Filename: ASMTPClass.h
**
**   Author: Troy E Bouchard (Wawa Kopa Saghalie - Talks to the Sky)
**   WKS Software.
**
**   DESC: H Module for Amiga SMTP C++ Class
**
**   Uses BSD sockets (Amiga bsdsocket.library)
**
**		File create 2005 - can't remember the exact date.
**
**   C++ Class SMTP Send Mail Utility.
**
**       YOU CAN DO ANYTHING WITH THIS CODE THAT YOU WANT TO DO.  JUST REMEMBER,
**       TROY E BOUCHARD WILL BEAR ABSOLUTELY NO RESPONSIBILITY FOR THE USE, 
**       MISUSE, INABILITY TO USE OR INABLITY TO UNDERSTAND ANY OR ALL PARTS OF 
**       THIS CODE.  ENJOY IT IN GOOD HEALTH.                                   
*/

#ifndef ASMTP_CLASS_H
#define ASMTP_CLASS_H

#ifdef ASMTP_AMIGA
#include <exec/types.h>
#else
typedef int BOOL;
#endif

#define SMTP_NO_SOCKET	      -1
#define SMTP_STATUS_REPLY     211
#define SMTP_HELP_MESSAGE     214
#define SMTP_SERVICE_READY    220
#define SMTP_SERVICE_CLOSE    221
#define SMTP_OK 	      250
#define SMTP_OK_FORWARD       251
#define SMTP_SEND_MAIL	      354
#define SMTP_CRASH_CLOSE      421
#define SMTP_MBOX_BUSY	      450
#define SMTP_ABORT_FAILURE    451
#define SMTP_STORAGE_FULL     452
#define SMTP_BAD_CMD_SYNTAX   500
#define SMTP_BAD_PARM_SYNTAX  501
#define SMTP_UNKNOWN_CMD      502
#define SMTP_BAD_CMD_SEQ      503
#define SMTP_UNKNOWN_PARM     504
#define SMTP_UNKNOWN_MBOX     550
#define SMTP_FORWARD_TO       551
#define SMTP_STORAGE_IS_FULL  552
#define SMTP_BAD_MBOX_SYNTAX  553
#define SMTP_TX_FAILURE       554

#define USERID_LEN 16
#define USERNAME_LEN 64
#define HOSTNAME_LEN 256
#define CMDBUF_SIZE 512
#define DATBUF_SIZE 1024

// Blocking, IPv4 SMTP client for trusted, unauthenticated relays only.
// One task/thread per instance; do not share Amiga socket bases across tasks.
class ASMTPSocket {
public:
    ASMTPSocket();
    ~ASMTPSocket();
    BOOL CreateS();
    BOOL ConnectS(const char *host, int port);
    void CloseS();
    BOOL SendMail(const char *helo, const char *from, const char *to,
                  const char *subject, const char *body);
    const char *LastError() const { return error; }
private:
    ASMTPSocket(const ASMTPSocket &);
    ASMTPSocket &operator=(const ASMTPSocket &);
    long hSocket;
    BOOL ready;
    BOOL network;
    char error[DATBUF_SIZE];
    BOOL fail(const char *message);
    BOOL writeAll(const char *data, unsigned long size);
    int reply();
    BOOL command(const char *line, int expected, int alternate = -1);
};
#endif
