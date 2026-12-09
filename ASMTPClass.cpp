/*
**   Filename: ASMTPClass.cpp
**
**   Author: Troy E Bouchard (Wawa Kopa Saghalie - Talks to the Sky)
**   WKS Software.
**
**   DESC: C Module for Amiga SMTP C++ Class
**
**   C++ Class SMTP Send Mail Utility.
**
**   Uses BSD sockets (Amiga bsdsocket.library)
**
**		File created 2005 - can't remember the exact date.
**
**       YOU CAN DO ANYTHING WITH THIS CODE THAT YOU WANT TO DO.  JUST REMEMBER,
**       TROY E BOUCHARD WILL BEAR ABSOLUTELY NO RESPONSIBILITY FOR THE USE, 
**       MISUSE, INABILITY TO USE OR INABLITY TO UNDERSTAND ANY OR ALL PARTS OF 
**       THIS CODE.  ENJOY IT IN GOOD HEALTH.                                   
*/

#include "ASMTPClass.h"
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netdb.h>
#ifdef ASMTP_AMIGA
#include <proto/exec.h>
#include <proto/bsdsocket.h>
// Application owns SocketBase; see example.cpp.
#else
#include <unistd.h>
#include <arpa/inet.h>
#endif

ASMTPSocket::ASMTPSocket() : hSocket(-1), ready(0), network(0) {
    error[0] = 0;
}
ASMTPSocket::~ASMTPSocket() { CloseS(); }
BOOL ASMTPSocket::fail(const char *message) {
    snprintf(error, sizeof(error), "%s", message);
    return 0;
}
BOOL ASMTPSocket::CreateS() {
    CloseS();
    error[0] = 0;
#ifdef ASMTP_AMIGA
    if (!SocketBase) return fail("bsdsocket.library is not open");
#endif
    hSocket = socket(AF_INET, SOCK_STREAM, 0);
    if (hSocket < 0) return fail("Socket allocation failed");
    network = 1;
    return 1;
}
void ASMTPSocket::CloseS() {
    if (hSocket >= 0) {
        shutdown(hSocket, 2);
#ifdef ASMTP_AMIGA
        CloseSocket(hSocket);
#else
        close(hSocket);
#endif
    }
    hSocket = -1;
    ready = network = 0;
}
BOOL ASMTPSocket::ConnectS(const char *host, int port) {
    CloseS();
    error[0] = 0;
    if (!host || !*host || port < 1 || port > 65535)
        return fail("Invalid host or port");
    if (!CreateS()) return 0;
    struct hostent *entry = gethostbyname(host);
    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    if (!entry || entry->h_addrtype != AF_INET ||
        entry->h_length != sizeof(addr.sin_addr) ||
        !entry->h_addr_list || !entry->h_addr_list[0]) {
        CloseS();
        return fail("IPv4 hostname resolution failed");
    }
#ifdef ASMTP_AMIGA
    addr.sin_len = sizeof(addr);
#endif
    addr.sin_family = AF_INET;
    addr.sin_port = htons((unsigned short)port);
    memcpy(&addr.sin_addr, entry->h_addr_list[0], sizeof(addr.sin_addr));
    if (connect(hSocket, (struct sockaddr *)&addr, sizeof(addr)) != 0) {
        CloseS();
        return fail("TCP connection failed");
    }
    if (reply() != 220) {
        CloseS();
        return fail("SMTP greeting failed (expected 220)");
    }
    ready = 1;
    return 1;
}
BOOL ASMTPSocket::writeAll(const char *data, unsigned long size) {
    while (size) {
        long n = send(hSocket, data, size > 4096 ? 4096 : size,
#ifdef MSG_NOSIGNAL
                      MSG_NOSIGNAL
#else
                      0
#endif
        );
        if (n <= 0) return fail("Socket write failed");
        data += n;
        size -= n;
    }
    return 1;
}
int ASMTPSocket::reply() {
    int expected = -1;
    for (int lines = 0; lines < 100; ++lines) {
        char line[DATBUF_SIZE];
        unsigned int n = 0;
        for (;;) {
            char ch;
            if (recv(hSocket, &ch, 1, 0) != 1) {
                fail("Socket read failed or server disconnected");
                return -1;
            }
            if (n >= sizeof(line)-1) {
                fail("SMTP reply too long");
                return -1;
            }
            line[n++] = ch;
            if (ch == '\n') break;
        }
        line[n] = 0;
        if (n < 5 || line[n-2] != '\r' ||
            line[0] < '2' || line[0] > '5' ||
            line[1] < '0' || line[1] > '9' ||
            line[2] < '0' || line[2] > '9') {
            fail("Malformed SMTP response");
            return -1;
        }
        int code = (line[0]-'0')*100 + (line[1]-'0')*10 + line[2]-'0';
        if (expected < 0) expected = code;
        if (code != expected) {
            fail("Inconsistent multiline SMTP response");
            return -1;
        }
        if (line[3] == '-' ) continue;
        if (line[3] != ' ' && line[3] != '\r') {
            fail("Malformed SMTP response separator");
            return -1;
        }
        snprintf(error, sizeof(error), "%s", line);
        return code;
    }
    fail("Too many SMTP reply lines");
    return -1;
}
BOOL ASMTPSocket::command(const char *line, int expected, int alternate) {
    if (!writeAll(line, strlen(line))) return 0;
    int code = reply();
    return code >= 0 && (code == expected || code == alternate);
}
static bool safeField(const char *s, unsigned long max, bool address) {
    if (!s || strlen(s) > max || (address && !*s)) return false;
    for (; *s; ++s) {
        unsigned char ch = (unsigned char)*s;
        if (ch < 32 || ch >= 127 || (address && (ch == '<' || ch == '>' || ch == ' ')))
            return false;
    }
    return true;
}
BOOL ASMTPSocket::SendMail(const char *helo, const char *from, const char *to,
                           const char *subject, const char *body) {
    if (!ready) return fail("No SMTP connection");
    if (!safeField(helo, 255, true) || !safeField(from, 254, true) ||
        !safeField(to, 254, true) || !safeField(subject, 450, false) || !body)
        return fail("Invalid SMTP message fields");
    unsigned int length = 0;
    for (const char *p = body; *p; ++p) {
        unsigned char ch = (unsigned char)*p;
        if (ch == '\r' || ch == '\n') length = 0;
        else if ((ch < 32 && ch != '\t') || ch >= 127 || ++length > 998)
            return fail("Body must be ASCII with lines of at most 998 characters");
    }
    char line[1024];
    snprintf(line, sizeof(line), "EHLO %s\r\n", helo);
    if (!writeAll(line, strlen(line))) { CloseS(); return 0; }
    int code = reply();
    if (code == 500 || code == 502 || code == 504) {
        snprintf(line, sizeof(line), "HELO %s\r\n", helo);
        if (!command(line, 250)) { CloseS(); return 0; }
    } else if (code != 250) { CloseS(); return 0; }
    snprintf(line, sizeof(line), "MAIL FROM:<%s>\r\n", from);
    if (!command(line, 250)) { CloseS(); return 0; }
    snprintf(line, sizeof(line), "RCPT TO:<%s>\r\n", to);
    if (!command(line, 250, 251)) { CloseS(); return 0; }
    if (!command("DATA\r\n", 354)) { CloseS(); return 0; }
    snprintf(line, sizeof(line), "From: <%s>\r\nTo: <%s>\r\nSubject: %s\r\n\r\n", from, to, subject);
    if (!writeAll(line, strlen(line))) { CloseS(); return 0; }
    bool start = true;
    for (const char *p = body; *p; ++p) {
        if (*p == '\r' || *p == '\n') {
            if (*p == '\r' && p[1] == '\n') ++p;
            if (!writeAll("\r\n", 2)) { CloseS(); return 0; }
            start = true;
        } else {
            if (start && *p == '.' && !writeAll(".", 1)) { CloseS(); return 0; }
            if (!writeAll(p, 1)) { CloseS(); return 0; }
            start = false;
        }
    }
    if (!start && !writeAll("\r\n", 2)) { CloseS(); return 0; }
    if (!command(".\r\n", 250)) { CloseS(); return 0; }
    // Once accepted, QUIT failure must not cause duplicate delivery.
    writeAll("QUIT\r\n", 6);
    CloseS();
    error[0] = 0;
    return 1;
}
