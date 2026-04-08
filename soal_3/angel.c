#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <time.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>

#define LOVE_FILE   "LoveLetter.txt"
#define LOG_FILE    "ethereal.log"
#define PID_FILE    "/tmp/angel_maya.pid"
#define INTERVAL    10

// 4 kalimat yang dika pikirin
static const char *kalimat[] = {
    "aku akan fokus pada diriku sendiri",
    "aku mencintaimu dari sekarang hingga selamanya",
    "aku akan menjauh darimu, hingga takdir mempertemukan kita di versi kita yang terbaik.",
    "kalau aku dilahirkan kembali, aku tetap akan terus menyayangimu"
};

#define JUMLAH_KALIMAT 4

// logging
static void tulis_log(const char *proses, const char *status) {
    FILE *f = fopen(LOG_FILE, "a");
    if (!f) return;

    time_t now = time(NULL);
    struct tm *t = localtime(&now);

    // format: [dd:mm:yyyy]-[hh:mm:ss]_nama-proses_STATUS
    fprintf(f, "[%02d:%02d:%04d]-[%02d:%02d:%02d]_%s_%s\n",
            t->tm_mday, t->tm_mon + 1, t->tm_year + 1900,
            t->tm_hour, t->tm_min, t->tm_sec,
            proses, status);
    fflush(f);
    fclose(f);
}

// base64
static const char b64_tabel[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

// encode string biasa ke base64, hasil di-malloc, caller harus free
static char *base64_encode(const char *input, size_t panjang) {
    size_t out_len = 4 * ((panjang + 2) / 3);
    char *out = malloc(out_len + 1);
    if (!out) return NULL;

    size_t i, j = 0;
    for (i = 0; i + 2 < panjang; i += 3) {
        out[j++] = b64_tabel[(unsigned char)input[i] >> 2];
        out[j++] = b64_tabel[((unsigned char)input[i] & 0x3) << 4 | (unsigned char)input[i+1] >> 4];
        out[j++] = b64_tabel[((unsigned char)input[i+1] & 0xF) << 2 | (unsigned char)input[i+2] >> 6];
        out[j++] = b64_tabel[(unsigned char)input[i+2] & 0x3F];
    }
    if (i < panjang) {
        out[j++] = b64_tabel[(unsigned char)input[i] >> 2];
        if (i + 1 < panjang) {
            out[j++] = b64_tabel[((unsigned char)input[i] & 0x3) << 4 | (unsigned char)input[i+1] >> 4];
            out[j++] = b64_tabel[((unsigned char)input[i+1] & 0xF) << 2];
        } else {
            out[j++] = b64_tabel[((unsigned char)input[i] & 0x3) << 4];
            out[j++] = '=';
        }
        out[j++] = '=';
    }
    out[j] = '\0';
    return out;
}

// decode base64 ke string biasa, hasil di-malloc, caller harus free
static char *base64_decode(const char *input, size_t *out_len) {
    size_t panjang = strlen(input);
    if (panjang % 4 != 0) return NULL;

    *out_len = panjang / 4 * 3;
    if (input[panjang - 1] == '=') (*out_len)--;
    if (input[panjang - 2] == '=') (*out_len)--;

    char *out = malloc(*out_len + 1);
    if (!out) return NULL;

    // bikin lookup table balik
    unsigned char lookup[256];
    memset(lookup, 0xFF, sizeof(lookup));
    for (int i = 0; i < 64; i++)
        lookup[(unsigned char)b64_tabel[i]] = i;

    size_t j = 0;
    for (size_t i = 0; i < panjang; i += 4) {
        unsigned char a = lookup[(unsigned char)input[i]];
        unsigned char b = lookup[(unsigned char)input[i+1]];
        unsigned char c = (input[i+2] == '=') ? 0 : lookup[(unsigned char)input[i+2]];
        unsigned char d = (input[i+3] == '=') ? 0 : lookup[(unsigned char)input[i+3]];

        out[j++] = (a << 2) | (b >> 4);
        if (input[i+2] != '=') out[j++] = (b << 4) | (c >> 2);
        if (input[i+3] != '=') out[j++] = (c << 6) | d;
    }
    out[j] = '\0';
    return out;
}

// read & write file
static char *baca_file(const char *path) {
    FILE *f = fopen(path, "r");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    rewind(f);
    if (sz <= 0) { fclose(f); return NULL; }
    char *buf = malloc(sz + 1);
    if (!buf) { fclose(f); return NULL; }
    fread(buf, 1, sz, f);
    buf[sz] = '\0';
    fclose(f);
    return buf;
}

static int tulis_file(const char *path, const char *isi) {
    FILE *f = fopen(path, "w");
    if (!f) return -1;
    fprintf(f, "%s", isi);
    fflush(f);
    fclose(f);
    return 0;
}

// fitur secret
// pilih kalimat acak, tulis ke LoveLetter.txt
static void jalankan_secret(void) {
    tulis_log("secret", "RUNNING");

    const char *pilihan = kalimat[rand() % JUMLAH_KALIMAT];
    if (tulis_file(LOVE_FILE, pilihan) < 0) {
        tulis_log("secret", "ERROR");
        return;
    }
    tulis_log("secret", "SUCCESS");
}

// fitur surprise
// baca LoveLetter.txt, enkripsi base64, tulis balik
static void jalankan_surprise(void) {
    tulis_log("surprise", "RUNNING");

    char *isi = baca_file(LOVE_FILE);
    if (!isi) {
        tulis_log("surprise", "ERROR");
        return;
    }

    char *encoded = base64_encode(isi, strlen(isi));
    free(isi);
    if (!encoded) {
        tulis_log("surprise", "ERROR");
        return;
    }

    if (tulis_file(LOVE_FILE, encoded) < 0) {
        tulis_log("surprise", "ERROR");
        free(encoded);
        return;
    }

    free(encoded);
    tulis_log("surprise", "SUCCESS");
}

// daemonize
static void daemonize(char **argv) {
    pid_t pid = fork();
    if (pid < 0) { perror("fork"); exit(EXIT_FAILURE); }
    if (pid > 0) exit(EXIT_SUCCESS);   // parent keluar

    if (setsid() < 0) { perror("setsid"); exit(EXIT_FAILURE); }

    // fork kedua
    pid = fork();
    if (pid < 0) { perror("fork2"); exit(EXIT_FAILURE); }
    if (pid > 0) exit(EXIT_SUCCESS);

    // ganti nama proses jadi "maya"
    strncpy(argv[0], "maya", strlen(argv[0]));

    // tutup fd standar
    int devnull = open("/dev/null", O_RDWR);
    if (devnull >= 0) {
        dup2(devnull, STDIN_FILENO);
        dup2(devnull, STDOUT_FILENO);
        dup2(devnull, STDERR_FILENO);
        close(devnull);
    }

    // simpen PID buat keperluan -kill
    FILE *pf = fopen(PID_FILE, "w");
    if (pf) {
        fprintf(pf, "%d\n", getpid());
        fclose(pf);
    }
}

// daemon mode
static void mode_daemon(char **argv) {
    srand((unsigned)time(NULL));
    daemonize(argv);

    // loop utama: secret + surprise tiap 10 detik
    time_t last_run = 0;
    while (1) {
        time_t sekarang = time(NULL);
        if (sekarang - last_run >= INTERVAL) {
            jalankan_secret();
            jalankan_surprise();
            last_run = sekarang;
        }
        usleep(500000);   // cek tiap 0.5 s
    }
}

// decrypt mode
static void mode_decrypt(void) {
    tulis_log("decrypt", "RUNNING");

    // cek file ada apa engga
    if (access(LOVE_FILE, F_OK) != 0) {
        fprintf(stderr, "Error: %s tidak ada.\n", LOVE_FILE);
        tulis_log("decrypt", "ERROR");
        return;
    }

    char *encoded = baca_file(LOVE_FILE);
    if (!encoded) {
        fprintf(stderr, "Error: gagal baca %s.\n", LOVE_FILE);
        tulis_log("decrypt", "ERROR");
        return;
    }

    // buang newline trailing kalo ada
    size_t n = strlen(encoded);
    while (n > 0 && (encoded[n-1] == '\n' || encoded[n-1] == '\r'))
        encoded[--n] = '\0';

    size_t out_len;
    char *decoded = base64_decode(encoded, &out_len);
    free(encoded);

    if (!decoded) {
        fprintf(stderr, "Error: gagal decode base64.\n");
        tulis_log("decrypt", "ERROR");
        return;
    }

    if (tulis_file(LOVE_FILE, decoded) < 0) {
        fprintf(stderr, "Error: gagal nulis hasil decrypt.\n");
        tulis_log("decrypt", "ERROR");
        free(decoded);
        return;
    }

    printf("LoveLetter.txt berhasil didecrypt:\n%s\n", decoded);
    free(decoded);
    tulis_log("decrypt", "SUCCESS");
}

// kill mode
static void mode_kill(void) {
    tulis_log("kill", "RUNNING");

    // baca PID dari file
    FILE *pf = fopen(PID_FILE, "r");
    if (!pf) {
        fprintf(stderr, "Error: daemon belum jalan (PID file tidak ada).\n");
        tulis_log("kill", "ERROR");
        return;
    }

    pid_t pid;
    fscanf(pf, "%d", &pid);
    fclose(pf);

    if (kill(pid, SIGTERM) < 0) {
        fprintf(stderr, "Error: gagal kill PID %d.\n", pid);
        tulis_log("kill", "ERROR");
        return;
    }

    remove(PID_FILE);
    printf("Daemon (PID %d) berhasil dihentikan.\n", pid);
    tulis_log("kill", "SUCCESS");
}

// usage
static void tampilkan_usage(void) {
    printf("Penggunaan:\n");
    printf("  ./angel -daemon  : jalankan sebagai daemon (nama proses: maya)\n");
    printf("  ./angel -decrypt : decrypt LoveLetter.txt\n");
    printf("  ./angel -kill    : kill proses\n");
}

int main(int argc, char *argv[]) {
    if (argc < 2) {
        tampilkan_usage();
        return 0;
    }

    if (strcmp(argv[1], "-daemon") == 0) {
        mode_daemon(argv);
    } else if (strcmp(argv[1], "-decrypt") == 0) {
        mode_decrypt();
    } else if (strcmp(argv[1], "-kill") == 0) {
        mode_kill();
    } else {
        tampilkan_usage();
    }

    return 0;
}
