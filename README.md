# ASMTP
C++ Amiga SMTP Class

Source code for the Amiga SMTP module for use as a reference for developers.

This is a program for time.  I am Just learning about C++ and this is one of my first attempts.

## Development build

This revision targets classic AmigaOS 3.1 with the m68k-amigaos GCC toolchain and bsdsocket.library v4. The application owns SocketBase and must keep it open until all ASMTPSocket objects are destroyed.

    make amiga
    make test

The second command builds and tests on Linux with a local mock SMTP server, without sending real mail. Both builds require verification on the target toolchain.

Amiga example (replace addresses and relay with your own authorized test values):

    ASMTP 192.168.1.10 25 sender@example.test recipient@example.test

ConnectS opens the connection and checks the SMTP greeting. SendMail takes a HELO name, bare sender and recipient addresses, subject and ASCII body. It closes the connection after the transaction. LastError provides diagnostic information. Return values are boolean.

**Limitations:** IPv4 only, one recipient, blocking operations without explicit deadlines, no TLS, no authentication, no MIME or attachments. Use only with a trusted local test relay. Do not use for credentials or sensitive messages. A successful return means the relay accepted the message, not that final delivery occurred. A disconnect after DATA can leave delivery status uncertain. AmiSSL integration and Amiga runtime testing remain future work.
