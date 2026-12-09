"""Local protocol smoke test; no external email is sent."""
import socket
import subprocess
import threading
import queue

def run(reject=False):
    errors = queue.Queue()
    with socket.socket() as listener:
        listener.bind(("127.0.0.1", 0))
        listener.listen()
        listener.settimeout(5)
        port = listener.getsockname()[1]
        def serve():
            try:
                with listener.accept()[0] as conn:
                    conn.settimeout(5)
                    with conn.makefile("rb") as stream:
                        conn.sendall(b"220 local test\r\n")
                        def expect(line, response):
                            got = stream.readline()
                            assert got == line, (got, line)
                            conn.sendall(response)
                        expect(b"EHLO localhost\r\n", b"250-local\r\n250 OK\r\n")
                        expect(b"MAIL FROM:<sender@example.test>\r\n", b"250 OK\r\n")
                        expect(b"RCPT TO:<recipient@example.test>\r\n", b"550 denied\r\n" if reject else b"250 OK\r\n")
                        if reject:
                            assert stream.readline() == b""
                            return
                        expect(b"DATA\r\n", b"354 go ahead\r\n")
                        data = []
                        while True:
                            line = stream.readline()
                            if line == b".\r\n": break
                            assert line, "unexpected EOF"
                            data.append(line)
                        assert b"..dot test\r\n" in data
                        assert b"\r\n" in data
                        conn.sendall(b"250 queued\r\n")
                        assert stream.readline() == b"QUIT\r\n"
            except Exception as exc:
                errors.put(exc)
        thread = threading.Thread(target=serve, daemon=True)
        thread.start()
        proc = subprocess.run(["./asmtp", "127.0.0.1", str(port),
                               "sender@example.test", "recipient@example.test"],
                              capture_output=True, timeout=8)
        thread.join(6)
        assert not thread.is_alive()
        if not errors.empty(): raise errors.get()
        assert proc.returncode == (20 if reject else 0), proc.stderr

run()
run(True)
print("SMTP smoke tests passed")
