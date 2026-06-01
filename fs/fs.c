#include "../include/fs.h"
#include <stddef.h>
#include <stdint.h>

/* ---- tiny string helpers (no libc) ---- */
static size_t kstrlen(const char *s) {
    size_t n = 0; while (s[n]) n++; return n;
}
static int kstrcmp(const char *a, const char *b) {
    while (*a && *a == *b) { a++; b++; }
    return (unsigned char)*a - (unsigned char)*b;
}
static void kstrcpy(char *d, const char *s, size_t n) {
    size_t i = 0;
    for (; i < n - 1 && s[i]; i++) d[i] = s[i];
    d[i] = '\0';
}
static void kmemcpy(void *d, const void *s, size_t n) {
    char *dd = d; const char *ss = s;
    for (size_t i = 0; i < n; i++) dd[i] = ss[i];
}
static void kstrncat(char *d, const char *s, size_t max) {
    size_t dl = kstrlen(d);
    size_t i  = 0;
    while (s[i] && dl + i + 1 < max) { d[dl + i] = s[i]; i++; }
    d[dl + i] = '\0';
}

/* ---- node pool ---- */
static fs_node_t nodes[FS_MAX_NODES];
static int       cwd_idx = 0;      /* root = 0 */
static int       next_free = 1;

static int alloc_node(void) {
    for (int i = 1; i < FS_MAX_NODES; i++) {
        if (!nodes[i].in_use) { nodes[i].in_use = 1; return i; }
    }
    return -1;
}

void fs_init(void) {
    /* Clear all nodes */
    for (int i = 0; i < FS_MAX_NODES; i++) {
        nodes[i].in_use      = 0;
        nodes[i].num_children = 0;
        nodes[i].data_len    = 0;
        nodes[i].parent      = 0;
    }
    /* Create root directory */
    nodes[0].in_use = 1;
    nodes[0].type   = NODE_DIR;
    nodes[0].parent = 0;
    kstrcpy(nodes[0].name, "/", FS_MAX_NAME);

    /* Create some default dirs */
    cwd_idx = 0;
    fs_mkdir("home");
    fs_mkdir("etc");
    fs_mkdir("bin");
    fs_mkdir("tmp");

    /* Go into home and add user dir */
    int saved = cwd_idx;
    int home  = fs_resolve("home");
    if (home >= 0) {
        cwd_idx = home;
        fs_mkdir("user");
        cwd_idx = saved;
    }

    /* /etc/motd */
    int etc = fs_resolve("etc");
    if (etc >= 0) {
        cwd_idx = etc;
        fs_touch("motd");
        fs_write("motd", "Welcome to ArkOS!\n", 18);
        cwd_idx = saved;
    }

    /* Start in /home/user */
    int user = -1;
    if (home >= 0) {
        int old = cwd_idx;
        cwd_idx = home;
        user = fs_resolve("user");
        cwd_idx = old;
    }
    cwd_idx = (user >= 0) ? user : 0;
    (void)next_free;
}

int fs_get_cwd(void) { return cwd_idx; }
void fs_set_cwd(int idx) { cwd_idx = idx; }

fs_node_t *fs_get_node(int idx) {
    if (idx < 0 || idx >= FS_MAX_NODES || !nodes[idx].in_use) return 0;
    return &nodes[idx];
}

/* Find child of dir by name */
static int find_child(int dir, const char *name) {
    fs_node_t *d = &nodes[dir];
    for (int i = 0; i < d->num_children; i++) {
        int ci = d->children[i];
        if (nodes[ci].in_use && kstrcmp(nodes[ci].name, name) == 0)
            return ci;
    }
    return -1;
}

/* Resolve relative or absolute path */
int fs_resolve(const char *path) {
    if (!path || !path[0]) return cwd_idx;

    int cur;
    const char *p = path;

    if (p[0] == '/') {
        cur = 0;   /* start from root */
        p++;
    } else {
        cur = cwd_idx;
    }

    /* Walk components */
    char comp[FS_MAX_NAME];
    while (*p) {
        /* Extract component */
        int i = 0;
        while (*p && *p != '/') comp[i++] = *p++;
        comp[i] = '\0';
        if (*p == '/') p++;

        if (comp[0] == '\0' || kstrcmp(comp, ".") == 0) continue;
        if (kstrcmp(comp, "..") == 0) {
            cur = nodes[cur].parent;
            continue;
        }
        int child = find_child(cur, comp);
        if (child < 0) return -1;
        cur = child;
    }
    return cur;
}

int fs_mkdir(const char *name) {
    if (find_child(cwd_idx, name) >= 0) return -1; /* exists */
    int idx = alloc_node();
    if (idx < 0) return -1;
    nodes[idx].type   = NODE_DIR;
    nodes[idx].parent = cwd_idx;
    nodes[idx].num_children = 0;
    nodes[idx].data_len = 0;
    kstrcpy(nodes[idx].name, name, FS_MAX_NAME);

    fs_node_t *par = &nodes[cwd_idx];
    if (par->num_children >= FS_MAX_CHILDREN) { nodes[idx].in_use = 0; return -1; }
    par->children[par->num_children++] = idx;
    return idx;
}

int fs_touch(const char *name) {
    if (find_child(cwd_idx, name) >= 0) return 0; /* already exists, ok */
    int idx = alloc_node();
    if (idx < 0) return -1;
    nodes[idx].type     = NODE_FILE;
    nodes[idx].parent   = cwd_idx;
    nodes[idx].data_len = 0;
    kstrcpy(nodes[idx].name, name, FS_MAX_NAME);

    fs_node_t *par = &nodes[cwd_idx];
    if (par->num_children >= FS_MAX_CHILDREN) { nodes[idx].in_use = 0; return -1; }
    par->children[par->num_children++] = idx;
    return idx;
}

int fs_write(const char *name, const char *data, size_t len) {
    int idx = find_child(cwd_idx, name);
    if (idx < 0) return -1;
    if (nodes[idx].type != NODE_FILE) return -1;
    if (len > FS_MAX_DATA) len = FS_MAX_DATA;
    kmemcpy(nodes[idx].data, data, len);
    nodes[idx].data_len = len;
    return (int)len;
}

int fs_read(const char *name, char *buf, size_t bufsz) {
    int idx = find_child(cwd_idx, name);
    if (idx < 0) return -1;
    if (nodes[idx].type != NODE_FILE) return -1;
    size_t n = nodes[idx].data_len;
    if (n > bufsz - 1) n = bufsz - 1;
    kmemcpy(buf, nodes[idx].data, n);
    buf[n] = '\0';
    return (int)n;
}

static void remove_child(int dir, int child_idx) {
    fs_node_t *d = &nodes[dir];
    for (int i = 0; i < d->num_children; i++) {
        if (d->children[i] == child_idx) {
            d->children[i] = d->children[--d->num_children];
            return;
        }
    }
}

int fs_rm(const char *name) {
    int idx = find_child(cwd_idx, name);
    if (idx < 0) return -1;
    if (nodes[idx].type != NODE_FILE) return -1;
    remove_child(cwd_idx, idx);
    nodes[idx].in_use = 0;
    return 0;
}

int fs_rmdir(const char *name) {
    int idx = find_child(cwd_idx, name);
    if (idx < 0) return -1;
    if (nodes[idx].type != NODE_DIR) return -1;
    if (nodes[idx].num_children > 0) return -2; /* not empty */
    remove_child(cwd_idx, idx);
    nodes[idx].in_use = 0;
    return 0;
}

int fs_ls(char *out, size_t outsz) {
    out[0] = '\0';
    fs_node_t *d = &nodes[cwd_idx];
    for (int i = 0; i < d->num_children; i++) {
        int ci = d->children[i];
        if (!nodes[ci].in_use) continue;
        kstrncat(out, nodes[ci].name, outsz);
        if (nodes[ci].type == NODE_DIR) kstrncat(out, "/", outsz);
        kstrncat(out, "  ", outsz);
    }
    return 0;
}

int fs_cd(const char *path) {
    int idx = fs_resolve(path);
    if (idx < 0) return -1;
    if (nodes[idx].type != NODE_DIR) return -2;
    cwd_idx = idx;
    return 0;
}

void fs_pwd(char *buf, size_t bufsz) {
    /* Build path by walking up to root */
    char parts[32][FS_MAX_NAME];
    int  depth = 0;
    int  cur   = cwd_idx;

    while (cur != 0 && depth < 32) {
        kstrcpy(parts[depth++], nodes[cur].name, FS_MAX_NAME);
        cur = nodes[cur].parent;
    }

    buf[0] = '\0';
    if (depth == 0) { kstrcpy(buf, "/", bufsz); return; }

    for (int i = depth - 1; i >= 0; i--) {
        kstrncat(buf, "/", bufsz);
        kstrncat(buf, parts[i], bufsz);
    }
}
