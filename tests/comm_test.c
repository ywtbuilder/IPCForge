// Compile this file alone. Use real Win32 endpoints, with deterministic
// short reads/writes and per-process names isolated from the interactive demo.
#include <winsock2.h>
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>

#define CHECK(cond) do { if (!(cond)) { \
    fprintf(stderr, "FAILED at line %d: %s\n", __LINE__, #cond); exit(1); \
} } while (0)

#define COMM_ENDPOINTS_DEFINED
#define SOCKET_PORT port
#define SOCKET_BIND_ADDR htonl(INADDR_LOOPBACK)
#define SHARED_MEM_NAME mappingName
#define SHARED_MUTEX_NAME mutexName
#define SHARED_EVENT_NAME eventName
#define PIPE_NAME pipeName
#define MAILSLOT_NAME mailName

static unsigned short port;
static wchar_t mappingName[80], mutexName[80], eventName[80], pipeName[80], mailName[80];
static HANDLE ready;
static const char* expected;
static int printed;
static int splitPipe;
static int dropTerminator;

static HANDLE NotifyReady(HANDLE h) {
    CHECK(h != NULL && h != INVALID_HANDLE_VALUE);
    CHECK(SetEvent(ready));
    return h;
}

static int ListenLocal(SOCKET s, int backlog) {
    struct sockaddr_in address;
    int len = sizeof(address);
    CHECK(listen(s, backlog) == 0);
    CHECK(getsockname(s, (struct sockaddr*)&address, &len) == 0);
    port = ntohs(address.sin_port);
    CHECK(SetEvent(ready));
    return 0;
}

static int ShortSend(SOCKET s, const char* data, int len, int flags) {
    if (dropTerminator && len == 1) {
        return 0;
    }
    return send(s, data, min(len - dropTerminator, 127), flags);
}

static BOOL ShortWrite(HANDLE h, const void* data, DWORD len, DWORD* written, OVERLAPPED* ov) {
    if (dropTerminator && len == 1) {
        *written = 0;
        return TRUE;
    }
    len -= dropTerminator;
    return WriteFile(h, data, splitPipe ? min(len, 127) : len, written, ov);
}

static void CheckOutput(const char* format, ...) {
    if (strstr(format, "%s") != NULL) {
        va_list ap;
        va_start(ap, format);
        const char* text = va_arg(ap, char*);
        CHECK(expected != NULL && strcmp(text, expected) == 0);
        va_end(ap);
        ++printed;
    }
}

#define printf CheckOutput
#define listen ListenLocal
#define send ShortSend
#define recv(s, buf, len, flags) recv(s, buf, min(len, 113), flags)
#define CreateEventW(...) NotifyReady(CreateEventW(__VA_ARGS__))
#define CreateNamedPipeW(...) NotifyReady(CreateNamedPipeW(__VA_ARGS__))
#define CreateMailslotW(...) NotifyReady(CreateMailslotW(__VA_ARGS__))
#define WriteFile ShortWrite
#define ReadFile(h, buf, len, n, ov) ReadFile(h, buf, splitPipe ? min(len, 113) : (len), n, ov)
#include "../comm/comm.c"
#undef printf
#undef listen
#undef send
#undef recv
#undef CreateEventW
#undef CreateNamedPipeW
#undef CreateMailslotW
#undef WriteFile
#undef ReadFile

typedef int (*Sender)(const char*);
typedef int (*Receiver)(void);

static char data[MESSAGE_BUFFER_SIZE + 1];

static DWORD WINAPI Receive(void* arg) {
    return (DWORD)(*(Receiver*)arg)();
}

static void RoundTrip(Sender sendMessage, Receiver receiveMessage, const char* message, int truncate) {
    CHECK(ResetEvent(ready));
    port = 0;
    splitPipe = sendMessage == StartPipeSender;
    dropTerminator = truncate;
    printed = 0;
    expected = truncate ? NULL : message;
    HANDLE thread = CreateThread(NULL, 0, Receive, &receiveMessage, 0, NULL);
    CHECK(thread != NULL);
    CHECK(WaitForSingleObject(ready, 5000) == WAIT_OBJECT_0);
    if (message[0] == '\0') {
        // A rejected write must leave this receiver waiting for a valid message.
        size_t limit = sendMessage == StartSharedMemorySender ? SHARED_BUFFER_SIZE : MESSAGE_BUFFER_SIZE;
        CHECK(sendMessage(data + MESSAGE_BUFFER_SIZE - limit) != 0);
    }
    CHECK((sendMessage(message) != 0) == truncate);
    CHECK(WaitForSingleObject(thread, 10000) == WAIT_OBJECT_0);
    DWORD status;
    CHECK(GetExitCodeThread(thread, &status));
    CHECK((status != 0) == truncate);
    CHECK(printed == !truncate);
    CloseHandle(thread);
}

static void CheckUnterminatedMapping(void) {
    HANDLE mapping = CreateFileMappingW(INVALID_HANDLE_VALUE, NULL, PAGE_READWRITE,
                                        0, SHARED_BUFFER_SIZE, mappingName);
    CHECK(mapping != NULL);
    void* view = MapViewOfFile(mapping, FILE_MAP_WRITE, 0, 0, SHARED_BUFFER_SIZE);
    CHECK(view != NULL);
    memset(view, 'X', SHARED_BUFFER_SIZE);
    HANDLE event = CreateEventW(NULL, TRUE, TRUE, eventName);
    CHECK(event != NULL);
    expected = NULL;
    CHECK(StartSharedMemoryReceiver() != 0);
    CloseHandle(event);
    UnmapViewOfFile(view);
    CloseHandle(mapping);
}

int main(void) {
    DWORD id = GetCurrentProcessId();
    swprintf(mappingName, 80, L"Local\\IPCForgeTestMap%lu", id);
    swprintf(mutexName, 80, L"Local\\IPCForgeTestMutex%lu", id);
    swprintf(eventName, 80, L"Local\\IPCForgeTestEvent%lu", id);
    swprintf(pipeName, 80, L"\\\\.\\pipe\\IPCForgeTest%lu", id);
    swprintf(mailName, 80, L"\\\\.\\mailslot\\IPCForgeTest%lu", id);
    ready = CreateEventW(NULL, FALSE, FALSE, NULL);
    CHECK(ready != NULL);

    for (size_t i = 0; i < MESSAGE_BUFFER_SIZE; ++i) {
        data[i] = (char)('a' + i % 26);
    }
    CHECK(StartSharedMemorySender("no receiver") != 0);
    RoundTrip(StartSharedMemorySender, StartSharedMemoryReceiver, "", 0);
    RoundTrip(StartSharedMemorySender, StartSharedMemoryReceiver,
              data + MESSAGE_BUFFER_SIZE - SHARED_BUFFER_SIZE + 1, 0);
    CheckUnterminatedMapping();

    Sender senders[] = { StartSocketSender, StartPipeSender, StartMailslotSender };
    Receiver receivers[] = { StartSocketReceiver, StartPipeReceiver, StartMailslotReceiver };
    for (size_t i = 0; i < sizeof(senders) / sizeof(senders[0]); ++i) {
        RoundTrip(senders[i], receivers[i], "", 0);
        RoundTrip(senders[i], receivers[i], data + MESSAGE_BUFFER_SIZE - 1600, 0);
        RoundTrip(senders[i], receivers[i], data + 1, 0);
        RoundTrip(senders[i], receivers[i], "incomplete", 1);
    }
    CloseHandle(ready);
    puts("PASS: four IPC transports, exact payloads, short I/O, limits and incomplete messages");
    return 0;
}
