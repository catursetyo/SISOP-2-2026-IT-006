#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>

// fungsi untuk mengecek apakah proses child berhasil (exit status 0)
void cek_status(int status) {
    if (!WIFEXITED(status) || WEXITSTATUS(status) != 0) {
        printf("[ERROR] Aiyaa! Proses gagal, file atau folder tidak ditemukan.\n");
        exit(EXIT_FAILURE); // langsung exit program
    }
}

int main() {
    pid_t pid;
    int status;

	// mkdir brankas_kedai
    pid = fork();
    if (pid == 0) {
        execlp("mkdir", "mkdir", "brankas_kedai", NULL);
        exit(EXIT_FAILURE); 
    }
    waitpid(pid, &status, 0);
    cek_status(status);

	// copy file buku_hutang.csv ke directory brankas_kedai
    pid = fork();
    if (pid == 0) {
        execlp("cp", "cp", "buku_hutang.csv", "brankas_kedai/", NULL);
        exit(EXIT_FAILURE);
    }
    waitpid(pid, &status, 0);
    cek_status(status);

    // cari status 'belum lunas' dan simpen ke daftar_penunggak.txt
    pid = fork();
    if (pid == 0) {
    	// pake bash -c buat jalanin command dengan output '>'
        execlp("bash", "bash", "-c", "grep 'Belum Lunas' brankas_kedai/buku_hutang.csv > brankas_kedai/daftar_penunggak.txt", NULL);
        exit(EXIT_FAILURE);
    }
    waitpid(pid, &status, 0);
    cek_status(status);

    pid = fork();
    if (pid == 0) {
    	// compress brankas_kedai ke zip
        execlp("zip", "zip", "-r", "rahasia_muthu.zip", "brankas_kedai", NULL);
        exit(EXIT_FAILURE);
    }
    waitpid(pid, &status, 0);
    cek_status(status);

    printf("[INFO] Fuhh, selamat! Buku hutang dan daftar penagihan berhasil diamankan.\n");

    return 0;
}
