# Laporan Praktikum Modul 2 Sistem Operasi

**Nama:** Catur Setyo Ragil\
**NRP:** 5027251066\
**Kelas:** Sistem Operasi B\
**Kode Asisten:** SCRA

---

## Struktur Repository
```
.
├── soal_1/
│   ├── brankas_kedai/
│   │   ├── buku_hutang.csv
│   │   └── daftar_penunggak.txt
│   ├── buku_hutang.csv
│   ├── kasir_muthu.c
│   └── rahasia_muthu.zip
├── soal_2/
│   ├── contract_daemon.c
│   ├── contract.txt
│   └── work.log
└── soal_3/
    ├── angel.c
    ├── ethereal.log
    └── LoveLetter.txt
```

---

## Pembahasan Soal

## Soal 1: Kasbon Warga Kampung Durian Runtuh

Pada soal ini, diminta untuk membuat program C bernama `kasir_muthu.c` yang mengelola buku hutang kedai Muthu menggunakan **fork-exec** untuk menjalankan perintah sistem. Program melakukan beberapa operasi secara berurutan: membuat directory `brankas_kedai`, menyalin `buku_hutang.csv` ke dalamnya, memfilter data pelanggan berstatus `Belum Lunas` ke `daftar_penunggak.txt`, lalu mengompres semuanya ke dalam `rahasia_muthu.zip`.

Setiap operasi dilakukan dengan pola **fork → exec → waitpid**, dan status exit dari setiap child process dicek menggunakan fungsi `cek_status()`.

```c
void cek_status(int status) {
    if (!WIFEXITED(status) || WEXITSTATUS(status) != 0) {
        printf("[ERROR] Aiyaa! Proses gagal, file atau folder tidak ditemukan.\n");
        exit(EXIT_FAILURE);
    }
}
```

Fungsi ini memastikan bahwa jika salah satu child process gagal (exit status bukan 0), program langsung berhenti dan tidak melanjutkan proses berikutnya.

### Membuat directory `brankas_kedai`

```c
pid = fork();
if (pid == 0) {
    execlp("mkdir", "mkdir", "brankas_kedai", NULL);
    exit(EXIT_FAILURE);
}
waitpid(pid, &status, 0);
cek_status(status);
```

Child process menjalankan perintah `mkdir brankas_kedai`. Parent menunggu child selesai menggunakan `waitpid`, lalu mengecek statusnya.

### Menyalin `buku_hutang.csv`

```c
pid = fork();
if (pid == 0) {
    execlp("cp", "cp", "buku_hutang.csv", "brankas_kedai/", NULL);
    exit(EXIT_FAILURE);
}
waitpid(pid, &status, 0);
cek_status(status);
```

Child process menjalankan `cp buku_hutang.csv brankas_kedai/` untuk menyalin file sumber ke dalam directory yang baru dibuat.

### Filter Data `Belum Lunas`

```c
pid = fork();
if (pid == 0) {
    execlp("bash", "bash", "-c",
        "grep 'Belum Lunas' brankas_kedai/buku_hutang.csv > brankas_kedai/daftar_penunggak.txt",
        NULL);
    exit(EXIT_FAILURE);
}
waitpid(pid, &status, 0);
cek_status(status);
```

Karena perintah `grep` dengan output redirection `>` membutuhkan shell untuk diinterpretasikan, child process dijalankan melalui `bash -c`. Hasil grep (baris yang mengandung `Belum Lunas`) langsung disimpan ke `daftar_penunggak.txt`.

### Compress ke ZIP

```c
pid = fork();
if (pid == 0) {
    execlp("zip", "zip", "-r", "rahasia_muthu.zip", "brankas_kedai", NULL);
    exit(EXIT_FAILURE);
}
waitpid(pid, &status, 0);
cek_status(status);
```

Child process menjalankan `zip -r rahasia_muthu.zip brankas_kedai` untuk mengompres seluruh directory `brankas_kedai` secara rekursif menjadi satu file ZIP.

### Hasil Akhir

Isi dari `daftar_penunggak.txt` yang dihasilkan:

```
Mail,Ayam Goreng 2 Paha,10.50,Belum Lunas
Fizi,Es ABC Spesial,3.50,Belum Lunas
Ahtong,Kopi O Tarik,2.00,Belum Lunas
Upin,Nasi Lemak Telur Mata,4.00,Belum Lunas
Ipin,Ayam Goreng 1 Dada,5.00,Belum Lunas
Mei Mei,Susu Kedelai,2.50,Belum Lunas
Susanti,Mie Goreng Mamak,5.50,Belum Lunas
Ijat,Es Limau,1.50,Belum Lunas
Ehsan,Nasi Lemak Ayam Goreng,9.50,Belum Lunas
```

Terdapat **9 pelanggan** yang belum melunasi hutangnya.

---

## Soal 2: The world never stops, even when you feel tired

Pada soal ini, diminta untuk membuat program C bernama `contract_daemon.c` yang berjalan sebagai **daemon process** untuk menjaga integritas file `contract.txt`. Daemon menulis status kerja ke `work.log` setiap 5 detik, dan secara aktif memantau apakah `contract.txt` dihapus atau dimodifikasi, lalu file akan dipulihkan ke kondisi semula.

### Daemonize

```c
static void daemonize(void) {
    pid_t pid = fork();
    if (pid > 0) exit(EXIT_SUCCESS);   // parent keluar

    setsid();

    pid = fork();                      // fork kedua
    if (pid > 0) exit(EXIT_SUCCESS);

    // arahkan stdin/stdout/stderr ke /dev/null
    int devnull = open("/dev/null", O_RDWR);
    dup2(devnull, STDIN_FILENO);
    dup2(devnull, STDOUT_FILENO);
    dup2(devnull, STDERR_FILENO);
    close(devnull);
}
```

Double-fork digunakan agar proses benar-benar terlepas dari terminal (tidak dapat menjadi session leader lagi). `setsid()` membuat sesi baru, dan pengalihan fd standar ke `/dev/null` memastikan daemon tidak terhubung ke terminal manapun.

### Pembuatan Contract

Saat daemon pertama kali berjalan, `contract.txt` dibuat dengan timestamp saat itu:

```c
get_timestamp(created_at, sizeof(created_at));
contract_pke_ts("created at", created_at);
```

Format isi `contract.txt`:
```
"A promise to keep going, even when unseen."

created at: YYYY-MM-DD HH:MM:SS
```

### Cek dan restore

Daemon mengecek kondisi `contract.txt` setiap 0.5 detik:

```c
if (access(CONTRACT, F_OK) != 0) {
    // file dihapus → restore dengan timestamp baru
    sleep(1 + rand() % 2);
    get_timestamp(ts_restore, sizeof(ts_restore));
    contract_pke_ts("restored at", ts_restore);
    ...
} else {
    // file ada → cek isinya sesuai canonical atau tidak
    char *isi = baca_contract();
    if (strcmp(isi, canonical) != 0) {
        tulis_log("contract violated.");
        contract_pke_ts(canonical_label, canonical_ts);
    }
    free(isi);
}
```

- Jika file **dihapus**: direstore dalam 1–2 detik dengan label `restored at` dan timestamp baru.
- Jika isi file **dimodifikasi**: dicatat sebagai `contract violated.` di `work.log`, lalu dikembalikan ke versi canonical terakhir.

### Signal handling

```c
signal(SIGTERM, handle_signal);
signal(SIGINT,  handle_signal);
```

Ketika daemon menerima `SIGTERM` atau `SIGINT`, flag `running` di-set ke 0, loop berhenti, dan daemon menulis pesan penutup ke log:

```
We really weren't meant to be together
```

### Analisis `work.log`

Dari `work.log` yang dihasilkan, terlihat bahwa:
- Daemon berjalan dan log status (`awake`, `drifting`, `numbness`) ditulis setiap 5 detik.
- Terdapat **3 kali** `contract violated.` — artinya isi `contract.txt` diubah secara paksa sebanyak 3 kali.
- Terdapat **3 kali** `We really weren't meant to be together` — daemon dihentikan dan dijalankan kembali sebanyak 3 kali sesi.

Isi `contract.txt` saat ini:
```
"A promise to keep going, even when unseen."

restored at: 2026-04-08 09:39:11
```

---

## Soal 3: One letter for destiny

Pada soal ini, diminta untuk membuat program C bernama `angel.c` yang berjalan sebagai daemon dengan nama proses `maya`. Daemon secara berkala memilih kalimat acak, menulisnya ke `LoveLetter.txt` (fitur `secret`), lalu mengenkripsi isinya ke format Base64 (fitur `surprise`). Program juga memiliki mode `decrypt` untuk mendekripsi isi file, dan mode `kill` untuk menghentikan daemon.

Program dijalankan dengan argumen:

```bash
./angel -daemon   # jalankan sebagai daemon (nama proses: maya)
./angel -decrypt  # decrypt LoveLetter.txt
./angel -kill     # kill daemon
```

### Daemonize & Rename Proses

```c
static void daemonize(char **argv) {
    pid_t pid = fork();
    if (pid > 0) exit(EXIT_SUCCESS);
    setsid();
    pid = fork();
    if (pid > 0) exit(EXIT_SUCCESS);

    strncpy(argv[0], "maya", strlen(argv[0]));  // ganti nama proses

    // tutup fd standar
    int devnull = open("/dev/null", O_RDWR);
    dup2(devnull, STDIN_FILENO);
    dup2(devnull, STDOUT_FILENO);
    dup2(devnull, STDERR_FILENO);
    close(devnull);

    // simpan PID ke file
    FILE *pf = fopen(PID_FILE, "w");
    fprintf(pf, "%d\n", getpid());
    fclose(pf);
}
```

`strncpy(argv[0], "maya", ...)` mengganti nama proses yang terlihat di `ps` menjadi `maya`. PID disimpan ke `/tmp/angel_maya.pid` agar dapat dibaca oleh mode `-kill`.

### Fitur `secret` untuk menulis kalimat acak

```c
static void jalankan_secret(void) {
    tulis_log("secret", "RUNNING");
    const char *pilihan = kalimat[rand() % JUMLAH_KALIMAT];
    tulis_file(LOVE_FILE, pilihan);
    tulis_log("secret", "SUCCESS");
}
```

Kalimat dipilih secara acak dari array 4 kalimat yang telah ditentukan, lalu ditulis ke `LoveLetter.txt`.

### Fitur `surprise` untuk encrypt base64

```c
static void jalankan_surprise(void) {
    tulis_log("surprise", "RUNNING");
    char *isi = baca_file(LOVE_FILE);
    char *encoded = base64_encode(isi, strlen(isi));
    tulis_file(LOVE_FILE, encoded);
}
```

Isi `LoveLetter.txt` dibaca, dienkripsi menggunakan implementasi Base64 custom, lalu ditimpa kembali ke file yang sama. Kedua fitur ini dijalankan secara berurutan setiap 10 detik.

### Mode `-daemon`

Ketika dijalankan dengan argumen `-daemon`, program memanggil `mode_daemon()` yang menginisialisasi seed random berdasarkan waktu, lalu memanggil `daemonize()` untuk melepaskan diri dari terminal. Setelah berhasil menjadi daemon, program masuk ke loop utama yang menjalankan `jalankan_secret()` dan `jalankan_surprise()` setiap 10 detik.

```c
static void mode_daemon(char **argv) {
    srand((unsigned)time(NULL));
    daemonize(argv);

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
```

Loop tidak memiliki kondisi berhenti — daemon hanya dapat dihentikan dari luar melalui mode `-kill`. Pengecekan dilakukan setiap 0.5 detik agar tidak terlalu membebani CPU.


### Mode `-decrypt`

```c
static void mode_decrypt(void) {
    char *encoded = baca_file(LOVE_FILE);
    // buang trailing newline
    size_t n = strlen(encoded);
    while (n > 0 && (encoded[n-1] == '\n' || encoded[n-1] == '\r'))
        encoded[--n] = '\0';

    size_t out_len;
    char *decoded = base64_decode(encoded, &out_len);
    tulis_file(LOVE_FILE, decoded);
    printf("LoveLetter.txt berhasil didecrypt:\n%s\n", decoded);
}
```

File dibaca, trailing newline dihapus agar decode tidak gagal, lalu di-decode menggunakan lookup table Base64 terbalik. Hasil decode ditimpa kembali ke `LoveLetter.txt` dan ditampilkan ke terminal.

### Mode `-kill`

```c
static void mode_kill(void) {
    tulis_log("kill", "RUNNING");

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
```

Mode ini membaca PID daemon dari file `/tmp/angel_maya.pid` yang disimpan saat daemonisasi. PID tersebut lalu digunakan untuk mengirim sinyal `SIGTERM` menggunakan `kill()`. Setelah sinyal terkirim, PID file dihapus agar tidak meninggalkan sisa. Jika PID file tidak ada (daemon belum pernah dijalankan), program langsung menampilkan pesan error. Seluruh proses ini dicatat ke `ethereal.log` dengan status `RUNNING` dan `SUCCESS`/`ERROR`.

### Dekripsi `LoveLetter.txt`

Isi `LoveLetter.txt` saat ini (terenkripsi):
```
YWt1IGFrYW4gbWVuamF1aCBkYXJpbXUsIGhpbmdnYSB0YWtkaXIgbWVtcGVydGVtdWthbiBraXRhIGRpIHZlcnNpIGtpdGEgeWFuZyB0ZXJiYWlrLg==
```

Setelah dijalankan `./angel -decrypt`, hasil dekripsinya adalah:
```
aku akan menjauh darimu, hingga takdir mempertemukan kita di versi kita yang terbaik.
```

### Format Log (`ethereal.log`)

```c
static void tulis_log(const char *proses, const char *status) {
    fprintf(f, "[%02d:%02d:%04d]-[%02d:%02d:%02d]_%s_%s\n",
            t->tm_mday, t->tm_mon + 1, t->tm_year + 1900,
            t->tm_hour, t->tm_min, t->tm_sec,
            proses, status);
}
```

Format: `[dd:mm:yyyy]-[hh:mm:ss]_nama-proses_STATUS`

Contoh dari `ethereal.log`:
```
[08:04:2026]-[08:57:27]_secret_RUNNING
[08:04:2026]-[08:57:27]_secret_SUCCESS
[08:04:2026]-[08:57:27]_surprise_RUNNING
[08:04:2026]-[08:57:27]_surprise_SUCCESS
...
[08:04:2026]-[08:57:51]_decrypt_RUNNING
[08:04:2026]-[08:57:51]_decrypt_SUCCESS
...
[08:04:2026]-[08:58:18]_kill_RUNNING
[08:04:2026]-[08:58:18]_kill_SUCCESS
```

Dari log terlihat daemon berjalan dari pukul 08:57:27 hingga dihentikan pada 08:58:18, dengan siklus `secret → surprise` setiap 10 detik, satu kali `decrypt` di tengah sesi, dan diakhiri dengan `kill`.