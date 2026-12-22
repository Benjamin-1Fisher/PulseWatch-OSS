#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <windows.h>
#include <shellapi.h>
#include <bcrypt.h>
typedef SOCKET Socket;
typedef int AddrLen;
#define close_socket closesocket
#define BAD INVALID_SOCKET
#else
#include <arpa/inet.h>
#include <signal.h>
#include <sys/select.h>
#include <sys/time.h>
#include <unistd.h>
#include <fcntl.h>
typedef int Socket;
typedef socklen_t AddrLen;
#define close_socket close
#define BAD (-1)
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "memory.h"
#include "metric.h"
#include "page.h"

static bool launch(const char *url) {
#ifdef _WIN32
    return (INT_PTR)ShellExecuteA(NULL, "open", url, NULL, NULL, SW_SHOWNORMAL) > 32;
#else
    pid_t pid = fork();
    if (pid < 0) return false;
    if (!pid) {
#ifdef __APPLE__
        execl("/usr/bin/open", "open", url, (char *)NULL);
#else
        execlp("xdg-open", "xdg-open", url, (char *)NULL);
#endif
        _exit(1);
    }
    return true;
#endif
}

static bool nonce(char *text) {
    unsigned char bytes[16];
#ifdef _WIN32
    if (BCryptGenRandom(NULL, bytes, sizeof bytes, BCRYPT_USE_SYSTEM_PREFERRED_RNG)) return false;
#else
    FILE *file = fopen("/dev/urandom", "rb");
    if (!file) return false;
    size_t n = fread(bytes, 1, sizeof bytes, file);
    fclose(file);
    if (n != sizeof bytes) return false;
#endif
    for (size_t i = 0; i < sizeof bytes; ++i)
        snprintf(text + 2*i, 3, "%02x", bytes[i]);
    return true;
}

static bool write_all(Socket client, const char *data) {
    int left = (int)strlen(data);
    while (left) {
        int n = send(client, data, left, 0);
        if (n <= 0) return false;
        data += n;
        left -= n;
    }
    return true;
}

static void reply(Socket client, int status, const char *type, const char *body) {
    char header[640];
    snprintf(header, sizeof header, "HTTP/1.1 %d %s\r\nContent-Type: %s; charset=utf-8\r\n"
        "Content-Length: %zu\r\nConnection: close\r\nCache-Control: no-store\r\n"
        "Referrer-Policy: no-referrer\r\nX-Content-Type-Options: nosniff\r\n"
        "Content-Security-Policy: default-src 'none'; script-src 'unsafe-inline'; "
        "style-src 'unsafe-inline'; connect-src 'self'; frame-ancestors 'none'; base-uri 'none'\r\n\r\n",
        status, status == 200 ? "OK" : "Error", type, strlen(body));
    if (write_all(client, header)) write_all(client, body);
}

typedef enum { REQUEST_IGNORE, REQUEST_ACTIVE, REQUEST_STOP } Action;

static Action handle(Socket client, const char *prefix, const char *host) {
#ifdef _WIN32
    DWORD timeout = 500;
#else
    struct timeval timeout = {0, 500000};
#endif
    setsockopt(client, SOL_SOCKET, SO_RCVTIMEO, (const char *)&timeout, sizeof timeout);
    setsockopt(client, SOL_SOCKET, SO_SNDTIMEO, (const char *)&timeout, sizeof timeout);
    char request[8192] = {0}, method[8], path[128];
    int used = 0;
    for (int i = 0; i < 8 && !strstr(request, "\r\n\r\n"); i++) {
        int n = recv(client, request + used, (int)sizeof request - used - 1, 0);
        if (n <= 0) return REQUEST_IGNORE;
        used += n;
    }
    char *end = strstr(request, "\r\n\r\n");
    if (!end) return REQUEST_IGNORE;
    end[2] = 0;
    if (sscanf(request, "%7s %127s", method, path) != 2 ||
        !strstr(request, host) || strncmp(path, prefix, strlen(prefix))) goto reject;
    const char *route = path + strlen(prefix);
    if (!strcmp(method, "POST") && !strcmp(route, "quit")) {
        reply(client, 200, "text/plain", "OK");
        return REQUEST_STOP;
    }
    if (strcmp(method, "GET")) goto reject;
    if (!*route) {
        reply(client, 200, "text/html", (const char *)page);
    } else if (!strcmp(route, "ping")) {
        reply(client, 200, "text/plain", "OK");
    } else if (!strncmp(route, "ram?t=", 6)) {
        const char *digits = route + 6;
        if (!*digits || strlen(digits) > 3 || digits[strspn(digits, "0123456789")]) goto reject;
        Metric ram = {"RAM", 0, atoi(digits)};
        if (ram.threshold > 100) goto reject;
        Memory m;
        if (!collect(&m) || !percentage(&m, &ram.value)) {
            reply(client, 503, "application/json", "{}");
            return REQUEST_ACTIVE;
        }
        char body[512];
        snprintf(body, sizeof body, "{\"total\":%llu,\"available\":%llu,\"percent\":%.6f,"
            "\"warning\":%s,\"system\":\"%s\",\"source\":\"%s\",\"uptime\":%llu,\"time\":%lld}",
            (unsigned long long)m.total, (unsigned long long)m.available, ram.value,
            getStatus(&ram) == STATUS_WARNING ? "true" : "false", m.system, m.source,
            (unsigned long long)m.uptime, (long long)time(NULL));
        reply(client, 200, "application/json", body);
    } else goto reject;
    return REQUEST_ACTIVE;
reject:
    reply(client, 404, "text/plain", "Unknown request");
    return REQUEST_IGNORE;
}

static int serve(Socket server, bool headless) {
    struct sockaddr_in addr = {0};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    AddrLen len = sizeof addr;
    if (bind(server, (struct sockaddr *)&addr, len) || listen(server, 8) ||
        getsockname(server, (struct sockaddr *)&addr, &len)) return 1;
    char token[33], prefix[40], url[100], host[64];
    if (!nonce(token)) return 1;
    unsigned port = ntohs(addr.sin_port);
    snprintf(prefix, sizeof prefix, "/%s/", token);
    snprintf(url, sizeof url, "http://127.0.0.1:%u%s", port, prefix);
    snprintf(host, sizeof host, "\r\nHost: 127.0.0.1:%u\r\n", port);
    if (headless) {
        puts(url);
        fflush(stdout);
    } else if (!launch(url)) return 1;
    time_t last = time(NULL);
    while (difftime(time(NULL), last) < 90) {
        fd_set read_set;
        FD_ZERO(&read_set);
        FD_SET(server, &read_set);
        struct timeval delay = {1, 0};
#ifdef _WIN32
        int ready = select(0, &read_set, NULL, NULL, &delay);
#else
        int ready = select(server + 1, &read_set, NULL, NULL, &delay);
#endif
        if (ready < 0) return 1;
        if (!ready) continue;
        Socket client = accept(server, NULL, NULL);
        if (client == BAD) continue;
        Action action = handle(client, prefix, host);
        close_socket(client);
        if (action == REQUEST_STOP) break;
        if (action == REQUEST_ACTIVE) last = time(NULL);
    }
    return 0;
}

int main(int argc, char **argv) {
#ifdef _WIN32
    WSADATA data;
    if (WSAStartup(MAKEWORD(2,2), &data)) return 1;
#else
    signal(SIGPIPE, SIG_IGN);
    signal(SIGCHLD, SIG_IGN);
#endif
    Socket server = socket(AF_INET, SOCK_STREAM, 0);
    bool headless = argc == 2 && !strcmp(argv[1], "--headless");
    int code = 1;
    if (server != BAD) {
#ifndef _WIN32
        if (!headless) {
            /* The browser must never inherit our listening socket. */

            if (fcntl(server, F_SETFD, FD_CLOEXEC) < 0) return 1;
        }
#endif
        code = serve(server, headless);
        close_socket(server);
    }
#ifdef _WIN32
    WSACleanup();
    if (code && !headless) MessageBoxA(NULL, "Cannot start local dashboard.", "PulseWatch", MB_ICONERROR);
#endif
    return code;
}

