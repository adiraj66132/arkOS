#include "../include/shell.h"
#include "../include/terminal.h"
#include "../include/keyboard.h"
#include "../include/fs.h"
#include <stddef.h>
#include <stdint.h>

#define INPUT_MAX   256
#define HISTORY_MAX  16

/* ---- tiny string utils ---- */
static size_t slen(const char *s) { size_t n=0; while(s[n]) n++; return n; }
static int    scmp(const char *a, const char *b) {
    while (*a && *a==*b){a++;b++;} return (unsigned char)*a-(unsigned char)*b;
}
static int    sncmp(const char *a, const char *b, size_t n) {
    for (size_t i=0;i<n;i++){
        if (!a[i]&&!b[i]) return 0;
        if (a[i]!=b[i]) return (unsigned char)a[i]-(unsigned char)b[i];
    } return 0;
}
static void   scpy(char *d, const char *s, size_t n) {
    size_t i=0; for(;i<n-1&&s[i];i++) d[i]=s[i]; d[i]='\0';
}
static void   scat(char *d, const char *s, size_t max) {
    size_t dl=slen(d),i=0;
    while(s[i]&&dl+i+1<max){d[dl+i]=s[i];i++;} d[dl+i]='\0';
}
static int    sisspace(char c){ return c==' '||c=='\t'; }

/* ---- command line tokeniser ---- */
#define MAX_ARGS 16
static char *argv_buf[MAX_ARGS];
static char  arg_store[INPUT_MAX];

static int parse_args(const char *input) {
    scpy(arg_store, input, INPUT_MAX);
    int argc = 0;
    char *p = arg_store;
    while (*p && argc < MAX_ARGS) {
        while (sisspace(*p)) p++;
        if (!*p) break;
        argv_buf[argc++] = p;
        while (*p && !sisspace(*p)) p++;
        if (*p) *p++ = '\0';
    }
    return argc;
}

/* ---- history ---- */
static char history[HISTORY_MAX][INPUT_MAX];
static int  hist_count = 0;
static int  hist_idx   = 0;

static void history_add(const char *line) {
    if (slen(line) == 0) return;
    /* avoid duplicate of last */
    if (hist_count > 0 && scmp(history[(hist_count-1)%HISTORY_MAX], line)==0) return;
    scpy(history[hist_count % HISTORY_MAX], line, INPUT_MAX);
    hist_count++;
    hist_idx = hist_count;
}

/* ---- readline with arrow keys & backspace ---- */
static char input_buf[INPUT_MAX];
static int  input_len = 0;

static void readline(void) {
    input_len = 0;
    input_buf[0] = '\0';
    hist_idx = hist_count;

    while (1) {
        char c = keyboard_getchar();

        /* Enter */
        if (c == '\n') {
            terminal_putchar('\n');
            input_buf[input_len] = '\0';
            history_add(input_buf);
            return;
        }
        /* Backspace */
        if (c == '\b') {
            if (input_len > 0) {
                input_len--;
                input_buf[input_len] = '\0';
                terminal_putchar('\b');
            }
            continue;
        }
        /* Normal char */
        if (c >= 32 && c < 127 && input_len < INPUT_MAX-1) {
            input_buf[input_len++] = c;
            input_buf[input_len]   = '\0';
            terminal_putchar(c);
        }
    }
}

/* ---- prompt ---- */
static void print_prompt(void) {
    char pwd[512];
    fs_pwd(pwd, sizeof(pwd));
    terminal_write_color("ark", COLOR_LIGHT_GREEN, COLOR_BLACK);
    terminal_write_color("@", COLOR_WHITE, COLOR_BLACK);
    terminal_write_color("ArkOS", COLOR_LIGHT_CYAN, COLOR_BLACK);
    terminal_write_color(":", COLOR_WHITE, COLOR_BLACK);
    terminal_write_color(pwd, COLOR_LIGHT_BLUE, COLOR_BLACK);
    terminal_write_color(" $ ", COLOR_YELLOW, COLOR_BLACK);
}

/* ======================================================
 *  BUILT-IN COMMANDS
 * ====================================================== */

static void cmd_help(void) {
    terminal_setcolor(COLOR_LIGHT_CYAN, COLOR_BLACK);
    terminal_writeline("ArkOS Shell Commands:");
    terminal_setcolor(COLOR_LIGHT_GREY, COLOR_BLACK);
    terminal_writeline("  ls              List directory contents");
    terminal_writeline("  ls -l           List with details");
    terminal_writeline("  cd <dir>        Change directory");
    terminal_writeline("  pwd             Print working directory");
    terminal_writeline("  mkdir <dir>     Create directory");
    terminal_writeline("  rmdir <dir>     Remove empty directory");
    terminal_writeline("  touch <file>    Create empty file");
    terminal_writeline("  rm <file>       Remove file");
    terminal_writeline("  echo <text>     Print text");
    terminal_writeline("  cat <file>      Display file contents");
    terminal_writeline("  write <f> <txt> Write text to file");
    terminal_writeline("  clear           Clear screen");
    terminal_writeline("  uname           System information");
    terminal_writeline("  whoami          Current user");
    terminal_writeline("  uptime          System uptime");
    terminal_writeline("  history         Command history");
    terminal_writeline("  tree            Directory tree");
    terminal_writeline("  cp <src> <dst>  Copy file");
    terminal_writeline("  mv <src> <dst>  Move/rename file");
    terminal_writeline("  help            This help message");
    terminal_writeline("  reboot          Reboot system");
    terminal_writeline("  halt            Halt system");
}

static void cmd_ls(int argc, char **argv) {
    char buf[2048];
    fs_ls(buf, sizeof(buf));
    if (buf[0] == '\0') {
        terminal_writeline("(empty)");
        return;
    }

    int long_mode = (argc >= 2 && scmp(argv[1], "-l")==0);

    if (!long_mode) {
        terminal_writeline(buf);
        return;
    }

    /* Long listing: iterate children */
    int cwd = fs_get_cwd();
    fs_node_t *d = fs_get_node(cwd);
    if (!d) return;
    terminal_setcolor(COLOR_DARK_GREY, COLOR_BLACK);
    terminal_writeline("type  size    name");
    terminal_writeline("----  ------  ----");
    terminal_setcolor(COLOR_LIGHT_GREY, COLOR_BLACK);
    for (int i = 0; i < d->num_children; i++) {
        fs_node_t *child = fs_get_node(d->children[i]);
        if (!child) continue;
        if (child->type == NODE_DIR) {
            terminal_write_color("dir   ", COLOR_LIGHT_CYAN, COLOR_BLACK);
            terminal_write("     -  ");
            terminal_write_color(child->name, COLOR_LIGHT_CYAN, COLOR_BLACK);
            terminal_write("/\n");
        } else {
            terminal_write_color("file  ", COLOR_LIGHT_GREEN, COLOR_BLACK);
            kprintf("%6d  ", (int)child->data_len);
            terminal_write_color(child->name, COLOR_LIGHT_GREEN, COLOR_BLACK);
            terminal_putchar('\n');
        }
    }
}

static void cmd_cd(int argc, char **argv) {
    const char *path = (argc >= 2) ? argv[1] : "/";
    int r = fs_cd(path);
    if (r == -1)
        kprintf("cd: %s: No such file or directory\n", path);
    else if (r == -2)
        kprintf("cd: %s: Not a directory\n", path);
}

static void cmd_pwd(void) {
    char buf[512];
    fs_pwd(buf, sizeof(buf));
    terminal_writeline(buf);
}

static void cmd_mkdir(int argc, char **argv) {
    if (argc < 2) { terminal_writeline("Usage: mkdir <dirname>"); return; }
    for (int i = 1; i < argc; i++) {
        int r = fs_mkdir(argv[i]);
        if (r < 0) kprintf("mkdir: cannot create '%s': exists or no space\n", argv[i]);
    }
}

static void cmd_rmdir(int argc, char **argv) {
    if (argc < 2) { terminal_writeline("Usage: rmdir <dirname>"); return; }
    int r = fs_rmdir(argv[1]);
    if (r == -1) kprintf("rmdir: %s: No such directory\n", argv[1]);
    else if (r == -2) kprintf("rmdir: %s: Directory not empty\n", argv[1]);
}

static void cmd_touch(int argc, char **argv) {
    if (argc < 2) { terminal_writeline("Usage: touch <filename>"); return; }
    for (int i = 1; i < argc; i++) {
        int r = fs_touch(argv[i]);
        if (r < 0) kprintf("touch: cannot create '%s'\n", argv[i]);
    }
}

static void cmd_rm(int argc, char **argv) {
    if (argc < 2) { terminal_writeline("Usage: rm <filename>"); return; }
    for (int i = 1; i < argc; i++) {
        int r = fs_rm(argv[i]);
        if (r < 0) kprintf("rm: cannot remove '%s': No such file\n", argv[i]);
    }
}

static void cmd_echo(int argc, char **argv) {
    for (int i = 1; i < argc; i++) {
        if (i > 1) terminal_putchar(' ');
        terminal_write(argv[i]);
    }
    terminal_putchar('\n');
}

static void cmd_cat(int argc, char **argv) {
    if (argc < 2) { terminal_writeline("Usage: cat <filename>"); return; }
    char buf[FS_MAX_DATA + 1];
    int r = fs_read(argv[1], buf, sizeof(buf));
    if (r < 0) kprintf("cat: %s: No such file\n", argv[1]);
    else       terminal_write(buf);
}

static void cmd_write(int argc, char **argv) {
    if (argc < 3) { terminal_writeline("Usage: write <file> <content...>"); return; }
    /* Concatenate args 2.. into data */
    char data[FS_MAX_DATA];
    data[0] = '\0';
    for (int i = 2; i < argc; i++) {
        if (i > 2) scat(data, " ", sizeof(data));
        scat(data, argv[i], sizeof(data));
    }
    scat(data, "\n", sizeof(data));
    /* Create file if not exists */
    fs_touch(argv[1]);
    int r = fs_write(argv[1], data, slen(data));
    if (r < 0) kprintf("write: cannot write to '%s'\n", argv[1]);
}

static void cmd_cp(int argc, char **argv) {
    if (argc < 3) { terminal_writeline("Usage: cp <src> <dst>"); return; }
    char buf[FS_MAX_DATA];
    int r = fs_read(argv[1], buf, sizeof(buf));
    if (r < 0) { kprintf("cp: %s: No such file\n", argv[1]); return; }
    fs_touch(argv[2]);
    fs_write(argv[2], buf, (size_t)r);
}

static void cmd_mv(int argc, char **argv) {
    if (argc < 3) { terminal_writeline("Usage: mv <src> <dst>"); return; }
    char buf[FS_MAX_DATA];
    int r = fs_read(argv[1], buf, sizeof(buf));
    if (r < 0) { kprintf("mv: %s: No such file\n", argv[1]); return; }
    fs_touch(argv[2]);
    fs_write(argv[2], buf, (size_t)r);
    fs_rm(argv[1]);
}

static void cmd_uname(int argc, char **argv) {
    int all = (argc>=2 && scmp(argv[1],"-a")==0);
    terminal_write_color("ArkOS", COLOR_LIGHT_CYAN, COLOR_BLACK);
    if (all)
        terminal_write(" arkos 1.0.0 #1 SMP x86 i686 GNU-free");
    terminal_putchar('\n');
}

static void cmd_whoami(void) {
    terminal_writeline("ark");
}

/* Simple tick counter via PIT */
static uint32_t get_ticks(void) {
    /* We just read a rough counter — no IRQ setup, use RDTSC as proxy */
    uint32_t lo;
    __asm__ volatile ("rdtsc" : "=a"(lo) : : "edx");
    return lo / 1000000; /* rough seconds */
}

static void cmd_uptime(void) {
    kprintf("up %u seconds (approx)\n", get_ticks());
}

static void cmd_history(void) {
    int start = (hist_count > HISTORY_MAX) ? hist_count - HISTORY_MAX : 0;
    for (int i = start; i < hist_count; i++) {
        kprintf("  %3d  %s\n", i+1, history[i % HISTORY_MAX]);
    }
}

/* ---- tree helper ---- */
static void tree_recurse(int idx, int depth) {
    fs_node_t *d = fs_get_node(idx);
    if (!d || d->type != NODE_DIR) return;
    for (int i = 0; i < d->num_children; i++) {
        fs_node_t *child = fs_get_node(d->children[i]);
        if (!child) continue;
        for (int j = 0; j < depth; j++) terminal_write("  ");
        terminal_write("|-- ");
        if (child->type == NODE_DIR) {
            terminal_write_color(child->name, COLOR_LIGHT_CYAN, COLOR_BLACK);
            terminal_write("/\n");
            tree_recurse(d->children[i], depth+1);
        } else {
            terminal_write_color(child->name, COLOR_LIGHT_GREEN, COLOR_BLACK);
            terminal_putchar('\n');
        }
    }
}

static void cmd_tree(void) {
    char pwd[256]; fs_pwd(pwd, sizeof(pwd));
    terminal_write_color(pwd, COLOR_LIGHT_BLUE, COLOR_BLACK);
    terminal_putchar('\n');
    tree_recurse(fs_get_cwd(), 0);
}

static void cmd_reboot(void) {
    terminal_writeline("Rebooting ArkOS...");
    /* Triple fault reboot */
    __asm__ volatile (
        "cli\n"
        "lidt (0)\n"
        "int $3\n"
    );
}

static void cmd_halt(void) {
    terminal_setcolor(COLOR_LIGHT_RED, COLOR_BLACK);
    terminal_writeline("System halted. Safe to power off.");
    terminal_setcolor(COLOR_LIGHT_GREY, COLOR_BLACK);
    __asm__ volatile ("cli; hlt");
}

/* ---- MOTD ---- */
static void print_banner(void) {
    terminal_setcolor(COLOR_LIGHT_CYAN, COLOR_BLACK);
    terminal_writeline("   _         _    ___  ____  ");
    terminal_writeline("  / \\   _ __| | _/ _ \\/ ___| ");
    terminal_writeline(" / _ \\ | '__| |/ / | | \\___ \\ ");
    terminal_writeline("/ ___ \\| |  |   <| |_| |___) |");
    terminal_writeline("/_/   \\_\\_|  |_|\\_\\\\___/|____/ ");
    terminal_putchar('\n');
    terminal_setcolor(COLOR_YELLOW, COLOR_BLACK);
    terminal_writeline("  ArkOS v1.0.0  |  Bare-metal x86 OS");
    terminal_setcolor(COLOR_DARK_GREY, COLOR_BLACK);
    terminal_writeline("  Type 'help' for available commands\n");
    terminal_setcolor(COLOR_LIGHT_GREY, COLOR_BLACK);
}

/* ======================================================
 *  MAIN SHELL LOOP
 * ====================================================== */
void shell_run(void) {
    print_banner();

    while (1) {
        print_prompt();
        readline();

        if (input_buf[0] == '\0') continue;

        int argc = parse_args(input_buf);
        if (argc == 0) continue;

        char **argv = argv_buf;
        char  *cmd  = argv[0];

        if      (scmp(cmd, "help")   == 0) cmd_help();
        else if (scmp(cmd, "ls")     == 0) cmd_ls(argc, argv);
        else if (scmp(cmd, "cd")     == 0) cmd_cd(argc, argv);
        else if (scmp(cmd, "pwd")    == 0) cmd_pwd();
        else if (scmp(cmd, "mkdir")  == 0) cmd_mkdir(argc, argv);
        else if (scmp(cmd, "rmdir")  == 0) cmd_rmdir(argc, argv);
        else if (scmp(cmd, "touch")  == 0) cmd_touch(argc, argv);
        else if (scmp(cmd, "rm")     == 0) cmd_rm(argc, argv);
        else if (scmp(cmd, "echo")   == 0) cmd_echo(argc, argv);
        else if (scmp(cmd, "cat")    == 0) cmd_cat(argc, argv);
        else if (scmp(cmd, "write")  == 0) cmd_write(argc, argv);
        else if (scmp(cmd, "cp")     == 0) cmd_cp(argc, argv);
        else if (scmp(cmd, "mv")     == 0) cmd_mv(argc, argv);
        else if (scmp(cmd, "uname")  == 0) cmd_uname(argc, argv);
        else if (scmp(cmd, "whoami") == 0) cmd_whoami();
        else if (scmp(cmd, "uptime") == 0) cmd_uptime();
        else if (scmp(cmd, "history")== 0) cmd_history();
        else if (scmp(cmd, "tree")   == 0) cmd_tree();
        else if (scmp(cmd, "clear")  == 0) terminal_clear();
        else if (scmp(cmd, "reboot") == 0) cmd_reboot();
        else if (scmp(cmd, "halt")   == 0) cmd_halt();
        else if (scmp(cmd, "exit")   == 0) cmd_halt();
        else {
            terminal_write_color(cmd, COLOR_LIGHT_RED, COLOR_BLACK);
            terminal_writeline(": command not found. Type 'help' for commands.");
        }
    }
}
