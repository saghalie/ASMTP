#include "ASMTPClass.h"
#include <stdio.h>
#include <stdlib.h>
#ifdef ASMTP_AMIGA
#include <proto/exec.h>
#include <exec/libraries.h>
struct Library *SocketBase = 0;
#endif
int main(int argc, char **argv) {
    if (argc != 5) {
        fprintf(stderr, "Usage: asmtp HOST PORT FROM TO\n");
        return 20;
    }
    char *end;
    long port = strtol(argv[2], &end, 10);
    if (*end || end == argv[2] || port < 1 || port > 65535) return 20;
#ifdef ASMTP_AMIGA
    SocketBase = OpenLibrary("bsdsocket.library", 4);
    if (!SocketBase) { fprintf(stderr, "Cannot open bsdsocket.library\n"); return 20; }
#endif
    int result = 20;
    {
        ASMTPSocket smtp;
        if (smtp.ConnectS(argv[1], (int)port) &&
            smtp.SendMail("localhost", argv[3], argv[4], "ASMTP test", "Hello from ASMTP!\n.dot test\n")) {
            puts("Message accepted by relay");
            result = 0;
        } else fprintf(stderr, "%s\n", smtp.LastError());
    }
#ifdef ASMTP_AMIGA
    CloseLibrary(SocketBase);
#endif
    return result;
}
