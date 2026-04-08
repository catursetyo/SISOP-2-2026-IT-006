#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <time.h>
#include <signal.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <fcntl.h>

#define WORK_LOG    "work.log"
#define CONTRACT    "contract.txt"
#define INTERVAL    5

// flag buat ngecek daemon masih jalan apa engga
static volatile sig_atomic_t running = 1;

// nyimpen timestamp pertama kali contract dibuat
static char created_at[64] = "";

// helper
static void get_timestamp(char *buf, size_t len)
{
    time_t sekarang = time(NULL);
    struct tm *t = localtime(&sekarang);
    strftime(buf, len, "%Y-%m-%d %H:%M:%S", t);
}

static void tulis_log(const char *msg)
{
    FILE *f = fopen(WORK_LOG, "a");
    if (!f) return;
    fprintf(f, "%s\n", msg);
    fflush(f);
    fclose(f);
}

// milih status secara acak dari tiga pilihan
static const char *ran_stat(void)
{
    static const char *daftar_status[] = {"awake", "drifting", "numbness"};
    return daftar_status[rand() % 3];
}

// nulis contract.txt pake timestamp yang udah ditentuin
// baris kedua bisa "created at" atau "restored at" tergantung label yang dikasih
static void contract_pke_ts(const char *label, const char *ts)
{
    FILE *f = fopen(CONTRACT, "w");
    if (!f) return;
    fprintf(f, "\"A promise to keep going, even when unseen.\"\n\n");
    fprintf(f, "%s: %s\n", label, ts);
    fflush(f);
    fclose(f);
}

// baca isi contract.txt, hasilnya harus difree sama caller
static char *baca_contract(void)
{
    FILE *f = fopen(CONTRACT, "r");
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

// bikin string isi canonical buat dibandingin sama isi file yang sekarang
static void isi_canonical(char *buf, size_t len, const char *label, const char *ts)
{
    snprintf(buf, len,
             "\"A promise to keep going, even when unseen.\"\n\n"
             "%s: %s\n", label, ts);
}

// kalo dapet sinyal SIGTERM/SIGINT, set flag biar loop berhenti
static void handle_signal(int sig)
{
    (void)sig;
    running = 0;
}

static void daemonize(void)
{
    pid_t pid = fork();
    if (pid < 0) { perror("fork"); exit(EXIT_FAILURE); }
    if (pid > 0) exit(EXIT_SUCCESS);   // parent keluar, child lanjut

    if (setsid() < 0) { perror("setsid"); exit(EXIT_FAILURE); }

    // fork kedua biar daemon ga bisa ngeattach ke terminal lagi
    pid = fork();
    if (pid < 0) { perror("fork2"); exit(EXIT_FAILURE); }
    if (pid > 0) exit(EXIT_SUCCESS);

    // tutup semua fd standar, arahkan ke /dev/null
    int devnull = open("/dev/null", O_RDWR);
    if (devnull >= 0) {
        dup2(devnull, STDIN_FILENO);
        dup2(devnull, STDOUT_FILENO);
        dup2(devnull, STDERR_FILENO);
        close(devnull);
    }
}

int main(void)
{
    srand((unsigned)time(NULL));

    // daftarin signal handler sebelum daemonize
    signal(SIGTERM, handle_signal);
    signal(SIGINT,  handle_signal);

    daemonize();

    // bikin contract.txt pertama kali waktu daemon mulai
    get_timestamp(created_at, sizeof(created_at));
    contract_pke_ts("created at", created_at);

    // simpen versi canonical buat nanti dibandingin
    char canonical[512];
    isi_canonical(canonical, sizeof(canonical), "created at", created_at);

    // label & timestamp canonical yang lagi aktif
    char canonical_label[32] = "created at";
    char canonical_ts[64]    = "";
    strncpy(canonical_ts, created_at, sizeof(canonical_ts) - 1);

    time_t last_log = 0;

    while (running) {
        time_t sekarang = time(NULL);

        // tiap 5 detik tulis status ke work.log
        if (sekarang - last_log >= INTERVAL) {
            char msg[128];
            snprintf(msg, sizeof(msg), "still working... [%s]", ran_stat());
            tulis_log(msg);
            last_log = sekarang;
        }

        // cek contract.txt
        if (access(CONTRACT, F_OK) != 0) {
            // file kehapus, restore dalam 1-2 dtk (acak)
            sleep(1 + rand() % 2);

            // generate timestamp restore baru, update canonical
            char ts_restore[64];
            get_timestamp(ts_restore, sizeof(ts_restore));

            contract_pke_ts("restored at", ts_restore);
            isi_canonical(canonical, sizeof(canonical), "restored at", ts_restore);

            // simpan label & ts canonical yang sekarang aktif
            strncpy(canonical_label, "restored at", sizeof(canonical_label) - 1);
            strncpy(canonical_ts, ts_restore, sizeof(canonical_ts) - 1);

        } else {
            // file ada, cek isinya masih bener apa ngga
            char *isi = baca_contract();
            if (isi) {
                if (strcmp(isi, canonical) != 0) {
                    // isi berubah, log pelanggaran lalu kembalikan ke canonical yang terakhir
                    tulis_log("contract violated.");
                    contract_pke_ts(canonical_label, canonical_ts);
                }
                free(isi);
            }
        }

        usleep(500000);   // cek setiap 0.5 s
    }

    // stop daemon
    tulis_log("We really weren't meant to be together");

    return 0;
}