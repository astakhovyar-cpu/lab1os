// child.c
// gcc child.c -o child
// запускается из parent через execl

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

int main(int argc, char *argv[]) {
    // argv: [1]=fd_in, [2]=fd_out, [3]=output_file
    if (argc < 4) return 1;

    int fd_in = atoi(argv[1]);
    int fd_out = atoi(argv[2]);
    const char *out_file = argv[3];

    // чтение количества чисел и самих чисел из pipe1
    int n = 0;
    if (read(fd_in, &n, sizeof(int)) != (ssize_t)sizeof(int) || n < 2 || n > 1024) {
        int status = -2;
        write(fd_out, &status, sizeof(int));
        return 0;
    }

    int nums[1024];
    if (read(fd_in, nums, n * sizeof(int)) != (ssize_t)(n * sizeof(int))) {
        int status = -2;
        write(fd_out, &status, sizeof(int));
        return 0;
    }

    // === деление чисел (первое / каждое следующее) + проверка деления на 0 ===
    double res = (double)nums[0];
    for (int i = 1; i < n; i++) {
        if (nums[i] == 0) {
            int status = -1; // деление на 0 (по условию проверяет child)
            write(fd_out, &status, sizeof(int));
            return 0;
        }
        res /= (double)nums[i];
    }

    // === запись результата в файл ===
    FILE *f = fopen(out_file, "w");
    if (!f) {
        int status = -2;
        write(fd_out, &status, sizeof(int));
        return 0;
    }
    fprintf(f, "%.10g\n", res);
    fclose(f);

    // === отправка результата обратно в parent ===
    int status = 0;
    write(fd_out, &status, sizeof(int));
    write(fd_out, &res, sizeof(double));
    return 0;
}
