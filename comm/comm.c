// comm.c
#include "comm.h"
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#pragma comment(lib, "ws2_32.lib")

#define SOCKET_ADDR "127.0.0.1"
// All limits include the trailing NUL that terminates one message.
#define MESSAGE_BUFFER_SIZE (1024 * 1024)
#define SHARED_BUFFER_SIZE 1024
#define SHARED_WAIT_MS 15000
#define MAILSLOT_WAIT_MS 15000

// The regression tests use a private loopback port and per-process object names.
#ifndef COMM_ENDPOINTS_DEFINED
#define SOCKET_PORT 12345
#define SOCKET_BIND_ADDR INADDR_ANY
#define SHARED_MEM_NAME L"Local\\MySharedMemory"
#define SHARED_MUTEX_NAME L"Local\\MySharedMemoryMutex"
#define SHARED_EVENT_NAME L"Local\\MySharedMemoryReady"

#define PIPE_NAME L"\\\\.\\pipe\\MyPipe"
#define MAILSLOT_NAME L"\\\\.\\mailslot\\MyMailSlot"
#endif

static int PrintWin32ErrorCode(const char* message, DWORD code) {
    fprintf(stderr, "%s: %lu\n", message, code);
    return 1;
}

static int PrintWin32Error(const char* message) {
    return PrintWin32ErrorCode(message, GetLastError());
}

static int PrintSocketError(const char* message) {
    fprintf(stderr, "%s: %d\n", message, WSAGetLastError());
    return 1;
}

static DWORD MessageSize(const char* message, size_t capacity) {
    if (message == NULL) {
        fprintf(stderr, "Message must not be NULL.\n");
        return 0;
    }
    size_t length = strnlen(message, capacity);
    if (length == capacity) {
        fprintf(stderr, "Message too long. Maximum payload: %zu bytes.\n", capacity - 1);
        return 0;
    }
    return (DWORD)length + 1;
}

// TCP and byte-mode pipes may deliver the terminating NUL in a later read.
static int ReceiveStreamMessage(SOCKET client, HANDLE pipe) {
    DWORD used = 0;
    int result = 1;
    char* buffer = malloc(MESSAGE_BUFFER_SIZE);
    if (buffer == NULL) {
        fprintf(stderr, "Could not allocate message buffer.\n");
        return 1;
    }

    while (used < MESSAGE_BUFFER_SIZE) {
        DWORD count;
        if (client != INVALID_SOCKET) {
            int received = recv(client, buffer + used, (int)(MESSAGE_BUFFER_SIZE - used), 0);
            if (received == SOCKET_ERROR) {
                result = PrintSocketError("recv failed");
                goto cleanup;
            }
            count = (DWORD)received;
        }
        else if (!ReadFile(pipe, buffer + used, MESSAGE_BUFFER_SIZE - used, &count, NULL)) {
            result = PrintWin32Error("ReadFile failed");
            goto cleanup;
        }
        if (count == 0) {
            fprintf(stderr, "Connection closed before the message terminator.\n");
            goto cleanup;
        }

        const char* end = memchr(buffer + used, '\0', count);
        if (end != NULL) {
            if (client != INVALID_SOCKET) {
                printf("Bytes received: %zu\n", (size_t)(end - buffer) + 1);
                printf("Message: %s\n", buffer);
            }
            else {
                printf("Received message: %s\n", buffer);
            }
            result = 0;
            goto cleanup;
        }
        used += count;
    }
    fprintf(stderr, "Message too long or missing terminator.\n");

cleanup:
    free(buffer);
    return result;
}

// Socket Communication Functions
int StartSocketSender(const char* message) {
    int result = 1;
    WSADATA wsaData;
    SOCKET connectSocket = INVALID_SOCKET;
    struct sockaddr_in serverAddr;
    int iResult;
    DWORD size = MessageSize(message, MESSAGE_BUFFER_SIZE);
    DWORD sent = 0;
    if (size == 0) {
        return 1;
    }

    iResult = WSAStartup(MAKEWORD(2, 2), &wsaData);
    if (iResult != 0) {
        fprintf(stderr, "WSAStartup failed: %d\n", iResult);
        return 1;
    }

    connectSocket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (connectSocket == INVALID_SOCKET) {
        result = PrintSocketError("socket failed");
        goto cleanup;
    }

    memset(&serverAddr, 0, sizeof(serverAddr));
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(SOCKET_PORT);
    iResult = inet_pton(AF_INET, SOCKET_ADDR, &serverAddr.sin_addr);
    if (iResult != 1) {
        result = PrintSocketError("inet_pton failed");
        goto cleanup;
    }

    iResult = connect(connectSocket, (SOCKADDR*)&serverAddr, sizeof(serverAddr));
    if (iResult == SOCKET_ERROR) {
        result = PrintSocketError("connect failed");
        goto cleanup;
    }

    while (sent < size) {
        iResult = send(connectSocket, message + sent, (int)(size - sent), 0);
        if (iResult == SOCKET_ERROR) {
            result = PrintSocketError("send failed");
            goto cleanup;
        }
        if (iResult == 0) {
            fprintf(stderr, "send made no progress.\n");
            goto cleanup;
        }
        sent += (DWORD)iResult;
    }

    printf("Bytes sent: %lu\n", sent);
    result = 0;

cleanup:
    if (connectSocket != INVALID_SOCKET) {
        closesocket(connectSocket);
    }
    WSACleanup();
    return result;
}

int StartSocketReceiver() {
    int result = 1;
    WSADATA wsaData;
    SOCKET listenSocket = INVALID_SOCKET;
    SOCKET clientSocket = INVALID_SOCKET;
    struct sockaddr_in serverAddr;
    int iResult;

    iResult = WSAStartup(MAKEWORD(2, 2), &wsaData);
    if (iResult != 0) {
        fprintf(stderr, "WSAStartup failed: %d\n", iResult);
        return 1;
    }

    listenSocket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (listenSocket == INVALID_SOCKET) {
        result = PrintSocketError("socket failed");
        goto cleanup;
    }

    memset(&serverAddr, 0, sizeof(serverAddr));
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_addr.s_addr = SOCKET_BIND_ADDR;
    serverAddr.sin_port = htons(SOCKET_PORT);

    iResult = bind(listenSocket, (SOCKADDR*)&serverAddr, sizeof(serverAddr));
    if (iResult == SOCKET_ERROR) {
        result = PrintSocketError("bind failed");
        goto cleanup;
    }

    iResult = listen(listenSocket, SOMAXCONN);
    if (iResult == SOCKET_ERROR) {
        result = PrintSocketError("listen failed");
        goto cleanup;
    }

    clientSocket = accept(listenSocket, NULL, NULL);
    if (clientSocket == INVALID_SOCKET) {
        result = PrintSocketError("accept failed");
        goto cleanup;
    }

    result = ReceiveStreamMessage(clientSocket, INVALID_HANDLE_VALUE);

cleanup:
    if (clientSocket != INVALID_SOCKET) {
        closesocket(clientSocket);
    }
    if (listenSocket != INVALID_SOCKET) {
        closesocket(listenSocket);
    }
    WSACleanup();
    return result;
}

// Shared Memory Communication Functions
int StartSharedMemorySender(const char* message) {
    int result = 1;
    HANDLE hMutex = NULL;
    HANDLE hMapFile = NULL;
    HANDLE hEvent = NULL;
    LPVOID lpBase = NULL;
    DWORD waitResult;
    BOOL hasLock = FALSE;
    DWORD size = MessageSize(message, SHARED_BUFFER_SIZE);
    if (size == 0) {
        return 1;
    }

    // Only the receiver keeps these objects alive after a send completes.
    hMutex = OpenMutexW(SYNCHRONIZE | MUTEX_MODIFY_STATE, FALSE, SHARED_MUTEX_NAME);
    if (hMutex == NULL) {
        return PrintWin32Error("OpenMutex failed. Start the shared memory receiver first");
    }

    hMapFile = OpenFileMappingW(FILE_MAP_WRITE, FALSE, SHARED_MEM_NAME);
    if (hMapFile == NULL) {
        result = PrintWin32Error("OpenFileMapping failed");
        goto cleanup;
    }

    hEvent = OpenEventW(EVENT_MODIFY_STATE, FALSE, SHARED_EVENT_NAME);
    if (hEvent == NULL) {
        result = PrintWin32Error("OpenEvent failed");
        goto cleanup;
    }

    lpBase = MapViewOfFile(hMapFile, FILE_MAP_WRITE, 0, 0, SHARED_BUFFER_SIZE);
    if (lpBase == NULL) {
        result = PrintWin32Error("MapViewOfFile failed");
        goto cleanup;
    }

    waitResult = WaitForSingleObject(hMutex, SHARED_WAIT_MS);
    if (waitResult != WAIT_OBJECT_0 && waitResult != WAIT_ABANDONED) {
        if (waitResult == WAIT_TIMEOUT) {
            fprintf(stderr, "WaitForSingleObject (mutex) timed out.\n");
        }
        else {
            result = PrintWin32Error("WaitForSingleObject (mutex) failed");
        }
        goto cleanup;
    }
    hasLock = TRUE;

    if (!ResetEvent(hEvent)) {
        result = PrintWin32Error("ResetEvent failed");
        goto cleanup;
    }

    memcpy(lpBase, message, size);

    if (!SetEvent(hEvent)) {
        result = PrintWin32Error("SetEvent failed");
        goto cleanup;
    }

    result = 0;

cleanup:
    if (hasLock) {
        ReleaseMutex(hMutex);
    }
    if (lpBase != NULL) {
        UnmapViewOfFile(lpBase);
    }
    if (hEvent != NULL) {
        CloseHandle(hEvent);
    }
    if (hMapFile != NULL) {
        CloseHandle(hMapFile);
    }
    if (hMutex != NULL) {
        CloseHandle(hMutex);
    }
    return result;
}

int StartSharedMemoryReceiver() {
    int result = 1;
    HANDLE hMutex = NULL;
    HANDLE hMapFile = NULL;
    HANDLE hEvent = NULL;
    LPVOID lpBase = NULL;
    DWORD waitResult;
    BOOL hasLock = FALSE;

    hMutex = CreateMutexW(NULL, FALSE, SHARED_MUTEX_NAME);
    if (hMutex == NULL) {
        return PrintWin32Error("CreateMutex failed");
    }

    hMapFile = CreateFileMappingW(INVALID_HANDLE_VALUE, NULL, PAGE_READWRITE, 0, SHARED_BUFFER_SIZE, SHARED_MEM_NAME);
    if (hMapFile == NULL) {
        result = PrintWin32Error("CreateFileMapping failed");
        goto cleanup;
    }

    hEvent = CreateEventW(NULL, TRUE, FALSE, SHARED_EVENT_NAME);
    if (hEvent == NULL) {
        result = PrintWin32Error("CreateEvent failed");
        goto cleanup;
    }

    lpBase = MapViewOfFile(hMapFile, FILE_MAP_ALL_ACCESS, 0, 0, SHARED_BUFFER_SIZE);
    if (lpBase == NULL) {
        result = PrintWin32Error("MapViewOfFile failed");
        goto cleanup;
    }

    waitResult = WaitForSingleObject(hEvent, SHARED_WAIT_MS);
    if (waitResult != WAIT_OBJECT_0) {
        if (waitResult == WAIT_TIMEOUT) {
            fprintf(stderr, "Shared memory read timed out. Start sender and retry.\n");
        }
        else {
            result = PrintWin32Error("WaitForSingleObject (event) failed");
        }
        goto cleanup;
    }

    waitResult = WaitForSingleObject(hMutex, SHARED_WAIT_MS);
    if (waitResult == WAIT_ABANDONED) {
        hasLock = TRUE;
        fprintf(stderr, "Shared memory writer exited before releasing its lock.\n");
        goto cleanup;
    }
    if (waitResult != WAIT_OBJECT_0) {
        if (waitResult == WAIT_TIMEOUT) {
            fprintf(stderr, "WaitForSingleObject (mutex) timed out.\n");
        }
        else {
            result = PrintWin32Error("WaitForSingleObject (mutex) failed");
        }
        goto cleanup;
    }
    hasLock = TRUE;

    if (!ResetEvent(hEvent)) {
        result = PrintWin32Error("ResetEvent failed");
        goto cleanup;
    }

    if (memchr(lpBase, '\0', SHARED_BUFFER_SIZE) == NULL) {
        fprintf(stderr, "Shared memory message is missing its terminator.\n");
        goto cleanup;
    }
    printf("Received message: %s\n", (char*)lpBase);
    result = 0;

cleanup:
    if (hasLock) {
        ReleaseMutex(hMutex);
    }
    if (lpBase != NULL) {
        UnmapViewOfFile(lpBase);
    }
    if (hEvent != NULL) {
        CloseHandle(hEvent);
    }
    if (hMapFile != NULL) {
        CloseHandle(hMapFile);
    }
    if (hMutex != NULL) {
        CloseHandle(hMutex);
    }
    return result;
}

// Pipe Communication Functions
int StartPipeSender(const char* message) {
    HANDLE hPipe = INVALID_HANDLE_VALUE;
    DWORD bytesWritten;
    DWORD size = MessageSize(message, MESSAGE_BUFFER_SIZE);
    DWORD sent = 0;
    if (size == 0) {
        return 1;
    }

    if (!WaitNamedPipeW(PIPE_NAME, SHARED_WAIT_MS)) {
        return PrintWin32Error("WaitNamedPipe failed");
    }

    hPipe = CreateFileW(PIPE_NAME, GENERIC_WRITE, 0, NULL, OPEN_EXISTING, 0, NULL);
    if (hPipe == INVALID_HANDLE_VALUE) {
        return PrintWin32Error("CreateFile failed");
    }

    while (sent < size) {
        if (!WriteFile(hPipe, message + sent, size - sent, &bytesWritten, NULL)) {
            DWORD error = GetLastError();
            CloseHandle(hPipe);
            return PrintWin32ErrorCode("WriteFile failed", error);
        }
        if (bytesWritten == 0) {
            fprintf(stderr, "WriteFile made no progress.\n");
            CloseHandle(hPipe);
            return 1;
        }
        sent += bytesWritten;
    }

    printf("Message sent successfully.\n");
    CloseHandle(hPipe);
    return 0;
}

int StartPipeReceiver() {
    HANDLE hPipe = INVALID_HANDLE_VALUE;
    BOOL success;

    hPipe = CreateNamedPipeW(
        PIPE_NAME,
        PIPE_ACCESS_INBOUND,
        PIPE_TYPE_BYTE | PIPE_READMODE_BYTE | PIPE_WAIT,
        1,
        0,
        0,
        0,
        NULL);
    if (hPipe == INVALID_HANDLE_VALUE) {
        return PrintWin32Error("CreateNamedPipe failed");
    }

    success = ConnectNamedPipe(hPipe, NULL);
    if (!success) {
        DWORD lastError = GetLastError();
        if (lastError != ERROR_PIPE_CONNECTED) {
            CloseHandle(hPipe);
            return PrintWin32ErrorCode("ConnectNamedPipe failed", lastError);
        }
    }

    int result = ReceiveStreamMessage(INVALID_SOCKET, hPipe);
    CloseHandle(hPipe);
    return result;
}

// Mailslot Communication Functions
int StartMailslotSender(const char* message) {
    DWORD size = MessageSize(message, MESSAGE_BUFFER_SIZE);
    if (size == 0) {
        return 1;
    }
    HANDLE hQueue = CreateFileW(MAILSLOT_NAME, GENERIC_WRITE, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    DWORD bytesWritten;

    if (hQueue == INVALID_HANDLE_VALUE) {
        return PrintWin32Error("CreateFile (Mailslot Sender) failed");
    }

    // A second WriteFile would create a separate mailslot message.
    if (!WriteFile(hQueue, message, size, &bytesWritten, NULL)) {
        DWORD error = GetLastError();
        CloseHandle(hQueue);
        return PrintWin32ErrorCode("WriteFile (Mailslot Sender) failed", error);
    }
    if (bytesWritten != size) {
        fprintf(stderr, "Incomplete mailslot write.\n");
        CloseHandle(hQueue);
        return 1;
    }

    printf("Message sent successfully. %lu bytes written.\n", bytesWritten);

    CloseHandle(hQueue);
    return 0;
}

int StartMailslotReceiver() {
    HANDLE hMailSlot = INVALID_HANDLE_VALUE;
    DWORD bytesRead = 0;
    int result = 1;

    hMailSlot = CreateMailslotW(MAILSLOT_NAME, MESSAGE_BUFFER_SIZE, MAILSLOT_WAIT_MS, NULL);
    if (hMailSlot == INVALID_HANDLE_VALUE) {
        return PrintWin32Error("CreateMailslot failed");
    }

    char* buffer = malloc(MESSAGE_BUFFER_SIZE);
    if (buffer == NULL) {
        fprintf(stderr, "Could not allocate message buffer.\n");
    }
    else if (!ReadFile(hMailSlot, buffer, MESSAGE_BUFFER_SIZE, &bytesRead, NULL)) {
        DWORD lastError = GetLastError();
        if (lastError == ERROR_SEM_TIMEOUT) {
            fprintf(stderr, "Mailslot receive timed out. Start sender and retry.\n");
        }
        else {
            result = PrintWin32ErrorCode("ReadFile (Mailslot Receiver) failed", lastError);
        }
    }
    else if (bytesRead == 0 || memchr(buffer, '\0', bytesRead) != buffer + bytesRead - 1) {
        fprintf(stderr, "Mailslot message has an invalid or missing terminator.\n");
    }
    else {
        printf("Received message: %s\n", buffer);
        result = 0;
    }

    free(buffer);
    CloseHandle(hMailSlot);
    return result;
}
