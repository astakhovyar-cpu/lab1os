#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>

int main(int argc, char *argv[]) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <output_file>\n", argv[0]);
        return 1;
    }

    // создание пайпов
    int pipe1[2], pipe2[2];
    if (pipe(pipe1) == -1) return 1; //проверка на создание
    if (pipe(pipe2) == -1) return 1;

    // создание дочернего процесса
    pid_t pid = fork(); //следим родительский или дочерний
    if (pid < 0) return 1;

    if (pid == 0) {
        close(pipe1[1]);
        close(pipe2[0]);

        // запуск child и передача ей fd + имени файла
        char fd_in[16], fd_out[16];
        snprintf(fd_in, sizeof(fd_in), "%d", pipe1[0]);
        snprintf(fd_out, sizeof(fd_out), "%d", pipe2[1]);

        execl("./child", "./child", fd_in, fd_out, argv[1], (char*)NULL);
        return 1; // если execl не сработал
    }

    // parent: закрываем лишние концы пайпов
    close(pipe1[0]); // parent не читает из pipe1
    close(pipe2[1]); // parent не пишет в pipe2

    // ввод чисел от пользователя
    int nums[1024], n = 0;
    printf("Enter ints (e.g. 100 2 5), then Ctrl+D:\n");
    while (n < 1024 && scanf("%d", &nums[n]) == 1) n++;

    // === отправка данных в child через pipe1 ===
    // сначала n, потом массив nums
    write(pipe1[1], &n, sizeof(int));
    if (n > 0) write(pipe1[1], nums, n * sizeof(int));
    close(pipe1[1]); // сигнал child: данных больше нет

    // === получение статуса и результата от child через pipe2 ===
    int status = 0;
    if (read(pipe2[0], &status, sizeof(int)) != (ssize_t)sizeof(int)) status = -2;

    if (status == -1) {
        printf("Error: division by zero (detected in child)\n");
    } else if (status == -2) {
        printf("Error: input/file/IPC error\n");
    } else {
        double res = 0.0;
        if (read(pipe2[0], &res, sizeof(double)) == (ssize_t)sizeof(double)) {
            printf("Result = %.10g\n", res);
            printf("Written to file: %s\n", argv[1]);
        } else {
            printf("Error: cannot read result\n");
        }
    }

    close(pipe2[0]);

    // ожидание завершения child (чтобы не было зомби)
    waitpid(pid, NULL, 0);
    return 0;
}
