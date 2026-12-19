#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>

int main(void)
{
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd == -1)
    {
        perror("socket");
        return 1;
    }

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

    if (listen(fd, 10) == -1)
    {
        perror("listen");
        close(fd);
        return 1;
    }
    printf("Listening on port 8080\n");

    while (1)
    {
        int client_fd = accept(fd, NULL, NULL);
        if (client_fd == -1)
        {

            perror("accept");
            continue;
        }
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
        char method[16], path[256];
        if (sscanf(buf, "%15s %255s", method, path) != 2)
        {
            close(client_fd);
            continue;
        }
        printf("Path requested: %s\n", path);
        if (strcmp(path, "/") == 0)
        {
            strcpy(path, "/index.html");
        }
        char filepath[512];
        snprintf(filepath, sizeof(filepath), "public%s", path);
        printf("Opening: %s\n", filepath);
        const char *msg = "<h1>Hello from C!</h1>";
        const char *resp =
            "HTTP/1.0 200 OK\r\n"
            "Content-Type: text/html\r\n"
            "\r\n";
        write(client_fd, resp, strlen(resp));
        write(client_fd, msg, strlen(msg));
        close(client_fd);
    }

    close(fd);
    return 0;
}