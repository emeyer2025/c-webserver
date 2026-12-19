#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <fcntl.h>

int main(void)
{
    // 1. Create the listening socket (the front door)
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd == -1)
    {
        int opt = 1;
        setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
        perror("socket");
        return 1;
    }

    // 2. Bind it to port 8080
    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(8080);
    addr.sin_addr.s_addr = INADDR_ANY;
    if (bind(fd, (struct sockaddr *)&addr, sizeof(addr)) == -1)
    {
        perror("bind");
        close(fd);
        return 1;
    }

    // 3. Start listening
    if (listen(fd, 10) == -1)
    {
        perror("listen");
        close(fd);
        return 1;
    }
    printf("Listening on port 8080\n");

    while (1)
    {
        // 4. Wait for a visitor
        int client_fd = accept(fd, NULL, NULL);
        if (client_fd == -1)
        {
            perror("accept");
            continue;
        }

        // 5. Read their request into a buffer (leave room for \0)
        char buf[2048];
        ssize_t n = read(client_fd, buf, sizeof(buf) - 1);
        if (n == -1)
        {
            perror("read");
            close(client_fd);
            continue;
        }
        buf[n] = '\0';
        printf("%s\n", buf);

        // 6. Pull out method + path, e.g. "GET" "/about.html"
        char method[16], path[256];
        if (sscanf(buf, "%15s %255s", method, path) != 2)
        {
            close(client_fd);
            continue;
        }
        printf("Path requested: %s\n", path);

        // 7. "/" means the homepage
        if (strcmp(path, "/") == 0)
        {
            strcpy(path, "/index.html");
        }

        // 8. Build "public/about.html"
        char filepath[512];
        snprintf(filepath, sizeof(filepath), "public%s", path);
        printf("Opening: %s\n", filepath);

        // 9. Open the file
        int file_fd = open(filepath, O_RDONLY);
        if (file_fd == -1)
        {
            printf("File not found!\n");
            close(client_fd);
            continue;
        }

        // 10. Send headers
        const char *resp =
            "HTTP/1.0 200 OK\r\n"
            "Content-Type: text/html\r\n"
            "\r\n";
        write(client_fd, resp, strlen(resp));

        // 11. Send the file in chunks until EOF (read returns 0)
        char fbuf[4096];
        ssize_t bytes;
        while ((bytes = read(file_fd, fbuf, sizeof(fbuf))) > 0)
        {
            write(client_fd, fbuf, bytes);
        }

        // 12. Clean up: file first, then visitor
        close(file_fd);
        close(client_fd);
    }

    close(fd);
    return 0;
}